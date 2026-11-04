# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause
#
# Content partially generated with the assistance of AI tools.
# Claude Code: Opus 5

"""Markdown load-balance report for trace data.

Written for large runs (10,000+ ranks): per-rank tables are replaced by
statistical summaries (min/max/mean/p50/p95/p99).
"""

# TODO: improve the metrics based on real-world use cases, e.g. split the
#       time inside a coupling call (wait) from the time between calls
#       (compute) to get the actual imbalance.

import datetime as dt
import itertools
import logging
import sys
from pathlib import Path

import numpy as np

from _pak.trace_io import (
    ALL_TYPES,
    FIELD_EVENT_TYPES,
    REGION_TYPES,
    SETUP_TYPES,
    action_label,
    ensure_nesting,
    exclusive_durations,
    read_trace_csv,
    check_unknown,
)

logger = logging.getLogger(__name__)


def _ms(seconds):
    """Format seconds as milliseconds with 3 decimals."""
    return f"{seconds * 1000:.3f}"


def _table(w, headers, rows, alignments=None):
    """Write a markdown table and the blank line after it.

    alignments holds '<', '>' or '^' per column and defaults to all right.
    """
    if alignments is None:
        alignments = [">"] * len(headers)

    widths = [len(h) for h in headers]
    for row in rows:
        for i, cell in enumerate(row):
            widths[i] = max(widths[i], len(str(cell)))

    def fmt_row(cells):
        just = {"<": str.ljust, ">": str.rjust, "^": str.center}
        return (
            "| "
            + " | ".join(
                just[a](str(c), width) for c, width, a in zip(cells, widths, alignments)
            )
            + " |"
        )

    sep_map = {"<": ":-", ">": "-:", "^": ":-:"}
    sep_row = (
        "| "
        + " | ".join(
            sep_map[a][0] + "-" * (width - 1) + sep_map[a][1]
            for a, width in zip(alignments, widths)
        )
        + " |"
    )
    w("\n".join([fmt_row(headers), sep_row] + [fmt_row(r) for r in rows]))
    w()


# Columns of the per-type and per-field tables, which differ only in the
# first header.
_DURATION_HEADERS = ["Count", "Total (ms)", "Avg (ms)", "Min (ms)", "Max (ms)"]
_DURATION_ALIGN = ["<", ">", ">", ">", ">", ">"]


def _duration_cells(label, durations):
    """Row of count/total/avg/min/max for a series of durations."""
    return [
        label,
        str(len(durations)),
        _ms(durations.sum()),
        _ms(durations.mean()),
        _ms(durations.min()),
        _ms(durations.max()),
    ]


def _stats(values):
    """Return min/max/mean/p50/p95/p99 of an array."""
    a = np.asarray(values)
    return {
        "min": float(np.min(a)),
        "max": float(np.max(a)),
        "mean": float(np.mean(a)),
        "p50": float(np.percentile(a, 50)),
        "p95": float(np.percentile(a, 95)),
        "p99": float(np.percentile(a, 99)),
    }


def _imbalance(stats):
    """Spread between the slowest and the fastest rank, in percent."""
    return (stats["max"] - stats["min"]) / stats["mean"] * 100 if stats["mean"] else 0.0


# Action label of the field events of uncoupled fields.
_UNCOUPLED = "UNCOUPLED"


def _uncoupled_mask(df):
    """Field events of fields without a coupling.

    YAC records datetime and action only for fields that are coupled, so
    these events have an empty datetime.  The action alone is ambiguous,
    since WAIT events have no action either.
    """
    if "datetime" not in df.columns:
        return df["type"].isin(())
    return df["type"].isin(FIELD_EVENT_TYPES) & (
        df["datetime"].fillna("").astype(str).str.strip() == "")


# ---------------------------------------------------------------------------
# Report sections
# ---------------------------------------------------------------------------


def _write_metadata(w, meta):
    w("## Metadata")
    w()
    rows = []
    if meta.get("yac_pak_version"):
        rows.append(["yac_pak_version", meta["yac_pak_version"]])
    if meta.get("wtime_ref") is not None:
        rows.append(["wtime_ref (s)", str(meta["wtime_ref"])])
    if meta.get("epoch_ref") is not None:
        utc = dt.datetime.fromtimestamp(
            float(meta["epoch_ref"]), dt.timezone.utc
        ).strftime("%Y-%m-%d %H:%M:%S UTC")
        rows.append(["epoch_ref (s)", f"{meta['epoch_ref']} ({utc})"])
    if meta.get("rank_meta"):
        rows.append(["rank_meta", f"{len(meta['rank_meta'])} rank(s)"])
    if meta.get("trace_stride", 1) != 1:
        rows.append(["trace_stride", str(meta["trace_stride"])])
    if meta.get("flush_duration_s") is not None:
        rows.append(["flush I/O (s)", str(meta["flush_duration_s"])])
    if meta.get("merged"):
        rows.append(["merged", f"yes (method: {meta.get('pair_id_method', '?')})"])
    if rows:
        _table(w, ["Key", "Value"], rows, ["<", "<"])


def _write_overview(w, df):
    w("## Overview")
    w()
    rows = [
        ["Total ranks", str(df["rank"].nunique())],
        ["Total events", str(len(df))],
        ["Time span (s)", f"{df['tend'].max() - df['tstart'].min():.6f}"],
    ]
    if "datetime" in df.columns:
        dts = df["datetime"].dropna()
        dts = dts[dts != ""]
        if len(dts):
            rows.append(["Sim time range", f"{dts.min()} to {dts.max()}"])
    _table(w, ["Metric", "Value"], rows, ["<", "<"])


def _write_actions(w, df):
    if "action" not in df.columns or not df["action"].notna().any():
        return
    has_action = df[df["action"].fillna("").astype(str).str.strip() != ""]
    if has_action.empty:
        return
    w("## Action Type Breakdown")
    w()
    stats = (
        has_action.groupby("action")["duration"]
        .agg(["count", "sum", "mean"])
        .sort_values("sum", ascending=False)
    )
    rows = [
        [
            action_label(row["action"]),
            str(int(row["count"])),
            _ms(row["sum"]),
            _ms(row["mean"]),
        ]
        for row in stats.reset_index().to_dict("records")
    ]
    _table(w, ["Action", "Count", "Total (ms)", "Avg (ms)"], rows, ["<", ">", ">", ">"])


def _write_op_stats(w, df):
    w("## Operation Type Statistics")
    w()
    if df["type"].isin(REGION_TYPES).any():
        w(
            "> REGION times are nested inside the other types listed here "
            "and therefore overlap them; see *Region Statistics*."
        )
        w()
    rows = [
        _duration_cells(evt_type, durations)
        for evt_type in ALL_TYPES
        if len(durations := df.loc[df["type"] == evt_type, "duration"])
    ]
    _table(w, ["Type"] + _DURATION_HEADERS, rows, _DURATION_ALIGN)


def _write_setup_timing(w, setup_df):
    w("## Setup Phase Timing")
    w()
    w("> Summary across all ranks. For large runs individual rank rows are omitted.")
    w()
    rows = []
    for evt_type in [t for t in ALL_TYPES if t in SETUP_TYPES]:
        type_df = setup_df[setup_df["type"] == evt_type]
        if not len(type_df):
            continue
        s = _stats(type_df.groupby("rank")["duration"].sum().values * 1000)
        rows.append(
            [
                evt_type,
                str(len(type_df)),
                f"{s['min']:.3f}",
                f"{s['max']:.3f}",
                f"{s['mean']:.3f}",
                f"{s['p95']:.3f}",
                f"{_imbalance(s):.1f}%",
            ]
        )
    _table(
        w,
        [
            "Type",
            "Events",
            "Min/rank (ms)",
            "Max/rank (ms)",
            "Avg/rank (ms)",
            "p95/rank (ms)",
            "Imbalance",
        ],
        rows,
        ["<", ">", ">", ">", ">", ">", ">"],
    )


def _write_field_stats(w, flat_df):
    has_field = flat_df[flat_df["field"].fillna("").astype(str).str.strip() != ""]
    if has_field.empty:
        return
    w("## Field Statistics")
    w()
    uncoupled_fields = set(
        has_field.assign(uncoupled=_uncoupled_mask(has_field))
        .groupby("field")["uncoupled"].all()
        .loc[lambda s: s].index
    )
    per_rank = (
        has_field.groupby(["field", "rank"])["duration"]
        .agg(["count", "sum", "min", "max", "mean"])
        .reset_index()
    )
    rows = []
    for field, grp in sorted(
        per_rank.groupby("field"),
        key=lambda kv: kv[1]["sum"].sum(),
        reverse=True,
    ):
        totals = grp["sum"].values * 1000
        s = _stats(totals)
        min_rank = int(grp.loc[grp["sum"].idxmin(), "rank"])
        max_rank = int(grp.loc[grp["sum"].idxmax(), "rank"])
        calls = int(grp["count"].sum())
        all_durations = has_field.loc[
            has_field["field"] == field, "duration"] * 1000
        rows.append([
            f"{field} (uncoupled)" if field in uncoupled_fields else field,
            str(calls),
            f"{all_durations.min():.3f}",
            f"{all_durations.mean():.3f}",
            f"{all_durations.max():.3f}",
            f"{s['min']:.3f}",
            str(min_rank),
            f"{s['max']:.3f}",
            str(max_rank),
            f"{s['mean']:.3f}",
            f"{_imbalance(s):.1f}%",
        ])
    _table(
        w,
        ["Field", "Calls", "t_min (ms)", "t_avg (ms)", "t_max (ms)",
         "Total min (ms)", "Min rank", "Total max (ms)", "Max rank",
         "Total avg (ms)", "Imbalance"],
        rows,
        ["<", ">", ">", ">", ">", ">", ">", ">", ">", ">", ">"],
    )


def _write_regions(w, df):
    """Regions with inclusive and self time, tree-indented like ICON timers."""
    w("## Region Statistics")
    w()
    w(
        "> Nested instrumentation regions. Each region runs *inside* another "
        "event, so its time is already included in that event's duration and "
        "is excluded from every other table in this report."
    )
    w()
    w(
        "> **Total** is inclusive (wall-clock time in the region); **Self** "
        "excludes the time spent in directly nested regions."
    )
    w()

    parent_line = df["parent_line"].to_numpy()
    safe_parent = np.clip(parent_line, 0, None)
    types = df["type"].to_numpy()
    fields = df["field"].to_numpy()
    regions = df.assign(
        self_duration=exclusive_durations(df),
        parent_type=np.where(parent_line >= 0, types[safe_parent], ""),
        parent_field=np.where(parent_line >= 0, fields[safe_parent], ""),
    )
    regions = regions[regions["type"].isin(REGION_TYPES)]

    nodes = (
        regions.groupby(["parent_type", "parent_field", "field"])
        .agg(
            count=("duration", "count"),
            total=("duration", "sum"),
            self_total=("self_duration", "sum"),
        )
        .reset_index()
    )
    roots = nodes[~nodes["parent_type"].isin(REGION_TYPES)]
    children = nodes[nodes["parent_type"].isin(REGION_TYPES)]
    child_map = {}
    for _, row in children.iterrows():
        child_map.setdefault(row["parent_field"], []).append(row)
    for k in child_map:
        child_map[k].sort(key=lambda r: r["total"], reverse=True)

    SP = "&nbsp;"
    PIPE = "&#124;"

    def _walk(parent_field, leaders):
        result = []
        kids = child_map.get(parent_field, [])
        for i, node in enumerate(kids):
            is_last = i == len(kids) - 1
            connector = "+-- " if is_last else PIPE + "-- "
            prefix = "".join(leaders) + connector
            result.append((prefix + node["field"], node))
            next_leaders = leaders + [SP * 4 if is_last else PIPE + SP * 3]
            result.extend(_walk(node["field"], next_leaders))
        return result

    rows = []
    for parent_key, group in sorted(
        roots.groupby(["parent_type", "parent_field"]),
        key=lambda kv: kv[1]["total"].sum(),
        reverse=True,
    ):
        parent_label = f"{parent_key[0]} {parent_key[1]}".strip()
        root_list = group.sort_values("total", ascending=False)
        rows.append([parent_label, "", "", "", ""])
        for i, (_, node) in enumerate(root_list.iterrows()):
            is_last = i == len(root_list) - 1
            connector = "+-- " if is_last else PIPE + "-- "
            rows.append([
                connector + node["field"],
                str(int(node["count"])),
                _ms(node["total"]),
                _ms(node["self_total"]),
                _ms(node["total"] / node["count"]),
            ])
            leaders = [SP * 4 if is_last else PIPE + SP * 3]
            for label, child in _walk(node["field"], leaders):
                rows.append([
                    label,
                    str(int(child["count"])),
                    _ms(child["total"]),
                    _ms(child["self_total"]),
                    _ms(child["total"] / child["count"]),
                ])

    _table(
        w,
        ["Region", "Count", "Total (ms)", "Self (ms)", "Avg (ms)"],
        rows,
        ["<", ">", ">", ">", ">"],
    )



def _write_balance(w, per_rank_ms):
    """Summary table of the per-rank total time (a Series indexed by rank)."""
    s = _stats(per_rank_ms.values)
    rows = [
        ["Min (ms)", f"{s['min']:.3f}", f"rank {per_rank_ms.idxmin()}"],
        ["Max (ms)", f"{s['max']:.3f}", f"rank {per_rank_ms.idxmax()}"],
        ["Mean (ms)", f"{s['mean']:.3f}", ""],
        ["Median (ms)", f"{s['p50']:.3f}", ""],
        ["p95 (ms)", f"{s['p95']:.3f}", ""],
        ["p99 (ms)", f"{s['p99']:.3f}", ""],
        ["Imbalance (%)", f"{_imbalance(s):.1f}", ""],
    ]
    _table(w, ["Metric", "Value", "Note"], rows, ["<", ">", "<"])


def _write_coupling_balance(w, coupling_df, n_uncoupled):
    w("## Per-Rank Load Balance: Coupling Events Only")
    w()
    if n_uncoupled:
        w(f"> {n_uncoupled} event(s) of uncoupled fields excluded.")
        w()
    per_rank = coupling_df.groupby("rank")["duration"].sum() * 1000
    _write_balance(w, per_rank)

    w("### Top 5 Most Loaded Ranks (coupling)")
    w()
    rows = [[str(int(rank)), f"{ms:.3f}"] for rank, ms in per_rank.nlargest(5).items()]
    _table(w, ["Rank", "Total (ms)"], rows, [">", ">"])

    w("### Top 5 Slowest Individual Coupling Events")
    w()
    rows = [
        [str(int(row["rank"])), row["type"], row["field"], _ms(row["duration"])]
        for row in coupling_df.nlargest(5, "duration").to_dict("records")
    ]
    _table(w, ["Rank", "Type", "Field", "Duration (ms)"], rows, [">", "<", "<", ">"])


def _write_slowest_setup(w, setup_df):
    w("## Slowest Event Per Setup Type")
    w()
    rows = []
    for evt_type in [t for t in ALL_TYPES if t in SETUP_TYPES]:
        type_df = setup_df[setup_df["type"] == evt_type]
        if len(type_df):
            worst = type_df.nlargest(1, "duration").iloc[0]
            rows.append([evt_type, str(int(worst["rank"])), _ms(worst["duration"])])
    _table(w, ["Type", "Rank", "Duration (ms)"], rows, ["<", ">", ">"])


# ---------------------------------------------------------------------------
# Reports
# ---------------------------------------------------------------------------


def _component_name(df, csv_file):
    """Most frequent component name in the file, or its stem."""
    if "component" in df.columns and len(df):
        names = df["component"].dropna()
        names = names[names != ""]
        if len(names):
            return names.mode().iloc[0]
    return Path(csv_file).stem.replace("_merged", "")


def _write_report(df, meta, name, out):
    """Write the report sections of one component and return its DataFrame."""
    if len(df):
        df = ensure_nesting(df)
        check_unknown(df["type"], df["action"])
        uncoupled = _uncoupled_mask(df)
        if "action" in df.columns and uncoupled.any():
            df = df.copy()
            df.loc[uncoupled, "action"] = _UNCOUPLED

    def w(text=""):
        print(text, file=out)

    w(f"# {name} - Trace Analysis")
    w()
    _write_metadata(w, meta)

    if not len(df):
        w("*No data rows.*")
        return df

    _write_overview(w, df)
    _write_actions(w, df)
    _write_op_stats(w, df)

    setup_df = df[df["type"].isin(SETUP_TYPES)]
    if len(setup_df):
        _write_setup_timing(w, setup_df)

    region_df = df[df["type"].isin(REGION_TYPES)]
    flat_df = df[~df["type"].isin(REGION_TYPES)]

    _write_field_stats(w, flat_df)
    if len(region_df):
        _write_regions(w, df)

    coupling_df = flat_df[~flat_df["type"].isin(SETUP_TYPES)]
    uncoupled = _uncoupled_mask(coupling_df)
    coupling_df = coupling_df[~uncoupled]
    if len(coupling_df):
        _write_coupling_balance(w, coupling_df, int(uncoupled.sum()))

    w("## Per-Rank Load Balance: All Events")
    w()
    if len(region_df):
        w("> Nested regions excluded (their time is already counted in the parent).")
        w()
    _write_balance(w, flat_df.groupby("rank")["duration"].sum() * 1000)

    if len(setup_df):
        _write_slowest_setup(w, setup_df)

    return df


def analyse_component(csv_file, out=sys.stdout, string_dicts=None):
    """Write the report of one component CSV and return its DataFrame."""
    df, meta = read_trace_csv(csv_file, string_dicts=string_dicts)
    return _write_report(df, meta, _component_name(df, csv_file), out)


def cross_component_comparison(dataframes, names, out=sys.stdout):
    """Write the workload comparison of all component pairs."""
    if len(dataframes) < 2:
        return

    def w(text=""):
        print(text, file=out)

    w("# Cross-Component Comparison")
    w()
    w("## Workload Summary (coupling events only)")
    w()
    avg = {}
    rows = []
    for df, name in zip(dataframes, names):
        coup = df[~df["type"].isin(SETUP_TYPES | REGION_TYPES)
                  & ~_uncoupled_mask(df)]
        total = coup["duration"].sum()
        n_ranks = df["rank"].nunique()
        avg[name] = total / n_ranks if n_ranks else 0.0
        rows.append([name, str(n_ranks), str(len(coup)), _ms(total), _ms(avg[name])])
    _table(
        w,
        ["Component", "Ranks", "Coupling events", "Total (ms)", "Avg/rank (ms)"],
        rows,
        ["<", ">", ">", ">", ">"],
    )

    w("## Pairwise Workload Ratios")
    w()
    rows = []
    for name1, name2 in itertools.combinations(names, 2):
        if avg[name1] <= 0:
            rows.append([f"{name2}/{name1}", "N/A", f"{name1} has no coupling events"])
            continue
        ratio = avg[name2] / avg[name1]
        slower = name2 if ratio > 1.5 else name1 if ratio < 0.67 else None
        note = (
            f"{slower} spends significantly more time at coupling points. "
            "This may indicate heavy computation or blocking on other "
            "components."
            if slower
            else "Relatively balanced"
        )
        rows.append([f"{name2}/{name1}", f"{ratio:.2f}x", note])
    _table(w, ["Pair", "Ratio (avg/rank)", "Assessment"], rows, ["<", ">", "<"])


def analyse(inputs, out=sys.stdout, metas=None, comp_names=None,
            string_dicts=None):
    """Write the report of every component, then compare them.

    inputs: trace CSV file paths, or trace DataFrames when metas and
    comp_names are given.
    """
    if metas is not None:
        dfs, names = inputs, comp_names
        print(f"Analyzing {len(dfs)} component(s)...", file=sys.stderr)
        dataframes = []
        for df, meta, name in zip(dfs, metas, names):
            print(f"  {name}", file=sys.stderr)
            dataframes.append(_write_report(df, meta, name, out))
    else:
        csv_files = inputs
        print(f"Analyzing {len(csv_files)} file(s)...", file=sys.stderr)
        dataframes, names = [], []
        for csv_file in csv_files:
            print(f"  {csv_file}", file=sys.stderr)
            dataframes.append(analyse_component(
                csv_file, out=out, string_dicts=string_dicts))
            names.append(
                Path(csv_file).stem.replace("_merged", "")
            )
    cross_component_comparison(dataframes, names, out=out)
