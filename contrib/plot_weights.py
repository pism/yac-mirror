#!/usr/bin/python3

from netCDF4 import Dataset
import matplotlib
import matplotlib.pyplot as plt
import cartopy.crs as ccrs
import cartopy.feature as cfeature
import numpy as np
from grid_utils import get_grid
import argparse

def plot_grid(ax, grid, plot_kwargs={}):
    edge_vertices = grid.edge_vertices
    x = grid.vlon[edge_vertices.ravel()].reshape(edge_vertices.shape)
    y = grid.vlat[edge_vertices.ravel()].reshape(edge_vertices.shape)

    # exclude edges outside the axis
    extent = np.array(ax.get_extent())
    mask = ((x[0, :] >= extent[0]) * (x[0, :] <= extent[1]) *
            (y[0, :] >= extent[2]) * (y[0, :] <= extent[3])) + \
           ((x[1, :] >= extent[0]) * (x[1, :] <= extent[1]) *
            (y[1, :] >= extent[2]) * (y[1, :] <= extent[3]))

    ax.plot(x[:, mask], y[:, mask], **plot_kwargs)


def plot_weights(ax, weightsfile, src_grid, tgt_grid, quiver_kwargs={}):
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

    src_idx = np.asarray(weights["src_address"])-src_grid.idx_offset
    tgt_idx = np.asarray(weights["dst_address"])-tgt_grid.idx_offset
    extent = np.array(ax.get_extent())
    mask = ((src_points[0, src_idx] >= extent[0]) * (src_points[0, src_idx] <= extent[1]) * \
            (src_points[1, src_idx] >= extent[2]) * (src_points[1, src_idx] <= extent[3])) + \
            ((tgt_points[0, tgt_idx] >= extent[0]) * (tgt_points[0, tgt_idx] <= extent[1]) * \
             (tgt_points[1, tgt_idx] >= extent[2]) * (tgt_points[1, tgt_idx] <= extent[3]))
    src_idx = src_idx[mask]
    tgt_idx = tgt_idx[mask]
    u = tgt_points[0, tgt_idx]-src_points[0, src_idx]
    v = tgt_points[1, tgt_idx]-src_points[1, src_idx]
    c = weights["remap_matrix"][mask, 0]

    norm = matplotlib.colors.Normalize()
    cm = matplotlib.cm.GnBu  # decide for colormap
    q = ax.quiver(src_points[0, src_idx], src_points[1, src_idx],
                  u, v, angles='xy', scale_units='xy', scale=1,
                  color=cm(norm(c)), **quiver_kwargs)
    sm = matplotlib.cm.ScalarMappable(cmap=cm, norm=norm)
    sm.set_array([])
    plt.colorbar(sm, ax=ax)


def main(source_grid, target_grid, weights_file, extent):
    fig = plt.figure()
    ax = fig.add_subplot(1, 1, 1, projection=ccrs.PlateCarree())
    ax.set_extent(extent, crs=ccrs.PlateCarree())

    # Put a background image on for nice sea rendering.
    ax.stock_img()
    ax.add_feature(cfeature.COASTLINE)

    src_grid = get_grid(source_grid)
    tgt_grid = get_grid(target_grid)
    plot_grid(ax, src_grid, plot_kwargs={"color": "green"})
    plot_grid(ax, tgt_grid, plot_kwargs={"color": "blue"})

    plot_weights(ax, weights_file, src_grid, tgt_grid, quiver_kwargs={})
    plt.show()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(prog="plot_weights.py",
                                     description="""
plot yac weights file
                                """)
    parser.add_argument("source_grid", type=str, help="source grid")
    parser.add_argument("target_grid", type=str, help="target grid")
    parser.add_argument("weights_file", type=str, help="YAC weights file")
    parser.add_argument("--extent", type=float, nargs=4, help="extent of the plot",
                        default=[-180, 180, -90, 90])
    args = parser.parse_args()
    main(**args.__dict__)
