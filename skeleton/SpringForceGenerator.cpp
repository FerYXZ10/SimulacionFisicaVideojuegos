#include "SpringForceGenerator.h"

namespace {
	constexpr float MIN_K = 0.1f;
	constexpr float MIN_LENGTH = 1e-6f;
}

SpringForceGenerator::SpringForceGenerator(float _k, float restingL, Particle* a, Particle* b, float dampingRat) noexcept : k(std::max<float>(_k, MIN_K)), restingLength(restingL), endA(a), endB(b), dampingRatio(std::max<float>(dampingRat, 0.0f)) {}

void SpringForceGenerator::updateForce(Particle* p) {
	const Particle* other = otherEnd(p);
	if (other == nullptr || p->getStatic() || p->getMass() <= 0.0f) {
		return;
	}

	const Vector3D d = p->getPosition() - other->getPosition();
	const float currentLength = d.magnitude();
	if (currentLength < MIN_LENGTH || !isActive(currentLength)) {
		return;
	}

	const Vector3D dir = d / currentLength;

	const float elasticForce = -k * (currentLength - restingLength);

	const float mEff = other->getStatic() ? p->getMass() : (p->getMass() * other->getMass()) / (p->getMass() + other->getMass());
	const float b = dampingRatio * criticalDamping(mEff);
	const Vector3D relativeVel = p->getVel() - other->getVel();

	p->addForce(elasticForce * dir - b * relativeVel);
}

float SpringForceGenerator::getK() const noexcept {
	return k;
}

void SpringForceGenerator::setK(float _k) noexcept {
	k = std::max<float>(_k, MIN_K);
}

float SpringForceGenerator::getDampingRatio() const noexcept {
	return dampingRatio;
}

void SpringForceGenerator::setDampingRatio(float ratio) noexcept {
	dampingRatio = std::max<float>(ratio, 0.0f);
}

Particle* SpringForceGenerator::getEndA() const noexcept {
	return endA;
}

Particle* SpringForceGenerator::getEndB() const noexcept {
	return endB;
}

Particle* SpringForceGenerator::otherEnd(const Particle* p) const noexcept {
	if (p == endA) {
		return endB;
	}
	if (p == endB) {
		return endA;
	}
	return nullptr;
}

float SpringForceGenerator::criticalDamping(float mEff) const noexcept {
	return 2.0f * std::sqrt(std::abs(k * mEff));
}

bool SpringForceGenerator::isActive(float len) const {
	PX_UNUSED(len);
	return true;
}
