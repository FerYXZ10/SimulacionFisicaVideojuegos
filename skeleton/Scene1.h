#pragma once
#include "Scene.h"
#include "Projectile.h"
#include "GravityForceGenerator.h"
#include "ForceRegistry.h"
#include <memory>

class Scene1 : public Scene
{
private:
	std::unique_ptr<GravityForceGenerator> m_pistolGravity;
	std::unique_ptr<GravityForceGenerator> m_canonGravity;

	std::vector<std::unique_ptr<Projectile>> m_projectiles;

	ForceRegistry m_registry;

	void fire(const Projectile::Config& config, GravityForceGenerator* gravity, const physx::PxGeometry& geo, const physx::PxTransform& camera);

	void updateDisplayText() override;

public:
	explicit Scene1(std::string name) : Scene(std::move(name)) {}

	void init() override;

	void update(double dt) override;

	void keyPress(unsigned char key, const physx::PxTransform& camera) override;

	void cleanup() override;
};

