#pragma once
#include "Particle.h"
#include <cassert>
class ForceGenerator
{
public:
	ForceGenerator() = default;
	virtual ~ForceGenerator() {
		assert(forceRegistrations == 0 && "ForceGenerator destroyed while still registered in a ForceRegistry");
	}

	ForceGenerator(const ForceGenerator&) = delete;
	ForceGenerator& operator=(const ForceGenerator&) = delete;

	virtual void tick(double dt) { PX_UNUSED(dt); }
	virtual void updateForce(Particle* p) = 0;

private:
	friend class ForceRegistry;

	int forceRegistrations = 0;
};
