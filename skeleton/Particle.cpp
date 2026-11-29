#include "Particle.h"
#include <cassert>

Particle::Particle(Vector3D Pos, Vector3D Vel, float Damping, const physx::PxGeometry& Geo, Vector4 Color, double LifeTime, float Mass) : vel(Vel), damping(Damping), pos(Pos.x, Pos.y, Pos.z), maxLifeTime(LifeTime), renderItem(nullptr) {
	setMass(Mass);
	physx::PxShape* shape = CreateShape(Geo);
	renderItem = new RenderItem(shape, &pos, Color);
	shape->release();
}

Particle::~Particle() {
	assert(forceRegistrations == 0 && "Particle destroyed while still registered in a ForceRegistry");
	liberar();
}

void Particle::integrateEuler(double t) {
	if (isStatic || t <= 0.0) {
		return;
	}
	const float ft = static_cast<float>(t);
	prevPos = pos;
	pos.p += vel * ft;
	vel = vel * std::pow(damping, ft) + (forceAccumulator / mass) * ft;
}

void Particle::integrateSemiImplicitEuler(double t) {
	if (isStatic || t <= 0.0) {
		return;
	}
	const float ft = static_cast<float>(t);
	prevPos = pos;
	vel = vel * std::pow(damping, ft) + (forceAccumulator / mass) * ft;
	pos.p += vel * ft;
}

void Particle::integrateVerlet(double t) {
	if (isStatic || t <= 0.0) {
		return;
	}
	const float ft = static_cast<float>(t);
	if (isFirstIntegration) {
		prevPos = pos;
		vel = vel * std::pow(damping, ft) + (forceAccumulator / mass) * ft;
		pos.p += vel * ft;
		isFirstIntegration = false;
	}
	else {
		Vector3D vel_implicit = (pos.p - prevPos.p) / ft;
		vel_implicit *= static_cast<float>(std::pow(damping, ft));
		const Vector3D a(forceAccumulator / mass);
		vel = vel_implicit + a * ft;
		const Vector3D newPos = pos.p + vel_implicit * ft + a * ft * ft;
		prevPos = pos;
		pos.p = newPos;
	}
}

void Particle::integrate(IntegrationMethod m, double dt) {
	switch (m) {
		case IntegrationMethod::Euler:
			integrateEuler(dt);
			break;
		case IntegrationMethod::SemiImplicitEuler:
			integrateSemiImplicitEuler(dt);
			break;
		case IntegrationMethod::Verlet:
			integrateVerlet(dt);
			break;
		case IntegrationMethod::Count:
		default:
			break;
	}
}

void Particle::addTime(double t) noexcept {
	if (maxLifeTime > 0.0) {
		aliveTime += t;
	}
}

bool Particle::isAlive() const noexcept {
	return maxLifeTime <= 0.0 || aliveTime < maxLifeTime;
}

Vector3D Particle::getPosition() const noexcept {
	return pos.p;
}

Vector3D Particle::getVel() const noexcept {
	return vel;
}

float Particle::getMass() const noexcept {
	return mass;
}

void Particle::setMass(float _mass) noexcept {
	if (_mass > 0.0f) {
		mass = _mass;
	}
}

bool Particle::getStatic() const noexcept {
	return isStatic;
}

void Particle::setStatic(bool _static) noexcept {
	if (isStatic == _static) {
		return;
	}

	isStatic = _static;
	if (_static) {
		vel = Vector3D(0.0f, 0.0f, 0.0f);
		forceAccumulator = Vector3D(0.0f, 0.0f, 0.0f);
	}

	prevPos = pos;
	isFirstIntegration = true;
}

void Particle::resetState(const Vector3D& position, const Vector3D& velocity) {
	pos.p = position;
	prevPos = pos;
	aliveTime = 0.0;
	vel = isStatic ? Vector3D(0.0f, 0.0f, 0.0f) : velocity;
	forceAccumulator = Vector3D(0.0f, 0.0f, 0.0f);
	isFirstIntegration = true;
}

void Particle::clearForces() noexcept {
	forceAccumulator = Vector3D(0, 0, 0);
}

void Particle::addForce(const Vector3D& f) noexcept {
	if (!isStatic) {
		forceAccumulator += f;
	}
}

void Particle::liberar() {
	if (renderItem) {
		renderItem->release();
		renderItem = nullptr;
	}
}