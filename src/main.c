/*
 *	Copyright (c) 2022-2026, Signaloid.
 *
 *	Permission is hereby granted, free of charge, to any person obtaining a copy
 *	of this software and associated documentation files (the "Software"), to deal
 *	in the Software without restriction, including without limitation the rights
 *	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *	copies of the Software, and to permit persons to whom the Software is
 *	furnished to do so, subject to the following conditions:
 *
 *	The above copyright notice and this permission notice shall be included in all
 *	copies or substantial portions of the Software.
 *
 *	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *	SOFTWARE.
 */

/*
 *	The functions blackScholesEqEuroNoDiv() and cumulativeNormalDistributionFunction(), struct OptionData and the contents
 *	of the function readPARSECInputs() are taken from the Black-Scholes
 *	application in the PARSEC Benchmark Suite, which carries the following copyright:
 *
 *	// Copyright (c) 2007 Intel Corp.
 *	// Black-Scholes
 *	// Analytical method for calculating European Options
 *	//
 *	//
 *	// Reference Source: Options, Futures, and Other Derivatives, 3rd Edition, Prentice
 *	// Hall, John C. Hull,
 */

#include <time.h>
#include <stdio.h>
#include "uxhw.h"
#include "utilities.h"
#include "parsec.h"
#include "kernel.h"

#ifdef NO_OS_AVAILABLE

void
returnZeroNoOS(void);
#endif

int
main(int argc, char *  argv[])
{
	CommandLineArguments arguments = { 0 };

	double *                        monteCarloOutputSamples = NULL;
	clock_t                         start               = 0;
	clock_t                         end                 = 0;
	double                          cpuTimeUsedSeconds  = 0;
	double                          outputVariables[kOutputDistributionIndexMax]        = { 0 };
	const char *                    outputVariableNames[kOutputDistributionIndexMax]    = {
		"output"
	};
	const kOutputVariableTypeIndex  outputVariableTypes[kOutputDistributionIndexMax] = {
		[kOutputDistributionIndexOptionPrice] = kOutputVariableTypeDistribution
	};
	size_t                          numberOfOptions;


	/*
	 *	Get command-line arguments.
	 */
	if (getCommandLineArguments(argc, argv, &arguments))
	{
		return kCommonConstantReturnTypeError;
	}

#ifndef MONTE_CARLO_BUILD
	/*
	 *	Only the native build compiles the Monte Carlo kernel.
	 */
	if (arguments.common.isMonteCarloMode)
	{
		printf("Monte Carlo mode (-M) is only available in the native build.\n");
		return kCommonConstantReturnTypeError;
	}
#endif

	/*
	 *	Reads inputs for PARSEC from specified input files.
	 */
	readPARSECInputs(
		&numberOfOptions,
		arguments.optionIndex,
		&arguments.kernelParameters.optionType,
		&arguments.kernelParameters.spotPrice,
		&arguments.kernelParameters.strikePrice,
		&arguments.kernelParameters.riskFreeInterestRate,
		&arguments.kernelParameters.volatilityDistributionSamples,
		&arguments.kernelParameters.volatilityDistributionSamplesCount,
		&arguments.kernelParameters.optionMaturityTime
	);

	/*
	 *	Allocate memory for the monteCarloOutputSamples array.
	 */
	if (arguments.common.isMonteCarloMode)
	{
		monteCarloOutputSamples =
			(double *) checkedMalloc(
				arguments.common.numberOfMonteCarloIterations * sizeof(double),
				__FILE__,
				__LINE__
			);
	}

	/*
	 *	Start timing.
	 */
	if (arguments.common.isTimingEnabled)
	{
		start = clock();
	}

	/*
	 *	Dispatch to the mode-specific kernel. The Monte Carlo loop lives
	 *	inside `calculateOutputMonteCarlo()`. UxHw mode runs a single
	 *	distributional evaluation inside `calculateOutputUxHw()`. Only
	 *	the native build (`MONTE_CARLO_BUILD`) has the Monte Carlo kernel.
	 */
#ifdef MONTE_CARLO_BUILD
	if (arguments.common.isMonteCarloMode)
	{
		calculateOutputMonteCarlo(
			&arguments.kernelParameters,
			arguments.common.numberOfMonteCarloIterations,
			outputVariables,
			monteCarloOutputSamples
		);

		/*
		 *	Approximate the cost of the third phase of Monte Carlo
		 *	(post-processing), by calculating the mean and variance.
		 */
		MeanAndVariance meanAndVariance = calculateMeanAndVarianceOfDoubleSamples(monteCarloOutputSamples, arguments.common.numberOfMonteCarloIterations);
		outputVariables[kOutputDistributionIndexOptionPrice] = meanAndVariance.mean;
	}
	else
#endif
	{
		calculateOutputUxHw(&arguments.kernelParameters, outputVariables);
	}

	/*
	 *	Stop timing.
	 */
	if (arguments.common.isTimingEnabled)
	{
		end                 = clock();
		cpuTimeUsedSeconds  = ((double) (end - start)) / CLOCKS_PER_SEC;
	}

	/*
	 *	Print the results (either in JSON or standard output format).
	 */
	if (!arguments.common.isOutputJSONMode)
	{
		printHumanConsumableOutput(
			&arguments.common,
			kOutputDistributionIndexMax,
			outputVariables,
			outputVariableNames,
			outputVariableNames,
			monteCarloOutputSamples,
			outputVariableTypes
		);
	}
	else
	{
		printJSONFormattedOutput(
			&arguments.common,
			monteCarloOutputSamples,
			outputVariables,
			outputVariableNames,
			kOutputDistributionIndexMax,
			"PARSEC Black-Scholes Options Pricing Benchmark",
			outputVariableTypes
		);
	}

	/*
	 *	Print timing result.
	 */
	if (arguments.common.isTimingEnabled)
	{
		printf("\nCPU time used: %lf seconds\n", cpuTimeUsedSeconds);
	}

	/*
	 *	Write output data.
	 */
	if (arguments.common.isWriteToFileEnabled)
	{
		if (writeOutputDoubleDistributionsToCSV(
				arguments.common.outputFilePath,
				outputVariables,
				outputVariableNames,
				kOutputDistributionIndexMax
		))
		{
			return kCommonConstantReturnTypeError;
		}
	}

	/*
	 *	Save Monte carlo outputs in an output file
	 */
	if (arguments.common.isMonteCarloMode)
	{
		saveMonteCarloDoubleDataToDataDotOutFile(
			monteCarloOutputSamples, (uint64_t) (cpuTimeUsedSeconds * 1000000),
			arguments.common.numberOfMonteCarloIterations
		);

		free(monteCarloOutputSamples);
	}

	free(arguments.kernelParameters.volatilityDistributionSamples);

#ifdef NO_OS_AVAILABLE
	returnZeroNoOS();
#else

	return 0;

#endif
}
