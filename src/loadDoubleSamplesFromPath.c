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

#include <stdio.h>
#include <stdlib.h>
#include "common.h"
#include <uxhw.h>

void
loadDoubleSamplesFromPath(
	const char *    filename,
	double * *      volatilityDistributionSamples,
	size_t *        volatilityDistributionSamplesCount)
{
	FILE *  fp;
	int     rv;

	fp = fopen(filename, "r");

	if (fp == NULL)
	{
		perror("error: could not open input file");
		exit(EXIT_FAILURE);
	}

	rv = fscanf(fp, "%zu\n", volatilityDistributionSamplesCount);

	if (rv != 1)
	{
		printf("ERROR: Unable to read from file `%s'.\n", filename);
		fclose(fp);
		exit(EXIT_FAILURE);
	}

	*volatilityDistributionSamples = checkedMalloc(
		(*volatilityDistributionSamplesCount) * sizeof(double),
		__FILE__,
		__LINE__
	);

	for (size_t i = 0; i < *volatilityDistributionSamplesCount; i++)
	{
		rv = fscanf(fp, "%lf\n", &(*volatilityDistributionSamples)[i]);

		if (rv != 1)
		{
			printf("ERROR: Unable to read from file `%s'.\n", filename);
			fclose(fp);
			exit(EXIT_FAILURE);
		}
	}

	if (fclose(fp) != 0)
	{
		perror("warning: could not close input file");
	}

	return;
}
