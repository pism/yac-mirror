#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

r"""\example output_component.py
Generic diagnostic component of the dynamic_config example, which shows how
a coupling configuration can be defined through the interface at run time
instead of being read from a configuration file. The other components of that
example are \ref atmosphere.F90 and \ref ocean.c.

This component knows nothing about the coupled system it is plugged into.
It registers a grid, synchronises the definitions, and then asks YAC what
the other components have defined. Every field it finds that can serve as
the source of a couple is coupled to a field of its own, which it defines
on the spot.

That is the point of defining couples through the interface: a
visualisation or output component can be written once and reused, because
nothing in the discovery below names a component, a grid or a field.

The component name is taken from the command line, so the same script can
be launched several times as different components.

Since the fields are discovered rather than configured, their time steps are
whatever the source components chose and may differ from one another. The
fields are therefore received asynchronously, one coroutine per field; see
receive_field for why that matters.

What the component does with the received data is selected on the command
line: by default it only reports it, --plot saves a picture per field and
time step, and --write appends everything to a NetCDF file. Both of those
need an optional YAC dependency (matplotlib and netCDF4 respectively), which
is why they are imported only when the corresponding option is given.
"""

import argparse
import asyncio
import pathlib
import sys

import numpy as np

import yac

# A regional regular longitude-latitude grid at 0.5 degree resolution, with
# the field data located at its corners. The model components of this example
# run on coarser global grids, so what this component receives is a
# high-resolution extract of a global field. A real component would register
# whatever grid it needs; nothing here has to match the sources.
LON_MIN, LON_MAX, NUM_LON = -40.0, 40.0, 161
LAT_MIN, LAT_MAX, NUM_LAT = -20.0, 20.0, 81
LON_DEGREES = np.linspace(LON_MIN, LON_MAX, NUM_LON)
LAT_DEGREES = np.linspace(LAT_MIN, LAT_MAX, NUM_LAT)
LON = np.deg2rad(LON_DEGREES)
LAT = np.deg2rad(LAT_DEGREES)

# Components normally compute first and exchange at the end of the time step,
# so the data a put provides belongs to the beginning of the next one. A lag
# of one time step on both sides of a couple tells YAC about that. This is a
# convention of the coupled system rather than something that can be
# discovered, so the diagnostic components follow the model components in it.
COUPLING_LAG = 1


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "component_name",
        help="name this component registers itself under, e.g. 'viz'")
    parser.add_argument(
        "--plot", metavar="DIR",
        help="save a PNG per received field and time step into DIR "
             "(requires matplotlib)")
    parser.add_argument(
        "--write", metavar="FILE.nc",
        help="append every received field to a NetCDF file "
             "(requires netCDF4)")
    return parser.parse_args()


def qualified_name_to_identifier(field_name):
    """Discovered fields are named "<component>::<field>", which is valid as
    a YAC field name but not as a file name or a NetCDF variable name."""
    return field_name.replace("::", "_")


def datetime_to_identifier(datetime):
    """YAC reports the time of a field as an ISO 8601 string, which contains
    characters that are awkward in a file name."""
    return datetime.replace("-", "").replace(":", "")


class PlotSink:
    """Saves one picture per received field and time step, named after the
    time YAC reports for the data.

    Only the first entry of a field collection is plotted; this is a quick
    look at the data, not an archive of it.
    """

    def __init__(self, directory, comp_name, log):
        import matplotlib
        matplotlib.use("Agg")       # no display in a batch job
        import matplotlib.pyplot as plt

        self._plt = plt
        self._directory = pathlib.Path(directory)
        self._directory.mkdir(parents=True, exist_ok=True)
        self._prefix = comp_name
        log(f"plotting into {self._directory}/{self._prefix}_*.png")

    def write(self, field_name, datetime, data):
        figure, axes = self._plt.subplots()
        image = axes.pcolormesh(
            LON_DEGREES, LAT_DEGREES, data[0].reshape(NUM_LAT, NUM_LON),
            shading="auto")
        axes.set_xlabel("longitude [degree]")
        axes.set_ylabel("latitude [degree]")
        axes.set_title(f"{field_name}\n{datetime}")
        figure.colorbar(image, ax=axes)
        figure.savefig(
            self._directory /
            f"{self._prefix}_{qualified_name_to_identifier(field_name)}"
            f"_{datetime_to_identifier(datetime)}.png")
        self._plt.close(figure)

    def close(self):
        pass


class NetcdfSink:
    """Appends every received field to a NetCDF file, one record per time
    step and one variable per field."""

    def __init__(self, path, fields, log):
        from netCDF4 import Dataset

        self._path = pathlib.Path(path)
        self._dataset = Dataset(self._path, "w")
        self._dataset.createDimension("time", None)   # unlimited
        self._dataset.createDimension("lat", NUM_LAT)
        self._dataset.createDimension("lon", NUM_LON)

        # the time YAC reports for a field, and the coordinates of the grid
        self._time = self._dataset.createVariable("time", str, ("time",))
        longitude = self._dataset.createVariable("lon", "f8", ("lon",))
        longitude.units = "degrees_east"
        longitude[:] = LON_DEGREES
        latitude = self._dataset.createVariable("lat", "f8", ("lat",))
        latitude.units = "degrees_north"
        latitude[:] = LAT_DEGREES

        self._time_index = {}
        self._variables = {}
        for field_name, field in fields.items():
            # a field collection is stored as an extra dimension, so that
            # nothing of what was received is lost
            level_dim = f"level{field.collection_size}"
            if level_dim not in self._dataset.dimensions:
                self._dataset.createDimension(level_dim, field.collection_size)
            variable = self._dataset.createVariable(
                qualified_name_to_identifier(field_name), "f8",
                ("time", level_dim, "lat", "lon"))
            variable.yac_field_name = field_name
            self._variables[field_name] = variable

        log(f"writing {self._path}")

    def write(self, field_name, datetime, data):
        # every field of this example shares one time axis; a component whose
        # fields have different time steps would need one axis per time step
        index = self._time_index.setdefault(datetime, len(self._time_index))
        self._time[index] = datetime
        variable = self._variables[field_name]
        variable[index, :, :, :] = data.reshape(
            data.shape[0], NUM_LAT, NUM_LON)

    def close(self):
        self._dataset.close()


def discover_source_fields(yac_instance, own_comp_name):
    """Collect every field of every other component that can serve as the
    source of a new couple.

    This can only be done after the synchronisation of definitions, which
    is what makes the definitions of all other processes visible locally.
    The walk is generic: component names, grid names and field names all
    come from YAC. In particular it does not assume that a component's grid
    is named after the component.

    A field that is already the target of a couple cannot be a source as
    well, so those are skipped. Fields that are not coupled at all are
    still valid sources and are picked up.
    """
    return [
        (comp_name, grid_name, field_name)
        for comp_name in yac_instance.component_names
        if comp_name != own_comp_name
        for grid_name in yac_instance.get_comp_grid_names(comp_name)
        for field_name in yac_instance.get_field_names(comp_name, grid_name)
        if yac_instance.get_field_role(comp_name, grid_name, field_name)
        is not yac.ExchangeType.TARGET
    ]


async def receive_field(field_name, field, log, sinks):
    """Receive one field until YAC reports the last valid get for it.

    This component is never told how long the run is. YAC reports the last
    exchange of a field as GET_FOR_RESTART, which is the signal to stop.

    An action of NONE is not a reason to stop. It only means that no exchange
    is due for this field in this step.

    The get is a coroutine rather than a blocking call, and every field gets
    its own. Fields discovered on other components may well have different
    time steps, and receiving them in lockstep - one blocking get per field
    per iteration - can deadlock: a source blocks on its next put until the
    previous put of that field has been received, so it can end up waiting
    for a get that this component will only issue once an unrelated,
    coarser-stepped field has arrived, which the blocked source is itself
    responsible for producing. Awaiting the fields independently removes that
    coupling: each field advances as soon as its own data is there.
    """
    step = 0
    while True:
        step += 1
        # the get advances the clock of the field, so the time the data
        # belongs to has to be read before it
        datetime = field.datetime
        data, action = await field.get_coro()
        value = "none" if data is None else f"{data[0][0]:12.6f}"
        log(f"{datetime} got {field_name:<32} "
            f"action={action.name} data[0]={value}")
        if data is not None:
            for sink in sinks:
                sink.write(field_name, datetime, data)
        if action in (yac.Action.GET_FOR_RESTART, yac.Action.OUT_OF_BOUND):
            return step


async def receive_all(fields, log, sinks):
    """Receive all discovered fields concurrently until each one is done."""
    steps = await asyncio.gather(
        *(receive_field(field_name, field, log, sinks)
          for field_name, field in fields.items()))
    log("all fields received their last data, stopping after "
        f"{max(steps, default=0)} step(s)")


def main():
    args = parse_args()
    comp_name = args.component_name
    grid_name = f"{comp_name}_grid"

    # All components write to the same terminal, so every message is
    # prefixed with the name of the component that emits it.
    def log(message):
        print(f"{comp_name:<16} {message}", flush=True)

    # Initialisation of the definition phase.
    #   No configuration file is read. The simulated period is defined by
    #   the atmosphere on behalf of the whole coupled system; it only has to
    #   be defined once.
    yac_instance = yac.YAC()
    yac.def_calendar(yac.Calendar.PROLEPTIC_GREGORIAN)

    # Definition of the component, the grid and the point set.
    #   No field is defined yet: this component cannot know which fields it
    #   will receive until it has seen what the other components provide.
    comp = yac_instance.def_comp(comp_name)
    grid = yac.Reg2dGrid(grid_name, LON, LAT)
    points = grid.def_points(yac.Location.CORNER, LON, LAT)

    # No domain decomposition is applied: every process would define the
    # whole grid, so this component must run on a single process. A parallel
    # version would instead split the grid across comp.size processes and
    # define only its local part below.
    if comp.size != 1:
        sys.exit(f"{comp_name}: this component must run on a single process")

    # Synchronisation of definitions.
    #   Afterwards the local configuration also contains the grids, fields
    #   and couples defined by all other processes. Only the components
    #   that want to look at those definitions have to call this; the two
    #   model components of this example do not.
    yac_instance.sync_def()
    log("definitions synchronised")

    # Additional definitions.
    #   A local target field plus a matching couple is defined for every
    #   discovered source field. Both are defined after the synchronisation
    #   and become known to the other processes at the end of the
    #   definition phase.
    #
    #   This component looks at the data, and its grid is finer than the
    #   ones of the model components, so it interpolates by a distance
    #   weighted average of the surrounding source points. Nearest
    #   neighbour would show the source cells rather than the field. The
    #   nearest neighbour behind it catches the target points that no
    #   source cell contains.
    interp_stack = yac.InterpolationStack()
    interp_stack.add_average(yac.AverageReductionType.AVG_DIST)
    interp_stack.add_nnn(yac.NNNReductionType.AVG, 1, 0.0, 1.0)

    fields = {}
    for source in discover_source_fields(yac_instance, comp_name):
        src_comp_name, src_grid_name, src_field_name = source

        # The local field name is qualified with the name of the source
        # component, because unrelated components may well provide fields
        # of the same name.
        field_name = f"{src_comp_name}::{src_field_name}"

        # The time step and the collection size are taken from the source
        # field, so that the local field matches what the source provides.
        timestep = yac_instance.get_field_timestep(*source)
        collection_size = yac_instance.get_field_collection_size(*source)

        log(f'found {src_comp_name}::{src_field_name} '
            f'(timestep "{timestep}"), receiving it as "{field_name}"')

        fields[field_name] = yac.Field.create(
            field_name, comp, points, collection_size,
            timestep, yac.TimeUnit.ISO_FORMAT)

        yac_instance.def_couple(
            src_comp_name, src_grid_name, src_field_name,  # source
            comp_name, grid_name, field_name,              # target
            timestep, yac.TimeUnit.ISO_FORMAT,
            yac.Reduction.TIME_AVERAGE, interp_stack,
            COUPLING_LAG, COUPLING_LAG)

    # End of the definition phase.
    #   This synchronises the definitions once more, so that the couples
    #   defined just above become known to their sources, and then computes
    #   the interpolation weights.
    yac_instance.enddef()

    # What to do with the received data is a matter of configuration, not of
    # the coupling. The sinks are built once the fields are known, because
    # the NetCDF one needs a variable per field.
    sinks = []
    if args.plot:
        sinks.append(PlotSink(args.plot, comp_name, log))
    if args.write:
        sinks.append(NetcdfSink(args.write, fields, log))

    # Exchange phase.
    #   Every field is received by its own coroutine, so that fields with
    #   different time steps cannot block each other. See receive_field.
    try:
        asyncio.run(receive_all(fields, log, sinks))
    finally:
        for sink in sinks:
            sink.close()

    return 0


if __name__ == "__main__":
    sys.exit(main())
