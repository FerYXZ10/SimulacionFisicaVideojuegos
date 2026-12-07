#include "BuoyancyForceGenerator.h"
#include "GravityForceGenerator.h"
#include <algorithm>
#include <limits>

namespace {
	constexpr float MIN_SIZE = 1e-3f;
	constexpr float SURFACE_HALF_THICKNESS = 0.05f;
}

BuoyancyForceGenerator::BuoyancyForceGenerator(const GravityForceGenerator& _gravity, float surfaceY, float density, float dragK1PerArea, float dragK2PerArea, float surfaceHalfSize, float liquidDepth, Vector4 surfaceColor, Vector4 liquidColor) : gravity(&_gravity), liquidDensity(std::max<float>(density, 0.0f)), liquidDragK1PerArea(std::max<float>(dragK1PerArea, 0.0f)), liquidDragK2PerArea(std::max<float>(dragK2PerArea, 0.0f)) {
	const float halfSize = std::max<float>(surfaceHalfSize, MIN_SIZE);
	const float halfDepth = std::max<float>(liquidDepth, MIN_SIZE) * 0.5f;

	liquidSurface = std::make_unique<Particle>(Vector3D(0.0f, surfaceY, 0.0f), Vector3D(), 1.0f, physx::PxBoxGeometry(halfSize, SURFACE_HALF_THICKNESS, halfSize), surfaceColor);
	liquidSurface->setStatic(true);

	// Su cara de arriba coincide con la de abajo de la superficie
	liquidVolume = std::make_unique<Particle>(Vector3D(0.0f, surfaceY - SURFACE_HALF_THICKNESS - halfDepth, 0.0f), Vector3D(), 1.0f, physx::PxBoxGeometry(halfSize, halfDepth, halfSize), liquidColor);
	liquidVolume->setStatic(true);
}

void BuoyancyForceGenerator::tick(double dt) noexcept {
	stepDt = dt;
}

void BuoyancyForceGenerator::updateForce(Particle* p) {
	if (p->getStatic()) {
		return;
	}

	const float immersed = getImmersedFraction(p);
	if (immersed <= 0.0f) {
		return;
	}

	const Vector3D buoyancy = gravity->getGravity().normalized() * -getBuoyancyForce(p, immersed);

	const Vector3D drag = p->getVel() * -getDragInfo(p, immersed).coefficient;

	p->addForce(buoyancy + drag);
}

void BuoyancyForceGenerator::setLiquid(float density, float dragK1PerArea, float dragK2PerArea) noexcept {
	liquidDensity = std::max<float>(density, 0.0f);
	liquidDragK1PerArea = std::max<float>(dragK1PerArea, 0.0f);
	liquidDragK2PerArea = std::max<float>(dragK2PerArea, 0.0f);
}

float BuoyancyForceGenerator::getLiquidDensity() const noexcept {
	return liquidDensity;
}

float BuoyancyForceGenerator::getDragK1(const Particle* p) const {
	return liquidDragK1PerArea * p->getCrossSectionArea();
}

float BuoyancyForceGenerator::getDragK2(const Particle* p) const {
	return liquidDragK2PerArea * p->getCrossSectionArea();
}

float BuoyancyForceGenerator::getSurfaceY() const noexcept {
	return liquidSurface->getPosition().y;
}

BuoyancyForceGenerator::ForceInfo BuoyancyForceGenerator::getForceInfo(const Particle* p) const {
	const float immersed = getImmersedFraction(p);
	return { immersed, getBuoyancyForce(p, immersed), getDragInfo(p, immersed) };
}

float BuoyancyForceGenerator::getBuoyancyForce(const Particle* p, float immersed) const {
	return liquidDensity * p->getVolume() * immersed * gravity->getGravity().magnitude();
}

float BuoyancyForceGenerator::getImmersedFraction(const Particle* p) const {
	const float height = p->getHeight();
	if (height < MIN_SIZE) {
		return 0.0f;
	}

	const float h = p->getPosition().y;
	const float h0 = getSurfaceY();

	if (h - h0 > height * 0.5f) {
		return 0.0f; // Completamente fuera
	}
	if (h0 - h > height * 0.5f) {
		return 1.0f; // Completamente sumergido: el empuje ya no aumenta con la profundidad
	}
	return (h0 - h) / height + 0.5f; // Sumergido en parte: crece de forma lineal con la profundidad
}

BuoyancyForceGenerator::DragInfo BuoyancyForceGenerator::getDragInfo(const Particle* p, float immersed) const {
	const float speed = p->getVel().magnitude();
	const float unlimited = (getDragK1(p) + getDragK2(p) * speed) * immersed;
	const float limit = getDragLimit(p);
	const float coefficient = std::min<float>(unlimited, limit);
	return { coefficient, coefficient * speed, unlimited > limit };

}

// Si en un paso el rozamiento frenara más de lo que la partícula lleva (coeficiente > m / dt), invertiría
// su velocidad y la simulación explotaría. Con este límite, como mucho la deja parada en ese paso
float BuoyancyForceGenerator::getDragLimit(const Particle* p) const noexcept {
	if (stepDt <= 0.0) {
		return (std::numeric_limits<float>::max)();
	}
	return p->getMass() / static_cast<float>(stepDt);
}
