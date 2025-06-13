#!/usr/bin/env python3
# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

import numpy as np
import uxarray as ux
import yac
import argparse
import logging
from itertools import count


def parse_duration(s):
    import isodate
    print(s)
    dt = isodate.parse_duration(s)
    return np.timedelta64(int(dt.total_seconds()*10e6), "us")


parser = argparse.ArgumentParser("yac_replay",
                                 description="""Replay simulation from a dataset.
The given files are loaded with `uxarray.open_dataset`.
It is currently not supported to run this component in parallel.""")
parser.add_argument("gridfile", type=str, nargs='+',
                    default="path to the gridfile")
parser.add_argument("datafile", type=str, nargs='+',
                    default="path to the dataset")
parser.add_argument("--compname", type=str, default="replay",
                    help="Name for the yac component (default: replay)")
parser.add_argument("--gridname", type=str, default="replay_grid",
                    help="Name for the yac grid (default: replay_grid)")
parser.add_argument("--log-level", default=logging.WARNING, type=lambda x: getattr(logging, x.upper()),
                    help="Configure the logging level.")
parser.add_argument("--coupling-config", type=str, default=None,
                    help="If given the yac config is read with yac.read_config_yaml")
parser.add_argument("--record", action='store_true',
                    help="Calls get instead of put for the fields and write the data"
                    " into the dataset instead of reading it")

args = parser.parse_args()

log_handler = logging.StreamHandler()
log_handler.setFormatter(logging.Formatter("%(asctime)-10s %(name)-10s %(levelname)-8s %(message)s"))
logging.basicConfig(level=args.loglevel, handlers=[log_handler])

logging.info("Instantiate yac")
y = yac.YAC()

if args.coupling_config:
    y.read_config_yaml(args.coupling_config)

logging.info(f"open dataset: {args.gridfile=}, {args.datafile=}")
ds = ux.open_dataset(args.gridfile, args.datafile)

dt = np.diff(ds.coords["time"])
assert np.all(dt[0] == dt), "Time coordinates are not equidistant"
dt = dt[0]

t0 = np.searchsorted(ds.coords["time"], y.start_datetime)

logging.info(f"define component: {args.compname}")
comp = y.def_comp(args.compname)

ncells = ds.uxgrid.n_faces
fields = []

cell_to_edge = np.asarray(ds.uxgrid.face_edge_connectivity).reshape((-1,), order="C")
cell_to_edge = cell_to_edge[cell_to_edge != ux.INT_FILL_VALUE]
edge_to_vertex = np.asarray(ds.uxgrid.edge_node_connectivity).reshape((-1,), order="C")
edge_to_vertex = edge_to_vertex[edge_to_vertex != ux.INT_FILL_VALUE]

grid = yac.UnstructuredGridEdge(args.gridname,
                                ds.uxgrid.n_nodes_per_face,
                                ds.uxgrid.node_lon, ds.uxgrid.node_lat,
                                cell_to_edge, edge_to_vertex)

cell_point_id = grid.def_points(yac.Location.CELL,
                                ds.uxgrid.face_lon, ds.uxgrid.face_lat)
edge_point_id = grid.def_points(yac.Location.EDGE,
                                ds.uxgrid.edge_lon, ds.uxgrid.edge_lat)
vertex_point_id = grid.def_points(yac.Location.CORNER,
                                  ds.uxgrid.node_lon, ds.uxgrid.node_lat)

for varname, var in ds.variables.items():
    logging.info(f"checking variable {varname}")
    if "time" not in var.dims:
        logging.info(f"{varname} was skipped: lacking time coordinate")
        continue
    spatial_axis = {"n_face", "n_edge", "n_node"} & var.dims
    if len(spatial_axis) == 1:
        logging.info(
            f"{varname} was skipped: exactly one of n_face, n_edge or n_node must be a coordinate.")
        continue
    vaxis = set(var.dims) - {"time", "n_face", "n_edge", "n_node"}
    if len(vaxis) > 1:
        logging.info(f"{varname} was skipped: too many coordinates")
        continue
    if len(vaxis) > 0:
        zcoord, = vaxis
        collection_size = ds[vaxis].shape[0]
    else:
        collection_size = 1

    point_id = {"n_face": cell_point_id,
                "n_edge": edge_point_id,
                "n_node": vertex_point_id}[*spatial_axis]
    fields.append((
        yac.Field.create(varname,
                         comp,
                         point_id,
                         collection_size,
                         str(int(dt / np.timedelta64(1, 'ms'))), yac.TimeUnit.MILLISECOND),
        var.transpose(["time", *vaxis, *spatial_axis])
    ))

logging.info("calling enddef")
y.enddef()

fields = [field for field in fields if field.role is
          (yac.ExchangeType.TARGET if args.record else yac.ExchangeType.SOURCE)
          ]
logging.info(f"{len(fields)} fields are coupled")

for t in count(t0):
    logging.info(f"Time: {ds['time'][t]}")
    for field in fields:
        logging.info(f"processing {field.name}")
        if args.record:
            data, info = field.get()
            ds[field.name].isel(time=t).data[...] = data
        else:
            info = field.put(ds[field.name].isel(time=t).data)

logging.info("done")
