#include "VortexForceGenerator.h"

namespace {
	constexpr float VORTEX_LIFT = 50.0f; // Término 50 - (y - y_c) de la ecuación del torbellino vista en clase
}

VortexForceGenerator::VortexForceGenerator(const Vector3D& cent, float radius, float str, float _k1, float _k2PerArea) noexcept : WindForceGenerator(Vector3D(0.0f, 0.0f, 0.0f), _k1, _k2PerArea, cent, radius), strength(str) {}

Vector3D VortexForceGenerator::computeWindVel(const Vector3D& position) const noexcept {
	// Ecuación de clase: v = K * (-(z - z_c), 50 - (y - y_c), x - x_c)
	const Vector3D rel = position - influenceCenter;

	return Vector3D(-strength * rel.z, strength * (VORTEX_LIFT - rel.y), strength * rel.x);
}
