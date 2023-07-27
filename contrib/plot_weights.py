#!/usr/bin/python3

from netCDF4 import Dataset
import matplotlib
import matplotlib.pyplot as plt
import cartopy.crs as ccrs
import cartopy.feature as cfeature
import numpy as np
from grid_utils import get_grid


def plot_grid(ax, grid, label, plot_kwargs={}):
    edge_vertices = grid.edge_vertices
    x = grid.vlon[edge_vertices]
    y = grid.vlat[edge_vertices]

    # exclude edges outside the extent
    extent = ax.get_extent()
    mask = ((x[0, :] >= extent[0]) * (x[0, :] <= extent[1]) *
            (y[0, :] >= extent[2]) * (y[0, :] <= extent[3])) + \
           ((x[1, :] >= extent[0]) * (x[1, :] <= extent[1]) *
            (y[1, :] >= extent[2]) * (y[1, :] <= extent[3]))

    ax.plot(x[:, mask], y[:, mask], **plot_kwargs)

    if label == "cell":
        pos = grid.clon, grid.clat
        txt = np.arange(len(grid.clon))+grid.idx_offset
    elif label == "edge":
        pos = grid.elon, grid.elat
        txt = np.arange(len(grid.elon))+grid.idx_offset
    elif label == "vertex":
        pos = grid.vlon, grid.vlat
        txt = np.arange(len(grid.vlon))+grid.idx_offset
    if label in ["cell", "edge", "vertex"]:
        mask = ((pos[0] >= extent[0]) * (pos[0] <= extent[1]) *
                (pos[1] >= extent[2]) * (pos[1] <= extent[3]))
        for x, y, t in zip(pos[0][mask], pos[1][mask], txt[mask]):
            ax.text(x, y, t)


def plot_weights(ax, weightsfile, src_grid, tgt_grid,
                 src_idx=None, tgt_idx=None, quiver_kwargs={}):
    weights = Dataset(weightsfile, "r")
    src_points = np.empty([2, 0])
    num_src_fields = weights.num_src_fields if "num_src_fields" in weights.variables else 1
    for src_field in range(num_src_fields):
        locstr = bytes(np.array(weights["src_locations"][src_field, :])).decode().rstrip("\0")
        if locstr == "CELL":
            src_points = np.hstack([src_points, np.stack([src_grid.clon,
                                                          src_grid.clat])])
        elif locstr == "CORNER":
            src_points = np.hstack([src_points, np.stack([src_grid.vlon,
                                                          src_grid.vlat])])
        elif locstr == "EDGE":
            src_points = np.hstack([src_points, np.stack([src_grid.vlon,
                                                          src_grid.vlat])])
        else:
            raise f"Unknown location string {locstr}"
    locstr = bytes(np.array(weights["dst_location"])).decode().rstrip("\0")
    if locstr == "CELL":
        tgt_points = np.stack([tgt_grid.clon, tgt_grid.clat])
    elif locstr == "CORNER":
        tgt_points = np.stack([tgt_grid.vlon, tgt_grid.vlat])
    elif locstr == "EDGE":
        tgt_points = np.stack([tgt_grid.elon, tgt_grid.elat])
    else:
        raise f"Unknown location string {locstr}"

    src_adr = np.asarray(weights["src_address"])-src_grid.idx_offset
    tgt_adr = np.asarray(weights["dst_address"])-tgt_grid.idx_offset
    extent = np.array(ax.get_extent())
    mask = ((src_points[0, src_adr] >= extent[0]) * (src_points[0, src_adr] <= extent[1]) * \
            (src_points[1, src_adr] >= extent[2]) * (src_points[1, src_adr] <= extent[3])) + \
            ((tgt_points[0, tgt_adr] >= extent[0]) * (tgt_points[0, tgt_adr] <= extent[1]) * \
             (tgt_points[1, tgt_adr] >= extent[2]) * (tgt_points[1, tgt_adr] <= extent[3]))
    if src_idx is not None:
        mask *= (src_adr == (src_idx-src_grid.idx_offset))
    if tgt_idx is not None:
        mask *= (tgt_adr == (tgt_idx-tgt_grid.idx_offset))
    src_adr = src_adr[mask]
    tgt_adr = tgt_adr[mask]
    u = tgt_points[0, tgt_adr]-src_points[0, src_adr]
    v = tgt_points[1, tgt_adr]-src_points[1, src_adr]
    c = weights["remap_matrix"][mask, 0]

    norm = matplotlib.colors.Normalize()
    cm = matplotlib.cm.Oranges  # decide for colormap
    ax.quiver(src_points[0, src_adr], src_points[1, src_adr],
              u, v, angles='xy', scale_units='xy', scale=1,
              color=cm(norm(c)), **quiver_kwargs)
    sm = matplotlib.cm.ScalarMappable(cmap=cm, norm=norm)
    sm.set_array([])
    plt.colorbar(sm, ax=ax)

    # add label if restricted to one cell:
    if src_idx is not None or tgt_idx is not None:
        if src_idx is not None:
            pos = tgt_points[0, tgt_adr], tgt_points[1, tgt_adr]
        else:
            pos = src_points[0, src_adr], src_points[1, src_adr]
        for x, y, t in zip(*pos, c):
            ax.text(x, y, f"{t:.3}")


def cell_extent(grid, idx, zoom=4):
    print(f"cell {idx}: ", grid.clon[idx-grid.idx_offset], grid.clat[idx-grid.idx_offset])
    vidx = grid.vertex_of_cell[:, idx-grid.idx_offset]
    e = np.array([np.min(grid.vlon[vidx]), np.max(grid.vlon[vidx]),
                  np.min(grid.vlat[vidx]), np.max(grid.vlat[vidx])])
    c = np.array([0.5*(e[0]+e[1]), 0.5*(e[0]+e[1]),
                  0.5*(e[2]+e[3]), 0.5*(e[2]+e[3])])
    return (e-c)*zoom + c


def main(source_grid, target_grid, weights_file, extent=None,
         source_idx=None, target_idx=None, zoom=2,
         label_src_grid=None, label_tgt_grid=None):
    src_grid = get_grid(source_grid)
    tgt_grid = get_grid(target_grid)
    fig = plt.figure()
    if extent:
        center = 0.5*np.array([extent[0]+extent[1], extent[2]+extent[3]])
    if extent is None and source_idx is not None:
        extent = cell_extent(src_grid, source_idx, zoom)
        center = [src_grid.clon[source_idx - src_grid.idx_offset],
                  src_grid.clat[source_idx - src_grid.idx_offset]]
    if extent is None and target_idx is not None:
        extent = cell_extent(tgt_grid, target_idx, zoom)
        center = [tgt_grid.clon[target_idx - tgt_grid.idx_offset],
                  tgt_grid.clat[target_idx - tgt_grid.idx_offset]]

    proj = ccrs.PlateCarree()
    ax = fig.add_subplot(1, 1, 1, projection=proj)
    ax.set_extent(extent, crs=proj)

    # Put a background image on for nice sea rendering.
    ax.stock_img()
    ax.add_feature(cfeature.COASTLINE)

    plot_grid(ax, src_grid, label=label_src_grid, plot_kwargs={"color": "green"})
    plot_grid(ax, tgt_grid, label=label_tgt_grid, plot_kwargs={"color": "blue"})

    plot_weights(ax, weights_file, src_grid, tgt_grid,
                 source_idx, target_idx, quiver_kwargs={})
    plt.show()


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser(prog="plot_weights.py",
                                     description="plot yac weights file")
    parser.add_argument("source_grid", type=str, help="source grid (netCDF file or [gG]lon,lat[extent])")
    parser.add_argument("target_grid", type=str, help="target grid (netCDF file or [gG]lon,lat[extent])")
    parser.add_argument("weights_file", type=str, help="YAC weights file")
    parser.add_argument("--extent", type=float, nargs=4, help="extent of the plot",
                        default=None, metavar=("MIN_LON", "MAX_LON", "MIN_LAT", "MAX_LAT"))
    parser.add_argument("--source_idx", "-s", type=int,
                        help="index of source cell to focus")
    parser.add_argument("--target_idx", "-t", type=int,
                        help="index of target cell to focus")
    parser.add_argument("--zoom", "-z", type=int, default=2,
                        help="zoom around the cell")
    parser.add_argument("--label_src_grid", type=str, default=None,
                        choices=("vertex", "edge", "cell"),
                        help="Add labels at the source grid")
    parser.add_argument("--label_tgt_grid", type=str, default=None,
                        choices=("vertex", "edge", "cell"),
                        help="Add labels with target indices")
    args = parser.parse_args()
    main(**args.__dict__)
