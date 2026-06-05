#!/usr/bin/env python3
#
# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file test_yac_plot_coupling_config.py
# @test
# Tests for yac_plot_coupling_config.py

import sys
import pathlib
import tempfile

TOOLS_DIR = pathlib.Path(__file__).parent.parent.parent / "tools"
sys.path.insert(0, str(TOOLS_DIR))

import yaml
import yac_plot_coupling_config as ypcc


# ---------------------------------------------------------------------------
# Tests: get_src_tgt
# ---------------------------------------------------------------------------


def test_get_src_tgt_explicit_keys():
    c = {"src_component": "atm", "tgt_component": "oce", "field": "SST"}
    assert ypcc.get_src_tgt(c) == ("atm", "oce")


def test_get_src_tgt_source_target_dicts():
    c = {
        "source": {"component": "atm", "grid": "atm_grid"},
        "target": {"component": "oce", "grid": "oce_grid"},
        "field": "SST",
    }
    assert ypcc.get_src_tgt(c) == ("atm", "oce")


def test_get_src_tgt_mixed_source_dict_tgt_key():
    c = {
        "source": {"component": "atm", "grid": "atm_grid"},
        "tgt_component": "oce",
        "field": "SST",
    }
    assert ypcc.get_src_tgt(c) == ("atm", "oce")


def test_get_src_tgt_mixed_src_key_target_dict():
    c = {
        "src_component": "atm",
        "target": {"component": "oce", "grid": "oce_grid"},
        "field": "SST",
    }
    assert ypcc.get_src_tgt(c) == ("atm", "oce")


# ---------------------------------------------------------------------------
# Tests: iter_field_attrs
# ---------------------------------------------------------------------------


def test_iter_field_attrs_plain_string():
    attrs = list(ypcc.iter_field_attrs("SST"))
    assert attrs == [{"label": "SST"}]


def test_iter_field_attrs_list_of_strings():
    attrs = list(ypcc.iter_field_attrs(["TAUX", "TAUY"]))
    assert attrs == [{"label": "TAUX"}, {"label": "TAUY"}]


def test_iter_field_attrs_src_tgt_dict():
    attrs = list(ypcc.iter_field_attrs({"src": "TAUX_out", "tgt": "TAUX_in"}))
    assert attrs == [{"taillabel": "TAUX_out", "headlabel": "TAUX_in"}]


def test_iter_field_attrs_mixed_list():
    field = [{"src": "TAUX_out", "tgt": "TAUX_in"}, "SST"]
    attrs = list(ypcc.iter_field_attrs(field))
    assert attrs == [
        {"taillabel": "TAUX_out", "headlabel": "TAUX_in"},
        {"label": "SST"},
    ]


def test_iter_field_attrs_single_item_list():
    attrs = list(ypcc.iter_field_attrs(["only"]))
    assert attrs == [{"label": "only"}]


# ---------------------------------------------------------------------------
# Tests: build_graph
# ---------------------------------------------------------------------------


def test_build_graph_nodes_explicit_keys():
    coupling = [
        {"src_component": "atm", "tgt_component": "oce", "field": "SST"},
        {"src_component": "oce", "tgt_component": "atm", "field": "wind"},
    ]
    dot = ypcc.build_graph(coupling)
    src = dot.source
    assert "atm" in src
    assert "oce" in src


def test_build_graph_nodes_source_target_dicts():
    coupling = [
        {
            "source": {"component": "atm", "grid": "g"},
            "target": {"component": "oce", "grid": "g"},
            "field": "SST",
        }
    ]
    dot = ypcc.build_graph(coupling)
    src = dot.source
    assert "atm" in src
    assert "oce" in src


def test_build_graph_single_field_edge():
    coupling = [
        {"src_component": "atm", "tgt_component": "oce", "field": "SST"},
    ]
    dot = ypcc.build_graph(coupling)
    assert dot.source.count("->") == 1
    assert "SST" in dot.source


def test_build_graph_multiple_fields_produce_multiple_edges():
    coupling = [
        {"src_component": "atm", "tgt_component": "oce",
         "field": ["TAUX", "TAUY", "SST"]},
    ]
    dot = ypcc.build_graph(coupling)
    assert dot.source.count("->") == 3


def test_build_graph_src_tgt_field_dict():
    coupling = [
        {
            "src_component": "atm",
            "tgt_component": "oce",
            "field": {"src": "TAUX_out", "tgt": "TAUX_in"},
        }
    ]
    dot = ypcc.build_graph(coupling)
    src = dot.source
    assert "TAUX_out" in src
    assert "TAUX_in" in src


def test_build_graph_from_yaml_coupling_yaml():
    """Round-trip test: build_graph accepts the full coupling.yaml format."""
    yaml_text = """
coupling:
  - source:
      component: atm
      grid: atm_grid
    target:
      component: oce
      grid: oce_grid
    field: [TAUX, TAUY]
  - source:
      component: oce
      grid: oce_grid
    target:
      component: atm
      grid: atm_grid
    field:
      - src: SST_out
        tgt: SST_in
      - wind
"""
    config = yaml.safe_load(yaml_text)
    dot = ypcc.build_graph(config["coupling"])
    src = dot.source
    assert "atm" in src
    assert "oce" in src
    # 2 fields in first coupling + 2 fields in second = 4 edges
    assert src.count("->") == 4


def test_build_graph_renders_to_file():
    """build_graph result can be rendered without errors."""
    coupling = [
        {"src_component": "A", "tgt_component": "B", "field": "f1"},
    ]
    dot = ypcc.build_graph(coupling)
    with tempfile.TemporaryDirectory() as tmpdir:
        outfile = str(pathlib.Path(tmpdir) / "out.svg")
        dot.render(outfile=outfile, view=False)
        assert pathlib.Path(outfile).exists()


# ---------------------------------------------------------------------------
# Tests: CLI argument behaviour (via subprocess)
# ---------------------------------------------------------------------------


_SIMPLE_YAML = """
coupling:
  - src_component: atm
    tgt_component: oce
    field: SST
"""


def test_cli_default_writes_coupling_svg():
    """No flags: coupling.svg is written in the cwd."""
    import subprocess
    tool = str(TOOLS_DIR / "yac_plot_coupling_config.py")
    with tempfile.TemporaryDirectory() as tmpdir:
        cfg = pathlib.Path(tmpdir) / "cfg.yaml"
        cfg.write_text(_SIMPLE_YAML)
        result = subprocess.run(
            [sys.executable, tool, str(cfg)],
            capture_output=True, text=True, cwd=tmpdir,
        )
        assert result.returncode == 0, result.stderr
        assert (pathlib.Path(tmpdir) / "coupling.svg").exists()


def test_cli_outfile_writes_named_file():
    """--outfile writes to the named path."""
    with tempfile.TemporaryDirectory() as outer:
        tool = str(TOOLS_DIR / "yac_plot_coupling_config.py")
        cfg = pathlib.Path(outer) / "cfg.yaml"
        cfg.write_text(_SIMPLE_YAML)
        outfile = pathlib.Path(outer) / "my.svg"
        import subprocess
        result = subprocess.run(
            [sys.executable, tool, "--outfile", str(outfile), str(cfg)],
            capture_output=True, text=True,
        )
        assert result.returncode == 0, result.stderr
        assert outfile.exists()


def test_cli_outfile_does_not_write_coupling_svg():
    """--outfile: only the named file is written, not coupling.svg."""
    import subprocess
    tool = str(TOOLS_DIR / "yac_plot_coupling_config.py")
    with tempfile.TemporaryDirectory() as tmpdir:
        cfg = pathlib.Path(tmpdir) / "cfg.yaml"
        cfg.write_text(_SIMPLE_YAML)
        outfile = pathlib.Path(tmpdir) / "my.svg"
        result = subprocess.run(
            [sys.executable, tool, "--outfile", str(outfile), str(cfg)],
            capture_output=True, text=True, cwd=tmpdir,
        )
        assert result.returncode == 0, result.stderr
        assert outfile.exists()
        assert not (pathlib.Path(tmpdir) / "coupling.svg").exists()


def test_cli_no_gv_left_behind():
    """No intermediate .gv file is left in the working directory."""
    import subprocess
    tool = str(TOOLS_DIR / "yac_plot_coupling_config.py")
    with tempfile.TemporaryDirectory() as tmpdir:
        cfg = pathlib.Path(tmpdir) / "cfg.yaml"
        cfg.write_text(_SIMPLE_YAML)
        result = subprocess.run(
            [sys.executable, tool, str(cfg)],
            capture_output=True, text=True, cwd=tmpdir,
        )
        assert result.returncode == 0, result.stderr
        gv_files = list(pathlib.Path(tmpdir).glob("*.gv"))
        assert gv_files == [], f"Unexpected .gv files: {gv_files}"


# ---------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------

if __name__ == "__main__":
    tests = [
        test_get_src_tgt_explicit_keys,
        test_get_src_tgt_source_target_dicts,
        test_get_src_tgt_mixed_source_dict_tgt_key,
        test_get_src_tgt_mixed_src_key_target_dict,
        test_iter_field_attrs_plain_string,
        test_iter_field_attrs_list_of_strings,
        test_iter_field_attrs_src_tgt_dict,
        test_iter_field_attrs_mixed_list,
        test_iter_field_attrs_single_item_list,
        test_build_graph_nodes_explicit_keys,
        test_build_graph_nodes_source_target_dicts,
        test_build_graph_single_field_edge,
        test_build_graph_multiple_fields_produce_multiple_edges,
        test_build_graph_src_tgt_field_dict,
        test_build_graph_from_yaml_coupling_yaml,
        test_build_graph_renders_to_file,
        test_cli_default_writes_coupling_svg,
        test_cli_outfile_writes_named_file,
        test_cli_outfile_does_not_write_coupling_svg,
        test_cli_no_gv_left_behind,
    ]

    failed = 0
    for t in tests:
        try:
            t()
            print(f"PASS  {t.__name__}")
        except Exception as e:
            import traceback
            print(f"FAIL  {t.__name__}: {e}")
            traceback.print_exc()
            failed += 1

    if failed:
        sys.exit(1)
