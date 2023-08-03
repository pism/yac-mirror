from netCDF4 import Dataset
import numpy as np
import os
import re
import cartopy.crs as ccrs


def to_numpy_deg(var):
    if "rad" in var.units:
        return np.rad2deg(var)
    else:
        return var   # assuming rad else


def xyz2lonlat(xyz):
    xyz = np.array(xyz)
    lat = np.arcsin(xyz[..., 2])
    lon = np.arctan2(xyz[..., 1], xyz[..., 0])
    return np.rad2deg(lon), np.rad2deg(lat)


class ICONGrid:
    """
    Read grid from netCDF File like it is stored in ICON with fields
    clon, clat, vlon, vlat, vertex_of_cell etc.
    """
    def __init__(self, filename, comm=None):
        with Dataset(filename, "r") as dataset:
            self.no_cells = dataset.dimensions["cell"].size
            self.nv = dataset.dimensions["nv"].size
            self.clon = to_numpy_deg(dataset["clon"])
            self.clat = to_numpy_deg(dataset["clat"])
            self.vlon = to_numpy_deg(dataset["vlon"])
            self.vlat = to_numpy_deg(dataset["vlat"])
            self.elon = to_numpy_deg(dataset["elon"])
            self.elat = to_numpy_deg(dataset["elat"])
            index_base = np.min(dataset["vertex_of_cell"])
            self.vertex_of_cell = dataset["vertex_of_cell"] - index_base
            self.edge_vertices = dataset["edge_vertices"] - index_base
            self.idx_offset = index_base
            self.transform = ccrs.Geodetic()


class GaussianGrid:
    """
    Generate Gaussian grid with an given resolution and extent
    (currently only on an closed interval in lon)
    """
    def __init__(self, string):
        m = re.match(r"([gG])([0-9]+),([0-9]+)(,(-?[0-9]+(\.[0-9]+)?),(-?[0-9]+(\.[0-9]+)?),(-?[0-9]+(\.[0-9]+)?),(-?[0-9]+(\.[0-9]+)?))?", string)
        if not m:
            raise Exception(f"Defintion of Gaussian grid {string} does not match regular expression.")
        self.idx_offset = 1 if m.groups()[0] == "g" else 2
        if m.groups()[3] is not None:
            extent = [float(m.groups()[4]), float(m.groups()[6]), float(m.groups()[8]), float(m.groups()[10])]
        else:
            extent = [-180, 180, -90, 90]
        res = [int(m.groups()[1]), int(m.groups()[2])]

        self.nv = 4
        self.lon = np.linspace(extent[0], extent[1], res[0]+1, endpoint=True)
        self.lat = np.linspace(extent[2], extent[3], res[1]+1, endpoint=True)[::-1]
        self.vlon, self.vlat = [x.flatten() for x in np.meshgrid(self.lon, self.lat)]
        self.clon, self.clat = [x.flatten() for x in
                                np.meshgrid(self.lon[:-1] + 0.5*np.abs(self.lon[1]-self.lon[0]),
                                            self.lat[1:] + 0.5*np.abs(self.lat[1]-self.lat[0]))]
        self.no_cells = len(self.clat)
        yidx, xidx = np.mgrid[0:res[1], 0:res[0]]

        self.vertex_of_cell = np.stack([(xidx     + yidx*(res[0]+1)).flatten(),
                                        ((xidx+1) + yidx*(res[0]+1)).flatten(),
                                        (xidx     + (yidx+1)*(res[0]+1)).flatten(),
                                        ((xidx+1) + (yidx+1)*(res[0]+1)).flatten()])

        yidx, xidx = np.mgrid[0:res[1]+1, 0:res[0]]
        hedges = np.stack([(xidx     + yidx*(res[0]+1)).flatten(),
                           ((xidx+1) + yidx*(res[0]+1)).flatten()])
        yidx, xidx = np.mgrid[0:res[1], 0:res[0]+1]
        vedges = np.stack([(xidx + yidx    *(res[0]+1)).flatten(),
                           (xidx + (yidx+1)*(res[0]+1)).flatten()])
        self.edge_vertices = np.hstack([hedges, vedges])
        self.elon = 0.5*np.sum(self.vlon[self.edge_vertices], axis=0)
        self.elat = 0.5*np.sum(self.vlat[self.edge_vertices], axis=0)
        self.transform = ccrs.PlateCarree()


class HealPixGrid:
    """
    HealPix Grid
    """
    def __init__(self, string):
        import healpy
        m = re.match(r"([hH]([0-9]+))", string)
        if not m:
            raise Exception(f"Defintion of HealPix grid {string} does not match regular expression.")
        self.idx_offset = 1 if m.groups()[0] == "h" else 2
        self.nside = int(m.groups()[1])
        self.nest = True
        ncells = healpy.pixelfunc.nside2npix(self.nside)
        centers_xyz = np.stack(
            healpy.pixelfunc.pix2vec(self.nside, range(ncells), nest=self.nest),
            axis=-1,
        )
        self.clon, self.clat = xyz2lonlat(centers_xyz)
        boundaries_xyz = (
            healpy.boundaries(self.nside, range(ncells), nest=self.nest)
            .transpose(0, 2, 1)
            .reshape(-1, 3)
        )
        verts_xyz, quads = np.unique(boundaries_xyz, return_inverse=True, axis=0)
        self.vlon, self.vlat = xyz2lonlat(verts_xyz)
        self.vertex_of_cell = quads.reshape(-1, 4).T
        edges = np.hstack([self.vertex_of_cell[(i, (i+1) % 4), :] for i in range(4)])
        edges = np.sort(edges, axis=0)
        self.edge_vertices = np.unique(edges, axis=1)
        print(self.edge_vertices.shape)
        self.transform = ccrs.Geodetic()


def get_grid(grid):
    if os.path.exists(grid):
        return ICONGrid(grid)
    elif grid[0] == "g" or grid[0] == "G":
        return GaussianGrid(grid)
    elif grid[0] == "h" or grid[0] == "H":
        return HealPixGrid(grid)
    else:
        raise Exception(f"cannot parse grid description: {grid}")
