#pragma once
#include "Scene.h"
#include <memory>
#include "Particle.h"
#include "ForceRegistry.h"
#include "GravityForceGenerator.h"
#include "BuoyancyForceGenerator.h"

enum class DragMode { None, Linear, Quadratic, Count };

class Scene4 : public Scene
{
private:
	std::unique_ptr<GravityForceGenerator> gravity;
	std::unique_ptr<BuoyancyForceGenerator> buoyancy;
	std::unique_ptr<Particle> body;

	int massIndex = 1;
	int volumeIndex = 1;
	int liquidIndex = 0;
	DragMode dragMode = DragMode::None;
	IntegrationMethod integrationMethod = IntegrationMethod::Verlet;
	double impulseTimer = 0.0;

	// Valores del último paso, guardados antes de integrar para que todo el texto sea del mismo paso que las fuerzas
	float lastImmersed = 0.0f; // Proporción sumergida (0-1)
	float lastBuoyancyForce = 0.0f; // N
	float lastDragCoefficient = 0.0f; // kg/s
	float lastDragForce = 0.0f; // N
	bool lastDragLimited = false;

	ForceRegistry registry;

	void createBody(const Vector3D& position, const Vector3D& velocity);
	void resetBody();
	void resetStepInfo() noexcept;
	void applyLiquid();

	void updateDisplayText() override;

public:
	explicit Scene4(std::string name) : Scene(std::move(name)) {}

	~Scene4() override;

	void init() override;

	void update(double dt) override;

	void keyPress(unsigned char key, const physx::PxTransform& camera) override;

	void cleanup() override;
};
