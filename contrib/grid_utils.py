from yac import *
from netCDF4 import Dataset
import numpy as np
import os
import re


class ICONGrid:
    """
    Read grid from netCDF File like it is stored in ICON with fields
    clon, clat, vlon, vlat, vertex_of_cell etc.
    """
    def __init__(self, filename, comm=None):
        with Dataset(filename, "r") as dataset:
            if comm is not None and comm.size > 1:
                domain_idx = np.flatnonzero(dataset["cell_no_of_domains"] == comm.size)[0]
                cell_idx = np.flatnonzero(dataset["cell_domain_id"][:, domain_idx] == comm.rank)
                vertex_idx = np.flatnonzero(dataset["vertex_of_cell"][:, cell_idx].flatten())
                self.no_cells = len(cell_idx)
            else:
                cell_idx = slice(None)
                vertex_idx = slice(None)
                self.no_cells = dataset.dimensions["cell"].size

            def to_numpy_deg(var):
                if "rad" in var.units:
                    return np.rad2deg(var)
                else:
                    return var   # assuming rad else

            self.nv = dataset.dimensions["nv"].size
            self.clon = to_numpy_deg(dataset["clon"])[cell_idx]
            self.clat = to_numpy_deg(dataset["clat"])[cell_idx]
            self.vlon = to_numpy_deg(dataset["vlon"])[vertex_idx]
            self.vlat = to_numpy_deg(dataset["vlat"])[vertex_idx]
            index_base = np.min(dataset["vertex_of_cell"])
            self.vertex_of_cell = dataset["vertex_of_cell"][:, cell_idx] - index_base
            self.edge_vertices = dataset["edge_vertices"] - index_base
            self.idx_offset = index_base


class GaussianGrid:
    """
    Generate Gaussian grid with an given resolution and extent
    (currently only on an closed interval in lon)
    """
    def __init__(self, res,
                 extent=[-180, 180, -90, 90],
                 idx_offset=2):
        self.nv = 4
        self.lon = np.linspace(extent[0], extent[1], res[0]+1, endpoint=True)
        self.lat = np.linspace(extent[2], extent[3], res[1]+1, endpoint=True)[::-1]
        self.vlon, self.vlat = [x.flatten() for x in np.meshgrid(self.lon, self.lat)]
        self.clon, self.clat = [x.flatten() for x in
                                np.meshgrid(self.lon[1:] + 0.5*np.abs(self.lon[1]-self.lon[0]),
                                            self.lat[:-1] + 0.5*(self.lat[1]-self.lat[0]))]
        self.no_cells = len(self.clat)
        xidx, yidx = np.mgrid[0:res[0], 0:res[1]]
        self.idx_offset = idx_offset

        self.vertex_of_cell = np.stack([(xidx     + yidx*res[0]).flatten(),
                                        ((xidx+1) + yidx*res[0]).flatten(),
                                        (xidx     + (yidx+1)*res[0]).flatten(),
                                        ((xidx+1) + (yidx+1)*res[0]).flatten()])
        xidx, yidx = np.mgrid[0:res[0]-1, 0:res[1]]
        hedges = np.stack([(xidx     + yidx*res[0]).flatten(),
                           ((xidx+1) + yidx*res[0]).flatten()])
        xidx, yidx = np.mgrid[0:res[0], 0:res[1]-1]
        vedges = np.stack([(xidx + yidx    *(res[0]+1)).flatten(),
                           (xidx + (yidx+1)*(res[0]+1)).flatten()])
        self.edge_vertices = np.hstack([hedges, vedges])


def get_grid(grid):
    m = re.match(r"([gG])([0-9]+),([0-9]+)(,(-?[0-9]+(\.[0-9]+)?),(-?[0-9]+(\.[0-9]+)?),(-?[0-9]+(\.[0-9]+)?),(-?[0-9]+(\.[0-9]+)?))?", grid)
    if m:
        kwargs = {"idx_offset": 1 if m.groups()[0] == "g" else 2}
        if m.groups()[3] is not None:
            kwargs["extent"] = [float(m.groups()[4]), float(m.groups()[6]), float(m.groups()[8]), float(m.groups()[10])]
        return GaussianGrid([int(m.groups()[1]), int(m.groups()[2])], **kwargs)
    elif os.path.exists(grid):
        return ICONGrid(grid)
    else:
        raise Exception(f"cannot parse grid description: {grid}")
