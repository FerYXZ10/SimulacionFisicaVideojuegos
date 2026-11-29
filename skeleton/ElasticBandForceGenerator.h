#pragma once
#include "SpringForceGenerator.h"
class ElasticBandForceGenerator : public SpringForceGenerator
{
public:
	using SpringForceGenerator::SpringForceGenerator;

	bool isActive(float len) const noexcept override;
};

