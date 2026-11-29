#include "ForceRegistry.h"
#include <algorithm>

ForceRegistry::~ForceRegistry() {
	clear();
}

void ForceRegistry::add(Particle* particle, ForceGenerator* generator) {
	if (particle == nullptr || generator == nullptr) {
		return;
	}

	auto& generators = generatorsByParticle[particle];
	if (std::find(generators.begin(), generators.end(), generator) == generators.end()) {
		generators.push_back(generator);
		onRegistered(particle, generator);
	}
}

void ForceRegistry::remove(Particle* particle, ForceGenerator* generator) {
	auto it = generatorsByParticle.find(particle);
	if (it == generatorsByParticle.end()) {
		return;
	}

	auto& generators = it->second;
	auto found = std::find(generators.begin(), generators.end(), generator);
	if (found != generators.end()) {
		generators.erase(found);
		onUnregistered(particle, generator);
	}
	if (generators.empty()) {
		generatorsByParticle.erase(it);
	}
}

void ForceRegistry::removeParticle(Particle* particle) {
	auto it = generatorsByParticle.find(particle);
	if (it == generatorsByParticle.end()) {
		return;
	}

	for (ForceGenerator* generator : it->second) {
		onUnregistered(particle, generator);
	}
	generatorsByParticle.erase(it);
}

void ForceRegistry::removeGenerator(ForceGenerator* generator) {
	for (auto it = generatorsByParticle.begin(); it != generatorsByParticle.end();) {
		auto& generators = it->second;
		auto found = std::find(generators.begin(), generators.end(), generator);
		if (found != generators.end()) {
			generators.erase(found);
			onUnregistered(it->first, generator);
		}
		it = generators.empty() ? generatorsByParticle.erase(it) : std::next(it);
	}
}

bool ForceRegistry::contains(Particle* particle, ForceGenerator* generator) const {
	auto it = generatorsByParticle.find(particle);
	return it != generatorsByParticle.end() && std::find(it->second.begin(), it->second.end(), generator) != it->second.end();
}

void ForceRegistry::clear() noexcept {
	for (const auto& entry : generatorsByParticle) {
		for (ForceGenerator* generator : entry.second) {
			onUnregistered(entry.first, generator);
		}
	}
	generatorsByParticle.clear();
}

void ForceRegistry::updateForces() const {
	for (const auto& entry : generatorsByParticle) {
		for (ForceGenerator* generator : entry.second) {
			generator->updateForce(entry.first);
		}
	}
}

void ForceRegistry::onRegistered(Particle* particle, ForceGenerator* generator) noexcept {
	++particle->forceRegistrations;
	++generator->forceRegistrations;
}

void ForceRegistry::onUnregistered(Particle* particle, ForceGenerator* generator) noexcept {
	--particle->forceRegistrations;
	--generator->forceRegistrations;
}
