#include "Projectile.h"
#include <cassert>

Projectile::Projectile(Vector3D Pos, Vector3D Vel, float Damping, const physx::PxGeometry& Geo, Vector4 Color, float SimulatedVel, float RealMass, float RealGravity) : Particle(Pos, Vel, Damping, Geo, Color), realMass(RealMass), simulatedMass(RealMass), realGravity(RealGravity), simulatedGravity(RealGravity), realVel(Vel.magnitude()), simulatedVel(SimulatedVel) {
	assert(realMass > 0.0f && "Projectile real mass must be positive");
	assert(simulatedVel > 0.0f && "Projectile simulated velocity must be positive");

	updateSimulatedValues();

	vel = (realVel > 0.0f) ? Vel.normalized() * simulatedVel : Vector3D(0.0f, 0.0f, 0.0f);
}

Projectile::Projectile(Vector3D Pos, Vector3D Vel, float Damping, float SimulatedVel, float RealMass, float RealGravity) : Projectile(Pos, Vel, Damping, physx::PxSphereGeometry(1.0f), Vector4(0.0f, 1.0f, 1.0f, 1.0f), SimulatedVel, RealMass, RealGravity) {}

void Projectile::setRealVel(float speed) noexcept {
	realVel = speed;
	updateSimulatedValues();
	vel = vel.normalized() * simulatedVel;
}

float Projectile::getSimulatedGravity() const noexcept {
	return simulatedGravity;
}

void Projectile::updateSimulatedValues() noexcept {
	simulatedMass = computeSimulatedMass(realVel, simulatedVel, realMass);
	simulatedGravity = computeSimulatedGravity(realVel, simulatedVel, realGravity);

	setMass(simulatedMass);
}

namespace {
	float velocityRatio(float realVel, float simVel) noexcept {
		return (realVel > 0.0f && simVel > 0.0f) ? realVel / simVel : 1.0f;
	}
}

float Projectile::computeSimulatedMass(float realVel, float simVel, float realMass) noexcept {
	const float ratio = velocityRatio(realVel, simVel);
	return realMass * ratio * ratio;
}

float Projectile::computeSimulatedGravity(float realVel, float simVel, float realGravity) noexcept {
	const float ratio = velocityRatio(realVel, simVel);
	return realGravity / (ratio * ratio);
}
