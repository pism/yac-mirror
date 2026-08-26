#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""Generic diagnostic component of the dynamic_config example.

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
"""

import argparse
import asyncio
import sys

import numpy as np

import yac

# A trivial square regular longitude-latitude grid with the field data
# located at its corners. A real component would register its own grid.
NUM_VERTICES = 3  # per direction
VERTICES = np.deg2rad(np.arange(NUM_VERTICES, dtype=np.double))


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "component_name",
        help="name this component registers itself under, e.g. 'viz'")
    return parser.parse_args()


def discover_source_fields(instance, own_comp_name):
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
        for comp_name in instance.component_names
        if comp_name != own_comp_name
        for grid_name in instance.get_comp_grid_names(comp_name)
        for field_name in instance.get_field_names(comp_name, grid_name)
        if instance.get_field_role(comp_name, grid_name, field_name)
        is not yac.ExchangeType.TARGET
    ]


async def receive_field(field_name, field, log):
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
        data, action = await field.get_coro()
        value = "none" if data is None else f"{data[0][0]:g}"
        log(f"step {step} got {field_name:<32} "
            f"action={action.name} data[0]={value}")
        if action in (yac.Action.GET_FOR_RESTART, yac.Action.OUT_OF_BOUND):
            return step


async def receive_all(fields, log):
    """Receive all discovered fields concurrently until each one is done."""
    steps = await asyncio.gather(
        *(receive_field(field_name, field, log)
          for field_name, field in fields.items()))
    log("all fields received their last data, stopping after "
        f"{max(steps, default=0)} step(s)")


def main():
    comp_name = parse_args().component_name
    grid_name = f"{comp_name}_grid"

    # All components write to the same terminal, so every message is
    # prefixed with the name of the component that emits it.
    def log(message):
        print(f"{comp_name:<16} {message}", flush=True)

    # Initialisation of the definition phase.
    #   No configuration file is read. The simulated period is defined by
    #   the atmosphere on behalf of the whole instance; it is sufficient
    #   that a single process defines it.
    instance = yac.YAC()
    yac.def_calendar(yac.Calendar.PROLEPTIC_GREGORIAN)

    # Definition of the component, the grid and the point set.
    #   No field is defined yet: this component cannot know which fields it
    #   will receive until it has seen what the other components provide.
    comp = instance.def_comp(comp_name)
    grid = yac.Reg2dGrid(grid_name, VERTICES, VERTICES)
    points = grid.def_points(yac.Location.CORNER, VERTICES, VERTICES)

    log(f"component runs on {comp.size} process(es)")

    # Synchronisation of definitions.
    #   Afterwards the local configuration also contains the grids, fields
    #   and couples defined by all other processes. Only the components
    #   that want to look at those definitions have to call this; the two
    #   model components of this example do not.
    instance.sync_def()
    log("definitions synchronised")

    # Additional definitions.
    #   A local target field plus a matching couple is defined for every
    #   discovered source field. Both are defined after the synchronisation
    #   and become known to the other processes at the end of the
    #   definition phase.
    #
    #   Nearest neighbour is sufficient as interpolation here, because all
    #   components in this example use identical grids.
    interp_stack = yac.InterpolationStack()
    interp_stack.add_nnn(yac.NNNReductionType.AVG, 1, 0.0, 1.0)

    fields = {}
    for source in discover_source_fields(instance, comp_name):
        src_comp_name, src_grid_name, src_field_name = source

        # The local field name is qualified with the name of the source
        # component, because unrelated components may well provide fields
        # of the same name.
        field_name = f"{src_comp_name}::{src_field_name}"

        # The time step and the collection size are taken from the source
        # field, so that the local field matches what the source provides.
        timestep = instance.get_field_timestep(*source)
        collection_size = instance.get_field_collection_size(*source)

        log(f'found {src_comp_name}::{src_field_name} '
            f'(timestep "{timestep}"), receiving it as "{field_name}"')

        fields[field_name] = yac.Field.create(
            field_name, comp, points, collection_size,
            timestep, yac.TimeUnit.ISO_FORMAT)

        instance.def_couple(
            src_comp_name, src_grid_name, src_field_name,  # source
            comp_name, grid_name, field_name,              # target
            timestep, yac.TimeUnit.ISO_FORMAT,
            yac.Reduction.TIME_AVERAGE, interp_stack)

    # End of the definition phase.
    #   This synchronises the definitions once more, so that the couples
    #   defined just above become known to their sources, and then computes
    #   the interpolation weights.
    instance.enddef()

    # Exchange phase.
    #   Every field is received by its own coroutine, so that fields with
    #   different time steps cannot block each other. See receive_field.
    asyncio.run(receive_all(fields, log))

    return 0


if __name__ == "__main__":
    sys.exit(main())
