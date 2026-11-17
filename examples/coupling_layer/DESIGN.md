<!--
Copyright (c) 2026 The YAC Authors

SPDX-License-Identifier: CC-BY-4.0
-->

# Coupling Interface Design

This file is the worked counterpart of the guide Coupling Interface Design,
which is installed alongside YAC as
`share/yac/doc/coupling_interface_design.dox`. The guide says how the code
through which a model talks to YAC should be structured and **why**; this
file says what the result looks like and where each part of it is. The guide
is cited by section name below, and so are the sources. The header of each
file states what its design decision costs the component.

Read [`atmosphere/model/model.F90`](atmosphere/model/model.F90)
first and notice what is **not** in it: no `yac_` symbol, no component, grid,
point or field id, no action code, no coupling library constant. Its time loop
is its own. What the model knows about being coupled is a single logical.
Everything else is in `atmosphere/coupling/`, and the same is true of the
ocean, the river and the radiation: each component keeps its model in `model/`
and its coupling layer in `coupling/`.

## Components

| component    | #ranks | language | source |
| ------------ | ----- | -------- | ------ |
| `atmosphere` | 2     | Fortran  | [`atmosphere/`](atmosphere/), the component to read first |
| `river`      | 1     | C        | [`river/`](river/), the same structure with `.h`/`.c` for a module |
| `ocean`      | 2     | Fortran  | [`ocean/`](ocean/) |
| `radiation`  | 2     | Python   | [`radiation/`](radiation/), the same design in the terms of Python; see [The radiation in Python](#the-radiation-in-python) |
| `output`     | 1     | Python   | [`output/diagnostic_output.py`](output/diagnostic_output.py) |

The rank counts are the launch scripts' choice rather than properties of the
components: the four model components decompose their grids over whatever they
are given. `output` is the exception: it defines its whole grid on every rank
it runs on. It therefore checks its rank count and stops if given more than
one.

The table lists five components, but the coupled system has **seven**. The
atmosphere and the radiation each register a second component on their own
ranks, `atmosphere_output` and `radiation_output`. Through these, they offer
their variables to be written out. See
[Offering variables for output](#offering-variables-for-output).

```
atmosphere        --- heat_flux, precipitation --------------> ocean
ocean             --- sea_surface_temperature ---------------> atmosphere
atmosphere        --- surface_runoff ------------------------> river
river             --- river_discharge -----------------------> ocean
atmosphere        --- air_temperature, surface_temperature --> radiation
radiation         --- radiative_heating_rate, ---------------> atmosphere
                      surface_net_downward_radiative_flux
atmosphere_output --- 5 of the 10 fields it offers ----------> output
radiation_output  --- 2 of the 3 fields it offers -----------> output
```

The couples between the model components are in the coupling configuration
file [`input/coupling_layer.yaml`](../../input/coupling_layer.yaml). The last
ones are not, and that is deliberate. `output` asks what `atmosphere_output`
and `radiation_output` offer, is told by its own options which of those to
write, and defines those couples itself. The four model components define none.

## Structure

Each model component splits its coupling code into the three modules and the
four entry points the guide's _Interfaces_ section names. The three modules
together are the component's **coupling layer**: everything between the model
and the coupling library. The atmosphere:

| file                                  | role                                                                                                                                         |
| ------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------- |
| `coupling/coupler_mod.F90`            | **coupler module** -- the generic name; selects an implementation at build time and re-exports it                                            |
| `coupling/coupler_yac_mod.F90`        | the YAC implementation, and the only file of the atmosphere that names a symbol of YAC                                                       |
| `coupling/coupler_none_mod.F90`       | the implementation for a build with no coupling library, which refuses every call                                                            |
| `coupling/coupling_mod.F90`           | **basic coupling module** -- component, grid, decomposition, masks, and the order of the definition phase; no field name and no partner name |
| `coupling/coupling_ocean_mod.F90`     | **partner-specific module** -- everything exchanged with the ocean                                                                           |
| `coupling/coupling_river_mod.F90`     | **partner-specific module** -- everything exchanged with the river                                                                           |
| `coupling/coupling_radiation_mod.F90` | **partner-specific module** -- everything exchanged with the radiation                                                                       |
| `coupling/coupling_output_mod.F90`    | **partner-specific module** -- for a consumer it never names, and with a component of its own                                                |
| `model/var_list_mod.F90`              | the model's list of its variables -- part of the model, not of the coupling layer; see below                                                 |
| `model/model.F90`                     | the model                                                                                                                                    |

The ocean is the same with two partner modules, and the river the same again in
C, where a module is a `.h`/`.c` pair. The radiation follows the same design
but not the same layout: it expresses each part in the terms of Python, see
[The radiation in Python](#the-radiation-in-python). For the collapsed
single-partner case the guide cites
[`examples/toy_ml_coupling/coupler_mod.F90`](../toy_ml_coupling/coupler_mod.F90).

A coupler module can be more than one file, because a component may be built
against more than one coupling library. The components take the three
available positions:

| component    | chooses       | how                                                                                                                                                 |
| ------------ | ------------- | --------------------------------------------------------------------------------------------------------------------------------------------------- |
| `atmosphere` | at build time | `atmosphere/coupling/coupler_mod.F90` re-exports the implementation `USE_COUPLER_YAC` selects                                                       |
| `ocean`      | at run time   | `ocean/coupling/coupler_mod.F90` constructs the one `--coupler` names, behind `ocean/coupling/coupler_base_mod.F90`, which states the contract once |
| `river`      | neither       | `river/coupling/coupler.[ch]` is the implementation and nothing sits above it                                                                       |
| `radiation`  | at run time   | `radiation/coupling/coupler.py` creates the subclass of the abstract base class in `radiation/coupling/coupler_base.py` that `--coupler` names      |

A component built against one library for good should carry no machinery for
choosing, and each coupler module's header says what that choice costs the
component.

The ocean and the radiation choose the same way. In both, the language
enforces the contract: an abstract type in Fortran, an abstract base class in
Python. Each refuses to create an implementation that lacks a method. In
Python importing is also what loads a library, so `coupler.py` imports only the
module of the implementation a run selects, and a run that selects `none`
never loads YAC.

Put the two YAC implementations side by side --
`atmosphere/coupling/coupler_yac_mod.F90` and
`ocean/coupling/coupler_yac_mod.F90`. They are deliberately not one shared
file: two models are two codebases, and what each of them lacks is a facility
its component does not use. The ocean's is the shorter.

Two things here belong to neither the models nor their layers.
[`common/`](common/) reads the ICON grid files, which a real component would
not need: its grid, decomposition, global indices and land-sea distribution
already exist, and the coupling layer is handed them.
[`output/diagnostic_output.py`](output/diagnostic_output.py) has no coupling
layer and is not meant to. Without the coupling, all that remains of it is a
NetCDF writer, so there is no separate model code to shield from the
library. What it does keep apart is its own logic: `NetcdfWriter` contains
no YAC.
The guide's introduction says where the design stops.

## The radiation in Python

The radiation makes every design decision the other components make, but
implements none of them the same way. Where they hold state in modules and
hand the model flags and buffers, it uses objects, iteration and a `with`
block:

| part of the design | atmosphere, ocean, river | radiation |
| --- | --- | --- |
| coupler contract | abstract type `coupler_base_t` (ocean) | abstract base class `Coupler` in `coupling/coupler_base.py` |
| coupling state | module variables, file-static variables | attributes of the `Coupler` object |
| init and finalise | two entry points the model calls | `with Coupling(...)`, the basic module as a context manager |
| partner-specific setup | one routine per stage, called if the run has the partner | a `Partner` subclass with one method per stage; the basic module calls each stage on every partner the run has |
| which partners a run has | a derived type of logicals, handed to the layer | a `CouplingConfig` dataclass, handed to `Coupling` |
| calling an optional partner | `IF (config%with_x) CALL exchange_with_x(...)` | `if partners.x is not None: partners.x.send(...)`, on the `Partners` that `setup` returns |
| received data | an array the model allocated, filled in place, and a flag | an `AtmosphereState` dataclass the layer returns |
| the model clock | a counted `DO` loop over the steps of the run | a `for` over `model_times`, a generator of the times the model computes at |
| configuration errors | an error routine that aborts the run | `CouplingError`, raised and never caught; the context manager aborts the run |
| reporting | a log routine of the coupler | the `logging` module |

Two of these carry a decision of their own. The context manager shuts the
coupling down only when the run ends normally: shutting down waits for every
other process, and after an exception those would then wait forever. It
aborts the coupler instead, which ends every process of the run whether or
not something above the model catches the exception. And `receive` returns
copies of what it received, so that the model may keep a state past the next
one. The arrays that receive the data stay with the layer. This is also why
the layer, not the model, fills every one of them before the first exchange.

The radiation has one mandatory partner, the atmosphere, and one optional
one, the output. `setup` returns both as one `Partners` named tuple. If the
run does not have an optional partner, the named tuple holds `None` in its
place. The model tests for `None` where it would call the partner. This test
is the Python form of the `IF` around a partner routine in the Fortran
models. `Partners` is a named tuple and not a dictionary keyed by name, so
that a misspelt partner fails at once and a type checker can verify that
every optional partner is tested before it is called. It is a named tuple
and not a dataclass, so that `present` can iterate over it and each partner
is named only once.

The output partner also shows what a partner can need before anything else:
a component of its own, which has to be registered before the component of
the model ends the registration. The Fortran components need a routine for
this, such as `atm_output_init`. In Python, the constructor of the partner
registers it, because `Coupling` creates the partners right before it calls
`def_comp`. For this reason, `Coupling` creates the partners and takes the
configuration of the run when it is created, not when it is set up.

## Grids and masks

`atmosphere` and `river` share the global icosahedral grid
`grids/icon_grid_R02B01.nc` (320 cells), which is the usual arrangement for a
hydrology component and what makes the runoff transfer exact. `ocean` runs on
the finer `grids/icon_grid_R03B01.nc` (720 cells), so the couples between them
have something to interpolate. `output` uses a regional one-degree
longitude-latitude grid covering 0-60E and 0-40N, small enough to read with
`ncdump`.

`radiation` reads no grid file. It builds a regular longitude-latitude grid of
20 degree cells (18 x 9) at run time, cyclic in longitude and reaching both
poles, and splits it into bands of whole latitude rows, one per process. It is
the coarsest grid of the run, as a radiation grid usually is, and the
couples to and from it interpolate in both directions. It has no halo and no
mask.

Every mask comes from `cell_sea_land_mask` in those files. ICON writes negative
values for sea and positive ones for land, with magnitude 1 for a cell
touching the coastline and 2 for one that does not -- so land is `> 0`, sea is
`< 0`, and the cells a river can reach the sea from are exactly `== 1`.
Nothing here is invented.

The three kinds of mask appear once each. Which kind applies depends on what
is being expressed; `share/yac/doc/masking.dox` covers the distinction:

| kind               | defined in                                                               | expresses                                                                                                                                               |
| ------------------ | ------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------- |
| core mask          | `ocean/coupling/coupler_yac_mod.F90`, `river/coupling/coupler.c`         | this component can never hold a valid value there, so YAC removes the cells from its grid. The three ICON components exclude their halo cells this way |
| named field masks  | `atmosphere/coupling/coupling_mod.F90`, looked up by two partner modules | `land` for the runoff, `sea` for the sea surface temperature: the component is valid everywhere and only single fields are not                          |
| unnamed field mask | `river/coupling/coupling_ocn.c`                                          | the discharge exists only on coastal cells, and no other partner module needs to know                                                                   |

A masked target point is never written, so the atmosphere's land cells keep the
value the model put there before the loop, whatever the ocean sends:

```
 [atmosphere] step 2: sea surface temperature new this step,
                      mean over sea 18.544, over land 15.000
```

## Interpolation

Every couple in the configuration file but three uses first-order
conservative interpolation with a fixed value behind it. The discharge uses
`source_to_target_map` (see `share/yac/doc/interp_stack.dox`). This method
sends each source point's value to the target cells nearest to it rather than
interpolating a field. A river mouth needs exactly this: the water has to
arrive somewhere in the ocean next to the coast, not be smeared along it.

The two couples from the radiation to the atmosphere go from the coarsest grid
of the run to a finer one, and use second-order conservative interpolation.
First order gives every atmosphere cell inside one radiation cell the same
value, so the 20 degree cells would show up as steps in the heating;
second order adds the gradient across each source cell and still conserves the
surface flux. The opposite direction stays at first order: averaging the
finer cells a coarse cell covers is what first order does well.

The couples `output` defines for itself are the other case. It is handed field
names it has never seen, so it cannot choose per field. It gives all of them
one general-purpose stack: a barycentric average within the source cell the
target point falls into, `ncc` behind it for the points that average has to
refuse, and a fixed value behind that. No point in this run reaches the fixed
value. Each level is there so that a target point cannot silently fall through.

## Units and metadata

The ocean offers the sea surface temperature in kelvin; the atmosphere wants
degrees Celsius. Neither carries code for that -- the couple applies
`scale_summand: -273.15`, which is where a unit convention belongs.

What a component may *check* about that is the more interesting part. The two
partner modules show the two possible answers.
[`atmosphere/coupling/coupling_ocean_mod.F90`](atmosphere/coupling/coupling_ocean_mod.F90)
checks nothing, and says at the call why it cannot. Nothing converts the
ocean's heat flux, so
[`ocean/coupling/coupling_atm_mod.F90`](ocean/coupling/coupling_atm_mod.F90)
does check, asking who provides the field and what that component recorded about
it. So does
[`radiation/coupling/coupling_atm.py`](radiation/coupling/coupling_atm.py),
for the two temperatures its grey radiation computes with in kelvin:

```
 [ocean] heat_flux comes from atmosphere/atmosphere_grid/heat_flux,
         offered in W m-2
```

The guide's _Metadata_ section has the rule. The same mechanism
is what lets `output` label the variables of fields it was never told about:

```
double atmosphere_surface_air_temperature(time, lat, lon) ;
        atmosphere_surface_air_temperature:units = "K" ;
        atmosphere_surface_air_temperature:standard_name = "air_temperature" ;
```

## Required and optional fields

A defined field is not required to be part of a couple. Calling put, get, or
update for an uncoupled field is allowed. The respective call will report that
nothing happened. A component that requires a specific field from another
component can ask whether that field is the target of a defined couple, and
stop with an error if it is not. This check is what makes the field required.
Whether a field is optional is the component's
knowledge, and each one states it. The guide's _What belongs in the
configuration file_ section says why it cannot come from the configuration:

| field | component | |
| --- | --- | --- |
| `heat_flux` | `ocean` | **required** -- a slab ocean without a surface flux is not a degraded run but a meaningless one |
| `surface_runoff` | `river` | **required** -- a routing scheme with no water entering it likewise |
| `sea_surface_temperature` | `atmosphere` | **required** -- of a run configured with an ocean; one without prescribes it and never defines the field |
| `river_discharge` | `ocean` | **required** -- likewise of a run configured with a river |
| `air_temperature`, `surface_temperature` | `radiation` | **required** -- a radiation scheme with no state to compute from has nothing to do |
| `radiative_heating_rate`, `surface_net_downward_radiative_flux` | `atmosphere` | **required** -- of a run configured with radiation; one without prescribes the flux and no heating |
| `precipitation` | `ocean` | optional -- useful and not essential, so an absent couple switches it off |

A missing couple definition for a required field is reported as a
configuration error, naming what was expected, because the person who has to
fix it is editing a configuration file and not the source:

```
ERROR [river] configuration: no couple provides 'surface_runoff';
this component requires it from atmosphere/atmosphere_grid/surface_runoff
```

## Offering variables for output

The atmosphere offers its whole variable list from
[`atmosphere/model/var_list_mod.F90`](atmosphere/model/var_list_mod.F90) to
whoever asks for it, through a component of its own, `atmosphere_output`.
Each entry of the list has a name, metadata and the array behind it.
Adding a variable to the output is one `atm_var_list_add` call in the model
and nothing else. The partner module serving the offer,
[`atmosphere/coupling/coupling_output_mod.F90`](atmosphere/coupling/coupling_output_mod.F90),
contains no field name, is told nothing about who receives what, and does not
even carry a number of levels. `air_temperature` and `radiative_heating_rate`
have four where the other eight are surface fields, and the shape travels with
the array. That file's header says why the offer needs a component of its own.

The radiation does the same through `radiation_output`, in
[`radiation/coupling/coupling_output.py`](radiation/coupling/coupling_output.py).
Its variables are the ones its scheme describes in `grey_radiation.DIAGNOSTICS`,
each with a function that takes it from what one call computed. So this
partner contains no field name either.

The log of a run shows the result. The consumer is told which output
components to serve and which variables to write. It writes each source to a
group of its own, with its own time axis, because both offer the surface net
radiation and do so at different time steps:

```
 [atmosphere] output: offering 10 variables as atmosphere_output
 [radiation] output: offering 3 variables as radiation_output
output       atmosphere_output offers 10 variables, requesting 5
output       radiation_output offers 3 variables, requesting 2
 [atmosphere] output: 5 of 10 offered variables requested
 [radiation] output: 2 of 3 offered variables requested
```

Whether a model offers anything at all is `--output-coupling` on its command
line, a decision taken before the coupling library is told which components
exist. Without it on the radiation, `output` notes that `radiation_output` is
not in the run and writes the rest.

## Which partners a component has in a run

Which partners a component has in a run is the model's own setting: one
logical per partner-specific module, handed to the layer once at
initialisation (`atm_coupling_config_t`, and `ocn_coupling_config_t` for the
ocean's two). A partner-specific routine is called when this run has that
partner and not called otherwise, so no partner module holds a record of being
switched on.

A run is therefore in one of the two states the guide's _Testing a coupling
layer_ section asks for. **Standalone**: every partner off, the layer never
entered, no coupling library brought up and **none linked** -- which is what
`atmosphere/coupling/coupler_none_mod.F90` and
`ocean/coupling/coupler_none_mod.F90` are for.
**Coupled**: a partner is on, and the configuration then has to provide every
field that partner module requires. Enabling a partner and coupling nothing to
it is not a third state but an unfinished configuration, reported as one
before the time loop starts.

Two questions that are easy to conflate:

| | decided by | known | when the answer is no |
| --- | --- | --- | --- |
| is this field in a couple? | the configuration file | after `enddef`, by asking | reported for a field this component offers, an error for one it asks for |
| is this partner in this run? | the model | before anything is defined | the field is never defined |

The two answers have to agree, and the run reports it when they do not. To
see this, remove an option from the atmosphere's launch in
`coupling_layer.sh`:

- Without `--ocean-coupling`, the run stops when the definition phase ends.
  YAC names the couple whose source no component defined.
- Without `--river-coupling`, the river stops the run first, because it has
  no `surface_runoff` to take its time step from.
- Without `--radiation-coupling`, the radiation stops the run the same way,
  because it has no `air_temperature` to take its number of levels from.

## Who splits `MPI_COMM_WORLD`

`atmosphere/model/model.F90` splits `MPI_COMM_WORLD` itself, with the MPI
handshake, and hands the layer the communicator it produced; `ocean`, `river`
and `radiation` pass the layer no communicator and let the coupling library
split `MPI_COMM_WORLD`. Both paths are in one job in order to demonstrate that
both can coexist. The guide's _Initialisation_ section says when each is
required.

For the handshake and the group name, the atmosphere's model goes to
`atm_coupler_mod` rather than to the basic coupling module, because neither is
a step of its coupling: the split serves the whole run and happens before any
coupling exists.

## Actions stay inside the layer

Every put and get reports what it did, and no such report reaches a model
here: `coupler_put` and `coupler_get` translate it into "was anything
exchanged". One action is turned into an error by every layer -- a put
past the end date of the run, which otherwise only warns and is easily missed
in the output of a coupled run.

Where a component ends its loop is the other half of action handling, and the
guide's
_Actions are the control flow_ section has both cases the example shows:

- **`atmosphere`, `ocean` and `radiation` run their own clocks** and end on
  their own run length. The coupling neither supplies nor overrides their
  start date, end date or time step.
- **`river` and `output` have no clock of their own** and take the end of the
  loop from the coupled system. The layer of the river reports
  `GET_FOR_RESTART` and `OUT_OF_BOUND` as one answer, "there will be no more";
  `output` asks the same question once per variable rather than once per step,
  because it has no step.

What the model of the river sees is a plain "will there be more", the same
kind of answer as "was anything exchanged". The radiation is a
parameterisation that another component calls, but it keeps a clock of its
own. It states its period to the coupling, loops over its own times, and is
never told by the coupling when to stop. Its layer uses the coupling clock
the other way round, to check the model's. Before each exchange, the layer
compares the time the coupled system attaches to the exchange with the time
the model is at, and stops with a configuration error when they differ:

```
 [radiation] configuration: air_temperature is exchanged for
 2026-01-01T00:00:00 where this component is at 2026-01-01T01:00:00; the lag
 or the coupling period of the couple disagrees with its time step
```

That is what a lag of zero on the side of the radiation in the configuration
file leads to.

## Time stepping and lag

Components are not required to use the same time step. In the example, for the
simulated six hours, the atmosphere and river component use a time step of
half an hour, while the ocean and the radiation use a full hour time step.
Every couple exchanges once an hour except the runoff, which exchanges every
half hour. The field time step is declared in component code and the coupling
period in the configuration file
[`input/coupling_layer.yaml`](../../input/coupling_layer.yaml). That file's
header comments explain the rest.

Two things follow from the atmosphere putting twice per coupling period.
`heat_flux`, `precipitation` and the river's discharge are rates -- the units
say so -- so the ocean gets the average of both provided values
(`time_reduction: average`) and not the last one.
The atmosphere receives on every second step, which its own report shows:

```
 [atmosphere] step 2: sea surface temperature new this step, ...
 [atmosphere] step 3: sea surface temperature unchanged, ...
```

That is the same "was anything exchanged" flag the model already receives,
and enough to act on. A step finer than the coupling period needs nothing
else -- but it does need a buffer that may be read again, which is why every
buffer here is filled before the first exchange.

The river declares no time step at all. It asks what the atmosphere gave
`surface_runoff` and defines both of its own fields with the answer, which is
what the synchronisation point in `river/coupling/coupling.c` is for:

```
 [river] running at the atmosphere's runoff time step PT30M
```

The radiation does the same for its number of levels. Its time step and its
run period are its own, an hour and the same six hours, but how many levels a
column has is the atmosphere's. `radiation/coupling/coupling.py` synchronises,
and the atmosphere partner in `radiation/coupling/coupling_atm.py` asks for the
collection size of the atmosphere's `air_temperature` and defines its own four
fields with it. The model allocates nothing for the layer; the levels arrive
with every state:

```
 [radiation] running on the 4 levels of the atmosphere, called every 1:00:00
```

The radiation answers within the exchange it is asked in. The atmosphere puts
its state and gets the heating at the end of every second step; the radiation
gets that state, computes, and puts the heating for the same time. Both
directions carry the lag of one step most other couples have, so they meet at
the same times, and the atmosphere applies each answer until the next one:

```
 [radiation] 2026-01-01T01:00:00: state new, sun overhead at 165.0E
 [atmosphere] step 2: radiation new this step, mean surface net flux  134.120
 [atmosphere] step 3: radiation unchanged, mean surface net flux  134.120
```

Most couples carry a lag of one step on both sides. `surface_runoff` carries
zero, because the river takes its first runoff from the atmosphere rather than
from a restart state. That exchange therefore happens before either time loop
and belongs to the start date. Both lags are agreements about when a put
happens, which is why they live next to the couple. The guide's _Lag is a
convention, not a discovery_ section has the rule.

## Running

```bash
cd <build_dir>/examples/coupling_layer
./coupling_layer.sh            # the full experiment
./coupling_layer_uncoupled.sh  # the same components, standalone
```

The two scripts run the same executables in two ways. They only show how the
components are launched and what each command-line option selects. The first
script (`coupling_layer.sh`) is the quickest way to see which decisions belong
to the model and are therefore not in the configuration file:

- which partners a run has,
- whether the atmosphere offers its variables for output,
- which coupling library the ocean runs through.

The second (`coupling_layer_uncoupled.sh`) runs the atmosphere and then the
ocean with no coupling partner at all. Neither is given a configuration file,
because a run with no partner never reads one, and neither brings the coupling
library up. What is left is the model: twelve half-hour steps of the
atmosphere and six hourly ones of the ocean. The atmosphere uses the sea
surface temperature it prescribes for itself, and the ocean's slab uses the
state it starts from. Nothing from the coupling layer appears in the output,
because it is never entered.

Running with no partner at all is the only uncoupled case worth testing,
for either component. The guide's _Testing a coupling layer_ section asks
one thing of it: the same executables are used, and nothing is compiled in
or out. Standalone is a run-time decision, not a build option. The river and
the radiation have no standalone run. The river has no clock of its own. The
radiation has a clock, but without the atmosphere it has nothing to compute
from.

The one option no script exercises is `--coupler none` with a coupling
partner enabled, because the `none` implementation does not support any
coupling operation and refuses the first one the configuration requires.
It is worth trying by hand: it shows what happens when a coupler
implementation cannot do what is asked of it.
`ocean/coupling/coupler_none_mod.F90` says why refusing is the right answer
rather than a gap:

```bash
./ocean/cpl_ocean.x --coupler none --atmosphere-coupling
```

```
 ERROR [ocean] coupler_init was called, but this run has no coupling library;
 it can only run with no coupling partner
```

The radiation, which has no standalone run, is refused the same way whenever
it is started with `--coupler none`.

## Out of scope

Fractional masking and 3D masks (`share/yac/doc/masking.dox` covers both) and
restart handling. Defining couples at run time appears only as far as the
diagnostic component needs it; [`examples/dynamic_config`](../dynamic_config/)
is the example for that.

## Files

| file                                                                                          | description                                                                        |
| --------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------- |
| `common/icon_reader_mod.F90`                                                                  | ICON reader, Fortran; scaffolding, not part of any component                       |
| `common/icon_reader.h`, `.c`                                                                  | the same in C                                                                      |
| `atmosphere/coupling/coupler_yac_mod.F90`                                                     | coupler module: the YAC implementation, complete                                   |
| `atmosphere/coupling/coupler_none_mod.F90`                                                    | coupler module: the implementation for a build with no coupling library            |
| `atmosphere/coupling/coupler_mod.F90`                                                         | coupler module: selects an implementation at build time and re-exports it          |
| `atmosphere/coupling/coupling_mod.F90`                                                        | basic coupling module                                                              |
| `atmosphere/model/grid_names_mod.F90`                                                         | the names of the grid and its masks                                                |
| `atmosphere/model/var_list_mod.F90`                                                           | the model's list of its own variables                                              |
| `atmosphere/coupling/coupling_ocean_mod.F90`                                                  | partner module: ocean                                                              |
| `atmosphere/coupling/coupling_river_mod.F90`                                                  | partner module: river                                                              |
| `atmosphere/coupling/coupling_radiation_mod.F90`                                              | partner module: radiation                                                          |
| `atmosphere/coupling/coupling_output_mod.F90`                                                 | partner module: output, and the `atmosphere_output` component                      |
| `atmosphere/model/model.F90`                                                                  | the model                                                                          |
| `ocean/coupling/coupler_base_mod.F90`                                                         | coupler module: the abstract type every implementation extends                     |
| `ocean/coupling/coupler_yac_mod.F90`                                                          | coupler module: the YAC implementation                                             |
| `ocean/coupling/coupler_none_mod.F90`                                                         | coupler module: the implementation for a run with no coupling library              |
| `ocean/coupling/coupler_mod.F90`                                                              | coupler module: constructs the implementation the run asked for and forwards to it |
| `ocean/coupling/coupling_mod.F90`                                                             | basic coupling module                                                              |
| `ocean/coupling/coupling_atm_mod.F90`                                                         | partner module: atmosphere                                                         |
| `ocean/coupling/coupling_river_mod.F90`                                                       | partner module: river                                                              |
| `ocean/model/model.F90`                                                                       | the model                                                                          |
| `river/coupling/coupler.h`, `.c`                                                              | coupler module: the YAC implementation, and the only one this component has        |
| `river/coupling/coupling.h`, `.c`                                                             | basic coupling module                                                              |
| `river/coupling/coupling_atm.h`, `.c`                                                         | partner module: atmosphere                                                         |
| `river/coupling/coupling_ocn.h`, `.c`                                                         | partner module: ocean                                                              |
| `river/model/model.c`                                                                         | the model                                                                          |
| `radiation/coupling/coupler_base.py`                                                          | coupler module: the abstract base class every implementation extends               |
| `radiation/coupling/coupler.py`                                                               | coupler module: creates the implementation the run asks for                        |
| `radiation/coupling/coupler_yac.py`                                                           | coupler module: the YAC implementation                                             |
| `radiation/coupling/coupler_none.py`                                                          | coupler module: the implementation for a run with no coupling library              |
| `radiation/coupling/coupling.py`                                                              | basic coupling module, the context manager the model opens                         |
| `radiation/coupling/partner_base.py`                                                          | what a partner-specific module is: one method per stage of the definition phase    |
| `radiation/coupling/coupling_atm.py`                                                          | partner module: atmosphere                                                         |
| `radiation/coupling/coupling_output.py`                                                       | partner module: output, and the `radiation_output` component                       |
| `radiation/model/grid.py`                                                                     | the grid the model builds, and its decomposition                                   |
| `radiation/model/grey_radiation.py`                                                           | the radiation scheme                                                               |
| `radiation/model/model.py`                                                                    | the model                                                                          |
| `radiation/__main__.py`                                                                       | what `python -m radiation` runs                                                    |
| `radiation/__init__.py`, `radiation/coupling/__init__.py`, `radiation/model/__init__.py`      | what makes the three directories Python packages                                   |
| `output/diagnostic_output.py`                                                                 | the diagnostic component                                                           |
| `CMakeLists.txt`, `atmosphere/CMakeLists.txt`, `ocean/CMakeLists.txt`, `river/CMakeLists.txt` | build configuration                                                                |
| `coupling_layer.sh.in`, `coupling_layer_uncoupled.sh.in`                                      | launch script templates                                                            |
| `DESIGN.md`                                                                                   | this file                                                                          |
| `README.md`                                                                                   | overview and running instructions                                                  |
