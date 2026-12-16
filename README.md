[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-dark-latest.png#gh-dark-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-Finance-BlackScholes#gh-dark-mode-only)
[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-light-latest.png#gh-light-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-Finance-BlackScholes#gh-light-mode-only)

# Black-Scholes Option Pricing with an Empirical Volatility Distribution

European option prices from the Black-Scholes formula, with the volatility given as an empirical distribution instead of a single number.

## Overview

The Black-Scholes-Merton model[^1] values a European call or put option from the spot price $S$ of the underlying asset, the strike price $K$, the risk-free interest rate $r$, the time to maturity $T$, and the volatility $\sigma$ of the asset's returns. The model takes $\sigma$ as a known constant. In practice the volatility is estimated from historical prices and changes over time.

This application keeps the Black-Scholes formula but treats $\sigma$ as a distribution. The volatility distribution is built from an empirical dataset of 502 samples, the standard deviations of the 5-day closing price distribution of AAPL stock over ten years. The application makes no assumption about the shape of the volatility distribution and uses the dataset as it is.

The option parameters come from the `blackscholes` application of the PARSEC benchmark suite[^2], and the pricing code is the PARSEC code. When running on the Signaloid UxHw® acceleration platform, the application evaluates the Black-Scholes formula once, with the volatility as a distribution, and returns the distribution of the option price. The same source code also runs natively as a Monte Carlo simulation, using the UxHw compatibility layer with the GNU Scientific Library (GSL)[^3].

## Getting started

### Cloning the repository

The correct way to clone this repository to get the submodules is:
```sh
git clone --recursive git@github.com:signaloid/Signaloid-Demo-Finance-BlackScholes.git
```

If you forgot to clone with `--recursive` and end up with empty submodule directories, you can remedy this with:
```sh
git submodule update --init
```

## Running on Signaloid Cloud Developer Platform

To run this application on the [Signaloid Cloud Developer Platform](https://signaloid.io), you need a Signaloid account. You can sign up using [this link](https://get.signaloid.io).

Once you have an account, click the "add to signaloid.io" button at the top of this README to connect this repository to the platform and run the application.

### Choosing a core

The default core, a C0Pro Rome core at precision 32 with `Basic` dependency tracking, gives an accurate option price distribution. These results were checked for seven rows of `in_16.txt`, including the default row, against a native Monte Carlo reference with 1,000,000 samples and against the exact mean and standard deviation of the Black-Scholes price over the volatility dataset:

| Core type | Outputs it supports |
|---|---|
| Mercury | All. The means match the exact values and the standard deviations are within about 0.3 percent from precision 32 up. |
| Rome (dependency tracking `Basic`) | All. From precision 32 up, the means and standard deviations are within about 0.1 percent of the exact values. |
| Athens (dependency tracking `Basic`) | All, with the same accuracy as Rome with `Basic` dependency tracking. |
| Rome (dependency tracking `None`) | Not suitable. The volatility appears more than once in the formula, and without dependency tracking the default row's mean reads about 8 percent high and its standard deviation about 28 percent high. |
| Athens (dependency tracking `None`) | Not suitable, for the same reason. The default row's standard deviation reads almost twice the exact value. |
| Europa, Jupiter | Not evaluated. |

Use Mercury, or Rome or Athens with `Basic` dependency tracking.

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

The application reads its inputs from the working directory, so run it from `inputs/`. To run in Monte Carlo mode with 100,000 iterations for the default option, row 0 of `in_16.txt`:
```bash
cd inputs
../demo-native-mc -M 100000 -S 0
```

The results are in `data.out`.
The first line has the execution time in microseconds.
The next lines have the 100,000 output samples.

> **Note:** Without `-M`, the native build evaluates the formula once, with a *single sample* of the volatility from the compatibility layer, so the output is one sample. The distributional result comes from running on the Signaloid platform. Use Monte Carlo mode (`-M N`) for a representative native result.

## Command-line options

| Short | Long | Type | Default | Description |
|-------|------|------|---------|-------------|
| `-S` | `--select-output` | int | 0 | Select the output. The application has one output, `-S 0` |
|      | `--option-index` | int | 0 | Row of `in_16.txt` to price, 0 to 15 |
| `-o` | `--output` | string | - | Write the output to a CSV file. Not supported with `-M` |
| `-M` | `--multiple-executions` | int | 1 | Number of Monte Carlo iterations. Native build only |
| `-T` | `--time` | flag | false | Print the execution time of the kernel |
| `-j` | `--json` | flag | false | Print the output in JSON format |
| `-h` | `--help` | flag | false | Display the help message |

**Note**: Monte Carlo mode (`-M`) is only available in the native build. On Signaloid's platform, the distribution arithmetic gives the output distribution in a single execution, and the application stops with an error if `-M` is set.

## Inputs

The application reads two files from the working directory, both set in `src/parsec.h`:

- `in_16.txt`: the 16 options of the PARSEC input file of the same name. Each row gives the spot price, the strike price, the risk-free interest rate, the dividend rate, the volatility, the time to maturity, the option type (`C` for a call, `P` for a put), the dividend values and a reference price. The application uses the spot price, strike price, interest rate, time to maturity and option type. It replaces the volatility with the distribution below and does not use the dividends.
- `AAPL-10yr-5DayClosingPriceDistribution-standardDeviations.txt`: the volatility dataset, a count followed by 502 samples. Its median is 0.34, and it has a long right tail, with about 15 percent of the samples above 1.


## Outputs

| `-S` | Output | Type | Description |
|------|--------|------|-------------|
| 0 | `output` | Distribution | Price of the option selected by `--option-index`. |

## Model

For a non-dividend-paying asset the Black-Scholes prices of a European call $C$ and put $P$ are

$$C = S\,N(d_1) - K e^{-rT} N(d_2), \qquad P = K e^{-rT} N(-d_2) - S\,N(-d_1)$$

$$d_1 = \frac{\ln(S/K) + (r + \sigma^2/2)\,T}{\sigma\sqrt{T}}, \qquad d_2 = d_1 - \sigma\sqrt{T}$$

where $N$ is the standard normal cumulative distribution function. As in PARSEC, the application approximates $N$ with the polynomial of Abramowitz and Stegun, formula 26.2.17[^4]. The polynomial holds for non-negative arguments, and $N(-x) = 1 - N(x)$ gives the rest. With $\sigma$ a distribution, $d_1$ and $d_2$ can take both signs, so the application applies this symmetry with `fabs()` and `copysign()` rather than a branch on the sign of the argument. The result is the same for a single value, and every value in the distributions of $d_1$ and $d_2$ gets the correct branch.

## Implementation details

### One model, two backends

The Black-Scholes formula is written once, in `parsec.c`, and both kernels call it:

- **Monte Carlo** (native build, GSL compatibility layer): `UxHwDoubleDistFromSamples` returns one sample drawn from the volatility dataset, so each iteration of the Monte Carlo kernel, `black-scholes-monte-carlo.c`, prices the option once.
- **Distributional** (Signaloid platform): the same call returns the full empirical distribution of the volatility, so a single evaluation in `black-scholes-uxhw.c` gives the distribution of the option price.

`kernel.c` holds the entry points that `main.c` calls, and `kernel.h` the `KernelParameters` structure that carries the inputs to the kernels.

## Expected results

For the default option, row 0 of `in_16.txt`, a call with $S = 42$, $K = 40$, $r = 0.1$ and $T = 0.5$:

| Source | Mean | Standard deviation | 1st percentile | Median | 99th percentile |
|------|------|------|------|------|------|
| Exact, over the volatility dataset | 8.732 | 6.744 | | | |
| Native Monte Carlo, 1,000,000 iterations, `GSL_RNG_SEED=1` | 8.732 | 6.750 | 3.96 | 6.16 | 36.2 |

With the fixed volatility of 0.2 from the PARSEC input, the price of this option is 4.76. The volatility dataset has a median of 0.34 and a long right tail, so the price distribution is right-skewed. Its mean is almost twice the fixed-volatility price, and one outcome in a hundred is above 36.

## Repository structure

```
.
├── README.md                          # This file
├── Makefile                           # Native Monte Carlo build (make local-build)
├── signaloid.yaml                     # Signaloid platform configuration
├── inputs/                            # Option parameters and volatility datasets
├── src/
│   ├── main.c                         # Entry point and output handling
│   ├── kernel.c                       # Kernel entry points
│   ├── black-scholes-uxhw.c           # UxHw kernel (one distributional evaluation)
│   ├── black-scholes-monte-carlo.c    # Monte Carlo kernel (one sample per iteration)
│   ├── black-scholes-no-os-inputs.h   # Inputs compiled in for builds without a file system
│   ├── parsec.c                       # PARSEC input reader and Black-Scholes formula
│   ├── loadDoubleSamplesFromPath.c    # Reads the volatility samples
│   ├── utilities.c                    # Command-line parsing
│   ├── Parsec-*                       # PARSEC copyright, README and version
│   └── config.mk                      # Source list for the Signaloid build
└── submodules/
    ├── common/                        # Command-line parsing and output routines
    └── compat/                        # UxHw compatibility layer for native builds
```

## References

[^1]: F. Black and M. Scholes, "The Pricing of Options and Corporate Liabilities," Journal of Political Economy 81(3), 637–654, 1973.

[^2]: Christian Bienia, Sanjeev Kumar, Jaswinder Pal Singh, and Kai Li. 2008. The PARSEC benchmark suite: characterization and architectural implications. In Proceedings of the 17th international conference on Parallel architectures and compilation techniques (PACT '08). Association for Computing Machinery, New York, NY, USA, 72–81. https://doi.org/10.1145/1454115.1454128.

[^3]: [GNU Scientific Library](https://www.gnu.org/software/gsl/).

[^4]: M. Abramowitz and I. A. Stegun, "Handbook of Mathematical Functions," National Bureau of Standards, 1964.

## License

See [LICENSE](LICENSE).

The Black-Scholes pricing code in `src/parsec.c` and `src/parsec.h`, and the options in `inputs/in_16.txt`, are from the `blackscholes` application of the PARSEC benchmark suite [^2], Copyright (c) 2007 Intel Corp. `src/main.c`, `src/parsec.c` and `src/parsec.h` carry its notice.
