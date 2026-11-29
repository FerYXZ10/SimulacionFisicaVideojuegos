#pragma once
#include "Scene.h"
#include "ParticleSystem.h"
#include "Firework.h"
#include "GravityForceGenerator.h"
#include "VortexForceGenerator.h"
#include "ExplosionForceGenerator.h"
#include <memory>
class Scene2 : public Scene
{
private:
	std::vector<std::unique_ptr<ParticleSystem>> systems;
	std::vector<std::string> systemLabels;
	std::vector<std::unique_ptr<Firework>> fireworks;

	std::unique_ptr<ParticleSystem> explosionSystem;
	ExplosionForceGenerator* explosionGenerator = nullptr;

	void updateDisplayText();
public:
	explicit Scene2(std::string name) : Scene(std::move(name)) {}

	void init() override;

	void update(double dt) override;

	void keyPress(unsigned char key, const physx::PxTransform& camera) override;

	void cleanup() override;
};

