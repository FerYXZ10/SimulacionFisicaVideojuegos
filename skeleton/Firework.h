#pragma once
#include "ParticleSystem.h"
#include "GravityForceGenerator.h"
#include "ForceRegistry.h"
#include "PhysicsConstants.h"
#include <utility>
#include <cmath>
#include <memory>
class Firework
{
public:
	struct Config {
		Vector3D origin = Vector3D(0.0f, 0.0f, 0.0f); // Origen del que sale el cohete
		float posVariance = 0.0f; // Varianza de la posición inicial
		float maxPosOffset = 0.0f; // Desplazamiento máximo de la posición inicial
		Vector3D meanVelocity = Vector3D(0.0f, 50.0f, 0.0f); // Velocidad media inicial
		float velVariance = 0.0f; // Varianza de la velocidad
		float maxVelMagnitude = 100.0f; // Magnitud máxima de la velocidad inicial
		float radius = 1.0f; // Tamaño de la partícula
		Vector4 color = Vector4(1.0f, 1.0f, 1.0f, 1.0f); // Color del cohete
		float damping = 1.0f; // Damping
		float mass = 1.0f; // Masa del cohete
		float gravity = EARTH_GRAVITY; // Gravedad (m/s2, hacia abajo) del cohete y de su explosión
		float explosionMaxDistance = 140.0f; // Distancia máxima de las partículas de la explosión a su centro
		IntegrationMethod integrationMethod = IntegrationMethod::Verlet; // Método de integración del cohete
		std::vector<Vector4> explosionColors; // Paleta de colores de las partículas de la explosión
	};

	Firework(const Config& conf, const ParticleSystem::Config& explConfig);
	~Firework() = default;

	Firework(const Firework&) = delete;
	Firework& operator=(const Firework&) = delete;

	void update(double dt);
	bool isFinished() const noexcept;
	size_t getParticleCount() const noexcept;

	void addForceGenerator(std::unique_ptr<ForceGenerator> fg);

private:
	Config config;
	std::mt19937 rng;
	std::normal_distribution<float> velDistribution;
	std::normal_distribution<float> posDistribution;
	std::unique_ptr<Particle> rocket;
	ParticleSystem::Config explosionConfig;
	std::vector<std::pair<std::unique_ptr<ParticleSystem>, double>> explosions;
	std::vector<std::unique_ptr<ForceGenerator>> forceGenerators;
	ForceRegistry registry;
};

