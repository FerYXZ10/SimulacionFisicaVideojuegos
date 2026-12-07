#include "GravityForceGenerator.h"

GravityForceGenerator::GravityForceGenerator(const Vector3D& g) noexcept : gravity(g) {}

void GravityForceGenerator::updateForce(Particle* p) noexcept {
	p->addForce(gravity * p->getMass());
}

const Vector3D& GravityForceGenerator::getGravity() const noexcept {
	return gravity;
}
