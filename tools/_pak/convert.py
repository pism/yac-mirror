# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause
#
# Content partially generated with the assistance of AI tools.
# Claude Code: Opus 5

"""Export of trace data to Perfetto JSON and OTF2.

Both formats put a nested REGION on the lane of the event enclosing it, at
any depth. Regions never take part in flow arrows.
"""

import gzip
import json
import logging
import os
import shutil
from collections import defaultdict

from _pak.trace_io import (
    DATA_TRANSFER_TYPES,
    PARENT_LINE_NONE,
    REGION_TYPES,
    SETUP_TYPES,
    build_rows,
    load_rows,
)

logger = logging.getLogger(__name__)

# Arrow budget above which a Perfetto export is refused: each arrow costs two
# JSON objects, so beyond a few million the build exhausts memory well before
# the result becomes readable.
MAX_FLOWS_DEFAULT = 2_000_000

_S_TO_US = 1e6
_US_DECIMALS = 3  # 3 decimals of a microsecond = nanosecond resolution
_TIMER_RES = int(1e9)  # OTF2 ticks per second


def _load(inputs, rank_stride, min_ranks, string_dicts=None):
    """Resolve inputs (file paths or DataFrames) to row dicts."""
    if inputs and isinstance(inputs[0], str):
        return load_rows(inputs, rank_stride, min_ranks,
                         string_dicts=string_dicts)
    return build_rows(inputs, rank_stride, min_ranks)


def convert(
    fmt, inputs, output, rank_stride=1, min_ranks=4, string_dicts=None,
    **perfetto_opts
):
    """Dispatch to the converter of 'fmt' ('perfetto' or 'otf2').

    inputs: trace CSV file paths or trace DataFrames.
    """
    common = dict(rank_stride=rank_stride, min_ranks=min_ranks,
                  string_dicts=string_dicts)
    if fmt == "perfetto":
        write_perfetto(inputs, output, **common, **perfetto_opts)
    elif fmt == "otf2":
        write_otf2(
            inputs,
            output,
            **common,
            name_mode=perfetto_opts.get("name_mode", "type+field"),
            no_flows=perfetto_opts.get("no_flows", False),
            flow_scope=perfetto_opts.get("flow_scope", "all"),
            max_flows=perfetto_opts.get("max_flows", MAX_FLOWS_DEFAULT),
        )
    else:
        raise SystemExit(f"ERROR: unknown format '{fmt}'. Choose 'perfetto' or 'otf2'.")


def event_name(evt_type, field, dt_str, name_mode):
    """Name of an event, shared by the Perfetto slices and the OTF2 regions.

    In OTF2 the name is also the identity of the region, which is what Vampir
    highlights and aggregates on:

      type+field  'PUT total_heat_flux'
      field       'total_heat_flux', so a PUT and its GET become one region
      couple      'total_heat_flux 2026-04-20T14:30:22', one per exchange

    REGIONs keep their own name in every mode; it is descriptive already.
    """
    if evt_type in REGION_TYPES or not field:
        return field or evt_type
    if name_mode == "couple" and dt_str:
        return f"{field} {dt_str}"
    if name_mode == "type+field":
        return f"{evt_type} {field}"
    return field


def _summary(all_rows):
    """Region count and max depth, for the closing message."""
    n_regions = sum(1 for r in all_rows if r["evt_type"] in REGION_TYPES)
    return n_regions, max((r["depth"] for r in all_rows), default=0)


# ---------------------------------------------------------------------------
# Perfetto
# ---------------------------------------------------------------------------


def _to_us(t, offset=0.0):
    """Convert seconds to microseconds, subtracting offset.

    Perfetto parses 'ts'/'dur' as doubles, so fractional microseconds are
    kept: rounding to whole microseconds would collapse sub-microsecond
    regions (YAC records down to ~50 ns) into invisible zero-duration slices.
    """
    return round((t - offset) * _S_TO_US, _US_DECIMALS)


def _predict_flow_count(pair_buckets, flow_scope):
    """Count the arrows a scope would emit, without building them."""
    total = 0
    for bucket in pair_buckets.values():
        n_put, n_get = len(bucket["PUT"]), len(bucket["GET"])
        if not n_put or not n_get:
            continue
        if flow_scope == "all":
            total += n_put * n_get
        elif flow_scope == "per-get":
            total += n_get
        else:  # per-pair
            total += 1
    return total


def _select_flow_pairs(puts, gets, flow_scope):
    """Choose which PUT/GET rows of one coupling event to connect.

    Which source rank feeds which target rank follows from the interpolation
    weights and is *not* recorded, so a GET may be receiving from any of the
    event's PUTs.

      all       Default. Every PUT to every GET, the only scope that claims
                no pairing the trace cannot support. Costs n_put * n_get
                arrows per event.
      per-get   One arrow per GET, from the PUT that finished last among
                those completing before it started.
      per-pair  One arrow per coupling event, between those same extremes.

    The reduced scopes drop real edges for readability on large runs, so
    their arrows must not be read as "this PUT fed this GET".

    Yields:
        (put_row, get_row) tuples to connect.
    """
    if flow_scope == "all":
        for put_row in puts:
            for get_row in gets:
                yield put_row, get_row
        return

    # Latest-finishing PUT, preferring one that completed before the GET
    # began so that the arrow runs forwards in time.
    def producer(get_row):
        done = [p for p in puts if p["tend_us"] <= get_row["ts_us"]]
        return (
            max(done, key=lambda p: p["tend_us"])
            if done
            else min(puts, key=lambda p: p["tend_us"])
        )

    if flow_scope == "per-pair":
        first_get = min(gets, key=lambda g: g["ts_us"])
        yield producer(first_get), first_get
        return

    for get_row in gets:  # per-get
        yield producer(get_row), get_row


def _flow_anchor(desired_us, ts_us, tend_us, children_us,
                  before_children=False):
    """Move a flow-arrow anchor onto the slice itself, not a nested one.

    Perfetto's flow-start binding (``ph: "s"``) uses legacy semantics:
    it latches to the most recently *opened* slice on the track, not the
    enclosing one.  Once a child region opens and closes, every later
    flow-start on that track still binds to the child.  So a flow-start
    anchor must be placed **before** the first child opens.

    Flow-end events (``ph: "f"`` with ``bp: "e"``) use enclosing-slice
    binding and only need to avoid landing *inside* a child.

    Args:
        desired_us:       requested anchor time.
        ts_us:            start of the enclosing PUT/GET slice.
        tend_us:          end of the enclosing PUT/GET slice.
        children_us:      (start, end) of the directly nested regions.
        before_children:  restrict the anchor to the gap *before* the
                          first child (for flow-start events).
    """
    eps = 10.0**-_US_DECIMALS

    free = []
    cursor = ts_us
    for child_ts, child_tend in sorted(children_us):
        if child_ts - eps >= cursor:
            free.append((cursor, min(child_ts - eps, tend_us - eps)))
            if before_children:
                break
        cursor = max(cursor, child_tend + eps)
    if not before_children and tend_us - eps >= cursor:
        free.append((cursor, tend_us - eps))

    if not free:
        if before_children:
            return round(ts_us, _US_DECIMALS)
        return round(min(max(desired_us, ts_us), tend_us), _US_DECIMALS)

    best = min(
        (min(max(desired_us, lo), hi) for lo, hi in free),
        key=lambda t: abs(t - desired_us),
    )
    return round(best, _US_DECIMALS)


def _flow_events(pair_buckets, flow_mode, flow_scope):
    """Build the flow-arrow events.

    Returns:
        (events, n_unbound) where n_unbound counts arrows whose head could
        not be placed on the GET slice.
    """
    events = []
    n_unbound = 0
    flow_id = 1

    for pair_id, bucket in pair_buckets.items():
        puts, gets = bucket["PUT"], bucket["GET"]
        if not puts or not gets:
            continue

        for put_row, get_row in _select_flow_pairs(puts, gets, flow_scope):
            if flow_mode == "put_end->get_start":
                want_start = put_row["tend_us"]
                want_end = get_row["ts_us"]
                if want_end <= want_start:
                    want_end = get_row["tend_us"]
            elif flow_mode == "put_end->get_end":
                want_start = put_row["tend_us"]
                want_end = get_row["tend_us"]
            else:  # midpoint->midpoint
                want_start = (put_row["ts_us"] + put_row["tend_us"]) / 2
                want_end = (get_row["ts_us"] + get_row["tend_us"]) / 2

            anchor_put = (put_row["ts_us"], put_row["tend_us"], put_row["kids"])
            anchor_get = (get_row["ts_us"], get_row["tend_us"], get_row["kids"])
            flow_start = _flow_anchor(want_start, *anchor_put,
                                      before_children=True)
            flow_end = _flow_anchor(want_end, *anchor_get)

            # A flow cannot run backwards. When the GET already opened before
            # the PUT closed (overlap or residual clock skew), slide to the
            # last point of the GET and the first point of the PUT before
            # giving up on binding the arrow at all.
            if flow_end <= flow_start:
                flow_end = _flow_anchor(get_row["tend_us"], *anchor_get)
            if flow_end <= flow_start:
                flow_start = _flow_anchor(put_row["ts_us"], *anchor_put,
                                          before_children=True)
            if flow_end <= flow_start:
                flow_end = round(flow_start + 10.0**-_US_DECIMALS, _US_DECIMALS)
                n_unbound += 1

            args = {
                "field": put_row["field"],
                "datetime": put_row["dt_str"],
                "action": put_row["action"],
                "put_component": put_row["component"],
                "put_rank": put_row["rank"],
                "get_component": get_row["component"],
                "get_rank": get_row["rank"],
                "pair_id": pair_id,
            }
            name = f"FLOW {put_row['field']}"
            events.append(
                {
                    "name": name,
                    "cat": "flow",
                    "ph": "s",
                    "ts": flow_start,
                    "pid": put_row["pid"],
                    "tid": put_row["tid"],
                    "id": flow_id,
                    "args": args,
                }
            )
            events.append(
                {
                    "name": name,
                    "cat": "flow",
                    "ph": "f",
                    "bp": "e",
                    "ts": flow_end,
                    "pid": get_row["pid"],
                    "tid": get_row["tid"],
                    "id": flow_id,
                    "args": args,
                }
            )
            flow_id += 1

    return events, n_unbound


def write_perfetto(
    csv_files,
    output_file,
    no_flows=False,
    name_mode="type+field",
    flow_mode="put_end->get_start",
    flow_scope="all",
    max_flows=MAX_FLOWS_DEFAULT,
    rank_stride=1,
    min_ranks=4,
    debug_match=False,
    string_dicts=None,
):
    """Convert trace data to Perfetto JSON (.json or .json.gz).

    Opens in https://ui.perfetto.dev, with one group per component and one
    track per rank inside it, ordered by rank. Flow arrows connect PUT to GET
    when pair_id is present.

    Args:
        csv_files:   trace CSV paths or DataFrames.
        output_file: output path (.json or .json.gz).
        no_flows:    suppress PUT->GET flow arrows.
        name_mode:   slice naming, see event_name.
        flow_mode:   'put_end->get_start' | 'put_end->get_end' |
                     'midpoint->midpoint'.
        flow_scope:  which PUT/GET rows to connect, see _select_flow_pairs.
        max_flows:   abort rather than emit more arrows than this
                     (0 disables the check).
        rank_stride: keep only every N-th rank of each component.
        min_ranks:   lower bound on the ranks kept per component.
        debug_match: print flow-matching statistics.
        string_dicts: pre-loaded trace_metadata.csv dictionaries.
    """
    all_rows, offset = _load(csv_files, rank_stride, min_ranks,
                             string_dicts=string_dicts)

    events = []
    # One Perfetto process per component, one track per rank inside it.
    comp_pid = {}
    tracks = set()
    pair_buckets = {}

    # Directly nested regions per event, so that flow arrows can be kept off
    # them (see _flow_anchor).
    children_us = defaultdict(list)
    if not no_flows:
        for row in all_rows:
            if row["parent"] != PARENT_LINE_NONE:
                children_us[row["parent"]].append(
                    (_to_us(row["tstart_s"], offset), _to_us(row["tend_s"], offset))
                )

    for idx, row in enumerate(all_rows):
        evt_type = row["evt_type"]
        field = row["field"]
        rank = row["rank"]
        component = row["component"]
        pid = comp_pid.setdefault(component, len(comp_pid))
        tracks.add((component, rank))
        ts_us = _to_us(row["tstart_s"], offset)
        tend_us = _to_us(row["tend_s"], offset)

        name = event_name(evt_type, field, row["dt_str"], name_mode)
        if evt_type in REGION_TYPES:
            cat = "region"
        else:
            cat = "setup" if evt_type in SETUP_TYPES else "coupling"

        events.append(
            {
                "name": name,
                "cat": cat,
                "ph": "X",
                "ts": ts_us,
                "dur": max(0.0, round(tend_us - ts_us, _US_DECIMALS)),
                "pid": pid,
                "tid": rank,
                "args": {
                    "field": field,
                    "component": component,
                    "type": evt_type,
                    "grid": row["grid"],
                    "action": row["action"],
                    "datetime": row["dt_str"],
                    "pair_id": row["pair_id"],
                    "depth": row["depth"],
                },
            }
        )

        if not no_flows and row["pair_id"] >= 0 and evt_type in DATA_TRANSFER_TYPES:
            bucket = pair_buckets.setdefault(row["pair_id"], {"PUT": [], "GET": []})
            bucket["PUT" if "PUT" in evt_type else "GET"].append(
                {
                    "ts_us": ts_us,
                    "tend_us": tend_us,
                    "kids": children_us.get(idx, ()),
                    "rank": rank,
                    "pid": pid,
                    "tid": rank,
                    "component": component,
                    "field": field,
                    "action": row["action"],
                    "dt_str": row["dt_str"],
                }
            )

    # Refuse to build a trace that would exhaust memory: with flow_scope
    # 'all' the arrow count grows as n_put * n_get per coupling event.
    predicted = _predict_flow_count(pair_buckets, flow_scope)
    if max_flows and predicted > max_flows:
        raise SystemExit(
            f"ERROR: this trace would need {predicted:,} flow arrows "
            f"({2 * predicted:,} JSON events), above the --max-flows limit "
            f"of {max_flows:,}.\n"
            f"  Building it would likely exhaust memory, and the result "
            f"would be too dense to read.\n"
            f"  Options:\n"
            f"    --flow-scope per-get   one arrow per GET "
            f"({_predict_flow_count(pair_buckets, 'per-get'):,} arrows)\n"
            f"    --flow-scope per-pair  one arrow per coupling event "
            f"({_predict_flow_count(pair_buckets, 'per-pair'):,} arrows)\n"
            f"    --no-flows             no arrows at all\n"
            f"    --max-flows N          raise the limit (0 = unlimited)"
        )

    flows, n_unbound = _flow_events(pair_buckets, flow_mode, flow_scope)
    events += flows
    n_flows = len(flows) // 2

    if debug_match:
        print(
            f"Flow matching: {n_flows} arrow(s) emitted"
            f" ({sum(len(b['PUT']) for b in pair_buckets.values())} PUT rows,"
            f" {sum(len(b['GET']) for b in pair_buckets.values())} GET rows,"
            f" {len(pair_buckets)} pair_ids,"
            f" {n_unbound} arrow(s) with an unbound head)"
        )
    if n_unbound:
        logger.warning(
            "%d flow arrow(s) connect a GET that opened before its PUT "
            "closed; their head was placed just after the PUT rather than "
            "on the GET slice.",
            n_unbound,
        )

    # Name the lanes and give them an explicit order: without a sort index
    # Perfetto orders by name, which reads 0, 1, 10, 11, 2 for the ranks.
    for component, pid in comp_pid.items():
        events.append(
            {
                "name": "process_name",
                "ph": "M",
                "pid": pid,
                "args": {"name": component},
            }
        )
        events.append(
            {
                "name": "process_sort_index",
                "ph": "M",
                "pid": pid,
                "args": {"sort_index": pid},
            }
        )
    for component, rank in tracks:
        events.append(
            {
                "name": "thread_name",
                "ph": "M",
                "pid": comp_pid[component],
                "tid": rank,
                "args": {"name": f"rank {rank}"},
            }
        )
        events.append(
            {
                "name": "thread_sort_index",
                "ph": "M",
                "pid": comp_pid[component],
                "tid": rank,
                "args": {"sort_index": rank},
            }
        )

    trace = {"displayTimeUnit": "ms", "traceEvents": events}
    if str(output_file).endswith(".gz"):
        with gzip.open(output_file, "wt", encoding="utf-8") as f:
            json.dump(trace, f, separators=(",", ":"))
    else:
        with open(output_file, "w", encoding="utf-8") as f:
            json.dump(trace, f, indent=1)

    n_regions, max_depth = _summary(all_rows)
    print(
        f"Wrote {output_file}"
        f"  ({len(events)} events,"
        f" {len(comp_pid)} component(s), {len(tracks)} track(s),"
        f" {n_flows} flow arrow(s),"
        f" {n_regions} nested region(s), max depth {max_depth})"
    )


# ---------------------------------------------------------------------------
# OTF2
# ---------------------------------------------------------------------------


def _to_ticks(t, offset=0.0):
    """Convert seconds to integer nanosecond ticks."""
    return int(round((t - offset) * _TIMER_RES))


def _region_role(evt_type, otf2):
    """Map a YAC type name to an OTF2 RegionRole."""
    if evt_type in DATA_TRANSFER_TYPES:
        return otf2.RegionRole.DATA_TRANSFER
    if evt_type == "WAIT":
        # its duration is the time blocked on an asynchronous exchange
        return otf2.RegionRole.TASK_WAIT
    if evt_type in ("SYNC_DEF", "ENDDEF"):
        return otf2.RegionRole.BARRIER
    return otf2.RegionRole.FUNCTION


def _location_events(rows, offset):
    """Build a stack-correct OTF2 event list for one location.

    OTF2 demands strictly nested enter/leave pairs and non-decreasing
    timestamps per location, which sorting by timestamp alone does not give:
    a nested REGION precedes its parent in the file, and equal timestamps
    could interleave an enter with an unrelated leave. The rows are therefore
    swept in start order (as in assign_nesting) and held on a stack.

    Returns:
        (tick, kind, data) tuples in emission order, where kind is 'enter',
        'leave', 'param_string' or 'param_int'.
    """
    out = []
    stack = []
    last_tick = None

    def emit(tick, kind, data):
        # Clamp instead of failing: rounding to ticks can otherwise produce a
        # leave one tick before the enter of a zero-length event.
        nonlocal last_tick
        last_tick = tick if last_tick is None else max(tick, last_tick)
        out.append((last_tick, kind, data))

    def leave(row):
        emit(_to_ticks(row["tend_s"], offset), "leave", row["region_key"])

    for row in sorted(rows, key=lambda r: (r["tstart_s"], -r["tend_s"], -r["seq"])):
        while stack and stack[-1]["tend_s"] <= row["tstart_s"]:
            leave(stack.pop())
        # Partially overlapping events cannot be nested; close them so the
        # enter/leave stack stays well-formed.
        while stack and row["tend_s"] > stack[-1]["tend_s"]:
            leave(stack.pop())

        ts = _to_ticks(row["tstart_s"], offset)
        emit(ts, "enter", row["region_key"])
        if row["field"]:
            emit(ts, "param_string", ("field", row["field"]))
        if row["grid"]:
            emit(ts, "param_string", ("grid", row["grid"]))
        if row["dt_str"]:
            emit(ts, "param_string", ("datetime", row["dt_str"]))
        if row["action"] and row["action"] != "UNKNOWN":
            emit(ts, "param_string", ("action", row["action"]))
        if row["pair_id"] >= 0:
            emit(ts, "param_int", ("pair_id", row["pair_id"]))
        if row["depth"] > 0:
            emit(ts, "param_int", ("depth", row["depth"]))

        stack.append(row)

    while stack:
        leave(stack.pop())

    return out


def write_otf2(
    csv_files,
    output_dir,
    rank_stride=1,
    min_ranks=4,
    name_mode="type+field",
    string_dicts=None,
    no_flows=False,
    flow_scope="all",
    max_flows=MAX_FLOWS_DEFAULT,
):
    """Convert trace data to an OTF2 archive for Vampir / Score-P.

    Every rank becomes one process below the system tree node of its
    component, holding a single thread - the layout Vampir expects of an MPI
    run, and the same grouping as the Perfetto export. Each enter event is
    followed by parameter events for field, grid, datetime, action, pair_id
    and, for nested regions, depth.

    PUT-to-GET data flow is represented as MPI collective operations, one
    communicator per field and one collective per coupling event (pair_id).
    A field's communicator includes every rank of every component that
    participates in that field's exchange, so a PUT that feeds GETs in
    several components is a single collective across all of them.  Vampir
    renders collectives as connected bars on the timeline.  Only coupling
    events for which every rank of every participating component has a
    PUT/GET record are emitted; incomplete events (e.g. after
    --rank-stride filtering) are silently skipped.

    Args:
        csv_files:   trace CSV paths or DataFrames.
        output_dir:  output OTF2 archive directory.
        rank_stride: keep only every N-th rank of each component.
        min_ranks:   lower bound on the ranks kept per component.
        name_mode:   region naming, as for the Perfetto slices.
        string_dicts: pre-loaded trace_metadata.csv dictionaries.
        no_flows:    suppress PUT->GET collective operations.
        flow_scope:  ignored (kept for CLI compatibility).
        max_flows:   abort rather than emit more collectives than this.
    """
    try:
        import otf2
    except ImportError:
        raise SystemExit(
            "ERROR: The OTF2 Python bindings are required.\n"
            "Install with:  pip install otf2"
        )

    all_rows, offset = _load(csv_files, rank_stride, min_ranks,
                             string_dicts=string_dicts)

    rows_by_loc = defaultdict(list)
    region_roles = {}
    for row in all_rows:
        # The name is the identity of the region: events sharing it are one
        # function in Vampir and are highlighted together (see event_name).
        name = event_name(row["evt_type"], row["field"], row["dt_str"], name_mode)
        row["region_key"] = name
        region_roles.setdefault(name, row["evt_type"])
        rows_by_loc[(row["component"], row["rank"])].append(row)

    loc_events = {
        loc: _location_events(rows, offset) for loc, rows in rows_by_loc.items()
    }

    pair_buckets = {}
    if not no_flows:
        for row in all_rows:
            if row["pair_id"] >= 0 and row["evt_type"] in DATA_TRANSFER_TYPES:
                bucket = pair_buckets.setdefault(
                    row["pair_id"], {"PUT": [], "GET": []})
                side = "PUT" if "PUT" in row["evt_type"] else "GET"
                bucket[side].append({
                    "ts_s": row["tstart_s"],
                    "tend_s": row["tend_s"],
                    "loc": (row["component"], row["rank"]),
                    "field": row["field"],
                })

    field_events = defaultdict(list)
    for pair_id, bucket in pair_buckets.items():
        if not bucket["PUT"] or not bucket["GET"]:
            continue
        field = bucket["PUT"][0]["field"]
        field_events[field].append((pair_id, bucket))

    predicted = sum(len(pairs) for pairs in field_events.values())
    if max_flows and predicted > max_flows:
        raise SystemExit(
            f"ERROR: this trace has {predicted:,} coupling events, "
            f"above the --max-flows limit of {max_flows:,}.\n"
            f"  Options:\n"
            f"    --no-flows     no collectives at all\n"
            f"    --max-flows N  raise the limit (0 = unlimited)"
        )

    sorted_locs = sorted(loc_events.keys())
    comp_locs = defaultdict(set)
    for loc in sorted_locs:
        comp_locs[loc[0]].add(loc)

    n_flows = 0
    n_skipped = 0
    active_fields = {}
    for field, pairs in field_events.items():
        participating_comps = set()
        for _pid, bucket in pairs:
            for entry in bucket["PUT"] + bucket["GET"]:
                participating_comps.add(entry["loc"][0])
        members = sorted(
            loc for comp in participating_comps
            for loc in comp_locs[comp])
        pairs.sort(key=lambda x: min(
            min(p["ts_s"] for p in x[1]["PUT"]),
            min(g["ts_s"] for g in x[1]["GET"])))

        for pair_id, bucket in pairs:
            loc_times = {}
            for put in bucket["PUT"]:
                loc_times[put["loc"]] = (put["ts_s"], put["tend_s"])
            for get in bucket["GET"]:
                loc_times[get["loc"]] = (get["ts_s"], get["tend_s"])

            missing = [loc for loc in members if loc not in loc_times]
            if missing:
                n_skipped += 1
                continue

            for loc in members:
                ts_s, tend_s = loc_times[loc]
                start_tick = _to_ticks(ts_s, offset)
                end_tick = _to_ticks(tend_s, offset)
                if end_tick <= start_tick:
                    end_tick = start_tick + 1
                loc_events[loc].extend([
                    (start_tick, "enter", "_MPI_Alltoall"),
                    (start_tick, "collective_begin", None),
                    (end_tick, "collective_end", field),
                    (end_tick, "leave", "_MPI_Alltoall"),
                ])
            active_fields[field] = members
            n_flows += 1

    if n_skipped:
        logger.warning(
            "%d coupling event(s) skipped: not all ranks of the "
            "participating components have a PUT/GET for the pair_id.",
            n_skipped,
        )
    if n_flows:
        for loc in loc_events:
            loc_events[loc].sort()

    if os.path.exists(output_dir):
        anchor = os.path.join(output_dir, "traces.otf2")
        if os.path.isdir(output_dir) and not os.path.isfile(anchor):
            raise SystemExit(
                f"ERROR: {output_dir}/ exists but does not look like an OTF2 "
                f"archive (no traces.otf2). Remove it manually or choose a "
                f"different output path."
            )
        logger.warning("replacing existing OTF2 archive %s/", output_dir)
        shutil.rmtree(output_dir)

    with otf2.writer.open(output_dir, timer_resolution=_TIMER_RES) as trace:
        defs = trace.definitions
        root = defs.system_tree_node("YAC Coupling")
        components = {
            comp: defs.system_tree_node(comp, "component", root)
            for comp in sorted({loc[0] for loc in loc_events})
        }

        locations = {}
        for loc, evlist in sorted(loc_events.items()):
            component, rank = loc
            group = defs.location_group(
                f"rank {rank}",
                otf2.LocationGroupType.PROCESS,
                components[component],
            )
            locations[loc] = defs.location(
                f"rank {rank}", otf2.LocationType.CPU_THREAD, len(evlist), group
            )

        regions = {
            name: defs.region(
                name, name, "", _region_role(evt_type, otf2), otf2.Paradigm.USER
            )
            for name, evt_type in sorted(region_roles.items())
        }
        params = {
            name: defs.parameter(name, otf2.ParameterType.STRING)
            for name in ("field", "grid", "datetime", "action")
        }
        params.update(
            {
                name: defs.parameter(name, otf2.ParameterType.INT64)
                for name in ("pair_id", "depth")
            }
        )

        comms = {}
        if active_fields:
            regions["_MPI_Alltoall"] = defs.region(
                "MPI_Alltoall", "MPI_Alltoall", "",
                otf2.RegionRole.COLL_ALL2ALL, otf2.Paradigm.MPI)
            all_loc_refs = [locations[loc] for loc in sorted_locs]
            defs.group(
                "YAC", otf2.GroupType.COMM_LOCATIONS,
                otf2.Paradigm.MPI, otf2.GroupFlag.NONE,
                all_loc_refs)
            for field in sorted(active_fields):
                comm_members = [
                    locations[loc] for loc in active_fields[field]]
                comm_group = defs.group(
                    field, otf2.GroupType.COMM_GROUP,
                    otf2.Paradigm.MPI, otf2.GroupFlag.NONE,
                    comm_members)
                comms[field] = defs.comm(field, comm_group)

        for loc, evlist in sorted(loc_events.items()):
            writer = trace.event_writer_from_location(locations[loc])
            last_ts = 0
            for ts, kind, data in evlist:
                ts = max(ts, last_ts)
                last_ts = ts
                if kind == "enter":
                    writer.enter(ts, regions[data])
                elif kind == "leave":
                    writer.leave(ts, regions[data])
                elif kind == "param_string":
                    writer.parameter_string(ts, params[data[0]], data[1])
                elif kind == "param_int":
                    writer.parameter_int(ts, params[data[0]], data[1])
                elif kind == "collective_begin":
                    writer.mpi_collective_begin(ts)
                elif kind == "collective_end":
                    writer.mpi_collective_end(
                        ts, otf2.CollectiveOp.ALLTOALL,
                        comms[data], 0, 0, 0)

    n_regions, max_depth = _summary(all_rows)
    print(
        f"Wrote OTF2 archive: {output_dir}/"
        f"  ({len(all_rows)} events,"
        f" {len(loc_events)} location(s),"
        f" {n_flows} collective(s),"
        f" {n_regions} nested region(s), max depth {max_depth})"
    )
