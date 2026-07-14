<!--
Copyright (c) 2026 The YAC Authors

SPDX-License-Identifier: BSD-3-Clause
-->

# Coupling a Python Machine Learning Component with a Fortran Simulation

This example demonstrates how to couple a Python-based machine learning (ML)
component with a classical Fortran simulation component using YAC. It
serves as a reference for ML experts that want to integrate their models
into coupled Earth system simulations.

No additional ML libraries (such as PyTorch or TensorFlow) are required by
this example.\
The ML model is implemented using only NumPy.

## Overview

The two components run simultaneously and exchange data via YAC:

- `simulation_component` (Fortran):\
  Simulates a simple physical process by generating a synthetic
  temperature field on an unstructured global grid. At each timestep it
  sends the temperature to the Python ML component and receives a
  heat flux prediction in return.

- `ml_predictor` (Python):\
  Receives the temperature field on a regular 2D grid, applies a
  polynomial regression model to predict the corresponding heat
  flux, and sends the result back. The model is trained online
  during the first five timesteps and then used for inference in
  the remaining steps.\
  (for more details [see below](#python-machine-learning-component-workflow))

## Data Exchange

```mermaid
flowchart LR
simulation_component -- temperature --> ml_predictor
ml_predictor -- heat_flux --> simulation_component
```

Fields are exchanged on different grids, so YAC is configured to perform
a conservative interpolation between the two grids.

The coupling configuration is defined in `input/toy_ml_coupling.yaml`.

After sending the temperature field, the simulation component waits for the heat
flux prediction from the ML predictor before proceeding to the next timestep.
This results in idle time for the simulation component while waiting for the
prediction of the ML component. This approach is called sequential coupling.

### Hint

To avoid idle time, ESM simulations often use parallel coupling, where
during the coupling step components exchange the results of the previous
timestep. The model then uses slightly outdated data for its calculations,
which is often acceptable for ESM simulations. For the first exchange,
components have to make sure to provide valid data, which can be done by
initializing the model with data from a restart file of a previous simulation
or by using a spin-up phase. The toy could be adjusted to use parallel coupling.

## Python Machine Learning Component Workflow

The Python component follows a common ML workflow:

1. Data collection (steps 1-5):\
   receive temperature, compute the known target $H = 0.5*T + 0.01*T^2$,
   and store both.
2. Model training (step 5):\
   fit a polynomial regression model using NumPy least-squares on
   all collected data.
3. Inference (steps 6+):\
   apply the trained model to predict heat flux from temperature alone.

This pattern is intentionally simple so that it can be replaced with
any model architecture.

## Grids

The two components use different grids:

- `simulation_component` (Fortran):\
   unstructured global icosahedral grid, read from file.

- `ml_predictor` (Python):\
   regional non-cyclic regular 2D grid with 10 x 5 vertices
   (= 9 x 4 = 36 cells) covering 0-45 degree E longitude and
   0-20 degree N latitude.

## Building and Running

The example is built automatically when YAC is configured with Fortran
bindings, Python bindings, and example programs enabled (see Autotools or
CMake configuration options).\
It can be run from the build directory as follows:

```bash
cd <build_dir>/examples/toy_ml_coupling
./toy_ml_coupling.sh
```

Or manually:

```bash
mpirun -n 4 <path>/simulation_component.x \
         -c <path>/toy_ml_coupling.yaml \
         -g <path>/icon_grid.nc : \
       -n 1 python3 <path>/ml_predictor.py
```
(Remark: The `<path>`'s have to be replaced with the actual paths to the
 respective executables and files. In addition, a valid ICON grid file
 has to be provided, which can be downloaded from
 http://icon-downloads.mpimet.mpg.de/)

The Fortran component can be run with any number of processes (by replacing
`-n 4` above with an appropriate number). Its grid is decomposed across
processes.

The Python ML component must be run with a single rank, because it is not
parallelized. It has no direct dependencies on MPI; all communication with the
simulation component is handled by YAC.

## Files

| File                       | Description                           |
| -------------------------- | ------------------------------------- |
| `simulation_component.F90` | Fortran simulation component          |
| `icon_grid_mod.F90`        | Grid data type and ICON reader helper |
| `coupler_mod.F90`          | Fortran YAC wrapper                   |
| `ml_predictor.py`          | Python ML component                   |
| `ml_coupler.py`            | Python YAC wrapper                    |
| `CMakeLists.txt`           | Build configuration                   |
| `toy_ml_coupling.sh.in`    | Launch script template                |
| `README.md`                | This file                             |

