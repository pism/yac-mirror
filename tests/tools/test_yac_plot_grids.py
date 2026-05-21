#!/usr/bin/env python3
#
# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file test_yac_plot_grids.py
# @test
# Tests for yac_plot_grids.py

import sys
import pathlib
import tempfile

import numpy as np
import netCDF4
import matplotlib

matplotlib.use("Agg")  # headless — no display required

TOOLS_DIR = pathlib.Path(__file__).parent.parent.parent / "tools"
sys.path.insert(0, str(TOOLS_DIR))

import yac_plot_grids as ypg
from _utils.plotting import load_grid, setup_figure, compute_center, plot_grid_edges_in_ax


# ---------------------------------------------------------------------------
# Fixture helpers
# ---------------------------------------------------------------------------


def write_dummy_grid_file(
    path, grid_name, n_cells, n_corners, loc="CELL", core_mask=None
):
    """Write a minimal YAC debug-format grid NetCDF file."""
    with netCDF4.Dataset(path, "w") as nc:
        nc.createDimension(f"nc_{grid_name}", n_cells)
        nc.createDimension(f"nv_{grid_name}", n_corners)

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


# ---------------------------------------------------------------------------
# Tests: find_grids_in_file
# ---------------------------------------------------------------------------


def test_find_grids_in_file_single_grid():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4)

        found = ypg.find_grids_in_file(str(gf))

        assert found == ["mygrid"]


def test_find_grids_in_file_two_grids():
    """Two grids in the same file are both discovered."""
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "two.nc"
        with netCDF4.Dataset(gf, "w") as nc:
            for name, n in [("gridA", 3), ("gridB", 5)]:
                nc.createDimension(f"nc_{name}", n)
                nc.createDimension(f"nv_{name}", 4)
                lons = np.linspace(9.0, 11.0, n + 1)
                lats = np.linspace(49.0, 51.0, n + 1)
                clo = np.zeros((n, 4))
                cla = np.zeros((n, 4))
                for i in range(n):
                    clo[i] = [lons[i], lons[i + 1], lons[i + 1], lons[i]]
                    cla[i] = [lats[i], lats[i], lats[i + 1], lats[i + 1]]
                nc.createVariable(f"{name}.clo", "f8", (f"nc_{name}", f"nv_{name}"))[
                    :
                ] = clo
                nc.createVariable(f"{name}.cla", "f8", (f"nc_{name}", f"nv_{name}"))[
                    :
                ] = cla

        found = ypg.find_grids_in_file(str(gf))
        assert "gridA" in found
        assert "gridB" in found


def test_find_grids_in_file_empty_file():
    """A file with no grid variables returns an empty list."""
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "empty.nc"
        with netCDF4.Dataset(gf, "w"):
            pass

        found = ypg.find_grids_in_file(str(gf))
        assert found == []


# ---------------------------------------------------------------------------
# Tests: load_grid
# ---------------------------------------------------------------------------


def test_load_grid_cell():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4, loc="CELL")

        corner_coords, coords, ids, core_mask = load_grid([gf], "mygrid", "CELL")

        assert corner_coords.shape == (2, 4, 4)
        assert coords.shape == (2, 4)
        assert ids.shape == (4,)
        assert list(ids) == [0, 1, 2, 3]
        assert core_mask.dtype == bool
        assert core_mask.all()


def test_load_grid_corner():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4, loc="CORNER")

        corner_coords, coords, ids, core_mask = load_grid([gf], "mygrid", "CORNER")

        assert corner_coords.shape == (2, 4, 4)
        assert ids.shape == (16,)
        assert core_mask.shape == (4,)
        assert core_mask.all()


def test_load_grid_core_mask():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        mask = np.array([1, 0, 1, 0], dtype=np.int32)
        write_dummy_grid_file(
            gf, "mygrid", n_cells=4, n_corners=4, loc="CELL", core_mask=mask
        )

        _, _, _, core_mask = load_grid([gf], "mygrid", "CELL")

        assert core_mask.dtype == bool
        np.testing.assert_array_equal(core_mask, [True, False, True, False])


def test_load_grid_not_found_raises():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4)

        try:
            load_grid([gf], "nonexistent", "CELL")
            assert False, "Expected RuntimeError"
        except RuntimeError as e:
            assert "nonexistent" in str(e)


def test_load_grid_unsupported_loc_raises():
    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4)

        try:
            load_grid([gf], "mygrid", "EDGE")
            assert False, "Expected ValueError"
        except ValueError as e:
            assert "EDGE" in str(e)


# ---------------------------------------------------------------------------
# Tests: plot_grid_edges_in_ax (smoke tests — just verify no exceptions are raised)
# ---------------------------------------------------------------------------


def test_plot_grid_smoke():
    """plot_grid_edges_in_ax runs without error on a simple grid."""
    import matplotlib.pyplot as plt

    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4, loc="CELL")
        corner_coords, coords, ids, core_mask = load_grid([gf], "mygrid", "CELL")

        fig, ax = setup_figure(
            projection="orthographic",
            center=(10.0, 50.0),
            radius=500,
            focus_points=None,
            coast_res=None,
        )
        plot_grid_edges_in_ax(
            ax,
            corner_coords[0][core_mask],
            corner_coords[1][core_mask],
            plot_kwargs={"color": "green"},
        )
        plt.close(fig)


def test_plot_grid_with_halo_smoke():
    """plot_grid_edges_in_ax handles mixed core/halo cells without error."""
    import matplotlib.pyplot as plt

    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        mask = np.array([1, 0, 1, 0], dtype=np.int32)
        write_dummy_grid_file(
            gf, "mygrid", n_cells=4, n_corners=4, loc="CELL", core_mask=mask
        )
        corner_coords, coords, ids, core_mask = load_grid([gf], "mygrid", "CELL")

        fig, ax = setup_figure(
            projection="orthographic",
            center=(10.0, 50.0),
            radius=500,
            focus_points=None,
            coast_res=None,
        )
        plot_grid_edges_in_ax(
            ax,
            corner_coords[0][core_mask],
            corner_coords[1][core_mask],
            plot_kwargs={"color": "blue"},
        )
        plt.close(fig)


def test_radius_controls_extent():
    """--radius is respected whether or not --center is provided.

    A small radius must produce a smaller map extent than a large one, even
    when the center is auto-derived from the grid data (the common case that
    was previously broken).
    """
    import matplotlib.pyplot as plt

    with tempfile.TemporaryDirectory() as tmpdir:
        gf = pathlib.Path(tmpdir) / "grid.nc"
        write_dummy_grid_file(gf, "mygrid", n_cells=4, n_corners=4, loc="CELL")
        corner_coords, coords, ids, core_mask = load_grid([gf], "mygrid", "CELL")

        all_lon = coords[0]
        all_lat = coords[1]
        center = tuple(compute_center(all_lon, all_lat))

        extents = []
        for radius in (200, 2000):
            fig, ax = setup_figure(
                projection="orthographic",
                center=center,
                focus_points=None,
                radius=radius,
                coast_res=None,
            )
            ext = ax.get_extent()
            # width in projection units
            extents.append(ext[1] - ext[0])
            plt.close(fig)

        assert extents[0] < extents[1], (
            f"Small radius ({extents[0]:.0f}) should give smaller extent "
            f"than large radius ({extents[1]:.0f})"
        )


# ---------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------

if __name__ == "__main__":
    tests = [
        test_find_grids_in_file_single_grid,
        test_find_grids_in_file_two_grids,
        test_find_grids_in_file_empty_file,
        test_load_grid_cell,
        test_load_grid_corner,
        test_load_grid_core_mask,
        test_load_grid_not_found_raises,
        test_load_grid_unsupported_loc_raises,
        test_plot_grid_smoke,
        test_plot_grid_with_halo_smoke,
        test_radius_controls_extent,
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
