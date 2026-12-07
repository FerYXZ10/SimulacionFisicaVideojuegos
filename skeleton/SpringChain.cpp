#include "SpringChain.h"
#include "PhysicsConstants.h"
#include <algorithm>
#include <limits>

SpringChain::SpringChain(const Config& config) : k(config.k), dampingRatio(config.dampingRatio)
{
	if (config.numParticles < 2) {
		return;
	}

	createParticles(config);
	createLinks(config);
}

void SpringChain::update(double dt, IntegrationMethod integrationMethod) {
	if (particles.empty()) {
		return;
	}

	for (auto& p : particles) {
		p->clearForces();
	}

	// La cadena solo avanza en el tiempo los generadores que posee (sus enlaces)
	// Las fuerzas globales las avanza su dueño, aunque se registren aquí
	for (const auto& l : links) {
		l.spring->tick(dt);
		l.band->tick(dt);
	}
	registry.updateForces();

	if (impulseTimer > IMPULSE_TIMER_EPSILON) {
		particles.back()->addForce(impulseForce);
		impulseTimer -= dt;
	}

	for (auto& p : particles) {
		p->integrate(integrationMethod, dt);
	}
}

void SpringChain::toggleBand() {
	for (const auto& l : links) {
		unregisterLink(l);
	}

	useBand = !useBand;

	for (const auto& l : links) {
		registerLink(l);
	}
}

void SpringChain::setK(float _k) noexcept {
	for (auto& l : links) {
		l.spring->setK(_k);
		l.band->setK(_k);
	}
	k = links.empty() ? _k : links.front().spring->getK();
}

float SpringChain::getK() const noexcept {
	return k;
}

bool SpringChain::isUsingBand() const noexcept {
	return useBand;
}

float SpringChain::getLowestY() const noexcept {
	float lowest = (std::numeric_limits<float>::max)();
	for (const auto& p : particles) {
		lowest = std::min<float>(lowest, p->getPosition().y);
	}
	return lowest;
}

int SpringChain::getNumParticles() const noexcept {
	return static_cast<int>(particles.size());
}

void SpringChain::setDampingRatio(float dampingRat) noexcept {
	dampingRatio = std::max<float>(dampingRat, 0.0f);

	for (auto& l : links) {
		l.spring->setDampingRatio(dampingRatio);
		l.band->setDampingRatio(dampingRatio);
	}
}

float SpringChain::getDampingRatio() const noexcept {
	return dampingRatio;
}

void SpringChain::setAnchorStatic(bool isStatic) noexcept {
	if (!particles.empty()) {
		particles.front()->setStatic(isStatic);
	}
}

bool SpringChain::isAnchorStatic() const noexcept {
	return !particles.empty() && particles.front()->getStatic();
}

void SpringChain::applyImpulseToEnd(const Vector3D& force, double duration) noexcept {
	impulseForce = force;
	impulseTimer = duration;
}

void SpringChain::addGlobalForce(ForceGenerator* force) {
	for (auto& p : particles) {
		registry.add(p.get(), force);
	}
}

void SpringChain::removeGlobalForce(ForceGenerator* force) {
	registry.removeGenerator(force);
}

void SpringChain::createParticles(const Config& c) {
	particles.reserve(static_cast<size_t>(c.numParticles));

	for (int i = 0; i < c.numParticles; ++i) {
		const Vector3D pos = c.anchor + Vector3D(0.0f, -c.spacing * static_cast<float>(i), 0.0f);

		auto p = std::make_unique<Particle>(
			pos,
			Vector3D(0.0f, 0.0f, 0.0f),
			1.0f,
			physx::PxSphereGeometry(c.particleRadius),
			c.particleColor,
			0.0,
			c.particleMass
		);

		if (i == 0) {
			p->setStatic(true);
		}

		particles.push_back(std::move(p));
	}
}

void SpringChain::createLinks(const Config& c) {
	links.reserve(static_cast<size_t>(c.numParticles - 1));

	for (int i = 0; i < c.numParticles - 1; ++i) {
		Particle* pA = particles.at(i).get();
		Particle* pB = particles.at(i + 1).get();

		Link l;
		l.spring = std::make_unique<SpringForceGenerator>(c.k, c.restLength, pA, pB, c.dampingRatio);
		l.band = std::make_unique<ElasticBandForceGenerator>(c.k, c.restLength, pA, pB, c.dampingRatio);

		registerLink(l);
		links.push_back(std::move(l));
	}
}

void SpringChain::registerLink(const Link& l) {
	SpringForceGenerator* fg = l.active(useBand);
	registry.add(fg->getEndA(), fg);
	registry.add(fg->getEndB(), fg);
}

void SpringChain::unregisterLink(const Link& l) {
	registry.removeGenerator(l.active(useBand));
}
