#include "ExplosionForceGenerator.h"
#include <cmath>

namespace {
	constexpr double LIFETIME_IN_TAUS = 4.0;
}

ExplosionForceGenerator::ExplosionForceGenerator(const Vector3D& center, float rad, float _k, float tau) noexcept : center(center), radius(rad), k(_k), tau(tau), radiusSq(rad * rad) {}

Vector3D ExplosionForceGenerator::computeExplosionForce(const Vector3D& position, double elapsed) const noexcept {
	const Vector3D rel = position - center;
	const float rSq = rel.dot(rel);

	if (rSq < 1e-6f) {
		return Vector3D(0.0f, 0.0f, 0.0f);
	}

	const float factor1 = k / rSq;
	const float factor2 = static_cast<float>(std::exp(-elapsed / tau));

	return rel * factor1 * factor2;
}

void ExplosionForceGenerator::tick(double dt) noexcept {
	elapsedTime += dt;
}

void ExplosionForceGenerator::reset() noexcept {
	elapsedTime = 0.0;
}

bool ExplosionForceGenerator::isFinished() const noexcept {
	return elapsedTime > LIFETIME_IN_TAUS * tau;
}

void ExplosionForceGenerator::updateForce(Particle* p) noexcept {

	if (isFinished()) {
		return;
	}

	const Vector3D toCenter = p->getPosition() - center;
	if (toCenter.dot(toCenter) > radiusSq) {
		return;
	}

	p->addForce(computeExplosionForce(p->getPosition(), elapsedTime));
}