#pragma once

#include "RenderUtils.hpp"
#include "Vector3D.h"
#include "IntegrationMethod.h"
#include <cmath>

class Particle
{
public:
	Particle(Vector3D Pos, Vector3D Vel, float Damping, const physx::PxGeometry& Geo = physx::PxSphereGeometry(1.0f), Vector4 Color = Vector4(0.0f, 1.0f, 1.0f, 1.0f), double LifeTime = 0.0f, float Mass = 1.0f);
	virtual ~Particle();

	Particle(const Particle&) = delete;
	Particle& operator=(const Particle&) = delete;

	void integrate(IntegrationMethod m, double dt);

	void integrateEuler(double t);
	void integrateSemiImplicitEuler(double t);
	void integrateVerlet(double t);

	void addTime(double t) noexcept;
	bool isAlive() const noexcept;

	Vector3D getPosition() const noexcept;
	Vector3D getVel() const noexcept;
	float getMass() const noexcept;
	void setMass(float _mass) noexcept;
	float getInverseMass() const noexcept;
	bool getStatic() const noexcept;
	void setStatic(bool _static) noexcept;

	float getVolume() const;
	float getHeight() const;
	float getCrossSectionArea() const; // Área de la sección horizontal (m^2)


	void resetState(const Vector3D& position, const Vector3D& velocity = Vector3D(0.0f, 0.0f, 0.0f));

	void clearForces() noexcept;
	void addForce(const Vector3D& f) noexcept;

protected:
	Vector3D vel;

	float damping;

	physx::PxTransform prevPos;
	physx::PxTransform pos;

	bool isFirstIntegration = true;

	double aliveTime = 0.0;
	double maxLifeTime = 0.0;

	bool isStatic = false;

	Vector3D forceAccumulator = Vector3D(0.0f, 0.0f, 0.0f);

	RenderItem* renderItem;

	void liberar();

private:
	friend class ForceRegistry;

	int forceRegistrations = 0;

	float mass = 1.0f;
	float inverseMass = 1.0f;
};

