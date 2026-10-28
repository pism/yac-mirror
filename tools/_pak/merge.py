# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause
#
# Content partially generated with the assistance of AI tools.
# Claude Code: Opus 5

"""Merge per-rank CSV traces into combined trace data.

Merging combines the per-rank files of each component, pairs PUT/GET events
across components (pair_id), derives the nesting (depth/parent_line), and
folds the cross-rank clock alignment into tstart/tend so that all ranks
share a common timeline.
"""

import glob
import logging
import os
import re
from pathlib import Path

import numpy as np
import pandas as pd

from _pak.trace_io import (
    COLUMNS,
    FIELD_EVENT_TYPES,
    PAIR_ID_REGION,
    PAIR_ID_SETUP,
    ACTION_NAMES,
    PAIR_ID_UNMATCHED,
    PARENT_LINE_NONE,
    REGION_TYPES,
    SETUP_TYPES,
    apply_enddef_alignment,
    validate_legend,
    assign_nesting,
    compute_abs_times,
    rank_from_path,
    check_pak_version,
    read_legend,
    read_meta,
)

logger = logging.getLogger(__name__)


def detect_components(trace_dir):
    """Return the component names found as [component]_r[N].csv."""
    components = set()
    for f in glob.glob(os.path.join(trace_dir, "*_r*.csv")):
        m = re.match(r"^(.+)_r\d+\.csv$", os.path.basename(f))
        if m:
            components.add(m.group(1))
    return sorted(components)


def merge_component(trace_dir, component):
    """Merge the per-rank CSVs of one component in memory.

    Returns:
        (DataFrame, meta) or None if nothing could be merged.  The meta
        dict carries the global metadata of the lowest rank plus per-rank
        clock references in 'rank_meta'.
    """
    files = sorted(
        glob.glob(os.path.join(trace_dir, f"{component}_r*.csv")),
        key=rank_from_path,
    )
    if not files:
        logger.warning("no files found for component %r in %s", component, trace_dir)
        return None

    rank_metas = {
        rank_from_path(f): read_meta(f) for f in files if rank_from_path(f) >= 0
    }
    if not rank_metas:
        logger.warning("could not parse metadata for component %r", component)
        return None
    first_meta = rank_metas[min(rank_metas)]
    check_pak_version(
        first_meta, f"{component} (rank {min(rank_metas)})")

    frames = []
    for fpath in files:
        df = pd.read_csv(
            fpath,
            sep="\t",
            comment="#",
            dtype={"rank": "Int64", "put_idx": "Int64", "action": "Int64"},
            na_values=[""],
            keep_default_na=True,
            parse_dates=False,
        )
        if not df.empty:
            frames.append(df)

    merged = pd.concat(frames, ignore_index=True) if frames else pd.DataFrame(columns=COLUMNS)

    for col in ("field", "component", "grid", "type", "datetime"):
        if col in merged.columns:
            merged[col] = merged[col].fillna("").astype(str)
    for col in ("rank", "put_idx", "action"):
        if col in merged.columns:
            merged[col] = merged[col].fillna(-1).astype(int)

    meta = {}
    comment_lines = []
    if first_meta.get("yac_pak_version"):
        comment_lines.append(f"# yac_pak_version={first_meta['yac_pak_version']}")
        meta["yac_pak_version"] = first_meta["yac_pak_version"]
    comment_lines.append(f"# trace_stride={first_meta.get('trace_stride', 1)}")
    meta["trace_stride"] = first_meta.get("trace_stride", 1)
    for rank in sorted(rank_metas):
        wt = rank_metas[rank].get("wtime_ref", "")
        ep = rank_metas[rank].get("epoch_ref", "")
        if wt != "" and ep != "":
            comment_lines.append(
                f"# rank_meta rank={rank} wtime_ref={wt} epoch_ref={ep}"
            )
    meta["rank_meta"] = {
        r: {k: v for k, v in rm.items() if k != "_comment_lines"}
        for r, rm in rank_metas.items()
    }
    meta["_comment_lines"] = comment_lines

    print(
        f"  Merged {len(files)} file(s) for {component}"
        f"  ({len(merged)} events, {len(rank_metas)} rank(s))"
    )
    return merged, meta


def find_coupling_config(trace_dir):
    """Return the coupling_config.yaml of a trace directory, if any.

    YAC PAK writes it there when YAC_PAK_TRACE_CONFIG=1.
    """
    path = os.path.join(trace_dir, "coupling_config.yaml")
    return path if os.path.isfile(path) else None


def read_field_aliases(path):
    """Map (component, field) of both sides of a couple to one name.

    YAC writes 'field: {src: temp, tgt: temp_output}' when the two sides name
    a field differently. The trace then holds 'temp' on the PUT and
    'temp_output' on the GET, which never pair. Mapping both to the source
    name restores the pairing.

    Returns:
        ((component, field) -> shared name, configured components), or
        (None, None) if the file cannot be read.
    """
    try:
        import yaml
    except ImportError:
        logger.warning(
            "%s found but PyYAML is not installed; coupling configuration "
            "ignored. Install with:  pip install pyyaml",
            path,
        )
        return None, None

    with open(path, "r", encoding="utf-8") as f:
        config = yaml.safe_load(f) or {}

    aliases = {}
    for couple in config.get("coupling") or []:
        field = couple.get("field")
        if not isinstance(field, dict):
            continue  # both sides use the same name
        src, tgt = field.get("src"), field.get("tgt")
        if not src or not tgt:
            continue
        aliases[(couple.get("src_component"), src)] = src
        aliases[(couple.get("tgt_component"), tgt)] = src

    components = {
        comp.get("name")
        for comp in (config.get("debug_definitions") or {}).get("components") or []
    }
    return aliases, components - {None}


def _check_components(dfs, components, config):
    """Warn about trace components the coupling configuration does not have."""
    if not components:
        return
    traced = set()
    for df in dfs:
        if "component" in df.columns:
            traced |= set(df.loc[df["component"] != "", "component"])
    unknown = sorted(traced - components)
    if unknown:
        logger.warning(
            "component(s) %s are not in %s (configured: %s); their events "
            "cannot be paired through the configuration.",
            ", ".join(unknown),
            config,
            ", ".join(sorted(components)),
        )


def assign_pair_ids(dfs, aliases=None):
    """Assign pair_ids across all DataFrames in a shared namespace.

    Coupling events sharing a (datetime, action, field) key get the same
    non-negative pair_id, which links a PUT in one component file to the
    matching GET in another. Setup events get PAIR_ID_SETUP, regions
    PAIR_ID_REGION.

    Args:
        dfs:     DataFrames to pair together.
        aliases: (component, field) -> shared field name, see
                 read_field_aliases.

    Returns:
        One int64 array of pair_ids per DataFrame.
    """
    results = []
    keys, owners, positions = [], [], []

    for i, df in enumerate(dfs):
        types = df["type"].to_numpy()
        pair_ids = np.full(len(df), PAIR_ID_UNMATCHED, dtype=np.int64)
        pair_ids[np.isin(types, list(SETUP_TYPES))] = PAIR_ID_SETUP
        pair_ids[np.isin(types, list(REGION_TYPES))] = PAIR_ID_REGION
        results.append(pair_ids)

        has_dt = (df["datetime"].str.strip() != "").to_numpy()
        pos = np.flatnonzero((pair_ids == PAIR_ID_UNMATCHED) & has_dt)
        if not len(pos):
            continue
        coup = df.iloc[pos]
        fields = coup["field"].astype(str)
        if aliases:
            fields = pd.Series(
                [
                    aliases.get((comp, field), field)
                    for comp, field in zip(coup["component"], fields)
                ],
                index=fields.index,
            )
        keys.append(
            coup["datetime"].astype(str)
            + "\x00"
            + coup["action"].astype(str)
            + "\x00"
            + fields
        )
        owners.append(np.full(len(pos), i))
        positions.append(pos)

    if not keys:
        logger.info(
            "pair_id assignment: no matching coupling events in %d file(s)",
            len(dfs),
        )
        return results

    codes, uniques = pd.factorize(pd.concat(keys, ignore_index=True))
    owners = np.concatenate(owners)
    positions = np.concatenate(positions)
    for i, pair_ids in enumerate(results):
        sel = owners == i
        pair_ids[positions[sel]] = codes[sel]

    logger.info(
        "pair_id assignment: %d distinct pair_id(s) from %d events "
        "across %d file(s)",
        len(uniques),
        len(codes),
        len(dfs),
    )
    return results


_COUPLING_COLS = [
    "rank", "tstart", "tend", "duration",
    "field", "grid", "type", "put_idx", "datetime", "action", "pair_id",
]
_SETUP_COLS = [
    "rank", "tstart", "tend", "duration", "depth", "parent_line", "type",
]
_REGION_COLS = [
    "rank", "tstart", "tend", "duration", "depth", "parent_line", "name",
]


def _convert_parent_lines(sub_df, idx_to_line):
    """Replace DataFrame-index parent_line values with file line numbers."""
    if not len(sub_df) or "parent_line" not in sub_df.columns:
        return sub_df
    parent = sub_df["parent_line"].to_numpy(dtype=np.int64)
    valid = parent >= 0
    line_values = np.full_like(parent, PARENT_LINE_NONE)
    line_values[valid] = idx_to_line[parent[valid]]
    sub_df = sub_df.copy()
    sub_df["parent_line"] = line_values
    return sub_df


def _build_string_dict(*series):
    """Build a sorted ``{string: int}`` mapping from one or more Series."""
    values = set()
    for s in series:
        values.update(s.dropna().unique())
    values.discard("")
    return {s: i for i, s in enumerate(sorted(values))}


def _encode_col(df, col, mapping):
    """Replace string column *col* with integer indices from *mapping*."""
    if col not in df.columns or not mapping:
        return df
    df = df.copy()
    df[col] = df[col].map(mapping).fillna(-1).astype(int)
    return df


def _write_trace_csv(
    df, meta, output_path, clock_sync, component, string_dicts,
    renamed=0,
):
    """Write one trace DataFrame as a three-table merged CSV.

    Table 1 (coupling_event) holds field events, table 2 (setup) holds
    setup events, table 3 (region) holds REGION events.  The component
    column is constant per file and stored in the metadata header instead.
    String columns (field, grid, type, action) are dictionary-encoded
    using the shared *string_dicts* written to ``trace_metadata.csv``.
    """
    markers = {
        "merged": "true",
        "component": component,
        "pair_id_method": "datetime_action_field" + ("_config" if renamed else ""),
        "clock_sync": clock_sync,
        "nesting_method": "timestamp_containment",
    }
    comment_lines = [
        line
        for line in meta.get("_comment_lines", [])
        if line.lstrip("# ").partition("=")[0].strip() not in markers
    ]
    comment_lines += [f"# {k}={v}" for k, v in markers.items()]

    types = df["type"]
    is_field = types.isin(FIELD_EVENT_TYPES)
    is_region = types.isin(REGION_TYPES)
    is_setup = ~is_field & ~is_region

    field_df = df[is_field]
    setup_df = df[is_setup]
    region_df = df[is_region]

    field_df = _encode_col(field_df, "field", string_dicts.get("field", {}))
    field_df = _encode_col(field_df, "grid", string_dicts.get("grid", {}))
    field_df = _encode_col(field_df, "type", string_dicts.get("type", {}))
    field_df = _encode_col(
        field_df, "datetime", string_dicts.get("datetime", {}))
    if "action" in field_df.columns:
        field_df["action"] = (
            field_df["action"].map(ACTION_NAMES).fillna("UNKNOWN"))
    field_df = _encode_col(field_df, "action", string_dicts.get("action", {}))
    setup_df = _encode_col(setup_df, "type", string_dicts.get("type", {}))
    region_df = _encode_col(region_df, "field", string_dicts.get("field", {}))

    n_meta = len(comment_lines)
    n_field = len(field_df)
    n_setup = len(setup_df)

    if "parent_line" in df.columns and (len(setup_df) or len(region_df)):
        idx_to_line = np.full(len(df), -1, dtype=np.int64)
        idx_to_line[np.flatnonzero(is_field.to_numpy())] = (
            np.arange(n_field, dtype=np.int64) + n_meta + 3
        )
        idx_to_line[np.flatnonzero(is_setup.to_numpy())] = (
            np.arange(n_setup, dtype=np.int64) + n_meta + n_field + 5
        )
        idx_to_line[np.flatnonzero(is_region.to_numpy())] = (
            np.arange(len(region_df), dtype=np.int64)
            + n_meta + n_field + n_setup + 7
        )
        setup_df = _convert_parent_lines(setup_df, idx_to_line)
        region_df = _convert_parent_lines(region_df, idx_to_line)

    if "field" in region_df.columns:
        region_df = region_df.rename(columns={"field": "name"})

    coupling_cols = [c for c in _COUPLING_COLS if c in field_df.columns]
    setup_cols = [c for c in _SETUP_COLS if c in setup_df.columns]
    region_cols = [c for c in _REGION_COLS if c in region_df.columns]

    with Path(output_path).open("w", encoding="utf-8") as out:
        out.write("".join(line + "\n" for line in comment_lines))
        out.write("# table=coupling_event\n")
        field_df[coupling_cols].to_csv(
            out, index=False, float_format="%.9f",
        )
        out.write("# table=setup\n")
        setup_df[setup_cols].to_csv(
            out, index=False, float_format="%.9f",
        )
        out.write("# table=region\n")
        region_df[region_cols].to_csv(
            out, index=False, float_format="%.9f",
        )


def _apply_alignment(dfs):
    """Replace tstart/tend with aligned values and drop abs_tstart/abs_tend.

    The per-rank shift ``abs_tstart - tstart`` is constant within a rank.
    Subtracting the global minimum keeps timestamps near their original
    magnitude, preserving full float64 precision (epoch-scale values would
    lose ~0.5 us).
    """
    shifts = {}
    for df in dfs:
        per_rank = (df["abs_tstart"] - df["tstart"]).groupby(df["rank"]).first()
        shifts.update(per_rank.to_dict())

    if not shifts:
        return dfs

    shift_min = min(shifts.values())
    result = []
    for df in dfs:
        df = df.copy()
        delta = df["rank"].map(shifts).fillna(0.0) - shift_min
        df["tstart"] += delta
        df["tend"] += delta
        df.drop(columns=["abs_tstart", "abs_tend"], inplace=True)
        result.append(df)
    return result


def enrich(dfs, metas, clock_sync="enddef", aliases=None):
    """Enrich DataFrames, sharing one pair_id namespace and one clock.

    All DataFrames are processed together, so that a PUT and its GET get the
    same pair_id and the ENDDEF alignment uses one median across all
    components.  The alignment is folded into tstart/tend.

    Args:
        dfs:        merged DataFrames (one per component).
        metas:      matching metadata dicts (same length).
        clock_sync: 'enddef' (default) or 'none'.
        aliases:    (component, field) -> shared field name, see
                    read_field_aliases.

    Returns:
        The enriched DataFrames (same length as *dfs*).
    """
    enriched = []
    for df, meta, pair_ids in zip(dfs, metas, assign_pair_ids(dfs, aliases)):
        df = df.copy()
        df["pair_id"] = pair_ids
        df = compute_abs_times(df, meta)
        df["depth"], df["parent_line"] = assign_nesting(df)
        enriched.append(df)

    if clock_sync == "enddef":
        enriched = apply_enddef_alignment(enriched)

    return _apply_alignment(enriched)


def _print_trace_stats(dfs, comp_names, paths=None):
    for i, (comp, df) in enumerate(zip(comp_names, dfs)):
        target = f" -> {paths[i]}" if paths else ""
        n_pairs = df.loc[df["pair_id"] >= 0, "pair_id"].nunique()
        print(
            f"  {comp}: {len(df)} rows{target}\n"
            f"    Matched coupling : {int((df['pair_id'] >= 0).sum())}"
            f" ({n_pairs} pair_id(s))\n"
            f"    Unmatched        : "
            f"{int((df['pair_id'] == PAIR_ID_UNMATCHED).sum())}\n"
            f"    Setup            : "
            f"{int((df['pair_id'] == PAIR_ID_SETUP).sum())}\n"
            f"    Nested regions   : "
            f"{int((df['pair_id'] == PAIR_ID_REGION).sum())}"
            f" (max nesting depth {int(df['depth'].max()) if len(df) else 0})"
        )


def _write_trace_metadata(dfs, output_dir):
    """Build shared string dictionaries and write ``trace_metadata.csv``.

    Returns:
        ``{name: {string: int}}`` for field, grid, type, datetime, action.
    """
    all_fields = []
    all_grids = []
    all_types = []
    all_datetimes = []
    all_actions = []
    for df in dfs:
        types = df["type"]
        is_field = types.isin(FIELD_EVENT_TYPES)
        is_region = types.isin(REGION_TYPES)
        all_fields.append(df.loc[is_field, "field"] if "field" in df.columns
                          else pd.Series(dtype=str))
        all_fields.append(df.loc[is_region, "field"] if "field" in df.columns
                          else pd.Series(dtype=str))
        all_grids.append(df.loc[is_field, "grid"] if "grid" in df.columns
                         else pd.Series(dtype=str))
        all_types.append(df.loc[is_field, "type"])
        all_types.append(df.loc[~is_field & ~is_region, "type"])
        all_datetimes.append(df.loc[is_field, "datetime"]
                             if "datetime" in df.columns
                             else pd.Series(dtype=str))
        all_actions.append(
            df.loc[is_field, "action"].map(ACTION_NAMES).fillna("UNKNOWN")
            if "action" in df.columns
            else pd.Series(dtype=str))

    string_dicts = {
        "field": _build_string_dict(*all_fields),
        "grid": _build_string_dict(*all_grids),
        "type": _build_string_dict(*all_types),
        "datetime": _build_string_dict(*all_datetimes),
        "action": _build_string_dict(*all_actions),
    }

    path = os.path.join(output_dir, "trace_metadata.csv")
    with open(path, "w", encoding="utf-8") as out:
        for name in ("field", "grid", "type", "datetime", "action"):
            mapping = string_dicts[name]
            if not mapping:
                continue
            out.write(f"# table={name}\n")
            for s in sorted(mapping, key=mapping.get):
                out.write(s + "\n")

    return string_dicts


def write_trace_csvs(dfs, metas, comp_names, output_dir, clock_sync,
                     aliases=None):
    """Write trace DataFrames to *_merged.csv files.

    Also writes ``trace_metadata.csv`` with shared string dictionaries.

    Returns:
        The paths of the written files.
    """
    os.makedirs(output_dir, exist_ok=True)
    string_dicts = _write_trace_metadata(dfs, output_dir)
    renamed = len(aliases or ()) // 2
    paths = []
    for comp, df, meta in zip(comp_names, dfs, metas):
        out_path = os.path.join(output_dir, f"{comp}_merged.csv")
        _write_trace_csv(
            df, meta, out_path, clock_sync, comp, string_dicts,
            renamed=renamed,
        )
        paths.append(out_path)
    _print_trace_stats(dfs, comp_names, paths)
    return paths


def merge(
    trace_dir,
    components=None,
    clock_sync="enddef",
    config=None,
):
    """Merge a whole trace directory into combined trace data.

    The coupling configuration is taken from trace_dir unless 'config' names
    another file; pass 'none' to ignore it.

    Returns:
        (trace_dfs, metas, comp_names, context) where context holds the
        clock_sync and aliases needed by write_trace_csvs.
    """
    if not os.path.isdir(trace_dir):
        raise SystemExit(f"ERROR: {trace_dir} is not a directory.")

    if config is None:
        config = find_coupling_config(trace_dir)
    elif config == "none":
        config = None
    elif not os.path.isfile(config):
        raise SystemExit(f"ERROR: coupling config {config} not found.")

    if not components:
        components = detect_components(trace_dir)
        if not components:
            raise SystemExit(f"ERROR: no per-rank CSV files found in {trace_dir}.")
        print(f"Detected components: {', '.join(components)}")

    legend = read_legend(trace_dir)
    validate_legend(legend)

    print("\n--- Merging ---")
    merged = [
        (comp, result)
        for comp in components
        if (result := merge_component(trace_dir, comp)) is not None
    ]
    if not merged:
        raise SystemExit("ERROR: no components merged successfully.")
    comp_names = [comp for comp, _ in merged]
    dfs, metas = zip(*[result for _, result in merged])

    aliases = None
    if config:
        aliases, cfg_components = read_field_aliases(config)
        if aliases is None:
            config = None
        else:
            print(
                f"  Coupling config {config}:"
                f" {len(aliases) // 2} renamed field(s)"
            )
            _check_components(list(dfs), cfg_components, config)

    print("\n--- Enriching ---")
    trace_dfs = enrich(list(dfs), list(metas), clock_sync=clock_sync, aliases=aliases)

    context = dict(
        clock_sync=clock_sync, aliases=aliases,
    )
    return list(trace_dfs), list(metas), comp_names, context
