#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

r"""\example coupling_layer/output/diagnostic_output.py
The diagnostic component of the coupling_layer example.
It discovers what the atmosphere and the radiation offer, receives it on a
small regional grid and writes it to a NetCDF file. The other components are
\ref coupling_layer/atmosphere/model/model.F90 "atmosphere/model/model.F90",
\ref coupling_layer/ocean/model/model.F90 "ocean/model/model.F90",
\ref coupling_layer/river/model/model.c "river/model/model.c" and
\ref coupling_layer/radiation/model/model.py "radiation/model/model.py".

This component is the counterpart of
`atmosphere/coupling/coupling_output_mod.F90` and
`radiation/coupling/coupling_output.py`, each of which offers the variables of
its model through a component of its own -- `atmosphere_output` and
`radiation_output` -- and names no consumer. Neither side knows the other:

 - a model offers its variables, each under the name and with the units and
   standard name the model recorded;
 - this component asks each output component it was told about what it
   holds. It defines a matching field of its own for each variable it was
   asked to write. It labels its output with the metadata it was given.

The models behave identically whether or not this component is part of the
run. This component runs whether or not the models offer anything: it asks
and writes what it finds. If no output component it was told about is in
this run, it writes nothing.

__This component reads only from the output components it is told about.__
The models also have source fields of their own, and this component ignores
them. Each model offers its variables through a component dedicated to
output instead of through its own component. Because of this, everything an
output component holds is there to be written out. Choosing what to write is
therefore a question about variables. It is never a question about which
fields of a component are output and which are coupling. Two output
components may offer a variable of the same name -- here both offer the
surface net radiation -- so each one gets a group of its own in the file.

__This component also sets the lag of its couples.__ No query can report the
lag of a couple that this component has not yet defined. Such a query would
have to report an agreement that does not exist yet, because this component
is the one about to make it. An output component determines the lag by its
design: it exchanges at the end of the model's time step, so its source lag
is one step. `COUPLING_LAG` below therefore follows from what an output
component is for. It is not a guess about the run.

Two further design-guide points are worth reading with the code in front of
you.

__This component calls `def_couple`.__ The section _What belongs in the
configuration file_ of the guide allows `def_couple` in one case only:
couples that a component discovers at run time. That is why the four model
components of this example define none and take every couple from the
coupling configuration file.

__The fields are received concurrently, one coroutine per field.__ Receiving
them in a fixed order would work only as long as they share a time step, and
here they do not: the atmosphere offers its variables every half hour, the
radiation every hour. The definition phase below takes each field's time step
from the field rather than assuming one, and a receive loop should not assume
what the definitions do not. A
source blocks on its next put until the previous put has been received.
A lockstep loop can therefore leave a source waiting for a get that this
component issues only after an unrelated field with a coarser time step has
arrived. The blocked source may itself be responsible for producing that
field. Awaiting the fields independently removes that coupling: each advances
as soon as its own data is there.
`examples/dynamic_config/output_component.py` receives its discovered fields
the same way.
"""

import argparse
import asyncio
import sys

import numpy as np

import yac

# A regional regular longitude-latitude grid at 1 degree resolution, with the
# field data located at its corners. The model components run on global
# icosahedral grids, so this component receives a regular extract of an
# unstructured global field. This also keeps the output small enough to read
# with ncdump. Nothing here has to match a source: YAC interpolates, and the
# source's grid type and resolution are not visible to this component.
LON_MIN, LON_MAX, NUM_LON = 0.0, 60.0, 61
LAT_MIN, LAT_MAX, NUM_LAT = 0.0, 40.0, 41
LON_DEGREES = np.linspace(LON_MIN, LON_MAX, NUM_LON)
LAT_DEGREES = np.linspace(LAT_MIN, LAT_MAX, NUM_LAT)
LON = np.deg2rad(LON_DEGREES)
LAT = np.deg2rad(LAT_DEGREES)

# An output component exchanges at the end of the model's time step, so the
# data a put provides belongs to the beginning of the next one, and the lag of
# a couple taking it as its source is one time step. This lag follows from
# what an output component is, so it is not a guess about any one output
# component. The model components agree on the same lag in the configuration
# file, which this one never reads.
COUPLING_LAG = 1

# The output components this one talks to unless told otherwise. Their fields
# are the variables of a model, offered to be written out; see
# atmosphere/coupling/coupling_output_mod.F90.
DEFAULT_SOURCES = "atmosphere_output"

COMP_NAME = "output"
GRID_NAME = "output_grid"


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[1])
    parser.add_argument(
        "-o", "--output", default="coupling_layer_output.nc",
        help="NetCDF file to write")
    parser.add_argument(
        "-s", "--sources", default=DEFAULT_SOURCES,
        help="comma-separated output components to write the variables of; "
             f"default: {DEFAULT_SOURCES}")
    parser.add_argument(
        "-f", "--fields", default=None,
        help="comma-separated variables to write, each either a name, for "
             "every source offering it, or source/name; default: everything "
             "the sources offer")
    return parser.parse_args()


def log(message):
    print(f"{COMP_NAME:<12} {message}", flush=True)


def metadata_value(metadata, key):
    """One entry of the `key: value` metadata a source attached to a field.

    The query routines report names, roles, time steps and collection sizes.
    They do not report units or standard names; metadata carries those.
    Metadata is what allows a consumer written without knowledge of a source
    to label what it receives correctly.
    """
    for line in (metadata or "").splitlines():
        name, separator, value = line.partition(":")
        if separator and name.strip() == key:
            return value.strip()
    return ""


def available_sources(yac_instance, sources):
    """The output components of `sources` that are in this run.

    The component asks right after it has been defined, which is the earliest
    possible point. Defining a component distributes the list of component
    names by itself. The names of the whole coupled system are therefore known
    before the definitions are synchronised. Grids, fields and metadata are
    not -- those need the synchronisation.

    A component this one is written to serve may simply not be there: a model
    offers its variables for output only when it is configured to. That is not
    an error; it is a run with less output in it.
    """
    present = set(yac_instance.component_names)
    return [source for source in sources if source in present]


def discover_offered_fields(yac_instance, sources):
    """Every variable the output components `sources` offer.

    Only possible after the synchronisation of definitions, which is what
    makes the definitions of every other process visible locally. The walk
    names no field and no grid: both come from YAC. Every field of an output
    component is a variable offered to be written out, so there is nothing to
    filter and no role to inspect.
    """
    return [
        (source, grid_name, field_name)
        for source in sources
        for grid_name in yac_instance.get_comp_grid_names(source)
        for field_name in yac_instance.get_field_names(source, grid_name)
    ]


def is_requested(source, field_name, wanted):
    """Whether `-f` asks for this variable; everything if it was not given."""
    return (wanted is None or field_name in wanted or
            f"{source}/{field_name}" in wanted)


class NetcdfWriter:
    """Where the received data ends up.

    Receiving the data is part of the coupling. Handling the data afterwards
    is this component's own business, so this class keeps it in one place and
    does not use YAC.

    The writer addresses every variable by its source component and its name.
    It writes each variable to a group named after the source, because two
    sources may offer a variable of the same name. Each source has a time
    step of its own, so each group has its own time axis.
    """

    def __init__(self, path, attributes, collection_sizes):
        from netCDF4 import Dataset

        self._path = path
        self._dataset = Dataset(path, "w", format="NETCDF4")
        self._dataset.createDimension("lat", NUM_LAT)
        self._dataset.createDimension("lon", NUM_LON)

        # A vertical dimension for every distinct number of levels among the
        # variables that have more than one. Which those are was discovered,
        # not configured: the collection size came from the coupling library.
        # If a model adds a level to a variable, this code needs no change.
        self._collection_sizes = collection_sizes
        sizes = {n for n in collection_sizes.values() if n > 1}
        self._level_dim = {
            n: ("level" if len(sizes) == 1 else f"level_{n}") for n in sizes}
        for size, dimension in self._level_dim.items():
            self._dataset.createDimension(dimension, size)

        longitude = self._dataset.createVariable("lon", "f8", ("lon",))
        longitude.units = "degrees_east"
        longitude[:] = LON_DEGREES
        latitude = self._dataset.createVariable("lat", "f8", ("lat",))
        latitude.units = "degrees_north"
        latitude[:] = LAT_DEGREES

        self._time = {}
        self._time_index = {}
        self._variables = {}
        for key, size in collection_sizes.items():
            source, name = key
            group = self._dataset.groups.get(source)
            if group is None:
                group = self._dataset.createGroup(source)
                group.createDimension("time", None)
                self._time[source] = group.createVariable(
                    "time", str, ("time",))
                self._time_index[source] = {}
            dimensions = ("time", "lat", "lon") if size == 1 else \
                ("time", self._level_dim[size], "lat", "lon")
            variable = group.createVariable(name, "f8", dimensions)
            # written from what the source declared, never from a table in
            # this file
            for attribute, value in attributes[key].items():
                if value:
                    setattr(variable, attribute, value)
            self._variables[key] = variable

        log(f"writing {path}")

    def write(self, key, datetime, data):
        """Write one time step of one variable.

        What a get returns is shaped (levels, points), one row per level of
        the collection, so a surface field is the single-level case of the
        same thing rather than a different kind of data.
        """
        source, _ = key
        time_index = self._time_index[source]
        index = time_index.setdefault(datetime, len(time_index))
        self._time[source][index] = datetime
        levels = np.asarray(data)
        if self._collection_sizes[key] == 1:
            self._variables[key][index, :, :] = \
                levels[0].reshape(NUM_LAT, NUM_LON)
        else:
            self._variables[key][index, :, :, :] = \
                levels.reshape(len(levels), NUM_LAT, NUM_LON)

    def close(self):
        self._dataset.close()


async def receive_variable(key, field, writer):
    """Receive one variable until the coupled system reports its last data.

    This component has no clock of its own and is never told how long the run
    is. YAC reports the last exchange of a field as GET_FOR_RESTART, which is
    the signal to stop. OUT_OF_BOUND is the safety net for a configuration in
    which the end date is not a coupling time of these couples. An action of
    NONE ends nothing -- it only means that no exchange is due for this field
    right now.
    """
    source, name = key
    while True:
        # the get advances the field's clock, so the time the data belongs to
        # has to be read before it
        datetime = field.datetime
        data, action = await field.get_coro()
        if data is not None:
            writer.write(key, datetime, data)
            log(f"{datetime} got {source}/{name} "
                f"mean {np.mean(data):12.5g} ({action.name})")
        if action in (yac.Action.GET_FOR_RESTART, yac.Action.OUT_OF_BOUND):
            return


async def receive_all(fields, writer):
    """Receive every requested variable, each on its own clock."""
    await asyncio.gather(
        *(receive_variable(key, field, writer)
          for key, field in fields.items()))


def main():
    args = parse_args()

    # Initialisation.
    #   Brings the coupling library up, and MPI with it if nobody else has.
    #
    #   No coupling configuration file is read, and this component takes none.
    #   It is in no couple it does not define itself. The model components
    #   state the calendar and the simulated period once, and both reach this
    #   component through the synchronisation below. A component that read the
    #   file would be reading an experiment it takes no part in.
    #
    #   The `with` block cleans the instance up at its end. An exception,
    #   including `sys.exit` with a message, aborts the whole run instead, so
    #   an error below only has to raise.
    with yac.YAC() as yac_instance:

        # Definition of the component, the grid and the point set.
        #   No field yet: this component cannot know which fields it will
        #   receive until it has seen what the others provide.
        comp = yac_instance.def_comp(COMP_NAME)
        grid = yac.Reg2dGrid(GRID_NAME, LON, LAT)
        points = grid.def_points(yac.Location.CORNER, LON, LAT)

        # The grid is not decomposed, so every process would define all of it.
        if comp.size != 1:
            sys.exit(f"{COMP_NAME}: this component must run "
                     "on a single process")

        # Is there anything to write out?
        #   Answerable already, because defining a component distributes the
        #   component names. If the answer is no there is nothing to define.
        #   The definition phase still has to be ended, because it is
        #   collective over every process of the run. This includes the
        #   processes with nothing to say.
        requested_sources = args.sources.split(",")
        sources = available_sources(yac_instance, requested_sources)
        for source in requested_sources:
            if source not in sources:
                log(f"no {source} in this run, nothing of it to write")
        if not sources:
            log(f"none of {args.sources} in this run, nothing to write")
            yac_instance.enddef()
            return

        # Synchronisation of definitions.
        #   Afterwards the local configuration also holds the grids, fields and
        #   metadata defined by every other process. The model components of
        #   this example do not call it: only a component that wants to look at
        #   those definitions has to.
        yac_instance.sync_def()
        log("definitions synchronised")

        # A target field plus a matching couple for every requested variable.
        #   A component that discovers what it writes cannot pick a method per
        #   field the way a coupling configuration file does: it is handed
        #   names it has never seen and interpolates all of them the same way.
        #   So the stack is a general-purpose one, and every level of it is
        #   there to keep a target point from falling through.
        #
        #   For a point of this grid inside a source cell, the average
        #   triangulates that cell. It weights the source points at the corners
        #   of that cell by the barycentric coordinates of the target point
        #   within the triangle. Nearest corner cells comes after the average.
        #   It takes the points that the average has to refuse:
        #    - a point whose source cell has a masked corner;
        #    - a point that no source cell contains.
        #   Nearest corner cells interpolates these points from the source
        #   cells around the nearest corner, weighted by inverse distance. The
        #   fixed value comes after both. YAC writes it to every point that
        #   neither of them reaches. The fixed value stands out in the file,
        #   unlike whatever the buffer held.
        interp_stack = yac.InterpolationStack()
        interp_stack.add_average(yac.AverageReductionType.AVG_BARY)
        interp_stack.add_ncc(yac.NCCReductionType.DIST)
        interp_stack.add_fixed(-999.0)

        # What to write is this component's own configuration, the way an
        # output namelist selects variables: a model offers everything it has
        # and does not care which of it anybody wants. The variables nobody
        # asks for end up in no couple, and the model then never puts them.
        offered = discover_offered_fields(yac_instance, sources)
        wanted = set(args.fields.split(",")) if args.fields else None
        for source in sources:
            num_offered = sum(1 for s, _, _ in offered if s == source)
            num_requested = sum(1 for s, _, f in offered
                                if s == source and is_requested(s, f, wanted))
            log(f"{source} offers {num_offered} variables, "
                f"requesting {num_requested}")

        if wanted is not None:
            found = {f for _, _, f in offered} | \
                {f"{s}/{f}" for s, _, f in offered}
            missing = wanted - found
            if missing:
                sys.exit(f"{COMP_NAME}: no source offers "
                         f"{', '.join(sorted(missing))}")

        fields = {}
        attributes = {}
        collection_sizes = {}
        for source in offered:
            src_comp_name, src_grid_name, src_field_name = source

            if not is_requested(src_comp_name, src_field_name, wanted):
                continue

            # Two sources may offer the same name, so the name of the field of
            # this component and of the variable in the file includes the
            # source.
            key = (src_comp_name, src_field_name)
            name = f"{src_comp_name}/{src_field_name}"

            timestep = yac_instance.get_field_timestep(*source)
            collection_size = yac_instance.get_field_collection_size(*source)
            metadata = yac_instance.get_field_metadata(*source)

            attributes[key] = {
                "units": metadata_value(metadata, "units"),
                "standard_name": metadata_value(metadata, "standard_name"),
                "yac_source":
                    f"{src_comp_name}/{src_grid_name}/{src_field_name}",
            }

            collection_sizes[key] = collection_size

            log(f"writing {name} "
                f"in {attributes[key]['units'] or 'unknown units'}, "
                f"timestep {timestep}, "
                f"{collection_size} "
                f"level{'' if collection_size == 1 else 's'}")

            fields[key] = yac.Field.create(
                name, comp, points, collection_size, timestep,
                yac.TimeUnit.ISO_FORMAT)

            yac_instance.def_couple(
                src_comp_name, src_grid_name, src_field_name,  # source
                COMP_NAME, GRID_NAME, name,                    # target
                timestep, yac.TimeUnit.ISO_FORMAT,
                yac.Reduction.TIME_AVERAGE, interp_stack,
                COUPLING_LAG, COUPLING_LAG)

        # End of the definition phase.
        yac_instance.enddef()

        writer = NetcdfWriter(args.output, attributes, collection_sizes)

        # Exchange phase.
        #   One coroutine per variable, so that no field waits on another; see
        #   receive_variable for what each of them does and the module
        #   docstring for why they are not received in a fixed order.
        try:
            asyncio.run(receive_all(fields, writer))
        finally:
            writer.close()

        log("all fields received their last data")

    return 0


if __name__ == "__main__":
    sys.exit(main())
