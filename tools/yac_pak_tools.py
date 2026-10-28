#!/usr/bin/env python3
# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause
#
# Content partially generated with the assistance of AI tools.
# Claude Code: Opus 5
#
# /// script
# requires-python = ">=3.9"
# dependencies = ["pandas", "numpy"]
# ///

"""yac_pak_tools.py: YAC PAK trace processing toolkit.

**EXPERIMENTAL** version, expect changes.

Subcommands
-----------
  merge     Merge per-rank CSVs into combined trace data (pair_id, clock
            alignment, REGION nesting).
  analyse   Write a markdown load-balance report from merged trace data.
  convert   Export to Perfetto JSON (https://ui.perfetto.dev) or to an OTF2
            archive (Vampir, Score-P).
  pipeline  Run merge and convert in one shot.

Quick start
-----------
  python yac_pak_tools.py merge    ./traces/ -o ./out/
  python yac_pak_tools.py analyse  ./out/ -o report.md
  python yac_pak_tools.py convert  perfetto ./out/ -o coupling.json.gz
  python yac_pak_tools.py pipeline ./traces/ --format perfetto -o ./out/

Needs pandas and numpy, otf2 for 'convert otf2' and PyYAML to read a coupling
configuration. The implementation lives in the _pak folder next to this
file. The tracing documentation describes the trace format itself.
"""

import argparse
import logging
import os
import sys

try:
    import pandas  # noqa: F401
    import numpy  # noqa: F401
except ImportError:
    raise SystemExit(
        "ERROR: pandas and numpy are required.\n"
        "Install with:  pip install pandas numpy"
    )

from _pak import analyse, convert, merge
from _pak.trace_io import collect_trace_csvs, read_trace_metadata


def _positive_int(value):
    """Argparse type for positive integers (>= 1)."""
    ival = int(value)
    if ival < 1:
        raise argparse.ArgumentTypeError(f"{value} is not a positive integer")
    return ival


def cmd_merge(args):
    """Handle the 'merge' subcommand."""
    dfs, metas, comp_names, ctx = merge.merge(
        args.trace_dir,
        components=args.components,
        clock_sync=args.clock_sync,
        config=args.config,
    )
    output_dir = args.output or args.trace_dir
    paths = merge.write_trace_csvs(
        dfs, metas, comp_names, output_dir, **ctx,
    )

    print("\n--- Done ---")
    print("Trace data files:")
    for path in paths:
        print(f"  {path}")


def _load_metadata(args):
    """Read trace_metadata.csv from --metadata or return None (auto-detect)."""
    path = getattr(args, "metadata", None)
    if path is None:
        return None
    if not os.path.isfile(path):
        raise SystemExit(f"ERROR: metadata file not found: {path}")
    return read_trace_metadata(path)


def cmd_analyse(args):
    """Handle the 'analyse' subcommand."""
    csv_files = collect_trace_csvs(args.inputs)
    if not csv_files:
        raise SystemExit("ERROR: no CSV files to analyse.")

    string_dicts = _load_metadata(args)

    if not args.output:
        analyse.analyse(csv_files, out=sys.stdout, string_dicts=string_dicts)
        return

    try:
        out = open(args.output, "w", encoding="utf-8")
    except OSError as exc:
        raise SystemExit(f"ERROR: cannot write to {args.output}: {exc}")
    with out:
        analyse.analyse(csv_files, out=out, string_dicts=string_dicts)
    print(f"Report written to: {args.output}", file=sys.stderr)


def _convert_opts(args):
    """Collect the converter options; the perfetto ones are ignored by otf2."""
    return dict(
        rank_stride=args.rank_stride,
        min_ranks=args.min_ranks,
        no_flows=args.no_flows,
        name_mode=args.name_mode,
        flow_mode=args.flow_mode,
        flow_scope=args.flow_scope,
        max_flows=args.max_flows,
        debug_match=args.debug_match,
    )


def cmd_convert(args):
    """Handle the 'convert' subcommand."""
    csv_files = collect_trace_csvs(args.csv)
    if not csv_files:
        raise SystemExit("ERROR: no CSV files found.")

    string_dicts = _load_metadata(args)
    convert.convert(
        args.format, csv_files, args.output,
        string_dicts=string_dicts, **_convert_opts(args),
    )


def cmd_pipeline(args):
    """Handle the 'pipeline' subcommand."""
    output_dir = args.output or args.trace_dir
    os.makedirs(output_dir, exist_ok=True)

    dfs, metas, comp_names, ctx = merge.merge(
        args.trace_dir,
        components=args.components,
        clock_sync=args.clock_sync,
        config=args.config,
    )
    paths = merge.write_trace_csvs(
        dfs, metas, comp_names, output_dir, **ctx,
    )

    print(f"\n--- Converting to {args.format} ---")
    out_name = "otf2_trace" if args.format == "otf2" else "coupling.json.gz"
    convert.convert(
        args.format,
        dfs,
        os.path.join(output_dir, out_name),
        **_convert_opts(args),
    )

    print("\n--- Pipeline complete ---")
    print(f"Output directory: {output_dir}")
    print("Trace data files:")
    for path in paths:
        print(f"  {path}")


def _add_merge_args(parser):
    """Add the options shared by 'merge' and 'pipeline'."""
    parser.add_argument(
        "--config",
        default=None,
        metavar="FILE",
        help=(
            "Coupling configuration to resolve field names with (default: "
            "the coupling_config.yaml of the trace directory, written by "
            "YAC_PAK_TRACE_CONFIG=1). A couple whose two sides name the "
            "field differently only pairs with it. Pass 'none' to ignore "
            "the file. Requires PyYAML."
        ),
    )
    parser.add_argument(
        "--clock-sync",
        choices=["enddef", "none"],
        default="enddef",
        metavar="METHOD",
        help=(
            "Clock synchronization method (default: enddef). 'enddef': shift "
            "the per-rank absolute timestamps so that the ENDDEF barrier "
            "aligns across ranks; 'none': no clock alignment."
        ),
    )


def _add_convert_args(parser):
    """Add the converter options shared by 'convert' and 'pipeline'."""
    parser.add_argument(
        "--rank-stride",
        type=_positive_int,
        default=1,
        metavar="N",
        help=(
            "Export only every N-th rank of each component (default: 1, all "
            "ranks). The stride counts within the component, as "
            "YAC_PAK_TRACE_STRIDE does, so the first rank of every component "
            "is always kept and no component can disappear. Not available "
            "for 'analyse'."
        ),
    )
    parser.add_argument(
        "--min-ranks",
        type=_positive_int,
        default=4,
        metavar="N",
        help=(
            "(--rank-stride) Keep at least N ranks per component "
            "(default: 4), by capping the stride for small components."
        ),
    )
    parser.add_argument(
        "--no-flows",
        action="store_true",
        help="Suppress PUT->GET flow arrows.",
    )
    parser.add_argument(
        "--name-mode",
        choices=["type+field", "field", "couple"],
        default="type+field",
        help=(
            "How events are named in both exports (default: type+field). "
            "type+field: 'PUT total_heat_flux'; field: 'total_heat_flux', "
            "which makes the PUT and the GET of a field one function; "
            "couple: 'total_heat_flux 2026-04-20T14:30:22', one function per "
            "coupling event. In Vampir the name is what a function is "
            "selected and aggregated by, so 'field' and 'couple' let one "
            "click highlight both sides of an exchange."
        ),
    )
    parser.add_argument(
        "--flow-mode",
        choices=["put_end->get_start", "put_end->get_end", "midpoint->midpoint"],
        default="put_end->get_start",
        help="(perfetto) Flow arrow anchor points (default: put_end->get_start).",
    )
    parser.add_argument(
        "--flow-scope",
        choices=["all", "per-get", "per-pair"],
        default="all",
        help=(
            "How many flow arrows to draw per coupling event "
            "(default: all). The trace records no rank-to-rank mapping, so a "
            "GET may receive data from any of the event's PUTs. "
            "all: every PUT to every GET, i.e. one incoming arrow per source "
            "rank. per-get: one arrow per GET; per-pair: one arrow per "
            "coupling event. The latter two drop real edges and are meant "
            "for large runs where the full mapping is unreadable."
        ),
    )
    parser.add_argument(
        "--max-flows",
        type=int,
        default=convert.MAX_FLOWS_DEFAULT,
        metavar="N",
        help=(
            "Abort instead of emitting more than N flow arrows "
            f"(default: {convert.MAX_FLOWS_DEFAULT}, 0 = unlimited). Guards "
            "against full-rank runs, which could exhaust memory."
        ),
    )
    parser.add_argument(
        "--debug-match",
        action="store_true",
        help="(perfetto) Print flow-matching statistics.",
    )


def _build_parser():
    parser = argparse.ArgumentParser(
        prog="yac_pak_tools.py",
        description="[EXPERIMENTAL] YAC PAK trace processing toolkit.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Quick start
-----------
  python yac_pak_tools.py merge    ./traces/ -o ./out/
  python yac_pak_tools.py analyse  ./out/ -o report.md
  python yac_pak_tools.py convert  perfetto ./out/ -o coupling.json.gz
  python yac_pak_tools.py pipeline ./traces/ --format perfetto -o ./out/
""",
    )
    parser.add_argument(
        "-v",
        "--verbose",
        action="count",
        default=0,
        help="Increase verbosity (-v for INFO, -vv for DEBUG).",
    )

    sub = parser.add_subparsers(dest="subcommand", metavar="subcommand")
    sub.required = True

    p_merge = sub.add_parser(
        "merge",
        help="Merge per-rank CSVs into combined trace data.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python yac_pak_tools.py merge ./traces/
  python yac_pak_tools.py merge ./traces/ -o ./out/
  python yac_pak_tools.py merge ./traces/ --components atmo ocean
""",
    )
    p_merge.add_argument(
        "trace_dir",
        help="Directory containing per-rank CSV files ([component]_r[N].csv).",
    )
    p_merge.add_argument(
        "-o",
        "--output",
        default=None,
        metavar="DIR",
        help="Output directory (default: same as trace_dir).",
    )
    p_merge.add_argument(
        "--components",
        nargs="+",
        metavar="name",
        help="Component name(s) to merge (default: auto-detect all).",
    )
    _add_merge_args(p_merge)
    p_merge.set_defaults(func=cmd_merge)

    p_analyse = sub.add_parser(
        "analyse",
        help="Write a load-balance report from merged trace data (markdown).",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Requires the merged trace data written by 'merge' (the *_merged.csv files
and the trace_metadata.csv in the same directory).

Examples:
  python yac_pak_tools.py analyse ./out/ -o report.md
  python yac_pak_tools.py analyse atmo_merged.csv ocean_merged.csv
""",
    )
    p_analyse.add_argument(
        "inputs",
        nargs="+",
        help="Merged trace CSV files or a directory containing them.",
    )
    p_analyse.add_argument(
        "-o",
        "--output",
        default=None,
        metavar="FILE",
        help="Write the report to a file (default: stdout).",
    )
    p_analyse.add_argument(
        "--metadata",
        default=None,
        metavar="FILE",
        help=(
            "Path to trace_metadata.csv (default: auto-detect from the "
            "directory of the first input file)."
        ),
    )
    p_analyse.set_defaults(func=cmd_analyse)

    p_convert = sub.add_parser(
        "convert",
        help="Export to Perfetto JSON or OTF2.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python yac_pak_tools.py convert perfetto ./out/ -o coupling.json.gz
  python yac_pak_tools.py convert perfetto ./out/ -o coupling.json.gz \\
      --flow-mode midpoint->midpoint
  python yac_pak_tools.py convert otf2 ./out/ -o otf2_trace/

The trace data files written by 'merge' already carry aligned timestamps
in tstart/tend; run 'merge' first.
""",
    )
    p_convert.add_argument(
        "format", choices=["perfetto", "otf2"], help="Output format."
    )
    p_convert.add_argument("csv", nargs="+", help="Input CSV files or a directory.")
    p_convert.add_argument(
        "-o",
        "--output",
        required=True,
        metavar="PATH",
        help="Output file (.json/.json.gz) or directory (otf2).",
    )
    p_convert.add_argument(
        "--metadata",
        default=None,
        metavar="FILE",
        help=(
            "Path to trace_metadata.csv (default: auto-detect from the "
            "directory of the first input file)."
        ),
    )
    _add_convert_args(p_convert)
    p_convert.set_defaults(func=cmd_convert)

    p_pipeline = sub.add_parser(
        "pipeline",
        help="Run merge and convert in one shot.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python yac_pak_tools.py pipeline ./traces/ --format perfetto -o ./out/
  python yac_pak_tools.py pipeline ./traces/ --format otf2 -o ./out/

Takes the same conversion options as 'convert'; see its --help.
""",
    )
    p_pipeline.add_argument(
        "trace_dir",
        help="Directory containing per-rank CSV files.",
    )
    p_pipeline.add_argument(
        "--format",
        choices=["perfetto", "otf2"],
        default="perfetto",
        help="Output format (default: perfetto).",
    )
    p_pipeline.add_argument(
        "-o",
        "--output",
        default=None,
        metavar="DIR",
        help="Output directory (default: same as trace_dir).",
    )
    p_pipeline.add_argument(
        "--components",
        nargs="+",
        metavar="name",
        help="Component name(s) to merge (default: auto-detect all).",
    )
    _add_merge_args(p_pipeline)
    _add_convert_args(p_pipeline)
    p_pipeline.set_defaults(func=cmd_pipeline)

    return parser


def main():
    args = _build_parser().parse_args()
    log_level = [logging.WARNING, logging.INFO, logging.DEBUG][min(args.verbose, 2)]
    logging.basicConfig(level=log_level, format="%(levelname)s: %(message)s")
    sys.exit(args.func(args))


if __name__ == "__main__":
    main()
