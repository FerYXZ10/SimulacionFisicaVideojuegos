#pragma once
#include "SpringForceGenerator.h"
#include <memory>
class AnchoredSpringForceGenerator : public SpringForceGenerator
{
public:
	AnchoredSpringForceGenerator(float _k, float restingL, const Vector3D& anchorP, Particle* attached, float anchorTotalSize = 1.0f, Vector4 color = Vector4(0.0f, 0.0f, 1.0f, 1.0f), float dampingRat = 0.025f);

private:
	std::unique_ptr<Particle> anchor;
};
