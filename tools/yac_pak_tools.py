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

Quick start
-----------
  python yac_pak_tools.py merge ./traces/ -o ./out/

Needs pandas and numpy and PyYAML to read a coupling configuration.
The implementation lives in the _pak folder next to this file. The
tracing documentation describes the trace format itself.
"""

import argparse
import logging
import sys

try:
    import pandas  # noqa: F401
    import numpy  # noqa: F401
except ImportError:
    raise SystemExit(
        "ERROR: pandas and numpy are required.\n"
        "Install with:  pip install pandas numpy"
    )

from _pak import merge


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


def _build_parser():
    parser = argparse.ArgumentParser(
        prog="yac_pak_tools.py",
        description="[EXPERIMENTAL] YAC PAK trace processing toolkit.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Quick start
-----------
  python yac_pak_tools.py merge ./traces/ -o ./out/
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

    return parser


def main():
    args = _build_parser().parse_args()
    log_level = [logging.WARNING, logging.INFO, logging.DEBUG][min(args.verbose, 2)]
    logging.basicConfig(level=log_level, format="%(levelname)s: %(message)s")
    sys.exit(args.func(args))


if __name__ == "__main__":
    main()
