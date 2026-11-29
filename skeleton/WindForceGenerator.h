#pragma once
#include "ForceGenerator.h"
class WindForceGenerator : public ForceGenerator
{
public:
	WindForceGenerator(const Vector3D& windV, float _k1, float _k2, const Vector3D& center, float radius) noexcept;
	virtual ~WindForceGenerator() = default;

	void updateForce(Particle* p) override;

	void setWindVel(const Vector3D& windV) noexcept;

protected:
	virtual Vector3D computeWindVel(const Vector3D& position) const noexcept;

	Vector3D windVel;
	float k1;
	float k2;
	Vector3D influenceCenter;
	float influenceRadius;
	float influenceRadiusSq;
};
