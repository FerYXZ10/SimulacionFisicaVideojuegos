#pragma once
#include "Particle.h"
class Projectile : public Particle
{
public:
	struct Config {
		float realVel;
		float damping;
		Vector4 color;
		float simVel;
		float realMass;
		float realGravity;
	};

	Projectile(Vector3D Pos, Vector3D Vel, float Damping, const physx::PxGeometry& Geo, Vector4 Color, float SimulatedVel, float RealMass, float RealGravity);
	Projectile(Vector3D Pos, Vector3D Vel, float Damping, float SimulatedVel, float RealMass, float RealGravity);
	~Projectile() = default;

	void setRealVel(float speed) noexcept;
	float getSimulatedGravity() const noexcept;

	static float computeSimulatedMass(float realVel, float simVel, float realMass) noexcept;
	static float computeSimulatedGravity(float realVel, float simVel, float realGravity) noexcept;

private:
	void updateSimulatedValues() noexcept;

	float realMass;
	float simulatedMass;

	float realGravity;
	float simulatedGravity;

	float realVel;
	float simulatedVel;
};

