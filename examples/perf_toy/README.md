<!--
Copyright (c) 2026 The YAC Authors

SPDX-License-Identifier: BSD-3-Clause
-->

The main task of this program is performance measurements. It will
distribute the available processes evenly among two components:

1. ICON (perf_toy_icon.*; uses icosahedral grid)
2. CUBE (perf_toy_cube.*; uses cubed-sphere grid)

Each component reads its own grid from a NetCDF file. The CUBE component
will generate its own grid file, if not already available. A coupling
configuration file specifies the requested interpolation stack, whose
associated weight matrix will be generated online.

The setup can be launched with an arbitrary number of processes (> 1):

```sh
mpirun -np <NUM_PROCESSES> perf_toy.x \
       -c <PATH_TO_CONFIG_FILE> \
       -i <PATH_TO_ICON_GRID_FILE> \
       -n <CUBE_GRID_RESOLUTION>
```

Example:

```sh
mpirun -np 8 perf_toy.x \
       -c perf_toy.yaml \
       -i icon_grid_R02B01.nc \
       -n 7
```

Output:

```sh
init;8;perf_toy.yaml;icon_grid_R02B01.nc;7;1.767554e-03;1.757285e-03;1.774701e-03
read_grid;c_7.nc;2.898995e-03;2.868399e-03;2.930700e-03
read_grid;icon_grid_R02B01.nc;8.484844e-03;8.425051e-03;8.572665e-03
enddef;8;perf_toy.yaml;icon_grid_R02B01.nc;7;1.631735e-02;1.629048e-02;1.635329e-02
```

The output is a CSV-compatible semi-colon separated list of performance
measurements. The three numbers at the end of each line are the minimum,
average, and maximum execution time of the corresponding operation, measured
across all processes. All entries before are operation specific parameters,
which can be used to identify the operation in a post-processing step.

```
init;<NUM_PROCESSES>;<CONFIG_FILE>;<ICON_GRID_FILE>;<CUBE_GRID_RESOLUTION>;<MIN_TIME>;<AVG_TIME>;<MAX_TIME>
read_grid;<GRID_FILE>;<MIN_TIME>;<AVG_TIME>;<MAX_TIME>
enddef;<NUM_PROCESSES>;<CONFIG_FILE>;<ICON_GRID_FILE>;<CUBE_GRID_RESOLUTION>;<MIN_TIME>;<AVG_TIME>;<MAX_TIME>
```

init:
  Initialization of YAC, registration of components, and reading of the coupling
  configuration file.
read_grid:
  Parallel reading of a grid from a NetCDF file by a component and registration
  of the grid with YAC.
enddef:
  Finalization of YAC and all components (includes online weight computation
  and generation of all communication patterns required for the coupling).

The following command can be used to extract all initialization measurements
from the log files of different measurment runs (assuming all log-files start
with "LOG.") and sort them by number of processes, configuration file, and
ICON grid file:

```bash
find . -type f -name 'LOG.*' -exec grep -h '^enddef' {} + | sort -t';' -k2,2 -k3,3 -k4,4
```

Remark:
  Due to the size and missing ownership, ICON grid files are not included in
  this repository, but are available on request or can be downloaded from:
  http://icon-downloads.mpimet.mpg.de/