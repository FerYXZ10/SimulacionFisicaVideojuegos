#include "Scene2.h"
#include "TextFormat.h"
#include "PhysicsConstants.h"

namespace {
	constexpr float FIRE_LIFT = 2.0f;

	const Vector3D WIND_VELOCITY(5.0f, 0.0f, 0.0f);
	constexpr float WIND_K1 = 0.1f;
	constexpr float WIND_K2 = 0.0f;
	const Vector3D WIND_CENTER(0.0f, 5.0f, -5.0f);
	constexpr float WIND_RADIUS = 60.0f;

	const Vector3D VORTEX_CENTER(100.0f, 5.0f, -5.0f);
	constexpr float VORTEX_RADIUS = 250.0f;
	constexpr float VORTEX_STRENGTH = 5.0f;
	constexpr float VORTEX_K1 = 0.1f;
	constexpr float VORTEX_K2 = 0.0f;

	const Vector3D EXPLOSION_CENTER(-100.0f, 0.0f, 0.0f);
	constexpr float EXPLOSION_RADIUS = 400.0f;
	constexpr float EXPLOSION_INTENSITY = 20000.0f;
	constexpr float EXPLOSION_TAU = 0.4f;
}

void Scene2::init() {
	auto fountainGravity = std::make_unique<GravityForceGenerator>(Vector3D(0.0f, -EARTH_GRAVITY, 0.0f));
	auto fireGravity = std::make_unique<GravityForceGenerator>(Vector3D(0.0f, FIRE_LIFT, 0.0f));

	auto fogWind = std::make_unique<WindForceGenerator>(WIND_VELOCITY, WIND_K1, WIND_K2, WIND_CENTER, WIND_RADIUS);
	auto fireWind = std::make_unique<WindForceGenerator>(WIND_VELOCITY, WIND_K1, WIND_K2, WIND_CENTER, WIND_RADIUS);

	auto vortexWind = std::make_unique<VortexForceGenerator>(VORTEX_CENTER, VORTEX_RADIUS, VORTEX_STRENGTH, VORTEX_K1, VORTEX_K2);

	ParticleSystem::Config fountainConfig;
	fountainConfig.origin = Vector3D(0.0f, 0.0f, 0.0f);
	fountainConfig.spawnRate = 100.0f;
	fountainConfig.posVariance = 0.25f;
	fountainConfig.maxPosOffset = 1.5f;
	fountainConfig.meanVelocity = Vector3D(0.0f, 15.0f, 0.0f);
	fountainConfig.velVariance = 2.0f;
	fountainConfig.maxVelMagnitude = 21.0f;
	fountainConfig.maxLifetime = 3.0;
	fountainConfig.radius = 0.2f;
	fountainConfig.color = Vector4(0.0f, 0.5f, 1.0f, 1.0f);
	fountainConfig.damping = 1.0f;
	fountainConfig.mass = 2.0f;
	fountainConfig.maxDistanceSq = 40.0f * 40.0f;
	auto fountainSystem = std::make_unique<ParticleSystem>(fountainConfig);
	fountainSystem->addForceGenerator(std::move(fountainGravity));
	systems.push_back(std::move(fountainSystem));
	systemLabels.push_back("Fuente    (gravedad)        [F]");

	ParticleSystem::Config fogConfig;
	fogConfig.origin = Vector3D(0.0f, 10.0f, -10.0f);
	fogConfig.spawnRate = 500.0f;
	fogConfig.posVariance = 100.0f;
	fogConfig.maxPosOffset = 27.5f;
	fogConfig.meanVelocity = Vector3D(0.0f, 0.0f, 0.0f);
	fogConfig.velVariance = 0.5f;
	fogConfig.maxVelMagnitude = 4.0f;
	fogConfig.maxLifetime = 10.0;
	fogConfig.radius = 0.15f;
	fogConfig.color = Vector4(0.8f, 0.8f, 0.8f, 0.1f);
	fogConfig.damping = 0.9f;
	fogConfig.mass = 0.05f;
	fogConfig.maxDistanceSq = 55.0f * 55.0f;
	auto fogSystem = std::make_unique<ParticleSystem>(fogConfig);
	fogSystem->addForceGenerator(std::move(fogWind));
	systems.push_back(std::move(fogSystem));
	systemLabels.push_back("Niebla    (viento)          [N]");

	ParticleSystem::Config fireConfig;
	fireConfig.origin = Vector3D(5.0f, 0.0f, -5.0f);
	fireConfig.spawnRate = 200.0f;
	fireConfig.posVariance = 0.1f;
	fireConfig.maxPosOffset = 1.0f;
	fireConfig.meanVelocity = Vector3D(0.0f, 5.0f, 0.0f);
	fireConfig.velVariance = 3.0f;
	fireConfig.maxVelMagnitude = 13.0f;
	fireConfig.maxLifetime = 3.0;
	fireConfig.radius = 0.4f;
	fireConfig.color = Vector4(1.0f, 0.3f, 0.0f, 1.0f);
	fireConfig.damping = 1.0f;
	fireConfig.mass = 0.1f;
	fireConfig.maxDistanceSq = 15.0f * 15.0f;
	auto fireSystem = std::make_unique<ParticleSystem>(fireConfig);
	fireSystem->addForceGenerator(std::move(fireGravity));
	fireSystem->addForceGenerator(std::move(fireWind));
	systems.push_back(std::move(fireSystem));
	systemLabels.push_back("Fuego     (empuje + viento) [G]");

	ParticleSystem::Config vortexConfig;
	vortexConfig.origin = Vector3D(VORTEX_CENTER.x, VORTEX_CENTER.y - VORTEX_RADIUS + 50.0f, VORTEX_CENTER.z);
	vortexConfig.spawnRate = 1250.0f;
	vortexConfig.posVariance = 150.0f;
	vortexConfig.maxPosOffset = 50.0f;
	vortexConfig.meanVelocity = Vector3D(0.0f, 0.0f, 0.0f);
	vortexConfig.velVariance = 0.5f;
	vortexConfig.maxVelMagnitude = 4.0f;
	vortexConfig.maxLifetime = 7.5;
	vortexConfig.radius = 1.5f;
	vortexConfig.color = Vector4(0.8f, 0.8f, 0.8f, 0.1f);
	vortexConfig.damping = 0.95f;
	vortexConfig.mass = 0.05f;
	vortexConfig.maxDistanceSq = 500.0f * 500.0f;
	auto vortexSystem = std::make_unique<ParticleSystem>(vortexConfig);
	vortexSystem->addForceGenerator(std::move(vortexWind));
	systems.push_back(std::move(vortexSystem));
	systemLabels.push_back("Vortice   (torbellino)      [X]");

	updateDisplayText();
}

void Scene2::update(double dt) {
	for (auto& system : systems) {
		system->tick(dt);
		system->update(dt);
	}

	for (auto it = fireworks.begin(); it != fireworks.end();) {
		Firework* fw = it->get();
		fw->update(dt);

		if (fw->isFinished()) {
			it = fireworks.erase(it);
		}
		else {
			++it;
		}
	}

	if (explosionSystem) {
		explosionSystem->tick(dt);

		if (explosionGenerator && explosionGenerator->isFinished()) {
			explosionSystem->setActive(false);
		}

		explosionSystem->update(dt);

		if (!explosionSystem->isActive() && explosionSystem->getParticleCount() == 0) {
			explosionGenerator = nullptr;
			explosionSystem.reset();
		}
	}

	updateDisplayText();
}

void Scene2::keyPress(unsigned char key, const physx::PxTransform& camera) {
	PX_UNUSED(camera);

	switch (key) {
		case 'f':
		case 'F':
			if (systems.size() > 0) {
				auto& sys0 = systems.at(0);
				sys0->setActive(!sys0->isActive());
			}
			break;

		case 'n':
		case 'N':
			if (systems.size() > 1) {
				auto& sys1 = systems.at(1);
				sys1->setActive(!sys1->isActive());
			}
			break;

		case 'g':
		case 'G':
			if (systems.size() > 2) {
				auto& sys2 = systems.at(2);
				sys2->setActive(!sys2->isActive());
			}
			break;

		case 'x':
		case 'X':
			if (systems.size() > 3) {
				auto& sys3 = systems.at(3);
				sys3->setActive(!sys3->isActive());
			}
			break;

		case 'e':
		case 'E': {
			explosionGenerator = nullptr;
			explosionSystem.reset();

			ParticleSystem::Config explosionConfig;
			explosionConfig.origin = EXPLOSION_CENTER;
			explosionConfig.spawnRate = 5000.0f;
			explosionConfig.posVariance = 30.0f;
			explosionConfig.maxPosOffset = 15.0f;
			explosionConfig.meanVelocity = Vector3D(0.0f, 0.0f, 0.0f);
			explosionConfig.velVariance = 100.0f;
			explosionConfig.maxVelMagnitude = 80.0f;
			explosionConfig.maxLifetime = 1.2;
			explosionConfig.radius = 1.0f;
			explosionConfig.color = Vector4(1.0f, 0.6f, 0.0f, 1.0f);
			explosionConfig.damping = 0.98f;
			explosionConfig.mass = 0.3f;
			explosionConfig.maxDistanceSq = 500.0f * 500.0f;

			explosionSystem = std::make_unique<ParticleSystem>(explosionConfig);
			auto generator = std::make_unique<ExplosionForceGenerator>(EXPLOSION_CENTER, EXPLOSION_RADIUS, EXPLOSION_INTENSITY, EXPLOSION_TAU);
			explosionGenerator = generator.get();
			explosionSystem->addForceGenerator(std::move(generator));

			break;
		}

		case 'r':
		case 'R': {
			ParticleSystem::Config expConfig;
			expConfig.spawnRate = 30000.0f;
			expConfig.posVariance = 1.0f;
			expConfig.maxPosOffset = 2.0f;
			expConfig.meanVelocity = Vector3D(0.0f, 0.0f, 0.0f);
			expConfig.velVariance = 30.0f;
			expConfig.maxVelMagnitude = 30.0f;
			expConfig.maxLifetime = 5.0;
			expConfig.radius = 0.5f;
			expConfig.color = Vector4(1.0f, 0.5f, 0.0f, 1.0f);
			expConfig.damping = 0.95f;
			expConfig.mass = 0.1f;
			expConfig.maxDistanceSq = 200.0f * 200.0f;

			Firework::Config fwConfig;
			fwConfig.origin = Vector3D(0.0f, 0.0f, 0.0f);
			fwConfig.posVariance = 1.0f;
			fwConfig.maxPosOffset = 5.5f;
			fwConfig.meanVelocity = Vector3D(0.0f, 50.0f, 0.0f);
			fwConfig.velVariance = 20.0f;
			fwConfig.maxVelMagnitude = 62.5f;
			fwConfig.radius = 1.0f;
			fwConfig.color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
			fwConfig.damping = 1.0f;
			fwConfig.mass = 1.0f;
			fwConfig.gravity = EARTH_GRAVITY;
			fwConfig.explosionMaxDistance = 140.0f;
			fwConfig.explosionColors = {
				Vector4(1.0f, 0.0f, 0.0f, 1.0f),
				Vector4(0.0f, 1.0f, 0.0f, 1.0f),
				Vector4(0.0f, 0.0f, 1.0f, 1.0f),
				Vector4(1.0f, 1.0f, 0.0f, 1.0f),
				Vector4(1.0f, 0.0f, 1.0f, 1.0f),
				Vector4(0.0f, 1.0f, 1.0f, 1.0f),
				Vector4(1.0f, 0.5f, 0.0f, 1.0f),
				Vector4(1.0f, 0.0f, 0.5f, 1.0f),
				Vector4(0.5f, 1.0f, 0.0f, 1.0f),
				Vector4(0.5f, 0.0f, 1.0f, 1.0f),
				Vector4(0.0f, 1.0f, 0.5f, 1.0f),
				Vector4(0.0f, 0.5f, 1.0f, 1.0f)
			};
			fireworks.push_back(std::make_unique<Firework>(fwConfig, expConfig));

			break;
		}

		default:
			break;
	}
}

void Scene2::cleanup() {
	systems.clear();
	systemLabels.clear();
	fireworks.clear();

	explosionGenerator = nullptr;
	explosionSystem.reset();

	Scene::cleanup();
}

void Scene2::updateDisplayText() {
	size_t total = 0;
	std::string lines;

	for (size_t i = 0; i < systems.size() && i < systemLabels.size(); ++i) {
		const ParticleSystem& sys = *systems.at(i);
		const size_t count = sys.getParticleCount();
		total += count;
		lines += systemLabels.at(i) + (sys.isActive() ? " ON  " : " OFF ") + std::to_string(count) + "\n";
	}

	lines += "Explosion (radial, x=" + formatFloat(EXPLOSION_CENTER.x, 0) + ")  [E] ";
	if (explosionSystem) {
		const size_t count = explosionSystem->getParticleCount();
		total += count;
		const bool expanding = explosionGenerator && !explosionGenerator->isFinished();
		lines += std::string(expanding ? "activa " : "acabando ") + std::to_string(count) + "\n";
	}
	else {
		lines += "inactiva\n";
	}

	size_t fireworkCount = 0;
	for (const auto& fw : fireworks) {
		fireworkCount += fw->getParticleCount();
	}
	total += fireworkCount;
	lines += "Fuegos artificiales         [R] " + std::to_string(fireworks.size()) + " | " + std::to_string(fireworkCount);

	display_text = "Escena 2 | Sistemas de particulas | total: " + std::to_string(total) + "\n" + lines;
}