<!--
Copyright (c) 2026 The YAC Authors

SPDX-License-Identifier: CC-BY-4.0
-->

# Coupling Layer

This example demonstrates how the coupling code of a model component can be
structured so that the model itself contains no symbol of the coupling library.
The design is documented in the Coupling Interface Design guide, installed
alongside YAC as `share/yac/doc/coupling_interface_design.dox`.
[`DESIGN.md`](DESIGN.md) walks through where each part of the design appears in
this example and why.

## Components

| component    | #ranks | language | source                                                        |
| ------------ | ------ | -------- | ------------------------------------------------------------- |
| `atmosphere` | 2      | Fortran  | [`atmosphere/`](atmosphere/)                                  |
| `river`      | 1      | C        | [`river/`](river/)                                            |
| `ocean`      | 2      | Fortran  | [`ocean/`](ocean/)                                            |
| `radiation`  | 2      | Python   | [`radiation/`](radiation/)                                    |
| `output`     | 1      | Python   | [`output/diagnostic_output.py`](output/diagnostic_output.py) |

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

## Running

```bash
cd <build_dir>/examples/coupling_layer
./coupling_layer.sh            # the full experiment
./coupling_layer_uncoupled.sh  # the same components, standalone
```

The first script needs the Fortran bindings, the Python bindings and `netCDF4`
and exits 77 (skipped) without them. The second needs neither Python nor
`netCDF4`, which is why it is a separate script. Both need MCI, MPI, the
utilities library and NetCDF, for the grid reader in `common/`.
