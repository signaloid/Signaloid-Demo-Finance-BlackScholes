# Source Code

## `main.c`
Implementation of the main functionality of Black-Scholes application example.

## `kernel.c/h`
`KernelParameters`, the inputs the kernels use, and the entry points
`calculateOutputUxHw()` and `calculateOutputMonteCarlo()`.

## `black-scholes-uxhw.c/h`
The distribution-enabled kernel. It prices the option once, with the volatility
held as a distribution built from the volatility samples.

## `black-scholes-monte-carlo.c/h`
The native Monte Carlo kernel. It prices the option once per Monte Carlo
iteration, each time with one volatility drawn from the volatility samples.

## `black-scholes-no-os-inputs.h`
The option and volatility samples compiled in for builds without a file system.

## `loadDoubleSamplesFromPath.*`
Utility function to read samples from a file, given the path of the file.

## `parsec.*`
Declaration and implementation of functions taken from PARSEC benchmarking suite.

## `utilities.c/h`
These contain utility methods for parsing, setting, and reporting
the usage of demo-specific command-line arguments of C/C++ demo applications.
These methods call similar methods from `common.c` for handling
command-line arguments common to all of our C/C++ demo applications.

## `common.c/h`
These contain utility methods for parsing, setting, and reporting
the usage of command-line arguments common to all of our C/C++ demo applications,
as well as other methods that we commonly use across our
C/C++ demo applications, e.g., standard methods for I/O handling. These
source files are symlinks to the original files contained in the repository
[Signaloid-Demo-CommonUtilityRoutines](https://github.com/signaloid/Signaloid-Demo-CommonUtilityRoutines)
which is included as a submodule in `submodules/common`.

## `uxhw.c/h`
These contain methods that implement the probabilistic versions of the methods
in the UxHw® API (e.g., `UxHwDoubleGaussDist`) and uses the GNU Scientific Library (GSL)
random number generators to achieve that. This allows building our C/C++ demo applications
natively (i.e., on conventional architectures) and running native Monte Carlo evaluations
of our C/C++ demo applications without modifying the source code.
These source files are symlinks to the original files and are contained in the repository
[Signaloid-Demo-UxHwCompatibilityForNativeExecution](https://github.com/signaloid/Signaloid-Demo-UxHwCompatibilityForNativeExecution)
which is included as a submodule in `submodules/compat`.

## `config.mk`
Signaloid cores use this file to identify the source code files that they will use when
building the C/C++ demo application. It lists the UxHw sources only. The native build adds
the Monte Carlo kernel, `black-scholes-monte-carlo.c`, and defines `MONTE_CARLO_BUILD`.

## Native build

From the repository root, run `make local-build`. Then run `../demo-native-mc` from the `inputs/` folder.
