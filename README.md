[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-dark-latest.png#gh-dark-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-Physics-Absorption#gh-dark-mode-only)
[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-light-latest.png#gh-light-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-Physics-Absorption#gh-light-mode-only)

# Proton Energy Absorption in a Concrete Block

A physics simulation of a proton passing through a concrete block, which computes the distribution of the energy that the proton deposits in the concrete.

## Overview

A proton that passes through matter loses energy continuously by ionization, and from time to time it also loses a random fraction of its energy in an inelastic collision.
Whether a collision happens, and how much energy it takes, are both random, so the energy the proton deposits in the block is a distribution rather than a single value.
A traditional Monte Carlo simulation estimates that distribution by tracking independent protons one at a time.

When running on the Signaloid UxHw acceleration platform, the application tracks a single proton whose energy is a distribution, so a single pass through the block gives the distribution of the absorbed energy.
The same source code also runs natively as a Monte Carlo simulation, using the UxHw® compatibility layer with the GNU Scientific Library (GSL).

## Getting started

### Cloning the repository

The correct way to clone this repository to get the submodules is:
```sh
git clone --recursive git@github.com:signaloid/Signaloid-Demo-Physics-Absorption.git
```

If you forgot to clone with `--recursive` and end up with empty submodule directories, you can remedy this with:
```sh
git submodule update --init
```

## Running on Signaloid Cloud Developer Platform

To run this application on the [Signaloid Cloud Developer Platform](https://signaloid.io), you need a Signaloid account. You can sign up using [this link](https://get.signaloid.io).

Once you have an account, click the "add to signaloid.io" button at the top of this README to connect this repository to the platform and run the application.

## Running locally

You can compile and run this application locally as a native Monte Carlo implementation using GSL to generate samples.

### Prerequisites

The native build needs GNU Make, a C compiler, and GSL.

On Linux (Debian/Ubuntu):
```bash
sudo apt-get install -y build-essential libgsl-dev
```

On macOS, install the Xcode Command Line Tools and then install GSL with [Homebrew](https://brew.sh):
```bash
xcode-select --install
brew install gsl
```

### Compilation

From the repository root:
```bash
make local-build
```

This builds the native Monte Carlo executable `demo-native-mc` at the repository root, against the UxHw compatibility shim in `submodules/compat`. Run `make clean` to remove the build artifacts.

### Execution

Run in Monte Carlo mode with 10,000 protons:
```bash
./demo-native-mc -M 10000 -S 0
```

The results are in `data.out`.
The first line has the execution time in microseconds.
The next lines have the 10,000 output samples.
Monte Carlo mode needs a single output (`-S 0`).

> **Note:** Without `-M`, the native build evaluates the model once, with a *single sample* from the compatibility layer, so it prints the energy absorbed by one proton. The distributional result comes from running on the Signaloid platform. Use Monte Carlo mode (`-M N`) for a representative native result.

## Command-line options

| Short | Long | Type | Default | Description |
|-------|------|------|---------|-------------|
| `-S` | `--select-output` | int | all outputs | Select an output: 0 = energy absorbed, 1 = all outputs |
| - | `--energy`, `--initial-energy` | double | 800 | Initial proton energy in MeV |
| - | `--length`, `--concrete-length` | double | 0.1 | Length of the concrete block in meters, at most 2 |
| `-o` | `--output` | string | - | Write the outputs to a CSV file |
| `-M` | `--multiple-executions` | int | 1 | Number of Monte Carlo iterations (only needed for local execution) |
| `-T` | `--time` | flag | false | Print the execution time of the kernel |
| `-j` | `--json` | flag | false | Print the outputs in JSON format |
| `-h` | `--help` | flag | false | Display the help message |

**Note**: When running on Signaloid's platform, you do not need to set `-M`. The platform's distribution arithmetic gives the output distribution in a single execution.

## Outputs

Use `-S` to select an output:

| `-S` | Output | Type | Description |
|------|--------|------|-------------|
| 0 | `energyAbsorbed` | Distribution | Energy that the proton deposits in the concrete block (MeV) |
| 1 | All outputs (default) | | |

## Model

A proton with an initial energy of 800 MeV passes through a concrete block 0.1 m long.
The application divides the block into 100 steps, so each step is 1 mm long with the default length.
In each step the proton:

1. Loses energy by ionization, according to a simplified Bethe-Bloch stopping power for concrete, with the relativistic $\beta^2 = 1 - \left(m_p / (E + m_p)\right)^2$.
   A negative energy loss is clamped to zero, and the proton's energy cannot fall below zero.
2. Has an inelastic collision with a probability of 5 % per millimeter (50 per meter).
   If a collision occurs, the proton keeps a fraction $U$ of its current energy $E$, with $U \sim \text{Uniform}(0.7, 1)$, so it deposits $(1 - U) \cdot E$.

The energy absorbed is the initial energy minus the energy of the proton when it leaves the block.
The collision probability per step is $50 \cdot L / 100$ for a block of length $L$ meters, so $L$ can be at most 2 m.
The physical constants are in `src/kernel.h`.

### One model, two backends

`energyAbsorbed()` is written **once**, against the UxHw API, and runs in two ways:

- **Monte Carlo** (native build, GSL compatibility layer): every UxHw call returns one random sample, so each call tracks one proton, and the Monte Carlo kernel calls it repeatedly.
- **Distributional** (Signaloid platform): the same calls operate on full distributions. `UxHwDoubleMixture()` combines the collision and no-collision outcomes of each step, so a single call gives the distribution of the absorbed energy.

## Expected results

With the default parameters, the mean energy absorbed is about 425 MeV.
The probability mass near 0 is the probability that the proton has no inelastic collision.


## Repository structure

```
.
├── README.md                    # This file
├── Makefile                     # Native Monte Carlo build (make local-build)
├── signaloid.yaml               # Signaloid platform configuration
├── inputs/                      # Notes on the inputs
├── src/
│   ├── main.c                   # Entry point and output handling
│   ├── kernel.c                 # Model, constants, and kernel entry points
│   ├── kernel-uxhw.c            # UxHw kernel (one distributional pass)
│   ├── kernel-monte-carlo.c     # Monte Carlo kernel
│   ├── utilities.c              # Command-line parsing
│   └── config.mk                # Source list for the Signaloid build
└── submodules/
    ├── common/                  # Command-line parsing and output routines
    └── compat/                  # UxHw compatibility layer for native builds
```

## License

See [LICENSE](LICENSE).
