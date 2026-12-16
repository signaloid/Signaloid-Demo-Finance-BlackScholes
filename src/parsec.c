/*
 *	Copyright (c) 2024-2026, Signaloid.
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

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include <inttypes.h>
#include <string.h>
#include "parsec.h"
#include "common.h"
#include "loadDoubleSamplesFromPath.h"

#ifdef NO_OS_AVAILABLE
#include "black-scholes-no-os-inputs.h"
#endif

void
readPARSECInputs(
	size_t *                    numberOfOptions,
	size_t                      whichOptionToCalculate,
	PARSECblackScholesConst *   optionType,
	double *                    spotPrice,
	double *                    strikePrice,
	double *                    riskFreeInterestRate,
	double **                   volatilityDistributionSamples,
	size_t *                    volatilityDistributionSamplesCount,
	double *                    optionMaturityTime)
{
	OptionData * blackScholesOptionConfigData;
#ifndef NO_OS_AVAILABLE
	FILE *  file;
	int     rv;

	file = fopen(kPARSECblackScholesConstInputFileString, "r");

	if (file == NULL)
	{
		printf("ERROR: Unable to open file `%s'.\n", kPARSECblackScholesConstInputFileString);
		exit(EXIT_FAILURE);
	}

	rv = fscanf(file, "%zi", numberOfOptions);

	if (rv != 1)
	{
		printf("ERROR: Unable to read from file `%s'.\n", kPARSECblackScholesConstInputFileString);
		fclose(file);
		exit(EXIT_FAILURE);
	}
#else
	/*
	 *	The no-OS build may have no file system, so use the compiled-in inputs.
	 */
	*numberOfOptions = kNoOSInputsNumberOfOptions;
#endif

	if (whichOptionToCalculate >= (*numberOfOptions))
	{
		fprintf(
			stderr, "Option index (--option-index) %zu is not below the number of options in the input file: %zu\n", whichOptionToCalculate,
			*numberOfOptions
		);
#ifndef NO_OS_AVAILABLE
		fclose(file);
#endif
		exit(EXIT_FAILURE);
	}

	/*
	 *	Allocate memory for the option data.
	 */
	blackScholesOptionConfigData = (OptionData *) checkedMalloc(
		*numberOfOptions * sizeof(OptionData),
		__FILE__,
		__LINE__
	);

	/*
	 *	For distributional analysis, we load in a fixed volatility distribution.
	 */
#ifndef NO_OS_AVAILABLE
	loadDoubleSamplesFromPath(
		kPARSECblackScholesConstVolatilityDistributionFilePath,
		volatilityDistributionSamples,
		volatilityDistributionSamplesCount
	);
#else
	*volatilityDistributionSamplesCount = kNoOSInputsVolatilityDistributionSamplesCount;
	*volatilityDistributionSamples      = checkedMalloc(
		sizeof(noOSInputsVolatilityDistributionSamples),
		__FILE__,
		__LINE__
	);
	memcpy(*volatilityDistributionSamples, noOSInputsVolatilityDistributionSamples, sizeof(noOSInputsVolatilityDistributionSamples));
#endif

#ifdef NO_OS_AVAILABLE
	blackScholesOptionConfigData[0] = noOSInputsOption;
#else

	for (size_t i = 0; i < (*numberOfOptions); i++)
	{
		rv = fscanf(
			file,
			"%lf %lf %lf %lf %lf %lf %c %lf %lf",
			&blackScholesOptionConfigData[i].s,
			&blackScholesOptionConfigData[i].strikePrice,
			&blackScholesOptionConfigData[i].r,
			&blackScholesOptionConfigData[i].divq,
			&blackScholesOptionConfigData[i].v,
			&blackScholesOptionConfigData[i].t,
			&blackScholesOptionConfigData[i].OptionType,
			&blackScholesOptionConfigData[i].divs,
			&blackScholesOptionConfigData[i].DGrefval
		);

		/*
		 *	Check if scanf has correctly read all 9 values.
		 */
		if (rv != 9)
		{
			printf("ERROR: Unable to read from file `%s'.\n", kPARSECblackScholesConstInputFileString);
			fclose(file);
			exit(EXIT_FAILURE);
		}
	}

	rv = fclose(file);

	if (rv != 0)
	{
		printf("ERROR: Unable to close file `%s'.\n", kPARSECblackScholesConstInputFileString);
		exit(EXIT_FAILURE);
	}
#endif

	*optionType =
		(blackScholesOptionConfigData[whichOptionToCalculate].OptionType ==
		 'P') ? kPARSECblackScholesConstOptionTypePut : kPARSECblackScholesConstOptionTypeCall;
	*spotPrice              = blackScholesOptionConfigData[whichOptionToCalculate].s;
	*strikePrice            = blackScholesOptionConfigData[whichOptionToCalculate].strikePrice;
	*riskFreeInterestRate   = blackScholesOptionConfigData[whichOptionToCalculate].r;

	/*
	 *	We don't set volatility here. At the point of calculating the option price,
	 *	we override the volatility standard deviation with the distribution
	 *	read from `kPARSECblackScholesConstVolatilityDistributionFilePath`.
	 */
	*optionMaturityTime = blackScholesOptionConfigData[whichOptionToCalculate].t;

	free(blackScholesOptionConfigData);

	return;
}

double
cumulativeNormalDistributionFunction(double inputX)
{
	double  outputX;
	double  xInput;
	double  xNPrimeofX;
	double  expValues;
	double  xK2;
	double  xK2_2;
	double  xK2_3;
	double  xK2_4;
	double  xK2_5;
	double  xLocal;
	double  xLocal_1;
	double  xLocal_2;
	double  xLocal_3;

	/*
	 *	The polynomial approximation below holds for non-negative inputs.
	 *	The original PARSEC code negates a negative `inputX` and returns
	 *	`1 - N(-inputX)`. That branch would test an uncertain value (d1 and
	 *	d2 carry the volatility distribution), so evaluate the polynomial
	 *	at `|inputX|` and apply N(-x) = 1 - N(x) without branching, using
	 *	`copysign()` (see the end of the function).
	 */
	xInput = fabs(inputX);

	/*
	 *	Compute NPrimeX term common to both four & six decimal accuracy calcs
	 */
	expValues   = exp(-0.5f * xInput * xInput);
	xNPrimeofX  = expValues;
	xNPrimeofX  = xNPrimeofX * inv_sqrt_2xPI;

	xK2     = 0.2316419 * xInput;
	xK2     = 1.0 + xK2;
	xK2     = 1.0 / xK2;
	xK2_2   = xK2 * xK2;
	xK2_3   = xK2_2 * xK2;
	xK2_4   = xK2_3 * xK2;
	xK2_5   = xK2_4 * xK2;

	xLocal_1    = xK2 * 0.319381530;
	xLocal_2    = xK2_2 * (-0.356563782);
	xLocal_3    = xK2_3 * 1.781477937;
	xLocal_2    = xLocal_2 + xLocal_3;
	xLocal_3    = xK2_4 * (-1.821255978);
	xLocal_2    = xLocal_2 + xLocal_3;
	xLocal_3    = xK2_5 * 1.330274429;
	xLocal_2    = xLocal_2 + xLocal_3;

	xLocal_1    = xLocal_2 + xLocal_1;
	xLocal      = xLocal_1 * xNPrimeofX;
	xLocal      = 1.0 - xLocal;

	/*
	 *	`xLocal` is N(|inputX|), which is 0.5 or more. For a negative
	 *	`inputX`, 0.5 - (xLocal - 0.5) = 1 - xLocal = N(inputX). Both
	 *	subtractions are exact in floating point for xLocal in [0.5, 1],
	 *	so for a point value this matches the original branch bit for bit.
	 */
	outputX = 0.5 + copysign(xLocal - 0.5, inputX);

	return outputX;
}

double
blackScholesEqEuroNoDiv(
	double  spotPrice,
	double  strikePrice,
	double  riskFreeInterestRate,
	double  volatility,
	double  optionMaturityTime,
	int     optionType)
{
	double optionPrice;

	/*
	 *	This use of local copies is from the original PARSEC/Intel code :-(
	 *
	 *	local private working variables for the calculation
	 */
	double  xRiskFreeRate;
	double  xVolatility;
	double  xTime;
	double  xSqrtTime;

	double  logValues;
	double  xLogTerm;
	double  xD1;
	double  xD2;
	double  xPowerTerm;
	double  xDen;
	double  d1;
	double  d2;
	double  futureValueX;
	double  cndfOfD1;
	double  cndfOfD2;
	double  negCndfOfD1;
	double  negCndfOfD2;

	xRiskFreeRate   = riskFreeInterestRate;
	xVolatility     = volatility;

	xTime       = optionMaturityTime;
	xSqrtTime   = sqrt(xTime);

	logValues   = log(spotPrice / strikePrice);
	xLogTerm    = logValues;

	xPowerTerm  = xVolatility * xVolatility;
	xPowerTerm  = xPowerTerm * 0.5;

	xD1 = xRiskFreeRate + xPowerTerm;
	xD1 = xD1 * xTime;
	xD1 = xD1 + xLogTerm;

	xDen    = xVolatility * xSqrtTime;
	xD1     = xD1 / xDen;
	xD2     = xD1 - xDen;

	d1  = xD1;
	d2  = xD2;

	cndfOfD1    = cumulativeNormalDistributionFunction(d1);
	cndfOfD2    = cumulativeNormalDistributionFunction(d2);

	futureValueX = strikePrice * (exp(-(riskFreeInterestRate) * (optionMaturityTime)));

	if (optionType == kPARSECblackScholesConstOptionTypeCall)
	{
		optionPrice = (spotPrice * cndfOfD1) - (futureValueX * cndfOfD2);
	}
	else
	{
		negCndfOfD1 = (1.0 - cndfOfD1);
		negCndfOfD2 = (1.0 - cndfOfD2);
		optionPrice = (futureValueX * negCndfOfD2) - (spotPrice * negCndfOfD1);
	}

	return optionPrice;
}
