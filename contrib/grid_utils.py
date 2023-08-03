from netCDF4 import Dataset
import numpy as np
import re
import cartopy.crs as ccrs
from pathlib import Path


def to_numpy_deg(var):
    if "rad" in var.units:
        return np.rad2deg(var)
    else:
        return var   # assuming rad else


def lonlat2xyz(lon, lat):
    lon = np.deg2rad(lon)
    lat = np.deg2rad(lat)
    clat = np.cos(lat)
    slat = np.sin(lat)
    return np.stack([clat * np.cos(lon), clat * np.sin(lon), slat], axis=-1)


def xyz2lonlat(xyz):
    xyz = np.array(xyz)
    lat = np.arcsin(xyz[..., 2])
    lon = np.arctan2(xyz[..., 1], xyz[..., 0])
    return np.rad2deg(lon), np.rad2deg(lat)


def spherical_mean(lon, lat):
    m = np.mean(lonlat2xyz(lon, lat), axis=1)
    norm_inv = 1./np.linalg.norm(m, axis=-1)
    return xyz2lonlat(norm_inv[:,None] * m)


class GridBase:
    """
    Base class for Grids
    """
    def __init__(self):
        self.transform = ccrs.Geodetic()

    def plot(self, ax, label=None, plot_kwargs={}):
        edge_vertices = self.edge_vertices
        x = self.vlon[edge_vertices]
        y = self.vlat[edge_vertices]

        # exclude edges outside the extent
        extent = ax.get_extent(crs=ccrs.PlateCarree())
        mask = ((x[0, :] >= extent[0]) * (x[0, :] <= extent[1]) *
                (y[0, :] >= extent[2]) * (y[0, :] <= extent[3])) + \
               ((x[1, :] >= extent[0]) * (x[1, :] <= extent[1]) *
                (y[1, :] >= extent[2]) * (y[1, :] <= extent[3]))

        ax.plot(x[:, mask], y[:, mask], transform=self.transform,
                **plot_kwargs)

        def add_label_in_extent(x, y, txt):
            mask = ((x >= extent[0]) * (x <= extent[1]) *
                    (y >= extent[2]) * (y <= extent[3]))
            for xx, yy, tt in zip(x[mask], y[mask], txt[mask]):
                ax.text(xx, yy, tt, ha="center", va="center", transform=ccrs.PlateCarree())

        if label == "cell":
            add_label_in_extent(self.clon, self.clat,
                                np.arange(len(self.clon))+self.idx_offset)
        elif label == "edge":
            add_label_in_extent(self.elon, self.elat,
                                np.arange(len(self.elon))+self.idx_offset)
        elif label == "vertex":
            add_label_in_extent(self.vlon, self.vlat,
                                np.arange(len(self.vlon))+self.idx_offset)


class ICONGrid(GridBase):
    """
    Read grid from netCDF file like it is stored in ICON with fields
    clon, clat, vlon, vlat, vertex_of_cell etc.
    """
    def __init__(self, string):
        super().__init__()
        filename = Path(string[5:]).expanduser()  # truncate "icon:"
        with Dataset(filename, "r") as dataset:
            self.no_cells = dataset.dimensions["cell"].size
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


class GaussianGrid(GridBase):
    """
    Generate Gaussian grid with an given resolution and extent
    (currently only on an closed interval in lon)
    """
    def __init__(self, string):
        super().__init__()
        m = re.match(r"([gG])([0-9]+),([0-9]+)(,(-?[0-9]+(\.[0-9]+)?),(-?[0-9]+(\.[0-9]+)?),(-?[0-9]+(\.[0-9]+)?),(-?[0-9]+(\.[0-9]+)?))?", string)
        if not m:
            raise Exception(f"Defintion of Gaussian grid {string} does not match regular expression.")
        self.idx_offset = 0 if m.groups()[0] == "g" else 1
        if m.groups()[3] is not None:
            extent = [float(m.groups()[4]), float(m.groups()[6]), float(m.groups()[8]), float(m.groups()[10])]
        else:
            extent = [-180, 180, -90, 90]
        res = [int(m.groups()[1]), int(m.groups()[2])]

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


class HealPixGrid(GridBase):
    """
    HealPix Grid
    """
    def __init__(self, string):
        super().__init__()
        import healpy
        m = re.match(r"([hH]([0-9]+))([rn])?", string)
        if not m:
            raise Exception(f"Defintion of HealPix grid {string} does not match regular expression.")
        self.idx_offset = 0 if m.groups()[0] == "h" else 1
        self.nside = int(m.groups()[1])
        self.nest = m.groups()[2] != "r"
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


class FesomDualGrid(GridBase):
    def __init__(self, string):
        super().__init__()
        path = Path(string[10:]).expanduser()
        nodes = np.fromfile(path / "nod2d.out", sep=" ")[1:].reshape(-1, 4)
        elem = np.fromfile(path / "elem2d.out", sep=" ", dtype=int)[1:].reshape(-1, 3) - 1
        edges = np.fromfile(path / "edges.out", sep=" ", dtype=int).reshape(-1, 2) - 1
        edge_tri = np.fromfile(path / "edge_tri.out", sep=" ", dtype=int).reshape(-1, 2) - 1
        self.ncells = nodes.shape[0]
        nedges = edge_tri.shape[0]
        nelem = elem.shape[0]
        self.clon = nodes[:, 1]
        self.clat = nodes[:, 2]
        # compute corners
        elem_centers_lon, elem_centers_lat = spherical_mean(nodes[elem, 1], nodes[elem, 2])
        edge_centers_lon, edge_centers_lat = spherical_mean(nodes[edges, 1], nodes[edges, 2])
        boundary_edges = (edge_tri[:, 1] < 0)
        nboundary = sum(boundary_edges)
        boundary_nodes, bnodes_inverse = np.unique(edges[boundary_edges, :], return_inverse=True)
        bnodes_inverse = bnodes_inverse.reshape(-1, 2)
        self.vlon = np.concatenate([edge_centers_lon, elem_centers_lon, self.clon[boundary_nodes]])
        self.vlat = np.concatenate([edge_centers_lat, elem_centers_lat, self.clat[boundary_nodes]])
        # compute (our edges)
        self.edge_vertices = np.hstack(
            [np.stack([range(nedges), nedges+edge_tri[:, 0]]),
             np.stack([range(nedges-nboundary), nedges+edge_tri[~boundary_edges, 1]]),
             np.stack([np.flatnonzero(boundary_edges), nedges + nelem + bnodes_inverse[:, 0]]),
             np.stack([np.flatnonzero(boundary_edges), nedges + nelem + bnodes_inverse[:, 1]])])


class FesomGrid(GridBase):
    def __init__(self, string):
        super().__init__()
        path = Path(string[6:]).expanduser()
        nodes = np.fromfile(path / "nod2d.out", sep=" ")[1:].reshape(-1, 4)
        self.edge_vertices = np.fromfile(path / "edges.out", sep=" ", dtype=int).reshape(-1, 2).T - 1
        self.vlon = (((180 + nodes[:, 1]) % 360) - 180)
        self.vlat = nodes[:, 2]


def get_grid(grid):
    if grid.lower().startswith("icon:"):
        return ICONGrid(grid)
    if grid.lower().startswith("g"):
        return GaussianGrid(grid)
    if grid.lower().startswith("h"):
        return HealPixGrid(grid)
    if grid.lower().startswith("fesom:"):
        return FesomGrid(grid)
    if grid.lower().startswith("fesomdual:"):
        return FesomDualGrid(grid)
    else:
        raise Exception(f"cannot parse grid description: {grid}")

