<!--
Copyright (c) 2024 The YAC Authors

SPDX-License-Identifier: CC-BY-4.0
-->

# Dynamic Coupling Configuration

This example demonstrates how to define a coupling configuration through the
YAC interface at run time instead of reading it from a configuration file.
Everything that can be put into a coupling configuration file can also be
defined by a call to `yac_cdef_couple`.

The example illustrates the three properties of that interface that make it
useful:

1. `yac_cdef_couple` defines a couple at run time. No configuration file is
   involved; the YAC instance starts out with an empty configuration.
2. It is sufficient that a **single process** defines a couple, and that
   process may belong to either side of it. The definition is distributed to
   all other processes by the next synchronisation.
3. A couple may still be defined **after** the synchronisation of
   definitions. Since a process can query what all other processes have
   defined at that point, it can derive its couples from the definitions it
   finds instead of hard-coding them.

## Components

Four components are run as an MPMD job, one process each. They are
deliberately written in three different languages, to show that the interface
is the same everywhere and that a couple does not care which language its
source and target components are written in.

| component    | source                | language | role                                                                                |
| ------------ | --------------------- | -------- | ----------------------------------------------------------------------------------- |
| `atmosphere` | `atmosphere.F90`      | Fortran  | model, source of `temperature`/`precipitation`, target of `sea_surface_temperature` |
| `ocean`      | `ocean.c`             | C        | model, target of `temperature`/`precipitation`, source of `sea_surface_temperature` |
| `viz`        | `output_component.py` | Python   | diagnostic, discovers and receives                                                  |
| `output`     | `output_component.py` | Python   | diagnostic, discovers and receives                                                  |

`viz` and `output` are the *same* program, launched twice under different
names. A diagnostic component that has to be told what to receive is not
generic; this one is, so one implementation covers both.

The resulting couples are:

    atmosphere ---- temperature, precipitation ----> ocean
    ocean      ------ sea_surface_temperature -----> atmosphere

    atmosphere ---- temperature, precipitation ----> viz, output
    ocean      ------ sea_surface_temperature -----> viz, output

## Grids and fields

The two model components run on global regular longitude-latitude grids,
cyclic in longitude and deliberately of different resolution, so that the
couples between them actually have something to interpolate:

| component       | grid                    | resolution            |
| --------------- | ----------------------- | --------------------- |
| `atmosphere`    | global                  | 5°, 72 x 37 points    |
| `ocean`         | global                  | 4°, 90 x 46 points    |
| `viz`, `output` | −40°...40° x −20°...20° | 0.5°, 161 x 81 points |

The diagnostic components (`out` and `viz`) use a *regional* grid that is much finer than
either model grid. What they receive is therefore a high-resolution extract
of a global field, which is what their plots show. Nothing about their grid
has to match a source; YAC interpolates.

The fields carry a zonal profile that is warm at the equator and cold at the
poles, plus a wave in longitude that travels eastwards over the run. They are
not meant to be physical, but they make the plots worth looking at, and they
show that the coupling really transports a pattern rather than a constant.

Because the target grid is finer than the source grids, the diagnostic
components interpolate with a distance-weighted average of the surrounding
source points rather than nearest neighbour, which would show the source
cells instead of the field.

## What each component demonstrates

**Both model components** declare the couples of which they are the
*target*: each one knows which inputs it requires and where they come from,
so it names them itself. The atmosphere defines the one couple that brings
it `sea_surface_temperature`; the ocean defines the two that bring it
`temperature` and `precipitation`. Neither ever mentions the fields it
*sends* — the providing component does not have to know about the couple at
all.

A single process of each component does this. And note that the couples name
a component, a grid and fields that live in a different executable, written
in a different language: a couple is a property of the coupled system, not of
the process that happens to define it.

**`atmosphere` (Fortran)** additionally defines the simulated period for the
whole instance, which likewise only has to be done once.

**`ocean` (C)** is otherwise passive: grid, fields, `yac_cenddef`, put and
get. Like the atmosphere it never calls `yac_csync_def`. The synchronisation
is collective for the whole instance, but a process is not required to reach
it via `yac_csync_def` - `yac_cenddef` performs it for any process that did
not. A process that does call `yac_csync_def` therefore returns once every
other process has reached either `yac_csync_def` or `yac_cenddef`.

**`viz` / `output` (Python)** know nothing in advance, including how long
the run is. Before the
synchronisation they register only a grid. Afterwards they walk the
synchronised configuration (`component_names`, `get_comp_grid_names`,
`get_field_names`, `get_field_role`, `get_field_timestep`,
`get_field_collection_size`), pick every field that can serve as the source
of a new couple, and then define one target field plus one couple per
discovered field. Their local field names are qualified with the name of the
source component (`atmosphere::temperature`), because unrelated components
may well provide fields of the same name. No component, grid or field name is
hard-coded anywhere in that script — note in particular that the grids are
*not* named after their components, and the discovery does not assume they
are.

## Time stepping

Every couple exchanges once per second and the run consists of five time
steps. The last one falls exactly on the end date, which is how YAC signals
the end of a run: the put and get of that step report `PUT_FOR_RESTART` and
`GET_FOR_RESTART` instead of `COUPLING`.

The two model components know their own schedule, so they simply run a loop
over their five time steps. The diagnostic components do not know it and are
never told: each of their fields is received until it reports
`GET_FOR_RESTART`. An action of `NONE` does *not* end the loop — it only
means no exchange is due for that field in this step.

### Computation first, coupling at the end of the time step

Both model components do what a real one does: they compute the time step
first and exchange at the end of it. The computation is a stand-in with no
physical ambition — the air relaxes towards the sea surface temperature and
is pushed by a travelling wave, evaporation grows with the sea surface
temperature, and the sea surface relaxes towards the air temperature and is
cooled by the precipitation — but it makes the received fields actually feed
back into what is sent, so the coupling is visible in the output.

Because the exchange happens at the *end* of a step, the data a `put` provides
belongs to the beginning of the next one. Every couple therefore uses a lag
of one time step on both sides (`src_lag` and `tgt_lag`), which advances the
coupling clock of source and target accordingly. That is also why the
simulated period is one second longer than the loop: the clock starts one
step in, so five exchanges span six seconds of model time.

The diagnostic components use the same lag. When it is due to exchange is a
convention of the coupled system, not something that can be discovered, so
they follow the model components in it.

### The first time step

During the first time step nothing has been received yet — the first
exchange only happens at its end. The fields a component receives are
therefore initialised before the time loop, and both components carry a
comment saying so. A real component would read them from its restart file
instead, or add an exchange before the loop.

### Why the diagnostic components receive asynchronously

All fields happen to share a one-second time step here, but a component that
*discovers* its fields cannot count on that: it adopts whatever time step
each source chose, and those may differ. Receiving such fields in lockstep —
one blocking `get` per field per iteration — can deadlock.

A `put` returns without waiting for the receiver, but it does wait for the
*previous* `put` of the same field to complete, and for a message above the
MPI eager threshold that completion requires the receiver to have posted its
matching receive. So a source can end up blocked on a fast field, waiting for
a receive that the diagnostic component will only post once a slower field
has arrived — a field that same blocked source is responsible for producing.
Both sides wait forever.

`output_component.py` therefore gives each field its own coroutine and awaits
them together (`yac.Field.get_coro`, `asyncio.gather`), so every field
advances as soon as its own data is there. This is what the coroutine support
in the Python bindings is for.

## What the diagnostic components do with the data

Receiving the data is the coupling; what happens to it afterwards is
configuration. `output_component.py` takes two optional arguments:

| option            | effect                                        | requires     |
| ----------------- | --------------------------------------------- | ------------ |
| *(none)*          | report the received values only via stdout    | -            |
| `--plot DIR`      | save a PNG per field and time step into `DIR` | `matplotlib` |
| `--write FILE.nc` | append every field to a NetCDF file           | `netCDF4`    |

The runscript uses one of each, which is what makes the two component names
mean something: `viz` plots, `output` writes. Every process writes its own
files, so the component also works when it runs on more than one process.

The files are named after the model time of the data rather than after a
loop counter, which YAC reports per field through `yac_cget_field_datetime`
(`yac.Field.datetime` in Python). It has to be read *before* the get,
because the get advances the clock of the field. The NetCDF file stores the
same time as a coordinate variable, next to the longitudes and latitudes of
the grid.

Both libraries are optional YAC dependencies and are imported only when the
corresponding option is given.

## Running

The shell script `dynamic_config.sh` launches the four components with
`mpirun ... :`. This requires YAC to be configured with the MCI, the
Fortran bindings and the Python bindings must be built and installed, and
the Python packages `matplotlib` and `netCDF4` must be present;
the script exits with 77 (skipped) if any of these conditions is not fulfilled.

The script deletes the plots and the NetCDF file it produced when the run is
over, so that the example leaves nothing behind. Comment out the `rm` line at
the end of the script to keep them.

Each component can be launched with any number of processes.

## Output

Every process reports, prefixed with its component name, the couples it
defines, the fields it discovers and the result of each put and get. The
reported action is the value `yac_cput`/`yac_cget` return in their `info`
argument, printed by name: `COUPLING` for an ordinary exchange,
`PUT_FOR_RESTART`/`GET_FOR_RESTART` for the last exchange of the run, and
`NONE` when no exchange is due.

The diagnostic components additionally report the files they write.
