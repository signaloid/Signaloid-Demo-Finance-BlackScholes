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

#pragma once

#include <stddef.h>

typedef enum
{
	kPARSECblackScholesConstOptionTypeCall  = 0,
	kPARSECblackScholesConstOptionTypePut   = 1,
} PARSECblackScholesConst;

/*
 *	These files contain the configuration and inputs of the benchmark.
 *	readPARSECInputs function reads from them.
 */
#define kPARSECblackScholesConstInputFileString                 "in_16.txt"
#define kPARSECblackScholesConstVolatilityDistributionFilePath  "AAPL-10yr-5DayClosingPriceDistribution-standardDeviations.txt"

/*
 *	Cumulative Normal Distribution Function
 *	See Hull, Section 11.8, P.243-244
 */
#define inv_sqrt_2xPI 0.39894228040143270286

typedef struct
{
	double  s;              /* spot price */
	double  strikePrice;    /* strikePrice price */
	double  r;              /* risk-free interest rate */
	double  divq;           /* dividend risk-free interest rate */
	double  v;              /* volatility */
	double  t;              /* time to maturity in years (1yr = 1.0, 6mos = 0.5, ...) */
	char    OptionType;     /* Option type.  "P"=PUT, "C"=CALL */
	double  divs;           /* dividend vals (not used in this test) */
	double  DGrefval;       /* DerivaGem Reference Value */
} OptionData;

/**
 *	@brief	Reads all necessary inputs of for PARSEC and writes the values to the corresponding
 *		variable pointer. For `volatility`, it reads a number of samples. Based on code originally from PARSEC.
 *		Minimally cleaned up to preserve human-comparability.
 *
 *	@param	numberOfOptions				: The number of options to read
 *	@param	whichOptionToCalculate			: An array index corresponding to the security model's option to calculate
 *	@param	optionType				: The type of the option to be calculated. Can be call or put option.
 *	@param	spotPrice				: A pointer to the spot price of the asset.
 *	@param	strikePrice				: A pointer to the strike price of the asset.
 *	@param	riskFreeInterestRate			: A pointer to the risk-free interest rate of the asset.
 *	@param	volatilityDistributionSamples		: A pointer to the array of volatility samples.
 *	@param	volatilityDistributionSamplesCount	: A pointer to the number of volatility samples.
 *	@param	optionMaturityTime			: A pointer to the option maturity time.
 */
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
	double *                    optionMaturityTime);

/**
 *	@brief	Calculates either the put or the call option price using the Black-Scholes.
 *		formula.
 *
 *	@param	spotPrice		: The spot price of an asset.
 *	@param	strikePrice		: The strike price of an asset.
 *	@param	riskFreeInterestRate	: The risk-free interest rate.
 *	@param	volatility		: The volatility of the asset.
 *	@param	optionMaturityTime	: The option maturity time.
 *	@param	optionType		: `optionTyp` dictates which output the function calculates.
 *	@return	double			: Based on `optionType`, returns either the call or put option price.
 */
double
blackScholesEqEuroNoDiv(
	double  spotPrice,
	double  strikePrice,
	double  riskFreeInterestRate,
	double  volatility,
	double  optionMaturityTime,
	int     optionType);

/**
 *	@brief	Cumulative Normal Distribution Function (CNDF)
 *
 *	@param	inputX	: The input value of the function
 *	@return	double	: Returns the CNDF of `inputX`
 */
double
cumulativeNormalDistributionFunction(double inputX);
