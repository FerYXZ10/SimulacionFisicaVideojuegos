#include "Scene1.h"
#include "TextFormat.h"
#include "PhysicsConstants.h"
#include <algorithm>

namespace {
	const Projectile::Config PISTOL_CONFIG = { 300.0f, 1.0f, Vector4(1.0f, 1.0f, 0.0f, 1.0f), 15.0f, 0.008f, EARTH_GRAVITY };
	const Projectile::Config CANON_CONFIG = { 50.0f, 1.0f, Vector4(0.4f, 0.4f, 0.4f, 1.0f), 10.0f, 17.5f, EARTH_GRAVITY };

	constexpr float REMOVE_BELOW_Y = -100.0f;
	constexpr float SPAWN_DISTANCE = 2.0f;

	std::unique_ptr<GravityForceGenerator> makeSimulatedGravity(const Projectile::Config& c) {
		const float g = Projectile::computeSimulatedGravity(c.realVel, c.simVel, c.realGravity);
		return std::make_unique<GravityForceGenerator>(Vector3D(0.0f, -g, 0.0f));
	}
}

void Scene1::init() {
	m_pistolGravity = makeSimulatedGravity(PISTOL_CONFIG);
	m_canonGravity = makeSimulatedGravity(CANON_CONFIG);

	// Suelo
	physx::PxShape* floorShape = CreateShape(physx::PxBoxGeometry(50.0f, 1.0f, 50.0f));
	m_transforms.push_back(physx::PxTransform(physx::PxVec3(0.0f, -1.0f, 0.0f)));
	m_renderItems.push_back(new RenderItem(floorShape, &m_transforms.back(), Vector4(0.2f, 0.6f, 0.2f, 1.0f)));
	floorShape->release();

	// Diana
	physx::PxShape* targetShape = CreateShape(physx::PxBoxGeometry(3.0f, 3.0f, 0.25f));
	m_transforms.push_back(physx::PxTransform(physx::PxVec3(0.0f, 5.0f, -30.0f)));
	m_renderItems.push_back(new RenderItem(targetShape, &m_transforms.back(), Vector4(0.9f, 0.1f, 0.1f, 1.0f)));
	targetShape->release();

	// Centro de la diana
	physx::PxShape* centerShape = CreateShape(physx::PxSphereGeometry(1.0f));
	m_transforms.push_back(physx::PxTransform(physx::PxVec3(0.0f, 5.0f, -29.75f)));
	m_renderItems.push_back(new RenderItem(centerShape, &m_transforms.back(), Vector4(1.0f, 0.8f, 0.0f, 1.0f)));
	centerShape->release();
}

void Scene1::update(double dt) {
	for (auto& projectile : m_projectiles) {
		projectile->clearForces();
	}

	// Cada generador lo avanza en el tiempo su dueño, una vez por paso
	if (m_pistolGravity) {
		m_pistolGravity->tick(dt);
	}
	if (m_canonGravity) {
		m_canonGravity->tick(dt);
	}
	m_registry.updateForces();

	for (auto& projectile : m_projectiles) {
		projectile->integrateVerlet(dt);
	}

	const size_t before = m_projectiles.size();
	for (auto& projectile : m_projectiles) {
		if (projectile->getPosition().y < REMOVE_BELOW_Y) {
			m_registry.removeParticle(projectile.get());
		}
	}
	m_projectiles.erase(std::remove_if(m_projectiles.begin(), m_projectiles.end(), [](const std::unique_ptr<Projectile>& p) noexcept { return p->getPosition().y < REMOVE_BELOW_Y; }), m_projectiles.end());

	if (m_projectiles.size() != before) {
		markTextDirty();
	}
}

void Scene1::keyPress(unsigned char key, const physx::PxTransform& camera) {
	switch (key) {
		case 'f':
		case 'F':
			fire(PISTOL_CONFIG, m_pistolGravity.get(), physx::PxSphereGeometry(1.0f), camera);
			break;

		case 'j':
		case 'J':
			fire(CANON_CONFIG, m_canonGravity.get(), physx::PxSphereGeometry(2.0f), camera);
			break;

		default:
			break;
	}
}

void Scene1::cleanup() {
	m_registry.clear();
	m_projectiles.clear();
	m_pistolGravity.reset();
	m_canonGravity.reset();
	Scene::cleanup();
}

void Scene1::fire(const Projectile::Config& config, GravityForceGenerator* gravity, const physx::PxGeometry& geo, const physx::PxTransform& camera) {
	const Vector3D camPos(camera.p);
	const Vector3D camDir = Vector3D(camera.q.rotate(physx::PxVec3(0.0f, 0.0f, -1.0f)));
	const Vector3D spawnPos = camPos + camDir * SPAWN_DISTANCE;

	auto projectile = std::make_unique<Projectile>(
		spawnPos,
		camDir * config.realVel,
		config.damping,
		geo,
		config.color,
		config.simVel,
		config.realMass,
		config.realGravity
	);

	m_registry.add(projectile.get(), gravity);
	m_projectiles.push_back(std::move(projectile));
	markTextDirty();
}

void Scene1::updateDisplayText() {
	auto describe = [](const char* name, const Projectile::Config& c) {
		const float simMass = Projectile::computeSimulatedMass(c.realVel, c.simVel, c.realMass);
		const float simGravity = Projectile::computeSimulatedGravity(c.realVel, c.simVel, c.realGravity);
		return std::string(name) + " v=" + formatFloat(c.realVel, 3) + "->" + formatFloat(c.simVel, 3) + " m/s   m=" + formatFloat(c.realMass, 3) + "->" + formatFloat(simMass, 3) + "kg   g=" + formatFloat(simGravity, 3) + "\n";
	};

	std::string text;
	text += "Escena 1 | Proyectiles (Verlet) | En vuelo: " + std::to_string(m_projectiles.size()) + "\n";
	text += describe("Pistola [F]:", PISTOL_CONFIG);
	text += describe("Canon [J]:", CANON_CONFIG);
	text += "Se disparan desde la camara hacia donde mira";

	display_text = text;
}
