#pragma once
#include "ForceGenerator.h"
class WindForceGenerator : public ForceGenerator
{
public:
	// _k2PerArea es 1/2 * d_aire * C_d (kg/m^3); el k2 de cada partícula es ese valor por su sección (kg/m)
	WindForceGenerator(const Vector3D& windV, float _k1, float _k2PerArea, const Vector3D& center, float radius) noexcept;
	virtual ~WindForceGenerator() = default;

	void tick(double dt) noexcept override;
	void updateForce(Particle* p) override;

	void setWindVel(const Vector3D& windV) noexcept;

protected:
	virtual Vector3D computeWindVel(const Vector3D& position) const noexcept;

	Vector3D windVel;
	float k1; // Rozamiento lineal (kg/s)
	float k2PerArea; // Rozamiento cuadrático por unidad de área (kg/m^3)
	double stepDt = 0.0;

	Vector3D influenceCenter;
	float influenceRadiusSq;
};
