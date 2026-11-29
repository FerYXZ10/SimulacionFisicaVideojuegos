#include "ParticleSystem.h"
#include <cassert>

ParticleSystem::ParticleSystem(const Config& conf) : config(conf), rng(std::random_device{}()), velDistribution(0.0f, varianceToStdDev(config.velVariance)), posDistribution(0.0f, varianceToStdDev(config.posVariance)), lifeTimeDistribution(0.8f, 1.2f) {
	assert(config.spawnRate >= 0.0f && "spawnRate cannot be negative");
	assert(config.maxLifetime >= 0.0 && "maxLifetime cannot be negative (0 = unlimited lifetime)");
	assert(config.mass > 0.0f && "Particle mass must be positive");
	assert(config.radius > 0.0f && "Particle radius must be positive");
	assert(config.maxVelMagnitude >= 0.0f && "maxVelMagnitude cannot be negative");
	assert(config.maxPosOffset >= 0.0f && "maxPosOffset cannot be negative");
	assert(config.damping >= 0.0f && config.damping <= 1.0f && "Damping must be between 0 and 1");
	assert(config.maxDistanceSq > 0.0f && "maxDistanceSq must be positive");
}

ParticleSystem::~ParticleSystem() {
	cleanup();
}

void ParticleSystem::tick(double dt) {
	for (auto& fg : forceGenerators) {
		fg->tick(dt);
	}
}

void ParticleSystem::update(double dt) {
	for (auto& p : particles) {
		p->clearForces();
	}

	registry.updateForces();

	size_t i = 0;
	while (i < particles.size()) {
		Particle* p = particles.at(i).get();

		p->integrate(config.integrationMethod, dt);
		p->addTime(dt);

		const Vector3D distance = p->getPosition() - config.origin;
		const bool outOfBounds = distance.dot(distance) > config.maxDistanceSq;

		if (!p->isAlive() || outOfBounds) {
			registry.removeParticle(p);
			std::swap(particles.at(i), particles.back());
			particles.pop_back();
		}
		else {
			++i;
		}
	}

	if (active) {
		spawnAccumulator += dt * config.spawnRate;
		while (spawnAccumulator >= 1.0) {
			generateParticle();
			spawnAccumulator -= 1.0;
		}
	}
}

Vector3D ParticleSystem::getOrigin() const noexcept {
	return config.origin;
}

void ParticleSystem::setOrigin(const Vector3D& newOrigin) noexcept {
	config.origin = newOrigin;
}

void ParticleSystem::setActive(bool act) noexcept {
	active = act;
	if (!active) {
		spawnAccumulator = 0.0;
	}
}

bool ParticleSystem::isActive() const noexcept {
	return active;
}

size_t ParticleSystem::getParticleCount() const noexcept {
	return particles.size();
}

void ParticleSystem::addForceGenerator(std::unique_ptr<ForceGenerator> fg) {
	if (!fg) {
		return;
	}

	for (auto& p : particles) {
		registry.add(p.get(), fg.get());
	}
	forceGenerators.push_back(std::move(fg));
}

void ParticleSystem::removeForceGenerator(ForceGenerator* fg) {
	auto it = std::find_if(forceGenerators.begin(), forceGenerators.end(), [fg](const std::unique_ptr<ForceGenerator>& owned) { return owned.get() == fg; });
	if (it != forceGenerators.end()) {
		registry.removeGenerator(fg);
		forceGenerators.erase(it);
	}
}

void ParticleSystem::cleanup() noexcept {
	registry.clear();
	particles.clear();
	forceGenerators.clear();
}

void ParticleSystem::generateParticle() {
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

	const double particleLifeTime = config.maxLifetime * lifeTimeDistribution(rng);

	auto particle = std::make_unique<Particle>(pos, vel, config.damping, physx::PxSphereGeometry(config.radius), config.color, particleLifeTime, config.mass);

	for (auto& fg : forceGenerators) {
		registry.add(particle.get(), fg.get());
	}
	particles.push_back(std::move(particle));
}

float ParticleSystem::varianceToStdDev(float variance) noexcept {
	constexpr float MIN_STD_DEV = 1e-4f;
	return variance > 0.0f ? std::max<float>(std::sqrt(variance), MIN_STD_DEV) : MIN_STD_DEV;
}
