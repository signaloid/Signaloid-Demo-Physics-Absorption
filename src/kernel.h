/*
 *	Copyright (c) 2023-2026, Signaloid.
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

/*
 *	Simulation constants. Lengths are in meters and energies in MeV.
 *	`kPartitionSize` is the number of steps the concrete block is divided
 *	into, so each step is `concreteLength / kPartitionSize` long.
 */
typedef enum
{
	kPartitionSize = 100,
} AbsorptionIntConstant;

#define kProtonMass                         (938.3)
#define kElectronMass                       (0.511)
#define kZconcrete                          (11)
#define kIconcrete                          (0.000286)
#define kCollisionProbabilityDensityPerL    (50)
#define kLowerBoundOnInelasticEnergyLoss    (0.7)
#define kFudgeFactor1                       (0.15 * kZconcrete)
#define kFudgeFactor2                       (2 * kElectronMass / kIconcrete)

/*
 *	The probability of an inelastic collision in one step is
 *	`kCollisionProbabilityDensityPerL * concreteLength / kPartitionSize`. It
 *	must not exceed 1, which bounds the concrete length.
 */
#define kMaximumConcreteLength ((double) kPartitionSize / kCollisionProbabilityDensityPerL)

typedef enum
{
	kOutputDistributionIndexEnergyAbsorbed = 0,
	kOutputDistributionIndexMax,
} OutputDistributionIndex;

/**
 *	@brief	Model parameters consumed by the kernels. The caller populates it
 *		from the command-line arguments, so the kernels do not depend on
 *		the demo's `CommandLineArguments`.
 */
typedef struct
{
	double  initialEnergy;  /* Initial proton energy (MeV). */
	double  concreteLength; /* Length of the concrete block (m). */
} KernelParameters;

/**
 *	@brief	Energy the proton deposits in the concrete block on one pass,
 *		written once against the UxHw API. The block is divided into
 *		`kPartitionSize` steps. In each step the proton loses energy
 *		according to the Bethe-Bloch formula and has an inelastic collision
 *		with probability `kCollisionProbabilityDensityPerL` per unit length,
 *		which keeps a `Uniform(kLowerBoundOnInelasticEnergyLoss, 1)` fraction
 *		of its energy. On a Signaloid core the result is the full
 *		distribution. In a native build the compatibility layer returns one
 *		sample per UxHw call, so the result is one sample.
 *
 *	@param	parameters	: Model parameters (initial proton energy and concrete block length).
 *	@return	double		: The energy absorbed by the concrete block (MeV).
 */
double
energyAbsorbed(const KernelParameters * parameters);

/**
 *	@brief	UxHw-mode calculation kernel. Computes the energy absorbed using
 *		distributional arithmetic on a single evaluation. Writes the result
 *		into `outputVariables` and `monteCarloOutputSamples[0]`.
 *
 *	@param	parameters		: Model parameters (initial proton energy and concrete block length).
 *	@param	outputSelect		: Output to compute, or `kOutputDistributionIndexMax` for all outputs. The demo has a single output, so both compute it.
 *	@param	outputVariables		: Array of size `kOutputDistributionIndexMax` to fill.
 *	@param	monteCarloOutputSamples	: Single-element array for the distributional result.
 *	@return	double			: Returns the energy absorbed.
 */
double
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);

/**
 *	@brief	Monte Carlo calculation kernel. Runs
 *		`numberOfMonteCarloIterations` independent evaluations into
 *		`monteCarloOutputSamples`. Writes the last sample into
 *		`outputVariables`.
 *
 *	@param	parameters			: Model parameters (initial proton energy and concrete block length).
 *	@param	outputSelect			: Output to compute. Must be a single output.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo iterations to run.
 *	@param	outputVariables			: Array of size `kOutputDistributionIndexMax` to fill.
 *	@param	monteCarloOutputSamples		: Array of `numberOfMonteCarloIterations` doubles, filled with samples.
 *	@return	double				: Returns the last sample of the energy absorbed.
 */
double
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);
