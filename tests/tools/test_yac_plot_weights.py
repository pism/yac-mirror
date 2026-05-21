#!/usr/bin/env python3
#
# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file test_yac_plot_weights.py
# @test
# Tests for yac_plot_weights.py

import sys
import pathlib
import tempfile

import numpy as np
import netCDF4
import matplotlib

matplotlib.use("Agg")  # headless — no display required

# Make the tools directory importable
TOOLS_DIR = pathlib.Path(__file__).parent.parent.parent / "tools"
sys.path.insert(0, str(TOOLS_DIR))

import yac_plot_weights as ypw


# ---------------------------------------------------------------------------
# Fixture helpers
# ---------------------------------------------------------------------------


def write_dummy_grid_file(
    path, grid_name, n_cells, n_corners, loc="CELL", core_mask=None
):
    """Write a minimal YAC debug-format grid NetCDF file.

    Creates a regular 2-column x (n_cells/2)-row grid of quadrilateral cells
    spanning a small region around (10°E, 50°N).

    Args:
        core_mask: Optional boolean array of length n_cells.  When provided,
            the corresponding .cmk (CELL) or .vcmk (CORNER) variable is
            written so that load_grid() can read it back.
    """
    with netCDF4.Dataset(path, "w") as nc:
        nc.version = "yac weight file 1.0"
        nc.createDimension(f"nc_{grid_name}", n_cells)
        nc.createDimension(f"nv_{grid_name}", n_corners)

        # Corner coordinates: simple regular quads
        lons = np.linspace(9.0, 11.0, n_cells + 1)
        lats = np.linspace(49.0, 51.0, n_cells + 1)

        clo = np.zeros((n_cells, n_corners))
        cla = np.zeros((n_cells, n_corners))
        for i in range(n_cells):
            clo[i] = [lons[i], lons[i + 1], lons[i + 1], lons[i]]
            cla[i] = [lats[i], lats[i], lats[i + 1], lats[i + 1]]

        v = nc.createVariable(
            f"{grid_name}.clo", "f8", (f"nc_{grid_name}", f"nv_{grid_name}")
        )
        v[:] = clo
        v = nc.createVariable(
            f"{grid_name}.cla", "f8", (f"nc_{grid_name}", f"nv_{grid_name}")
        )
        v[:] = cla

        if loc == "CELL":
            v = nc.createVariable(f"{grid_name}.lon", "f8", (f"nc_{grid_name}",))
            v[:] = 0.5 * (lons[:-1] + lons[1:])
            v = nc.createVariable(f"{grid_name}.lat", "f8", (f"nc_{grid_name}",))
            v[:] = 0.5 * (lats[:-1] + lats[1:])
            v = nc.createVariable(f"{grid_name}.gid", "i4", (f"nc_{grid_name}",))
            v[:] = np.arange(n_cells, dtype=np.int32)
            if core_mask is not None:
                v = nc.createVariable(f"{grid_name}.cmk", "i4", (f"nc_{grid_name}",))
                v[:] = np.asarray(core_mask, dtype=np.int32)
        else:  # CORNER
            v = nc.createVariable(
                f"{grid_name}.vgid", "i4", (f"nc_{grid_name}", f"nv_{grid_name}")
            )
            v[:] = np.arange(n_cells * n_corners, dtype=np.int32).reshape(
                n_cells, n_corners
            )


def write_dummy_weight_file(
    path,
    src_grid_name,
    tgt_grid_name,
    src_loc,
    tgt_loc,
    src_address,
    tgt_address,
    weights,
    fixed_values=None,
):
    """Write a minimal YAC weight file (num_wgts == 1).

    Args:
        fixed_values: Optional list of (float_value, dst_address_array) tuples.
            When provided, the fixed_values, num_dst_per_fixed_value, and
            dst_address_fixed variables are written to the file.
    """
    n_links = len(src_address)

    with netCDF4.Dataset(path, "w") as nc:
        nc.version = "yac weight file 1.0"
        nc.src_grid_name = src_grid_name
        nc.dst_grid_name = tgt_grid_name

        nc.createDimension("num_links", n_links)
        nc.createDimension("num_wgts", 1)
        nc.createDimension("num_src_fields", 1)
        nc.createDimension("loc_str_len", 8)

        # src_locations: shape (num_src_fields, loc_str_len), NC_CHAR
        v = nc.createVariable("src_locations", "S1", ("num_src_fields", "loc_str_len"))
        v[0, :] = list(src_loc.ljust(8))

        # dst_location: shape (loc_str_len,), NC_CHAR
        v = nc.createVariable("dst_location", "S1", ("loc_str_len",))
        v[:] = list(tgt_loc.ljust(8))

        v = nc.createVariable("src_address", "i4", ("num_links",))
        v[:] = np.asarray(src_address, dtype=np.int32)

        v = nc.createVariable("dst_address", "i4", ("num_links",))
        v[:] = np.asarray(tgt_address, dtype=np.int32)

        v = nc.createVariable("remap_matrix", "f8", ("num_links", "num_wgts"))
        v[:] = np.asarray(weights, dtype=np.float64).reshape(-1, 1)

        if fixed_values is not None:
            n_distinct = len(fixed_values)
            dst_fixed_all = np.concatenate(
                [np.asarray(a, dtype=np.int32) for _, a in fixed_values]
            )
            n_fixed_dst = len(dst_fixed_all)

            nc.createDimension("num_fixed_values", n_distinct)
            nc.createDimension("num_fixed_dst", n_fixed_dst)

            v = nc.createVariable("fixed_values", "f8", ("num_fixed_values",))
            v[:] = np.array([val for val, _ in fixed_values], dtype=np.float64)

            v = nc.createVariable(
                "num_dst_per_fixed_value", "i4", ("num_fixed_values",)
            )
            v[:] = np.array([len(a) for _, a in fixed_values], dtype=np.int32)

            v = nc.createVariable("dst_address_fixed", "i4", ("num_fixed_dst",))
            v[:] = dst_fixed_all


# ---------------------------------------------------------------------------
# Tests: load_weight_file
# ---------------------------------------------------------------------------


def test_load_weight_file_basic():
    with tempfile.TemporaryDirectory() as tmpdir:
        wf = pathlib.Path(tmpdir) / "weights.nc"
        write_dummy_weight_file(
            wf,
            src_grid_name="src",
            tgt_grid_name="tgt",
            src_loc="CELL",
            tgt_loc="CELL",
            src_address=[1, 2, 3],
            tgt_address=[1, 1, 2],
            weights=[0.5, 0.3, 1.0],
        )

        src_name, tgt_name, src_loc, tgt_loc, src_addr, tgt_addr, w, fv = (
            ypw.load_weight_file(wf)
        )

        assert src_name == "src"
        assert tgt_name == "tgt"
        assert src_loc == "CELL"
        assert tgt_loc == "CELL"
        assert list(src_addr) == [1, 2, 3]
        assert list(tgt_addr) == [1, 1, 2]
        assert w.shape == (3, 1)
        np.testing.assert_allclose(w[:, 0], [0.5, 0.3, 1.0])
        assert fv == []


def test_load_weight_file_rejects_multi_weights():
    with tempfile.TemporaryDirectory() as tmpdir:
        wf = pathlib.Path(tmpdir) / "weights_bad.nc"
        with netCDF4.Dataset(wf, "w") as nc:
            nc.version = "yac weight file 1.0"
            nc.src_grid_name = "src"
            nc.dst_grid_name = "tgt"
            nc.createDimension("num_links", 1)
            nc.createDimension("num_wgts", 3)  # unsupported
            nc.createDimension("num_src_fields", 1)
            nc.createDimension("loc_str_len", 8)
            nc.createVariable("src_locations", "S1", ("num_src_fields", "loc_str_len"))
            nc.createVariable("dst_location", "S1", ("loc_str_len",))
            nc.createVariable("src_address", "i4", ("num_links",))
            nc.createVariable("dst_address", "i4", ("num_links",))
            nc.createVariable("remap_matrix", "f8", ("num_links", "num_wgts"))

        try:
            ypw.load_weight_file(wf)
            assert False, "Expected ValueError"
        except ValueError as e:
            assert "num_weights==1" in str(e)


# ---------------------------------------------------------------------------
# Tests: load_grid
# ---------------------------------------------------------------------------


def test_load_grid_cell():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4, loc="CELL")

        corner_coords, cell_coords, ids, core_mask = ypw.load_grid(
            [gf], "mygrid", "CELL"
        )

        assert corner_coords.shape == (2, 4, 4)
        assert cell_coords.shape == (2, 4)
        assert ids.shape == (4,)
        assert list(ids) == [0, 1, 2, 3]
        assert core_mask.shape == (4,)
        assert core_mask.all()  # no mask in file → all core


def test_load_grid_corner():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4, loc="CORNER")

        corner_coords, coords, ids, core_mask = ypw.load_grid([gf], "mygrid", "CORNER")

        assert corner_coords.shape == (2, 4, 4)
        assert ids.shape == (16, )
        assert core_mask.shape == (4,)
        assert core_mask.all()


def test_load_grid_not_found_raises():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4, loc="CELL")

        try:
            ypw.load_grid([gf], "nonexistent", "CELL")
            assert False, "Expected RuntimeError"
        except RuntimeError as e:
            assert "nonexistent" in str(e)


def test_load_grid_searches_multiple_files():
    """Grid is found in the second file when absent from the first."""
    with tempfile.TemporaryDirectory() as tmpdir:
        gf1 = pathlib.Path(tmpdir) / "grid1.nc"
        gf2 = pathlib.Path(tmpdir) / "grid2.nc"
        write_dummy_grid_file(gf1, "src", n_cells=4, n_corners=4, loc="CELL")
        write_dummy_grid_file(gf2, "tgt", n_cells=6, n_corners=4, loc="CELL")

        _, coords, ids, _ = ypw.load_grid([gf1, gf2], "tgt", "CELL")
        assert len(ids) == 6


def test_load_grid_unsupported_loc_raises():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4, loc="CELL")

        try:
            ypw.load_grid([gf], "mygrid", "EDGE")
            assert False, "Expected ValueError"
        except ValueError as e:
            assert "EDGE" in str(e)


def test_load_grid_core_mask_present():
    """core_mask reflects the .cmk variable when it is present in the file."""
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        mask = np.array([1, 0, 1, 0], dtype=np.int32)
        write_dummy_grid_file(
            gf, "mygrid", n_cells=4, n_corners=4, loc="CELL", core_mask=mask
        )

        _, _, _, core_mask = ypw.load_grid([gf], "mygrid", "CELL")

        assert core_mask.shape == (4,)
        assert core_mask.dtype == bool
        np.testing.assert_array_equal(core_mask, [True, False, True, False])


def test_load_grid_no_core_mask_all_true():
    """core_mask is all-True when no .cmk variable is present."""
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4, loc="CELL")

        _, _, _, core_mask = ypw.load_grid([gf], "mygrid", "CELL")

        assert core_mask.all()


# ---------------------------------------------------------------------------
# Tests: filter_weights_by_index
# ---------------------------------------------------------------------------


def _make_filter_inputs():
    """Return a small consistent set of inputs for filter_weights_by_index."""
    # 4 source cells with global IDs 10, 20, 30, 40
    src_ids = np.array([10, 20, 30, 40])
    src_points = np.array(
        [
            [9.0, 9.5, 10.0, 10.5],  # lon
            [50.0, 50.1, 50.2, 50.3],
        ]
    )  # lat

    # 3 target cells with global IDs 0, 1, 2
    tgt_ids = np.array([0, 1, 2])
    tgt_points = np.array([[9.2, 9.7, 10.2], [50.05, 50.15, 50.25]])

    # Weight links (src_address = global_id + 1, tgt_address = global_id + 1)
    # src 10 -> tgt 0, src 20 -> tgt 0, src 30 -> tgt 1
    src_address = np.array([11, 21, 31])  # global_ids 10, 20, 30 -> +1
    tgt_address = np.array([1, 1, 2])  # global_ids  0,  0,  1 -> +1
    weights = np.array([[0.4], [0.6], [1.0]])

    return (src_ids, src_points, tgt_ids, tgt_points, src_address, tgt_address, weights)


def test_filter_by_target_idx():
    src_ids, src_points, tgt_ids, tgt_points, src_addr, tgt_addr, w = (
        _make_filter_inputs()
    )

    fa, ta, fw, focus = ypw.filter_weights_by_index(
        None,
        0,  # tgt global ID 0
        src_addr,
        tgt_addr,
        w,
        src_ids,
        tgt_ids,
        src_points,
        tgt_points,
    )

    # tgt global ID 0 is addressed as 1, which matches two links
    assert len(fw) == 2
    np.testing.assert_array_equal(fa, [11, 21])
    np.testing.assert_array_equal(ta, [1, 1])
    np.testing.assert_allclose(fw[:, 0], [0.4, 0.6])

    # focus_points should include the fixed target + both linked sources
    assert focus.shape == (2, 3)


def test_filter_by_source_idx():
    src_ids, src_points, tgt_ids, tgt_points, src_addr, tgt_addr, w = (
        _make_filter_inputs()
    )

    fa, ta, fw, focus = ypw.filter_weights_by_index(
        30,
        None,  # src global ID 30
        src_addr,
        tgt_addr,
        w,
        src_ids,
        tgt_ids,
        src_points,
        tgt_points,
    )

    assert len(fw) == 1
    np.testing.assert_array_equal(fa, [31])
    np.testing.assert_array_equal(ta, [2])
    np.testing.assert_allclose(fw[:, 0], [1.0])


def test_filter_unknown_global_id_raises():
    src_ids, src_points, tgt_ids, tgt_points, src_addr, tgt_addr, w = (
        _make_filter_inputs()
    )

    try:
        ypw.filter_weights_by_index(
            None,
            999,
            src_addr,
            tgt_addr,
            w,
            src_ids,
            tgt_ids,
            src_points,
            tgt_points,
        )
        assert False, "Expected ValueError"
    except ValueError as e:
        assert "999" in str(e)


def test_filter_labels_match_global_ids():
    """--target-index value must match the label shown in the plot (global ID)."""
    src_ids, src_points, tgt_ids, tgt_points, src_addr, tgt_addr, w = (
        _make_filter_inputs()
    )

    for gid in tgt_ids:
        fa, ta, fw, _ = ypw.filter_weights_by_index(
            None,
            gid,
            src_addr,
            tgt_addr,
            w,
            src_ids,
            tgt_ids,
            src_points,
            tgt_points,
        )
        # Every returned tgt_address must resolve back to this global ID
        assert all(ta == gid + 1)


def test_load_weight_file_fixed_values():
    """fixed_values list is populated when the weight file contains fixed-value vars."""
    with tempfile.TemporaryDirectory() as tmpdir:
        wf = pathlib.Path(tmpdir) / "weights_fv.nc"
        write_dummy_weight_file(
            wf,
            src_grid_name="src",
            tgt_grid_name="tgt",
            src_loc="CELL",
            tgt_loc="CELL",
            src_address=[1, 2],
            tgt_address=[1, 2],
            weights=[0.5, 0.5],
            fixed_values=[
                (0.0, np.array([3, 4], dtype=np.int32)),
                (1.0, np.array([5], dtype=np.int32)),
            ],
        )

        _, _, _, _, _, _, _, fv = ypw.load_weight_file(wf)

        assert len(fv) == 2
        val0, addr0 = fv[0]
        assert val0 == 0.0
        np.testing.assert_array_equal(addr0, [3, 4])
        val1, addr1 = fv[1]
        assert val1 == 1.0
        np.testing.assert_array_equal(addr1, [5])


def test_load_weight_file_no_fixed_values():
    """fixed_values is an empty list when the weight file has no fixed-value vars."""
    with tempfile.TemporaryDirectory() as tmpdir:
        wf = pathlib.Path(tmpdir) / "weights_nofv.nc"
        write_dummy_weight_file(
            wf,
            src_grid_name="src",
            tgt_grid_name="tgt",
            src_loc="CELL",
            tgt_loc="CELL",
            src_address=[1],
            tgt_address=[1],
            weights=[1.0],
        )

        _, _, _, _, _, _, _, fv = ypw.load_weight_file(wf)
        assert fv == []


# ---------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------

if __name__ == "__main__":
    tests = [
        test_load_weight_file_basic,
        test_load_weight_file_rejects_multi_weights,
        test_load_weight_file_fixed_values,
        test_load_weight_file_no_fixed_values,
        test_load_grid_cell,
        test_load_grid_corner,
        test_load_grid_not_found_raises,
        test_load_grid_searches_multiple_files,
        test_load_grid_unsupported_loc_raises,
        test_load_grid_core_mask_present,
        test_load_grid_no_core_mask_all_true,
        test_filter_by_target_idx,
        test_filter_by_source_idx,
        test_filter_unknown_global_id_raises,
        test_filter_labels_match_global_ids,
    ]

    failed = 0
    for t in tests:
        try:
            t()
            print(f"PASS  {t.__name__}")
        except Exception as e:
            print(f"FAIL  {t.__name__}: {e}")
            failed += 1

    if failed:
        sys.exit(1)
