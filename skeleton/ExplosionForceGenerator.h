#pragma once
#include "ForceGenerator.h"
class ExplosionForceGenerator : public ForceGenerator
{
public:
	ExplosionForceGenerator(const Vector3D& center, float rad, float _k, float tau) noexcept;
	void tick(double dt) noexcept override;
	bool isFinished() const noexcept;
	// Vuelve a empezar la explosión desde t = 0
	void reset() noexcept;

	void updateForce(Particle* p) noexcept override;

private:
	Vector3D computeExplosionForce(const Vector3D& position, double elapsed) const noexcept;

	Vector3D center;
	float radius;
	float k;
	double tau;
	float radiusSq;
	double elapsedTime = 0.0;
};

