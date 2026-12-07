#pragma once
#include "Scene.h"
#include <memory>
#include "Particle.h"
#include "ForceRegistry.h"
#include "GravityForceGenerator.h"
#include "WindForceGenerator.h"
#include "AnchoredSpringForceGenerator.h"
#include "ElasticBandForceGenerator.h"
#include "SpringChain.h"
class Scene3 : public Scene
{
private:
	std::unique_ptr<GravityForceGenerator> gravity;
	std::unique_ptr<WindForceGenerator> wind;

	double impulseTimerSetup = 0.0;
	double impulseTimerPair = 0.0;
	IntegrationMethod integrationMethod = IntegrationMethod::Verlet;
	bool windPairActive = false; // Viento sobre el par (cada cadena tiene el suyo en ChainSetup::windActive)
	bool gravityActive = false; // Gravedad del muelle anclado, la pareja y la cadena, que se activa a la vez con H

	int windDirIndex = 0;

	struct SpringSetup {
		std::unique_ptr<Particle> particle;
		std::unique_ptr<AnchoredSpringForceGenerator> anchoredSpring;
		Vector3D initialPos;
		int kIndex = 0;
		int zetaIndex = 1;
	};

	std::vector<SpringSetup> setups;

	struct SpringPair {
		std::unique_ptr<Particle> particleA;
		std::unique_ptr<Particle> particleB;
		std::unique_ptr<SpringForceGenerator> spring;
		std::unique_ptr<SpringForceGenerator> band;
		bool useBand = false;
		Vector3D initialPosA;
		Vector3D initialPosB;
		int kIndex = 0;
		int zetaIndex = 1;

		SpringForceGenerator* active() const noexcept {
			return useBand ? band.get() : spring.get();
		}
	};

	std::vector<SpringPair> pairs;

	struct ChainSetup {
		std::unique_ptr<SpringChain> chain;
		SpringChain::Config config;
		int spacingIndex = 0;
		int restIndex = 0;
		int kIndex = 2;
		int zetaIndex = 2;
		bool windActive = false;
	};

	std::vector<ChainSetup> chains;

	ForceRegistry registry;

	void rebuildChain(ChainSetup& c);

	void registerPairSpring(const SpringPair& pair);
	void setPairForce(ForceGenerator* fg, bool active);
	void setGravityActive(bool active);

	void resetSetup();
	void resetPair();
	void resetChain();

	void updateDisplayText() override;

public:
	explicit Scene3(std::string name) : Scene(std::move(name)) {}

	~Scene3() override;

	void init() override;

	void update(double dt) override;

	void keyPress(unsigned char key, const physx::PxTransform& camera) override;

	void cleanup() override;
};
