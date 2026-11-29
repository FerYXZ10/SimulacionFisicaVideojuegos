#include "Firework.h"
#include <cassert>

namespace {
	constexpr double FALLBACK_LIFE_TIME = 2.0; // Vida del cohete si la gravedad no es válida
	constexpr double EXPLOSION_EXTRA_LIFE_TIME = 1.5; // Tiempo extra de las partículas tras caer
	constexpr double EXPLOSION_SPAWN_TIME = 0.05; // Tiempo durante el que emite la explosión
}

Firework::Firework(const Config& conf, const ParticleSystem::Config& explConfig) : config(conf), rng(std::random_device{}()), velDistribution(0.0f, ParticleSystem::varianceToStdDev(config.velVariance)), posDistribution(0.0f, ParticleSystem::varianceToStdDev(config.posVariance)), rocket(nullptr), explosionConfig(explConfig)
{
	assert(config.gravity > 0.0f && "Firework gravity must be positive");
	assert(config.explosionMaxDistance > 0.0f && "Firework explosionMaxDistance must be positive");
	assert(config.mass > 0.0f && "Rocket mass must be positive");
	assert(config.radius > 0.0f && "Rocket radius must be positive");
	assert(config.maxVelMagnitude >= 0.0f && "maxVelMagnitude cannot be negative");
	assert(config.maxPosOffset >= 0.0f && "maxPosOffset cannot be negative");
	assert(config.damping >= 0.0f && config.damping <= 1.0f && "Damping must be between 0 and 1");

	Vector3D offset(posDistribution(rng), posDistribution(rng), posDistribution(rng));

	const float mag = offset.magnitude();
	if (mag > config.maxPosOffset) {
		offset *= (config.maxPosOffset / mag);
	}

	const Vector3D pos = config.origin + offset;

	Vector3D vel(config.meanVelocity.x + velDistribution(rng), config.meanVelocity.y + velDistribution(rng), config.meanVelocity.z + velDistribution(rng));
	if (vel.magnitude() > config.maxVelMagnitude) {
		vel.normalize();
		vel *= config.maxVelMagnitude;
	}

	const double lifeTime = config.gravity > 0.0f ? std::abs(vel.y / config.gravity) : FALLBACK_LIFE_TIME;

	rocket = std::make_unique<Particle>(
		pos,
		vel,
		config.damping,
		physx::PxSphereGeometry(config.radius),
		config.color,
		lifeTime,
		config.mass
	);

	addForceGenerator(std::make_unique<GravityForceGenerator>(Vector3D(0.0f, -config.gravity, 0.0f)));
}

void Firework::update(double dt) {
	if (rocket) {
		for (auto& fg : forceGenerators) {
			fg->tick(dt);
		}

		rocket->clearForces();
		registry.updateForces();

		rocket->integrate(config.integrationMethod, dt);
		rocket->addTime(dt);

		if (!rocket->isAlive()) {
			explosionConfig.origin = rocket->getPosition();

			if (!config.explosionColors.empty()) {
				std::uniform_int_distribution<size_t> colorIndex(0, config.explosionColors.size() - 1);
				explosionConfig.color = config.explosionColors[colorIndex(rng)];
			}

			const double fallTime = config.gravity > 0.0f ? std::sqrt(std::abs(2.0f * explosionConfig.origin.y / config.gravity)) : FALLBACK_LIFE_TIME;
			explosionConfig.maxLifetime = fallTime + EXPLOSION_EXTRA_LIFE_TIME;

			explosionConfig.maxDistanceSq = config.explosionMaxDistance * config.explosionMaxDistance;

			auto explosionSystem = std::make_unique<ParticleSystem>(explosionConfig);
			explosionSystem->addForceGenerator(std::make_unique<GravityForceGenerator>(Vector3D(0.0f, -config.gravity, 0.0f)));

			explosions.emplace_back(std::move(explosionSystem), EXPLOSION_SPAWN_TIME);

			registry.removeParticle(rocket.get());
			rocket.reset();
		}
	}

	for (auto it = explosions.begin(); it != explosions.end();) {
		ParticleSystem* exp = it->first.get();
		double& timer = it->second;

		exp->tick(dt);
		exp->update(dt);
		timer -= dt;

		if (timer <= 0.0 && exp->isActive()) {
			exp->setActive(false);
		}

		if (!exp->isActive() && exp->getParticleCount() == 0) {
			it = explosions.erase(it);
		}
		else {
			++it;
		}
	}
}

bool Firework::isFinished() const noexcept {
	return rocket == nullptr && explosions.empty();
}

void Firework::addForceGenerator(std::unique_ptr<ForceGenerator> fg) {
	if (!fg) {
		return;
	}

	if (rocket) {
		registry.add(rocket.get(), fg.get());
	}
	forceGenerators.push_back(std::move(fg));
}

size_t Firework::getParticleCount() const noexcept {
	size_t count = rocket ? 1 : 0;
	for (const auto& exp : explosions) {
		count += exp.first->getParticleCount();
	}
	return count;
}
