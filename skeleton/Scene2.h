#pragma once
#include "Scene.h"
#include "ParticleSystem.h"
#include "Firework.h"
#include "ExplosionForceGenerator.h"
#include <memory>
class Scene2 : public Scene
{
private:
	std::vector<std::unique_ptr<ParticleSystem>> systems;
	std::vector<std::string> systemLabels;
	std::vector<std::unique_ptr<Firework>> fireworks;

	// Una fuerza de un sistema ya creado, guardada para poder activarla o desactivarla
	struct SystemForce {
		ParticleSystem* system;
		ForceGenerator* generator;
	};
	std::vector<SystemForce> gravityForces;
	std::vector<SystemForce> windForces;
	std::vector<SystemForce> liftForces;
	std::vector<SystemForce> vortexForces;

	// Cada sistema tiene su propia explosión, desactivada hasta que se pulsa la tecla
	struct SystemExplosion {
		ParticleSystem* system;
		ExplosionForceGenerator* generator;
	};
	std::vector<SystemExplosion> explosions;

	static void toggleForces(const std::vector<SystemForce>& forces);
	static bool areForcesActive(const std::vector<SystemForce>& forces) noexcept;
	void triggerExplosion();
	bool isExplosionActive() const noexcept;

	void updateDisplayText() override;

public:
	explicit Scene2(std::string name) : Scene(std::move(name)) {}

	void init() override;

	void update(double dt) override;

	void keyPress(unsigned char key, const physx::PxTransform& camera) override;

	void cleanup() override;
};

