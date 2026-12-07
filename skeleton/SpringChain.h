#pragma once
#include "Particle.h"
#include "SpringForceGenerator.h"
#include "ElasticBandForceGenerator.h"
#include "ForceRegistry.h"
#include <vector>
#include <memory>
class SpringChain
{
public:
	struct Config {
		Vector3D anchor = Vector3D(0, 15, 0);
		int numParticles = 8;
		float spacing = 1.0f; // Distancia inicial entre partículas consecutivas
		float restLength = 1.0f; // Longitud de reposo L0 de cada muelle
		float k = 30.0f;
		float dampingRatio = 0.025f; // Ratio de amortiguamiento (zeta)
		float particleMass = 1.0f;
		float particleRadius = 0.2f;
		Vector4 particleColor = Vector4(0.3f, 0.6f, 1.0f, 1.0f);
	};

	explicit SpringChain(const Config& config);
	~SpringChain() = default;

	SpringChain(const SpringChain&) = delete;
	SpringChain& operator=(const SpringChain&) = delete;

	void update(double dt, IntegrationMethod integrationMethod);
	void toggleBand();
	void setK(float _k) noexcept;

	float getK() const noexcept;
	bool isUsingBand() const noexcept;
	int getNumParticles() const noexcept;
	void setDampingRatio(float dampingRat) noexcept;
	float getDampingRatio() const noexcept;

	void setAnchorStatic(bool isStatic) noexcept;
	bool isAnchorStatic() const noexcept;

	// Altura (y) de la partícula más baja de la cadena
	float getLowestY() const noexcept;

	void applyImpulseToEnd(const Vector3D& force, double duration) noexcept;

	void addGlobalForce(ForceGenerator* force);
	void removeGlobalForce(ForceGenerator* force);

private:
	void createParticles(const Config& c);
	void createLinks(const Config& c);

	// Cada enlace une particles[i] y particles[i+1]. Tiene un muelle y una goma (un único generador cada uno, registrado para las dos partículas); solo uno está en el registro
	struct Link {
		std::unique_ptr<SpringForceGenerator> spring;
		std::unique_ptr<SpringForceGenerator> band;

		SpringForceGenerator* active(bool useBand) const noexcept {
			return useBand ? band.get() : spring.get();
		}
	};

	// Añade o quita del registro el generador activo de un enlace, para sus dos extremos
	void registerLink(const Link& l);
	void unregisterLink(const Link& l);

	std::vector<std::unique_ptr<Particle>> particles; // particles[0] = anclaje (estático salvo que se suelte)
	std::vector<Link> links;
	ForceRegistry registry;
	bool useBand = false;
	float k;
	float dampingRatio;

	Vector3D impulseForce = Vector3D(0.0f, 0.0f, 0.0f);
	double impulseTimer = 0.0;
};
