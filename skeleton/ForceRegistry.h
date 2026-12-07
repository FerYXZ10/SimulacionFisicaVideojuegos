#pragma once
#include "ForceGenerator.h"
#include <unordered_map>
#include <vector>
class ForceRegistry
{
public:
	ForceRegistry() noexcept = default;
	~ForceRegistry();

	ForceRegistry(const ForceRegistry&) = delete;
	ForceRegistry& operator=(const ForceRegistry&) = delete;

	void add(Particle* particle, ForceGenerator* generator);
	void remove(Particle* particle, ForceGenerator* generator);

	void removeParticle(Particle* particle);
	void removeGenerator(ForceGenerator* generator);

	bool contains(Particle* particle, ForceGenerator* generator) const;
	void clear() noexcept;

	void updateForces() const;

private:
	static void onRegistered(Particle* particle, ForceGenerator* generator) noexcept;
	static void onUnregistered(Particle* particle, ForceGenerator* generator) noexcept;

	std::unordered_map<Particle*, std::vector<ForceGenerator*>> generatorsByParticle;
};
