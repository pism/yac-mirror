#!/usr/bin/env python3
#
# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file test_yac_pak_tools.py
# @test
# Tests for yac_pak_tools.py: field events of uncoupled fields

import io
import sys
import pathlib
import tempfile
import contextlib

TOOLS_DIR = pathlib.Path(__file__).parent.parent.parent / "tools"
sys.path.insert(0, str(TOOLS_DIR))

import pandas as pd

from _pak import analyse, merge
from _pak.trace_io import read_trace_csv, _decode_col


# ---------------------------------------------------------------------------
# Synthetic trace directory
# ---------------------------------------------------------------------------

_HEADER = (
    "rank\tfield\tcomponent\tgrid\ttype\tput_idx\tdatetime\taction"
    "\ttstart\ttend\tduration"
)

DT1 = "2000-01-01T00:00:00.000"
DT2 = "2000-01-01T01:00:00.000"


def _row(rank, field, comp, grid, evt_type, datetime, action, tstart, tend):
    return (
        f"{rank}\t{field}\t{comp}\t{grid}\t{evt_type}\t-1\t{datetime}"
        f"\t{action}\t{tstart:.9f}\t{tend:.9f}\t{tend - tstart:.9f}"
    )


def _write_rank_file(trace_dir, comp, rank, size, rows):
    lines = [
        "# yac_pak_version=v0.2.0",
        "# write_mode=buffered_per_rank",
        "# trace_stride=1",
        f"# rank_meta rank={rank} wtime_ref=0.0 epoch_ref=1700000000.0 "
        f"component_rank={rank} component_size={size}",
        _HEADER,
    ] + rows
    path = trace_dir / f"{comp}_r{rank:03d}.csv"
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def _write_trace_dir(trace_dir):
    """atm (2 ranks) puts 'sst' to oce (1 rank); both sides only update the
    uncoupled field 'slp', whose events therefore have no datetime and no
    action. atm also waits for its put, which has no action either but a
    datetime."""
    for rank in (0, 1):
        rows = [
            _row(rank, "", "atm", "", "ENDDEF", "", -1, 1.0, 2.0),
            _row(rank, "sst", "atm", "atm_grid", "PUT", DT1, 2, 3.0, 3.1),
            _row(rank, "sst", "atm", "atm_grid", "WAIT", DT1, -1, 3.1, 3.2),
            _row(rank, "slp", "atm", "atm_grid", "UPDATE", "", -1, 3.2, 3.3),
            _row(rank, "sst", "atm", "atm_grid", "PUT", DT2, 2, 4.0, 4.1),
            _row(rank, "slp", "atm", "atm_grid", "UPDATE", "", -1, 4.2, 4.3),
        ]
        _write_rank_file(trace_dir, "atm", rank, 2, rows)
    rows = [
        _row(2, "", "oce", "", "ENDDEF", "", -1, 1.0, 2.0),
        _row(2, "sst", "oce", "oce_grid", "GET", DT1, 2, 3.0, 3.5),
        _row(2, "slp", "oce", "oce_grid", "UPDATE", "", -1, 3.5, 3.6),
        _row(2, "sst", "oce", "oce_grid", "GET", DT2, 2, 4.0, 4.5),
        _row(2, "slp", "oce", "oce_grid", "UPDATE", "", -1, 4.5, 4.6),
    ]
    _write_rank_file(trace_dir, "oce", 2, 1, rows)


@contextlib.contextmanager
def merged_traces():
    """Yield the merged CSV paths of the synthetic trace directory."""
    with tempfile.TemporaryDirectory() as tmpdir:
        trace_dir = pathlib.Path(tmpdir)
        _write_trace_dir(trace_dir)
        with contextlib.redirect_stdout(io.StringIO()):
            dfs, metas, comp_names, ctx = merge.merge(
                str(trace_dir), config="none")
            paths = merge.write_trace_csvs(
                dfs, metas, comp_names, str(trace_dir), **ctx)
        yield [pathlib.Path(p) for p in paths]


def _report(paths):
    out = io.StringIO()
    with contextlib.redirect_stderr(io.StringIO()):
        analyse.analyse([str(p) for p in paths], out=out)
    return out.getvalue()


def _section(report, title):
    """Text of the report section starting at the first '## title' line
    after the '# title' component header."""
    start = report.index(title)
    end = report.find("\n#", start + len(title))
    return report[start:end if end >= 0 else None]


def _component_report(report, comp):
    start = report.index(f"# {comp} - Trace Analysis")
    end = report.find("\n# ", start + 1)
    return report[start:end if end >= 0 else None]


def _table_row(section, label):
    """Cells of the table row whose first cell is 'label'."""
    for line in section.splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if cells and cells[0] == label:
            return cells
    raise AssertionError(f"no row '{label}' in:\n{section}")


# ---------------------------------------------------------------------------
# Tests: reading merged files
# ---------------------------------------------------------------------------


def test_merge_encodes_empty_datetime_as_negative_index():
    with merged_traces() as paths:
        atm = next(p for p in paths if p.name.startswith("atm"))
        lines = atm.read_text(encoding="utf-8").splitlines()
        header = next(l for l in lines if not l.startswith("#")).split(",")
        col = header.index("datetime")
        rows = [
            l.split(",") for l in lines
            if not l.startswith("#") and l.split(",") != header
        ]
        assert any(r[col] == "-1" for r in rows if len(r) == len(header))


def test_read_merged_with_uncoupled_fields():
    with merged_traces() as paths:
        for path in paths:
            df, _ = read_trace_csv(path)
            slp = df[df["field"] == "slp"]
            assert len(slp), path
            assert (slp["datetime"] == "").all()
            sst = df[df["field"] == "sst"]
            assert set(sst["datetime"]) == {DT1, DT2}


def test_decode_col_negative_index_is_empty_string():
    df = pd.DataFrame({"datetime": [0, -1, 1]})
    df = _decode_col(df, "datetime", {0: DT1, 1: DT2})
    assert list(df["datetime"]) == [DT1, "", DT2]


def test_decode_col_rejects_unknown_index():
    df = pd.DataFrame({"datetime": [0, 2]})
    try:
        _decode_col(df, "datetime", {0: DT1, 1: DT2})
    except SystemExit as e:
        assert "not present in trace_metadata.csv: 2" in str(e)
    else:
        raise AssertionError("unknown index 2 was accepted")


# ---------------------------------------------------------------------------
# Tests: recognising uncoupled events
# ---------------------------------------------------------------------------


def test_uncoupled_mask():
    df = pd.DataFrame({
        "type": ["UPDATE", "WAIT", "PUT", "ENDDEF", "REGION", "WAIT"],
        "datetime": ["", DT1, DT1, "", "", ""],
    })
    assert list(analyse._uncoupled_mask(df)) == [
        True, False, False, False, False, True]


def test_uncoupled_mask_without_datetime_column():
    df = pd.DataFrame({"type": ["UPDATE", "PUT"]})
    assert not analyse._uncoupled_mask(df).any()


# ---------------------------------------------------------------------------
# Tests: analyse report
# ---------------------------------------------------------------------------


def test_report_action_breakdown():
    with merged_traces() as paths:
        report = _report(paths)
    atm = _section(_component_report(report, "atm"), "## Action Type Breakdown")
    assert _table_row(atm, "UNCOUPLED")[1] == "4"
    # the WAIT has no action, but is not uncoupled
    assert _table_row(atm, "UNKNOWN")[1] == "2"
    assert _table_row(atm, "COUPLING")[1] == "4"
    oce = _section(_component_report(report, "oce"), "## Action Type Breakdown")
    assert _table_row(oce, "UNCOUPLED")[1] == "2"
    assert "UNKNOWN" not in oce


def test_report_field_statistics():
    with merged_traces() as paths:
        report = _report(paths)
    for comp, n_slp in (("atm", "4"), ("oce", "2")):
        section = _section(
            _component_report(report, comp), "## Field Statistics")
        assert _table_row(section, "slp (uncoupled)")[1] == n_slp
        _table_row(section, "sst")
        assert "sst (uncoupled)" not in section


def test_report_coupling_balance_excludes_uncoupled():
    with merged_traces() as paths:
        report = _report(paths)
    for comp, n_excluded, max_ms in (
        ("atm", 4, "300.000"),  # 2 PUT + 1 WAIT per rank
        ("oce", 2, "1000.000"),  # 2 GET
    ):
        section = _section(
            _component_report(report, comp),
            "## Per-Rank Load Balance: Coupling Events Only")
        assert f"> {n_excluded} event(s) of uncoupled fields excluded." \
            in section
        assert _table_row(section, "Max (ms)")[1] == max_ms


def test_report_coupling_balance_without_uncoupled_has_no_note():
    with merged_traces() as paths:
        df, meta = read_trace_csv(paths[0])
    df = df[df["field"] != "slp"]
    out = io.StringIO()
    analyse._write_report(df, meta, "atm", out)
    report = out.getvalue()
    assert "## Per-Rank Load Balance: Coupling Events Only" in report
    assert "uncoupled" not in report


def test_report_cross_component_excludes_uncoupled():
    with merged_traces() as paths:
        report = _report(paths)
    section = _section(report, "## Workload Summary (coupling events only)")
    assert _table_row(section, "atm")[2] == "6"
    assert _table_row(section, "oce")[2] == "2"


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

if __name__ == "__main__":
    tests = [
        test_merge_encodes_empty_datetime_as_negative_index,
        test_read_merged_with_uncoupled_fields,
        test_decode_col_negative_index_is_empty_string,
        test_decode_col_rejects_unknown_index,
        test_uncoupled_mask,
        test_uncoupled_mask_without_datetime_column,
        test_report_action_breakdown,
        test_report_field_statistics,
        test_report_coupling_balance_excludes_uncoupled,
        test_report_coupling_balance_without_uncoupled_has_no_note,
        test_report_cross_component_excludes_uncoupled,
    ]

    failed = 0
    for t in tests:
        try:
            t()
            print(f"PASS  {t.__name__}")
        except (Exception, SystemExit) as e:
            import traceback
            print(f"FAIL  {t.__name__}: {e}")
            traceback.print_exc()
            failed += 1

    if failed:
        sys.exit(1)
