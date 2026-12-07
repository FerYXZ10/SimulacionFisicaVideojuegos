#include "ParticleSystem.h"
#include <cassert>

namespace {
	// El tiempo de vida de cada partícula sale de U(0.8 * maxLifetime, 1.2 * maxLifetime)
	constexpr double MIN_LIFETIME_FACTOR = 0.8;
	constexpr double MAX_LIFETIME_FACTOR = 1.2;
	// Intentos para sacar una muestra dentro del límite antes de quedarse con el punto válido más cercano
	constexpr int MAX_SAMPLE_ATTEMPTS = 100;
}

ParticleSystem::ParticleSystem(const Config& conf) : config(conf), rng(std::random_device{}()), posStdDev(varianceToStdDev(config.posVariance)), velStdDev(varianceToStdDev(config.velVariance)), lifeTimeDistribution(MIN_LIFETIME_FACTOR * config.maxLifetime, MAX_LIFETIME_FACTOR * config.maxLifetime) {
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
	for (auto& f : forces) {
		if (f.active) {
			f.generator->tick(dt);
		}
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

ForceGenerator* ParticleSystem::addForceGenerator(std::unique_ptr<ForceGenerator> fg, bool act) {
	if (!fg) {
		return nullptr;
	}

	ForceGenerator* generator = fg.get();
	forces.push_back({ std::move(fg), false });
	setForceActive(generator, act);
	return generator;
}

void ParticleSystem::removeForceGenerator(ForceGenerator* fg) {
	auto it = std::find_if(forces.begin(), forces.end(), [fg](const OwnedForce& f) { return f.generator.get() == fg; });
	if (it != forces.end()) {
		registry.removeGenerator(fg);
		forces.erase(it);
	}
}

void ParticleSystem::setForceActive(ForceGenerator* fg, bool act) {
	auto it = std::find_if(forces.begin(), forces.end(), [fg](const OwnedForce& f) { return f.generator.get() == fg; });
	if (it == forces.end() || it->active == act) {
		return;
	}

	it->active = act;
	if (act) {
		for (auto& p : particles) {
			registry.add(p.get(), fg);
		}
	}
	else {
		registry.removeGenerator(fg);
	}
}

bool ParticleSystem::isForceActive(const ForceGenerator* fg) const noexcept {
	for (const auto& f : forces) {
		if (f.generator.get() == fg) {
			return f.active;
		}
	}
	return false;
}

void ParticleSystem::cleanup() noexcept {
	registry.clear();
	particles.clear();
	forces.clear();
}

void ParticleSystem::generateParticle() {
	const Vector3D pos = sampleNormal(rng, normalDistribution, config.origin, posStdDev, config.origin, config.maxPosOffset);
	const Vector3D vel = sampleNormal(rng, normalDistribution, config.meanVelocity, velStdDev, Vector3D(0.0f, 0.0f, 0.0f), config.maxVelMagnitude);
	const double particleLifeTime = lifeTimeDistribution(rng);

	auto particle = std::make_unique<Particle>(pos, vel, config.damping, physx::PxSphereGeometry(config.radius), config.color, particleLifeTime, config.mass);

	for (auto& f : forces) {
		if (f.active) {
			registry.add(particle.get(), f.generator.get());
		}
	}
	particles.push_back(std::move(particle));
}


float ParticleSystem::varianceToStdDev(float variance) noexcept {
	constexpr float MIN_STD_DEV = 1e-4f;
	return variance > 0.0f ? std::max<float>(std::sqrt(variance), MIN_STD_DEV) : MIN_STD_DEV;
}

Vector3D ParticleSystem::sampleNormal(std::mt19937& rng, std::normal_distribution<float>& normal, const Vector3D& mean, float stdDev, const Vector3D& limitCenter, float maxDistance) {
	if (maxDistance <= 0.0f) {
		return limitCenter;
	}

	const float maxDistanceSq = maxDistance * maxDistance;
	Vector3D sample = mean;
	for (int attempt = 0; attempt < MAX_SAMPLE_ATTEMPTS; ++attempt) {
		sample = Vector3D(normal(rng, std::normal_distribution<float>::param_type(mean.x, stdDev)), normal(rng, std::normal_distribution<float>::param_type(mean.y, stdDev)), normal(rng, std::normal_distribution<float>::param_type(mean.z, stdDev)));
		const Vector3D distance = sample - limitCenter;
		if (distance.dot(distance) <= maxDistanceSq) {
			return sample;
		}
	}

	// Solo se llega aquí si la media está fuera del límite o la varianza es enorme: se usa el punto válido más cercano
	return limitCenter + (sample - limitCenter).normalized() * maxDistance;
}
