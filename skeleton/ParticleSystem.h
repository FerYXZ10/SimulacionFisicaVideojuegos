#pragma once
#include "Particle.h"
#include "ForceGenerator.h"
#include "ForceRegistry.h"
#include <random>
#include <algorithm>
#include <memory>
class ParticleSystem
{
public:
	struct Config {
		Vector3D origin = Vector3D(0.0f, 0.0f, 0.0f); // Origen del sistema de partículas
		float spawnRate = 10.0f; // Partículas por segundo
		float posVariance = 0.0f; // Varianza de la posición inicial
		float maxPosOffset = 0.0f; // Desplazamiento máximo de la posición inicial
		Vector3D meanVelocity = Vector3D(0.0f, 0.0f, 0.0f); // Velocidad media inicial
		float velVariance = 0.0f; // Varianza de la velocidad
		float maxVelMagnitude = 100.0f; // Magnitud máxima de la velocidad inicial

		double maxLifetime = 1.0; // Tiempo de vida
		float radius = 0.2f; // Tamaño de la partícula
		Vector4 color = Vector4(1.0f, 1.0f, 1.0f, 1.0f); // Color
		float damping = 1.0f; // Damping
		float mass = 1.0f; // Masa

		float maxDistanceSq = 100.0f * 100.0f; // Distancia máxima al origen
		IntegrationMethod integrationMethod = IntegrationMethod::Verlet; // Método de integración de las partículas
	};

	ParticleSystem(const Config& config);
	~ParticleSystem();

	void tick(double dt);
	void update(double dt);
	Vector3D getOrigin() const noexcept;
	void setOrigin(const Vector3D& newOrigin) noexcept;
	void setActive(bool active) noexcept;
	bool isActive() const noexcept;
	size_t getParticleCount() const noexcept;
	ForceGenerator* addForceGenerator(std::unique_ptr<ForceGenerator> fg, bool active = true);
	void removeForceGenerator(ForceGenerator* fg);
	void setForceActive(ForceGenerator* fg, bool active);
	bool isForceActive(const ForceGenerator* fg) const noexcept;
	void cleanup() noexcept;

	static float varianceToStdDev(float variance) noexcept;

	// Vector cuyas componentes salen de N(mean_i, stdDev): la salida es la propia distribución, no un ruido sumado a la media.
	// Si se aleja de limitCenter más de maxDistance, se descarta y se saca otro, así que sigue una normal truncada
	static Vector3D sampleNormal(std::mt19937& rng, std::normal_distribution<float>& normal, const Vector3D& mean, float stdDev, const Vector3D& limitCenter, float maxDistance);

private:
	bool active = true;

	Config config;
	std::vector<std::unique_ptr<Particle>> particles;

	std::mt19937 rng;
	std::normal_distribution<float> normalDistribution;
	float posStdDev;
	float velStdDev;
	std::uniform_real_distribution<double> lifeTimeDistribution;

	double spawnAccumulator = 0.0;

	struct OwnedForce {
		std::unique_ptr<ForceGenerator> generator;
		bool active;
	};
	std::vector<OwnedForce> forces;
	ForceRegistry registry;


	void generateParticle();
};

