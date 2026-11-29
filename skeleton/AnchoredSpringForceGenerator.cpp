#include "AnchoredSpringForceGenerator.h"

AnchoredSpringForceGenerator::AnchoredSpringForceGenerator(float _k, float restingL, const Vector3D& anchorP, Particle* attached, float anchorTotalSize, Vector4 color, float dampingRat) : SpringForceGenerator(_k, restingL, nullptr, attached, dampingRat)
{
	const float halfSize = anchorTotalSize * 0.5f;
	anchor = std::make_unique<Particle>(anchorP, Vector3D(), 1.0f, physx::PxBoxGeometry(halfSize, halfSize, halfSize), color);
	anchor->setStatic(true);
	endA = anchor.get();
}
