#include "WindForceGenerator.h"
#include <algorithm>

WindForceGenerator::WindForceGenerator(const Vector3D& windV, float _k1, float _k2PerArea, const Vector3D& center, float radius) noexcept : windVel(windV), k1(_k1), k2PerArea(_k2PerArea), influenceCenter(center), influenceRadiusSq(radius * radius) {}

void WindForceGenerator::tick(double dt) noexcept {
	stepDt = dt;
}

void WindForceGenerator::updateForce(Particle* p) {

	const Vector3D toCenter = p->getPosition() - influenceCenter;
	if (toCenter.dot(toCenter) > influenceRadiusSq) {
		return;
	}

	// F = k1 * (v_v - v) + k2 * |v_v - v| * (v_v - v) = (k1 + k2 * |v_v - v|) * (v_v - v)
	const Vector3D relativeVel = computeWindVel(p->getPosition()) - p->getVel();
	const float k2 = k2PerArea * p->getCrossSectionArea();
	float dragCoefficient = k1 + k2 * relativeVel.magnitude();

	// Igual que en la flotación: con un coeficiente mayor que m / dt, la partícula pasaría de largo la velocidad del viento en un paso
	if (stepDt > 0.0) {
		dragCoefficient = std::min<float>(dragCoefficient, p->getMass() / static_cast<float>(stepDt));
	}
	p->addForce(relativeVel * dragCoefficient);

}

void WindForceGenerator::setWindVel(const Vector3D& windV) noexcept {
	windVel = windV;
}

Vector3D WindForceGenerator::computeWindVel(const Vector3D& position) const noexcept {
	PX_UNUSED(position);
	return windVel;
}
