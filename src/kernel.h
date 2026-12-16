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

#pragma once

#include <stddef.h>
#include "parsec.h"

typedef enum
{
	kOutputDistributionIndexOptionPrice = 0,
	kOutputDistributionIndexMax,
} OutputDistributionIndex;

/**
 *	@brief	Inputs consumed by the kernels. `main()` populates it from the
 *		PARSEC input files (before timing starts), so the kernels do not
 *		depend on the command-line argument struct and do no file I/O.
 */
typedef struct
{
	double                  spotPrice;                                  /* The spot price of the asset. */
	double                  strikePrice;                                /* The strike price of the asset. */
	double                  riskFreeInterestRate;                       /* The risk-free interest rate of the asset. */
	double *                volatilityDistributionSamples;              /* The samples for the volatility distribution. */
	size_t                  volatilityDistributionSamplesCount;         /* The number of samples to use for the volatility distribution. */
	double                  optionMaturityTime;                         /* The option maturity time. */
	PARSECblackScholesConst optionType;                                 /* The type of the option. Either put or call option. */
} KernelParameters;

/**
 *	@brief	UxHw-mode calculation kernel. Calculates the option price once, using
 *		distributional arithmetic. Writes the result to `outputVariables`.
 *
 *	@param	parameters		: The kernel inputs.
 *	@param	outputVariables		: A pointer to the array, where output is stored.
 *	@return	double			: Returns the option price.
 */
double
calculateOutputUxHw(
	const KernelParameters *    parameters,
	double *                    outputVariables);

#ifdef MONTE_CARLO_BUILD
/**
 *	@brief	Monte Carlo calculation kernel. Runs `numberOfMonteCarloIterations`
 *		iterations and writes the samples to `monteCarloOutputSamples` and
 *		their mean to `outputVariables`.
 *
 *	@param	parameters			: The kernel inputs.
 *	@param	numberOfMonteCarloIterations	: The number of Monte Carlo iterations.
 *	@param	outputVariables			: A pointer to the array, where output is stored.
 *	@param	monteCarloOutputSamples		: A pointer to the array where Monte Carlo samples are stored.
 *	@return	double				: Returns the mean option price.
 */
double
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);
#endif
