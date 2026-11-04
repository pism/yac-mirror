# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause
#
# Content partially generated with the assistance of AI tools.
# Claude Code: Opus 5

"""Shared constants, CSV reading, and the columns 'merge' derives.

Everything here is independent of the output format: absolute timestamps,
ENDDEF clock alignment and REGION nesting.
"""

import glob
import json
import logging
import os
import re
from collections import defaultdict
from io import StringIO
from pathlib import Path

import numpy as np
import pandas as pd

logger = logging.getLogger(__name__)

# The names below mirror yac_pak_event_type_t (yac_pak.h) and
# enum yac_action_type (event.h). Trace metadata that declares a name
# not in these tables is rejected by validate_legend().

# CSV columns as written by yac_pak.c
COLUMNS = [
    "rank",
    "field",
    "component",
    "grid",
    "type",
    "put_idx",
    "datetime",
    "action",
    "tstart",
    "tend",
    "duration",
]

# Lifecycle events, no field coupling
SETUP_TYPES = frozenset({"INIT", "DEF_COMP", "SYNC_DEF", "ENDDEF", "FINALIZE"})

# Regions recorded *inside* another event; their duration is already part of
# the parent's and must never be added to a total. Name is in 'field'.
REGION_TYPES = frozenset({"REGION"})

# Field exchange events. AGET is the asynchronous GET. UPDATE and WAIT are
# not here: they move no data and take part in no flow arrow.
DATA_TRANSFER_TYPES = frozenset({"PUT", "GET", "AGET"})

# All field-associated event types (table 1 in the two-table file format).
FIELD_EVENT_TYPES = frozenset({"PUT", "GET", "AGET", "UPDATE", "WAIT"})

# Canonical type ordering for reports
ALL_TYPES = (
    "PUT",
    "GET",
    "AGET",
    "UPDATE",
    "WAIT",
    "INIT",
    "DEF_COMP",
    "SYNC_DEF",
    "ENDDEF",
    "FINALIZE",
    "REGION",
)

# YAC PAK's own action vocabulary (matches yac_pak_action_t).
ACTION_NAMES = {
    -1: "UNKNOWN",
    0: "NONE",
    1: "REDUCTION",
    2: "COUPLING",
    3: "OUT_OF_BOUND",
}

# pair_id sentinels
PAIR_ID_SETUP = -1  # setup-phase event (no field coupling)
PAIR_ID_UNMATCHED = -2  # coupling event with no matching partner
PAIR_ID_REGION = -3  # nested region (never paired)

# parent_line sentinel: event is not nested inside any other event
PARENT_LINE_NONE = -1

# (major, minor) pairs of yac_pak_version that this tool can read.
SUPPORTED_PAK_VERSIONS = {(0, 2)}


def check_pak_version(meta, path):
    """Check that the yac_pak_version in *meta* is supported.

    Raises SystemExit on an unsupported version and logs a warning when
    the header is missing entirely.
    """
    raw = meta.get("yac_pak_version")
    if raw is None:
        logger.warning("%s: no yac_pak_version in header", path)
        return
    version = str(raw).lstrip("v")
    parts = version.split(".")
    try:
        major, minor = int(parts[0]), int(parts[1])
    except (IndexError, ValueError):
        raise SystemExit(
            f"ERROR: {path}: cannot parse yac_pak_version '{raw}'"
        )
    if (major, minor) not in SUPPORTED_PAK_VERSIONS:
        supported = ", ".join(
            f"v{M}.{m}" for M, m in sorted(SUPPORTED_PAK_VERSIONS))
        raise SystemExit(
            f"ERROR: {path}: yac_pak_version v{version} is not supported "
            f"by this version of the tools.\n"
            f"Supported: {supported}"
        )


def validate_legend(meta):
    """Check that the event/action names a trace declares are all known.

    Raises SystemExit if the trace metadata contains type or action names
    that this version of the tool does not recognize.

    Args:
        meta: 'event_types'/'action_types' as {value: name}
              (trace_metadata.json) or 'value:name,...' (CSV header).
    """

    def as_names(value):
        if isinstance(value, dict):
            return {str(v) for v in value.values()}
        return {
            item.split(":", 1)[1]
            for item in str(value).split(",")
            if ":" in item
        }

    if meta.get("event_types"):
        unknown = sorted(as_names(meta["event_types"]) - set(ALL_TYPES))
        if unknown:
            raise SystemExit(
                f"ERROR: unknown event type(s) {', '.join(unknown)} in "
                f"trace metadata; this tool is older than the YAC that "
                f"wrote the trace."
            )
    if meta.get("action_types"):
        known_actions = set(ACTION_NAMES.values())
        unknown = sorted(as_names(meta["action_types"]) - known_actions)
        if unknown:
            raise SystemExit(
                f"ERROR: unknown action(s) {', '.join(unknown)} in trace "
                f"metadata; this tool is older than the YAC that wrote "
                f"the trace."
            )


def read_legend(directory):
    """Read the legend of a trace directory from trace_metadata.json."""
    path = Path(directory) / "trace_metadata.json"
    if not path.is_file():
        return {}
    with path.open("r", encoding="utf-8") as f:
        meta = json.load(f)
    return {k: meta[k] for k in ("event_types", "action_types") if k in meta}


def _action_str(value):
    """Normalize an action value to its string name."""
    if isinstance(value, str) and value:
        return value
    try:
        return ACTION_NAMES.get(int(value), "UNKNOWN")
    except (TypeError, ValueError):
        return ""


def action_label(action):
    """Human-readable label for an action column entry."""
    if isinstance(action, str):
        return action
    action = int(action)
    return f"{ACTION_NAMES.get(action, 'UNKNOWN')} ({action})"


def check_unknown(types, actions):
    """Reject type/action values this tool does not know.

    Raises SystemExit if the data contains event types or action names
    not in the tool's fixed vocabulary.
    """
    unknown_types = sorted({str(t) for t in types} - set(ALL_TYPES))
    known_action_names = set(ACTION_NAMES.values())
    unknown_actions = sorted({str(a) for a in actions} - known_action_names - {""})
    if unknown_types:
        raise SystemExit(
            f"ERROR: unknown event type(s) {', '.join(unknown_types)}; "
            f"this tool is older than the YAC that wrote the trace."
        )
    if unknown_actions:
        raise SystemExit(
            f"ERROR: unknown action(s) {', '.join(unknown_actions)}; "
            f"this tool is older than the YAC that wrote the trace."
        )


# ---------------------------------------------------------------------------
# Reading
# ---------------------------------------------------------------------------


def _parse_meta_line(line, meta):
    """Parse one '#' comment line into meta (in-place).

    Handles '# rank_meta rank=N wtime_ref=... epoch_ref=...' and plain
    '# key=value' lines (typed as bool, int, float or str).
    """
    content = line[1:].strip()

    if content.startswith("rank_meta"):
        kv = dict(
            tok.split("=", 1)
            for tok in content.removeprefix("rank_meta").split()
            if "=" in tok
        )
        rank = int(kv.pop("rank", -1))
        if rank >= 0:
            meta.setdefault("rank_meta", {})[rank] = {
                k: float(v) for k, v in kv.items()
            }
        return

    if "=" not in content:
        return
    key, _, value = content.partition("=")
    key, value = key.strip(), value.strip()
    if value.lower() in ("true", "false"):
        meta[key] = value.lower() == "true"
        return
    for cast in (int, float):
        try:
            meta[key] = cast(value)
            return
        except ValueError:
            pass
    meta[key] = value


def read_meta(path):
    """Read only the '#' header of a trace CSV.

    Returns:
        The parsed keys, plus '_comment_lines' with the raw lines for
        verbatim rewrite and 'rank_meta' (dict[int, dict]) in merged files.
    """
    meta = {}
    comment_lines = []
    with Path(path).open("r", encoding="utf-8") as f:
        for line in f:
            if not line.startswith("#"):
                break
            comment_lines.append(line.rstrip("\n"))
            _parse_meta_line(comment_lines[-1], meta)
    meta["_comment_lines"] = comment_lines
    return meta


_CSV_DTYPES = {"rank": "Int64", "put_idx": "Int64", "action": "Int64"}


def _normalize_df(df):
    """Normalize column types after CSV read."""
    for col in ("field", "component", "grid", "type", "datetime"):
        if col in df.columns:
            df[col] = df[col].fillna("").astype(str)
    for col in ("rank", "put_idx"):
        if col in df.columns:
            df[col] = df[col].fillna(-1).astype(int)
    for col, fill in (
        ("pair_id", PAIR_ID_SETUP),
        ("depth", 0),
        ("parent_line", PARENT_LINE_NONE),
    ):
        if col in df.columns:
            df[col] = df[col].fillna(fill).astype(int)
    return df


def read_trace_metadata(path):
    """Read the shared string dictionaries from ``trace_metadata.csv``.

    Returns:
        ``{name: {int: str}}`` -- position-based int-to-string mappings
        for each ``# table=...`` section found in the file, or an empty
        dict if the file does not exist.
    """
    path = Path(path)
    if not path.is_file():
        return {}
    result = {}
    current = None
    idx = 0
    with path.open("r", encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith("# table="):
                current = line.split("=", 1)[1]
                result[current] = {}
                idx = 0
            elif current is not None and line:
                result[current][idx] = line
                idx += 1
    return result


def _decode_col(df, col, mapping, table_name=""):
    """Replace integer indices in *col* with strings from *mapping*.

    Negative indices denote empty strings (e.g. the datetime of UPDATE
    events on uncoupled fields) and decode to ``""``.
    """
    if col not in df.columns or not mapping or df[col].dtype.kind not in ("i", "f"):
        return df
    decoded = df[col].map(mapping)
    unmapped = df[col][decoded.isna() & (df[col] >= 0)].unique()
    if len(unmapped):
        indices = ", ".join(str(int(v)) for v in sorted(unmapped))
        ctx = f" in table '{table_name}'" if table_name else ""
        raise SystemExit(
            f"ERROR: column '{col}'{ctx} contains indices not present "
            f"in trace_metadata.csv: {indices}\n"
            "The metadata file does not match the trace data."
        )
    df[col] = decoded.fillna("")
    return df


def _read_table_section(lines, start, end):
    """Read one CSV table section (header + data rows)."""
    text = "".join(lines[start:end])
    if not text.strip():
        return pd.DataFrame()
    return pd.read_csv(
        StringIO(text),
        dtype=_CSV_DTYPES,
        na_values=[""],
        keep_default_na=True,
        parse_dates=False,
    )


def _read_multi_table_csv(lines, n_meta, separators, meta, string_dicts):
    """Parse a three-table merged CSV into a combined DataFrame.

    The coupling_event section sits between the metadata and the first
    ``# table=`` separator.  The setup and region sections follow their
    respective separators.  Dictionary-encoded string columns are decoded
    using *string_dicts* from ``trace_metadata.csv``.  ``parent_line``
    values are converted from 1-based file line numbers to DataFrame
    positional indices.
    """
    component = str(meta.get("component", ""))
    field_map = string_dicts.get("field", {})
    grid_map = string_dicts.get("grid", {})
    type_map = string_dicts.get("type", {})
    datetime_map = string_dicts.get("datetime", {})
    action_map = string_dicts.get("action", {})

    first_sep = separators[0][0]
    boundaries = [idx for idx, _ in separators] + [len(lines)]
    tables = [("coupling_event", n_meta, first_sep)]
    tables += [(name, idx + 1, boundaries[i + 1])
               for i, (idx, name) in enumerate(separators)]

    dfs = []
    file_line_ranges = []
    for table_name, sec_start, sec_end in tables:
        section_df = _read_table_section(lines, sec_start, sec_end)
        if section_df.empty:
            dfs.append(section_df)
            file_line_ranges.append((sec_start, 0))
            continue

        if table_name == "coupling_event":
            section_df = _decode_col(section_df, "field", field_map, table_name)
            section_df = _decode_col(section_df, "grid", grid_map, table_name)
            section_df = _decode_col(section_df, "type", type_map, table_name)
            section_df = _decode_col(section_df, "datetime", datetime_map, table_name)
            section_df = _decode_col(section_df, "action", action_map, table_name)
        elif table_name == "setup":
            section_df = _decode_col(section_df, "type", type_map, table_name)
        elif table_name == "region":
            section_df = _decode_col(section_df, "name", field_map, table_name)
            section_df = section_df.rename(columns={"name": "field"})
            section_df["type"] = "REGION"

        section_df["component"] = component
        dfs.append(section_df)
        file_line_ranges.append((sec_start + 2, len(section_df)))

    df = pd.concat(dfs, ignore_index=True)

    if "parent_line" in df.columns and len(df):
        max_line = max(
            (start + n - 1) for start, n in file_line_ranges if n
        )
        line_to_idx = np.full(max_line + 2, PARENT_LINE_NONE, dtype=np.int64)
        offset = 0
        for start, n in file_line_ranges:
            if n:
                line_to_idx[start:start + n] = (
                    np.arange(n, dtype=np.int64) + offset
                )
            offset += n

        parent = (
            df["parent_line"].fillna(PARENT_LINE_NONE).astype(np.int64).to_numpy()
        )
        valid = (parent >= 1) & (parent <= max_line)
        converted = np.full_like(parent, PARENT_LINE_NONE)
        converted[valid] = line_to_idx[parent[valid]]
        df["parent_line"] = converted

    return df


def read_trace_csv(path, string_dicts=None):
    """Read a merged YAC PAK CSV trace file (three-table format).

    Args:
        path:         path to the merged CSV file.
        string_dicts: shared ``{name: {int: str}}`` dictionaries from
                      :func:`read_trace_metadata`.  Passed through to
                      decode dictionary-encoded string columns.

    Returns:
        (df, meta), see read_meta for meta.
    """
    path = Path(path)
    meta = read_meta(path)
    check_pak_version(meta, path)
    validate_legend(meta)

    with path.open("r", encoding="utf-8") as f:
        lines = f.readlines()

    n_meta = 0
    for i, line in enumerate(lines):
        if not line.startswith("#"):
            n_meta = i
            break
    else:
        return pd.DataFrame(columns=COLUMNS), meta

    separators = []
    for i in range(n_meta, len(lines)):
        if lines[i].startswith("# table="):
            name = lines[i].strip().split("=", 1)[1]
            separators.append((i, name))

    if not separators:
        raise SystemExit(
            f"ERROR: {path} contains no '# table=' separators.\n"
            "Expected a three-table merged CSV (coupling_event / setup / "
            "region).\nRun 'merge' first:  python yac_pak_tools.py merge "
            "<trace_dir>"
        )

    if string_dicts is None:
        meta_path = path.parent / "trace_metadata.csv"
        if not meta_path.is_file():
            raise SystemExit(
                f"ERROR: {meta_path} not found.\n"
                "The merged trace CSV files require the shared metadata "
                "file written by 'merge' in the same directory."
            )
        string_dicts = read_trace_metadata(meta_path)

    df = _read_multi_table_csv(lines, n_meta, separators, meta, string_dicts)

    if df.empty:
        return pd.DataFrame(columns=COLUMNS), meta

    missing = [c for c in ("rank", "type", "tstart", "tend") if c not in df.columns]
    if missing:
        raise ValueError(
            f"{path}: missing required columns {missing}. Found: {list(df.columns)}"
        )

    df = _normalize_df(df)
    if "action" in df.columns:
        if df["action"].dtype.kind in ("i", "f"):
            df["action"] = df["action"].fillna(-1).astype(int)
            df["action"] = df["action"].map(ACTION_NAMES).fillna("UNKNOWN")
        else:
            df["action"] = df["action"].fillna("").astype(str)
    return df, meta


def collect_trace_csvs(inputs):
    """Resolve files/directories to trace CSVs.

    Directories are searched for *_merged.csv; files are taken as given.
    """
    csv_files = []
    for inp in inputs:
        if os.path.isdir(inp):
            found = sorted(glob.glob(os.path.join(inp, "*_merged.csv")))
            if not found:
                raw = sorted(glob.glob(os.path.join(inp, "*_r[0-9]*.csv")))
                if raw:
                    logger.warning(
                        "%s contains raw per-rank trace files but no "
                        "merged data. Run 'merge' first.", inp)
                else:
                    logger.warning("no trace CSV files found in %s", inp)
            csv_files.extend(found)
        elif os.path.isfile(inp):
            csv_files.append(inp)
        else:
            logger.warning("input path not found: %s", inp)
    return csv_files


def rank_from_path(path):
    """Extract the rank from a per-rank filename: atmo_r3.csv -> 3."""
    m = re.search(r"_r(\d+)\.csv$", str(path))
    return int(m.group(1)) if m else -1


# ---------------------------------------------------------------------------
# Nesting
# ---------------------------------------------------------------------------


def assign_nesting(df):
    """Derive the nesting of every event from timestamp containment.

    YAC PAK records no nesting level, and writes events when they close, so
    an inner REGION appears before its parent. Events are therefore swept per
    rank in start order and the event on top of the stack is the parent; a
    full tie is broken by row order, since the event written later closed
    later and is the outer one. Any depth works.

    Returns:
        (depth, parent_line) int64 arrays aligned with df; depth 0 is top
        level, parent_line is PARENT_LINE_NONE there.
    """
    n = len(df)
    depth = np.zeros(n, dtype=np.int64)
    parent_line = np.full(n, PARENT_LINE_NONE, dtype=np.int64)
    if n == 0:
        return depth, parent_line

    tstart = df["tstart"].to_numpy(dtype=float)
    tend = df["tend"].to_numpy(dtype=float)
    ranks = df["rank"].to_numpy(dtype=np.int64)
    n_overlap = 0

    for rank in np.unique(ranks):
        rows = np.flatnonzero(ranks == rank)
        order = sorted(rows, key=lambda i: (tstart[i], -tend[i], -i))

        stack = []
        for i in order:
            while stack and tend[stack[-1]] <= tstart[i]:
                stack.pop()
            # Partially overlapping events cannot be nested and must not
            # corrupt the stack; unwind until this event fits.
            while stack and tend[i] > tend[stack[-1]]:
                n_overlap += 1
                stack.pop()
            if stack:
                parent_line[i] = stack[-1]
                depth[i] = depth[stack[-1]] + 1
            stack.append(i)

    if n_overlap:
        logger.warning(
            "nesting: %d event(s) partially overlap their enclosing event "
            "and were treated as top-level/siblings; the trace may be "
            "malformed.",
            n_overlap,
        )
    logger.info(
        "nesting: max depth %d over %d event(s) on %d rank(s)",
        int(depth.max()),
        n,
        len(np.unique(ranks)),
    )
    return depth, parent_line


def ensure_nesting(df):
    """Return df with 'depth'/'parent_line', deriving them if absent.

    Lets the converters and the analysis run on merged CSVs, not only on
    merged ones.
    """
    if "depth" in df.columns and "parent_line" in df.columns:
        return df
    df = df.copy()
    df["depth"], df["parent_line"] = assign_nesting(df)
    return df


def exclusive_durations(df):
    """Return the self time per event: duration minus its direct children.

    Summing 'duration' over nested events double-counts, since a region's
    duration is part of its parent's.
    """
    duration = df["duration"].to_numpy(dtype=float)
    parent_line = df["parent_line"].to_numpy(dtype=np.int64)

    excl = duration.copy()
    child = np.flatnonzero(parent_line != PARENT_LINE_NONE)
    if len(child):
        np.subtract.at(excl, parent_line[child], duration[child])

    # Clock jitter can push a child marginally past its parent.
    return np.clip(excl, 0.0, None)


# ---------------------------------------------------------------------------
# Absolute time
# ---------------------------------------------------------------------------


def compute_abs_times(df, meta):
    """Add abs_tstart/abs_tend: epoch_ref + (t_event - wtime_ref).

    Merged files use the per-rank references from 'rank_meta', per-rank files
    the global ones; without either, the raw timestamps are copied.

    Returns:
        A copy of df with both columns added/overwritten.
    """
    df = df.copy()
    rank_meta = meta.get("rank_meta")

    if rank_meta:
        global_wtime = float(meta.get("wtime_ref", 0.0))
        global_epoch = float(meta.get("epoch_ref", 0.0))
        wtime = df["rank"].map(
            {r: rm.get("wtime_ref", global_wtime) for r, rm in rank_meta.items()}
        )
        epoch = df["rank"].map(
            {r: rm.get("epoch_ref", global_epoch) for r, rm in rank_meta.items()}
        )
        wtime = wtime.fillna(global_wtime).to_numpy(dtype=float)
        epoch = epoch.fillna(global_epoch).to_numpy(dtype=float)
        df["abs_tstart"] = epoch + (df["tstart"].to_numpy() - wtime)
        df["abs_tend"] = epoch + (df["tend"].to_numpy() - wtime)

    elif meta.get("wtime_ref") is not None and meta.get("epoch_ref") is not None:
        wtime_ref = float(meta["wtime_ref"])
        epoch_ref = float(meta["epoch_ref"])
        df["abs_tstart"] = epoch_ref + (df["tstart"] - wtime_ref)
        df["abs_tend"] = epoch_ref + (df["tend"] - wtime_ref)

    else:
        df["abs_tstart"] = df["tstart"]
        df["abs_tend"] = df["tend"]

    return df


def apply_enddef_alignment(dfs):
    """Shift each rank so that its ENDDEF ends at the median across ranks.

    Corrects the offset between the node clocks. Call after compute_abs_times
    with all components at once, so that they share the reference. Returns
    copies, or the input unchanged if fewer than 2 ranks have an ENDDEF.
    """
    rank_enddef = {}
    for df in dfs:
        for rank, grp in df[df["type"] == "ENDDEF"].groupby("rank"):
            # Use the last ENDDEF per rank (most complete barrier).
            rank_enddef[int(rank)] = float(grp["abs_tend"].iloc[-1])

    if len(rank_enddef) < 2:
        logger.warning(
            "ENDDEF alignment: fewer than 2 ranks with ENDDEF events; "
            "skipping alignment."
        )
        return dfs

    reference = float(np.median(list(rank_enddef.values())))
    logger.info(
        "ENDDEF alignment: reference=%.6f s, %d rank(s)",
        reference,
        len(rank_enddef),
    )

    result = []
    for df in dfs:
        df = df.copy()
        for rank, enddef_tend in rank_enddef.items():
            offset = reference - enddef_tend
            if abs(offset) > 1.0:
                logger.warning(
                    "ENDDEF alignment: rank %d offset %+.3f s is large "
                    "(>1 s); possible clock issue.",
                    rank,
                    offset,
                )
            mask = df["rank"] == rank
            if mask.any():
                df.loc[mask, "abs_tstart"] += offset
                df.loc[mask, "abs_tend"] += offset
                logger.debug("  rank %d: offset=%+.6f s", rank, offset)
        result.append(df)

    return result


# ---------------------------------------------------------------------------
# Row loading for the converters
# ---------------------------------------------------------------------------


def _stride_ranks(ranks, stride, min_ranks):
    """Pick every stride-th rank of one component, keeping its first rank.

    The stride counts within the component, as YAC_PAK_TRACE_STRIDE does, and
    is capped so that at least min_ranks survive: a component smaller than
    the stride would otherwise collapse to one rank.

    Returns:
        (kept ranks, effective stride).
    """
    ranks = sorted(ranks)
    stride = max(stride, 1)
    eff = min(stride, max(1, len(ranks) // max(min_ranks, 1)))
    return set(ranks[::eff]), eff


def build_rows(dfs, rank_stride=1, min_ranks=4):
    """Build row dicts from DataFrames, shared by the converters.

    Rows carry component, rank, evt_type, field, grid, dt_str, action,
    pair_id, depth, parent (an index into the returned list), seq, tstart_s
    and tend_s. Setup rows with an empty component inherit their rank's.

    The trace DataFrames already carry aligned timestamps in tstart/tend
    (the alignment is folded in by 'merge'), so no further clock
    correction is done here.

    Args:
        dfs:         trace DataFrames (one per component).
        rank_stride: keep only every N-th rank of each component (1 = all).
        min_ranks:   lower bound on the ranks kept per component.

    Returns:
        (rows, global_offset), offset by min(tstart_s) so display starts at 0.
    """
    all_rows = []

    for df in dfs:
        if df.empty:
            continue
        df = ensure_nesting(df)

        has_pair = "pair_id" in df.columns

        records = df.to_dict("records")
        rank_to_comp = {
            int(r["rank"]): r["component"]
            for r in records
            if r.get("component") and r.get("type") not in SETUP_TYPES
        }

        kept_ranks = None
        if rank_stride > 1:
            kept_ranks = set()
            comp_ranks = defaultdict(list)
            for rank, comp in rank_to_comp.items():
                comp_ranks[comp].append(rank)
            for comp, ranks in sorted(comp_ranks.items()):
                kept, eff = _stride_ranks(ranks, rank_stride, min_ranks)
                kept_ranks |= kept
                print(f"  {comp}: {len(ranks)} -> {len(kept)} rank(s) (stride {eff})")

        pos_to_idx = {}
        parent_links = []

        for seq, row in enumerate(records):
            if (kept_ranks is not None) and (int(row["rank"]) not in kept_ranks):
                continue

            component = str(row.get("component", "") or "").strip()
            if not component:
                component = rank_to_comp.get(int(row["rank"]), "")
                if not component:
                    continue

            all_rows.append(
                {
                    "component": component,
                    "rank": int(row["rank"]),
                    "evt_type": str(row.get("type", "") or ""),
                    "field": str(row.get("field", "") or ""),
                    "grid": str(row.get("grid", "") or ""),
                    "dt_str": str(row.get("datetime", "") or ""),
                    "action": _action_str(row.get("action", "")),
                    "pair_id": int(row["pair_id"]) if has_pair else PAIR_ID_UNMATCHED,
                    "depth": int(row.get("depth", 0)),
                    "parent": PARENT_LINE_NONE,
                    "seq": seq,
                    "tstart_s": float(row["tstart"]),
                    "tend_s": float(row["tend"]),
                }
            )
            pos_to_idx[seq] = len(all_rows) - 1
            parent_links.append(
                (len(all_rows) - 1, int(row.get("parent_line", PARENT_LINE_NONE)))
            )

        for idx, parent_pos in parent_links:
            if parent_pos != PARENT_LINE_NONE:
                all_rows[idx]["parent"] = pos_to_idx.get(parent_pos, PARENT_LINE_NONE)

    if not all_rows:
        raise SystemExit("No data rows found in input.")

    check_unknown((r["evt_type"] for r in all_rows), (r["action"] for r in all_rows))
    return all_rows, min(r["tstart_s"] for r in all_rows)


def load_rows(csv_files, rank_stride=1, min_ranks=4, string_dicts=None):
    """Load CSV files into row dicts. See build_rows for the row format."""
    dfs = []
    for path in csv_files:
        df, _ = read_trace_csv(path, string_dicts=string_dicts)
        dfs.append(df)
    return build_rows(dfs, rank_stride, min_ranks)
