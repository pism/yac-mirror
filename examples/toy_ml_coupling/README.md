<!--
Copyright (c) 2026 The YAC Authors

SPDX-License-Identifier: BSD-3-Clause
-->

# Coupling a Python ML Component with a Fortran Simulation

This example demonstrates how to couple a Python-based machine learning
component with a classical Fortran simulation component using YAC. It
serves as a reference for ML experts that want to integrate their models
into coupled Earth system simulations.

No additional ML libraries (such as PyTorch or TensorFlow) are required.\
The ML model is implemented using only NumPy.

## Overview

The two components run simultaneously and exchange data via YAC:

- `fortran_producer` (Fortran):\
  Simulates a simple physical process by generating a synthetic
  temperature field on an unstructured global grid. At each timestep it
  sends the temperature to the Python component and receives a
  heat flux prediction in return.

- `ml_predictor` (Python):\
  Receives the temperature field on a regular 2D grid, applies a
  polynomial regression model to predict the corresponding heat
  flux, and sends the result back. The model is trained online
  during the first five timesteps and then used for inference in
  the remaining steps.

## Data Exchange

```mermaid
flowchart LR
fortran_producer -- temperature --> ml_predictor
ml_predictor -- heat_flux --> fortran_producer
```

Fields are exchanged on different grids, so YAC is configured to perform
a conservative interpolation between the two grids.

The coupling configuration is defined in `input/toy_ml_coupling.yaml`.

After sending the temperature field, the Fortran producer waits for the heat
flux prediction from the ML predictor before proceeding to the next timestep.
This results in idle time for the Fortran producer while waiting for the
prediction of the ML component. This approach is called sequential coupling.

### Hint

To avoid idle time, ESM simulations often use parallel coupling, where
during the coupling step components exchange the results of the previous
timestep. The model then uses slightly outdated data for its calculations,
which is often acceptable for ESM simulations. For the first exchange,
components have to make sure to provide valid data, which can be done by
initializing the model with data from a restart file of a previous simulation
or by using a spin-up phase. The toy could be adjusted to use parallel coupling.

## ML Workflow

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

- `fortran_producer`:\
   unstructured global icosahedral grid, read from file.

- `ml_predictor`:\
   regional non-cyclic regular 2D grid with 10 x 5 vertices
   (= 9 x 4 = 36 cells) covering 0-45 degree E longitude and
   0-20 degree N latitude.

## Building and Running

The example is built automatically when YAC is configured with Fortran
and Python bindings enabled. It can be run from the build tree:

```bash
mpirun -n 4 <path>/fortran_producer.x \
         -c <path>/toy_ml_coupling.yaml \
         -g <path>/icon_grid.nc : \
       -n 1 python3 <path>/ml_predictor.py
```

Or manually:

```bash
ctest -R toy_ml_coupling
```

The Fortran component can be run with any number of processes (by replacing
`-n 4` above with an appropriate number). Its grid is decomposed across
processes.

The Python component must be run with a single rank, because it is not
parallelized. It has no direct dependencies on MPI; all communication with the
Fortran component is handled by YAC.

## Files

| File | Description |
| --- | --- |
| `fortran_producer.F90` | Fortran simulation component |
| `icon_grid_mod.F90` | Grid data type and ICON reader helper |
| `coupler_mod.F90` | YAC init/setup/exchange/finalize wrapper |
| `ml_predictor.py` | Python ML component |
| `ml_coupler.py` | Python YAC init/setup/exchange/finalize wrapper |
| `CMakeLists.txt` | Build configuration |
| `toy_ml_coupling.sh.in` | Launch script template |
| `README.md` | This file |
