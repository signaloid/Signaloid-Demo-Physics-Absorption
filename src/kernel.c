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

#include <math.h>
#include <stddef.h>
#include <uxhw.h>
#include "kernel.h"
#include "kernel-uxhw.h"
#include "kernel-monte-carlo.h"

/**
 *	@brief	Stopping power of the concrete for a proton, from a simplified
 *		Bethe-Bloch formula. `betaSquared` is the relativistic
 *		`1 - (m / (E + m))^2`. Below the speed at which the logarithm
 *		reaches zero, the formula no longer applies and the stopping power
 *		is zero. Flooring `betaSquared` there, rather than branching,
 *		keeps the UxHw path free of branches on uncertain values.
 *
 *	@param	energy	: Proton kinetic energy (MeV).
 *	@return	double	: Energy loss per unit length.
 */
static double
betheBloch(double energy)
{
	double  betaSquared = fmax(1 - pow(kProtonMass / (energy + kProtonMass), 2), 1 / kFudgeFactor2);
	double  dEdx        = (kFudgeFactor1 / betaSquared) * log(kFudgeFactor2 * betaSquared);

	return dEdx;
}

/**
 *	@brief	The model behind `energyAbsorbed()`, with the parameters passed
 *		by value.
 *
 *	@param	initialEnergy	: Initial proton energy (MeV).
 *	@param	concreteLength	: Length of the concrete block (m).
 *	@return	double		: The energy absorbed by the concrete block (MeV).
 */
static double
energyAbsorbedInBlock(double initialEnergy, double concreteLength)
{
	double  energy  = initialEnergy;
	double  dx      = concreteLength / kPartitionSize;
	double  inelasticCollisionProbability = dx * kCollisionProbabilityDensityPerL;

	for (int i = 0; i < kPartitionSize; i++)
	{
		double  dEdx    = betheBloch(energy);
		double  dE      = fmaxf(dEdx * dx, 0);

		/*
		 *	The proton cannot lose more energy than it has.
		 */
		energy = fmax(energy - dE, 0);

		/*
		 *	With probability `inelasticCollisionProbability` the proton
		 *	has an inelastic collision and keeps a uniformly distributed
		 *	fraction of its energy.
		 */
		energy = UxHwDoubleMixture(
			energy,
			energy * UxHwFloatUniformDist(kLowerBoundOnInelasticEnergyLoss, 1),
			1 - inelasticCollisionProbability
		);
	}

	return initialEnergy - energy;
}

double
energyAbsorbed(const KernelParameters * parameters)
{
	return energyAbsorbedInBlock(parameters->initialEnergy, parameters->concreteLength);
}

double
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples)
{
	/*
	 *	The demo has a single output, which is computed whether it is
	 *	selected on its own or as part of all outputs.
	 */
	(void) outputSelect;

	outputVariables[kOutputDistributionIndexEnergyAbsorbed] = energyAbsorbedUxHw(parameters);
	monteCarloOutputSamples[0] = outputVariables[kOutputDistributionIndexEnergyAbsorbed];

	return monteCarloOutputSamples[0];
}

double
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples)
{
	outputVariables[outputSelect] = sampleEnergyAbsorbedMonteCarlo(
		parameters,
		numberOfMonteCarloIterations,
		monteCarloOutputSamples
	);

	return outputVariables[outputSelect];
}
