<!--
Copyright (c) 2026 The YAC Authors

SPDX-License-Identifier: CC-BY-4.0
-->

# YAC — Installed Documentation

## Where you are

This directory is `share/yac/` of an installed YAC, or the identically
structured `share/yac/` that a build assembles from the source tree. The two
have the same contents, so nothing here depends on which one you are
reading.

YAC (Yet Another Coupler) is a coupling library for Earth system models. It
exchanges fields between independently developed model components, and
interpolates and redistributes them on the way: the components may run on
different grids, in different programming languages, and on different numbers
of processes.

This directory exists because an installed YAC carries no source tree and no
rendered documentation. What is here is the guidance that travels with the
library, so it always matches the version you are linking against.

## Files here

| file | read it when |
| --- | --- |
| `AGENTS.md` | you are orienting; this file |
| `doc/coupling_interface_design.dox` | you are writing, reviewing or refactoring the code through which a model talks to YAC |
| `doc/*.dox` | you need the detail behind a specific topic; see the map below |
| `interface/` | you need the Fortran or Python signatures; the C ones are in the installed `yac.h` |
| `input/*.yaml` | you are writing a coupling configuration file and want working examples of one |
| `examples/coupling_layer/` | you are structuring a component's coupling code; the guide above, carried out in full for four model components in Fortran, C and Python |
| `examples/dynamic_config/` | you need a component that derives its coupling configuration at run time, in Fortran, C or Python |
| `examples/toy_ml_coupling/` | you need a worked coupling module with a narrow interface to the model |

The files under `doc/` are the doxygen sources of the corresponding
documentation pages, installed unconverted because they carry
cross-reference, image and diagram markup that Markdown cannot express. Read
them as text and ignore the markup: `\ref
<target>` and `\ref <target> "text"` are links, `\anchor <id>` marks a link
target, `\section`/`\subsection` are headings, as are the Markdown `##` of
`coupling_interface_design.dox`, and `\code{.yaml}` ...
`\endcode` delimits a code block. A `\ref` whose target is not among the
installed files points at a symbol of the installed interface, or at a page
of the documentation site. `reference.dox` is the one page that is almost
entirely HTML table markup; strip the tags and it reads as the grouped lists
of routine names it is.

`\image html <file>` marks a figure. The figures themselves are **not**
installed -- they are several megabytes of raster images, of no use when the
page is read as text -- so only the caption that follows the file name is
available here. The rendered pages on the documentation site have them.

## The pages under doc/

| page | topic |
| --- | --- |
| `coupling_interface_design.dox` | how to structure the code through which this component talks to YAC; the guide this index exists for |
| `usage.dox` | the interface walkthrough: the call sequence from initialisation to exchange, in C, Fortran and Python |
| `yaml_file.dox` | the coupling configuration file: every key, its default and its meaning |
| `time_handling.dox` | field time step, coupling period, lag, the field clock, and which action is reported when |
| `initialisation.dox` | the initialisation options, including how `MPI_COMM_WORLD` is split |
| `mpi_handshake.dox` | the algorithm YAC uses to split `MPI_COMM_WORLD`; using it makes a component compatible with other libraries that also need their own communicators |
| `instance.dox` | the instance concept: several independent coupled systems in one executable |
| `interp_stack.dox` | the interpolation stack: how methods are chained and how fallbacks work |
| `interp_methods.dox` | each interpolation method in detail |
| `masking.dox` | the three kinds of mask — core, field and fractional — what each excludes and which one to use |
| `fractional_mask.dox` | fractional masking in detail: the computation, its combination with a time reduction, and a worked example |
| `raw_exchange.dox` | exchanging without interpolation, as an alternative to the exchange-grid approach |
| `io_config.dox` | configuring YAC's parallel file system access; relevant when writing a run script |
| `exchanger_config.dox` | the yaxt exchanger methods, as named by the configuration file |
| `tracing.dox` | YAC's internal tracing, for finding performance problems and deadlocks |
| `known_issues.dox` | known issues of this version; check here before assuming a bug is yours |
| `weight_files.dox` | interpolation weight files: how to generate, interpret and visualise them |
| `record_and_replay.dox` | recording a component and replaying it, to stand in for a partner during development |
| `reference.dox` | which C, Fortran and Python routines correspond to each other, grouped by the task they belong to |
| `yac_generate_weights.dox`, `yac_compute_weights.dox` | generating weight files for a given grid and interpolation configuration |
| `yac_plot_coupling_config.dox` | visualising a coupling configuration file; useful for setups with more than two components |
| `yac_plot_grids.dox` | visualising the grid a component passed to YAC; an incorrect grid definition is a common problem and hard to see otherwise |
| `yac_plot_weights.dox` | visualising the contents of a weight file, which is often easier than interpreting a wrong target field |

## What to read for which task

| task | where |
| --- | --- |
| add a coupled field to an existing component | `doc/coupling_interface_design.dox`, sections _What belongs in the configuration file_ and _Field shape_ |
| make a field optional, or run without a partner | section _What belongs in the configuration file_, on the field role and how to react to it; `examples/coupling_layer/` does both and is tested coupled and uncoupled |
| structure the coupling code of a new component | the whole guide, then its `## Checklist`; `examples/coupling_layer/DESIGN.md` is the same thing worked out |
| offer a model's variables to be written out by an output component | section _Lag is a convention, not a discovery_, then _The Narrow Interface the Model Sees_ on handing the layer a variable registry; `examples/coupling_layer/atmosphere/coupling/coupling_output_mod.F90` registers a component of its own with `predef_comp` and contains no field name |
| choose the lag of a couple a component defines at run time | section _Lag is a convention, not a discovery_: it cannot be discovered, so take it from what the source component is for |
| diagnose a hang in a coupled run | section _Actions are the control flow_, then the data-exchange section of the online documentation on why a put can block |
| diagnose a restart mismatch or an off-by-one datetime | `doc/time_handling.dox`, on the field clock and on reading the field datetime before the exchange |
| diagnose a run that produced no data but no error either | section _Error handling_; an out-of-bound action only warns |
| decide which mask type expresses a given restriction | `doc/masking.dox`; `examples/coupling_layer/` uses a core mask, shared named field masks and a partner-owned field mask in one setup |
| couple a field whose mask differs between its vertical levels | `doc/masking.dox`, section _3D Masks_ |
| change coupling period, lag, interpolation or masking | the coupling configuration file of the experiment, not the component's code; `doc/yaml_file.dox` is its reference |
| look up a key of the coupling configuration file, or its default | `doc/yaml_file.dox` |
| write a coupling configuration file from scratch | `input/toy_atm_ocn.yaml` for a two-component setup, then `doc/yaml_file.dox` for the keys |
| configure the same field two ways, coupled and uncoupled | `input/toy_ml_coupling.yaml` and `input/toy_ml_coupling_train.yaml` are that pair |
| find the call a routine belongs in, or its arguments | `doc/usage.dox`, then the interface file for your language |
| work out which action a put or get will report, and when | `doc/time_handling.dox` |
| set up a component's MPI communicators alongside another library | `doc/mpi_handshake.dox`, then `doc/initialisation.dox`; `examples/coupling_layer/atmosphere/model/model.F90` performs the handshake while its partners do not |
| choose or chain interpolation methods | `doc/interp_stack.dox`, then `doc/interp_methods.dox` |
| find out why interpolated values look wrong | `doc/yac_plot_weights.dox` and `doc/yac_plot_grids.dox` |
| suspect the grid you passed to YAC is wrong | `doc/yac_plot_grids.dox` |
| understand a complex multi-component setup | `doc/yac_plot_coupling_config.dox` |
| develop against a partner that does not exist yet | `doc/record_and_replay.dox` |
| investigate a deadlock or a performance problem | `doc/tracing.dox` |
| decide whether a suspected bug is already known | `doc/known_issues.dox` |
| look up a routine signature or its exact semantics | the interface file for your language, see below |
| find the counterpart of a routine in another language | `doc/reference.dox` |

## The installed interface

The Model Coupling Interface exists in three languages, and each has its own
authoritative definition. Use the one for the language you are writing:

| language | read | note |
| --- | --- | --- |
| C | `../../include/yac.h` | the installed public header; its doxygen groups also cover the actions a put or get reports, the time reductions and the time units |
| Fortran | `interface/yac_module.F90` | the source of `module yac`, which is what `USE yac` provides; the installed `../../include/yac.mod` is compiled and cannot be read |
| Python | `interface/_yac.py` | the source of the `yac` package, carrying the docstrings; the installed package is a compiled extension module, and its names are re-exported from `yac._yac` as plain `yac` |

`../../include/yac_core.h` is the core library, for regridding without the
coupling interface.

The two files under `interface/` are installed to be read, not to be
compiled: they are the definitions the respective binding is built from.

Names correspond across the languages as follows. A Fortran routine is
generally its C counterpart with `yac_c` replaced by `yac_f`, but not
always: where the Fortran interface is generic it covers several C routines
at once, and a few are named differently. The Python interface is
object-oriented rather than a set of free functions, so its names cannot be
derived from the C ones at all, and some C routines have no Python
equivalent. `doc/reference.dox` lists the correspondence in full, grouped by
task. It gives names, not signatures: do not assume a routine exists in a
language before finding it in the file above.

Together these say _what_ the interface is. This directory says _how to
structure_ a component around it.

To find this directory from a build system:

```sh
pkg-config --variable=yac_datadir yac-core
```

A CMake project that uses `find_package(YAC)` gets the same path as
`YAC_DATA_DIR`. That variable is only available when YAC was built with
CMake; for an Autotools installation, use pkg-config.

## The full documentation

<https://dkrz-sw.gitlab-pages.dkrz.de/yac/>

Everything here is published there as well, rendered, with the
cross-references resolved and the diagrams drawn — which is worth preferring
when you have network access, especially for the pages under `doc/`.

What the site has that is deliberately not installed: the Python bindings;
the release history; the instructions for building YAC itself; and the
figures of the pages under `doc/`.

## What is not here

No YAC source, no test suite, and no build system. The runnable examples that
the design guide refers to are installed here as sources for reading, but not
as buildable projects; they can be built in a checkout of the repository at
<https://gitlab.dkrz.de/dkrz-sw/yac>.

## If you are contributing to YAC itself

This directory is for components that _use_ YAC. Work on YAC's own source
belongs in a checkout of the repository above, which carries its own
contributor instructions. Note that YAC requires AI-assisted contributions to
be disclosed with an `Assisted-by:` commit trailer; the policy is the
"AI-Assisted Contributions" page of the documentation.
