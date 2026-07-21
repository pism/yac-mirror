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

There are three separate components in this example, which are run in two
separate configurations; a training/evaluation run and a prediction run.

- `simulation_component` (Fortran):\
  Simulates a simple physical process by generating a synthetic
  temperature field on an unstructured global grid. At each timestep it
  sends the temperature to the Python ML component. During the prediction
  run it additionally receives a heat flux prediction in return; during
  the training run this feedback is absent.

- `ml_train` (Python):\
  Trains and evaluates the model during a first run and
  saves it to disk.

- `ml_predictor` (Python):\
  Reads the trained model from disk,
  receives the temperature field on a regular 2D grid, applies a
  polynomial regression model to predict the corresponding heat
  flux, and, sends the result back.

## Data Exchange

During the training/evaluation run, `simulation_component` sends the
temperature field to `ml_train` (one-way coupling), which in turn uses it to
train the model:

```mermaid
flowchart LR
simulation_component -- temperature --> ml_train
```

During the prediction run, the addition `heat_flux` is returned by the ML
component (two-way coupling):

```mermaid
flowchart LR
simulation_component -- temperature --> ml_predictor
ml_predictor -- heat_flux --> simulation_component
```

During the prediction run, the simulation component sends the temperature
field to the ML predictor, which applies the trained model to predict the
heat flux and sends it back to the simulation component. The simulation
component then uses the predicted heat flux to update its state and proceeds
to the next timestep.

Fields are exchanged on different grids, so YAC is configured to perform
a conservative interpolation between the two grids.

### Hint

To avoid idle time due to serial coupling, ESM simulations often use a parallel
coupling approach, where during the coupling step components exchange the
results of the previous timestep. The model then uses slightly outdated data
for its calculations, which is often acceptable for ESM simulations. For the
first exchange, components have to make sure to provide valid data, which can be
done by initializing the model with data from a restart file of a previous
simulation or by using a spin-up phase. The toy could be adjusted to use
parallel coupling.

## Python Machine Learning Component Workflow

The `PolynomialRegressor` model (`polynomial_regressor.py`) is intentionally
simple (least-squares polynomial regression using only NumPy) so that it can
be replaced with any other model architecture. Its interface loosely
follows common ML frameworks (e.g. PyTorch/scikit-learn): `fit`/`predict`
for training and inference, `evaluate` for computing error metrics, and
`state_dict`/`load_state_dict` plus `save`/`load` for persisting a trained
model to disk.

Training/evaluation and prediction are implemented as two separate,
dedicated scripts that are run one after another (see
[Building and Running](#building-and-running)):

- `ml_train.py` (steps 1-5: training, steps 6+: evaluation):\
  1. Data collection (steps 1-5):\
     receive temperature, compute the known target
     $H = 0.5*T + 0.01*T^2$, and store both.
  2. Model training (step 5):\
     fit the polynomial regression model using NumPy least-squares on
     all collected data.
  3. Evaluation (steps 6+):\
     apply the trained model to the remaining, held-out timesteps and
     compare its predictions against the known target. This step is what
     lets you monitor how well the model is expected to perform during
     actual inference before it is deployed. Since this run only uses
     one-way coupling (see [Data Exchange](#data-exchange)), the
     predictions are not actually sent back to `simulation_component`.
  4. Save the trained model to disk (default: `ml_model.npz`).

- `ml_predict.py` (all steps: inference):\
  Loads the model trained and evaluated by `ml_train.py` and applies it
  to predict heat flux from temperature alone, without access to the
  ground truth. This mirrors how the model would be used in a real
  coupled simulation, once training and evaluation have been completed
  offline.

## Grids

The simulation and ML components use different grids:

- `simulation_component` (Fortran):\
   unstructured global icosahedral grid, read from file.

- `ml_train`/`ml_predict` (Python):\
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

Or manually, first the training/evaluation run, using the one-way coupling
configuration `toy_ml_coupling_train.yaml`:

```bash
mpirun -n 4 <path>/simulation_component.x \
         -c <path>/toy_ml_coupling_train.yaml \
         -g <path>/icon_grid.nc : \
       -n 1 python3 <path>/ml_train.py --model-path ml_model.npz
```

and then, using the model saved by the run above and the two-way coupling
configuration `toy_ml_coupling.yaml`, the prediction run:

```bash
mpirun -n 4 <path>/simulation_component.x \
         -c <path>/toy_ml_coupling.yaml \
         -g <path>/icon_grid.nc : \
       -n 1 python3 <path>/ml_predict.py --model-path ml_model.npz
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

| File                       | Description                                  |
| -------------------------- | --------------------------------------------- |
| `simulation_component.F90` | Fortran simulation component                  |
| `icon_grid_mod.F90`        | Grid data type and ICON reader helper         |
| `coupler_mod.F90`          | Fortran YAC wrapper                           |
| `polynomial_regressor.py`  | NumPy-only polynomial regression model        |
| `ml_train.py`              | Python ML training/evaluation script          |
| `ml_predict.py`            | Python ML prediction (inference-only) script  |
| `ml_coupler.py`            | Python YAC wrapper                            |
| `CMakeLists.txt`           | Build configuration                           |
| `toy_ml_coupling.sh.in`    | Launch script template                        |
| `README.md`                | This file                                     |

