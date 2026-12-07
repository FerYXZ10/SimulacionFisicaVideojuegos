#pragma once
#include "ForceGenerator.h"
#include <memory>

class GravityForceGenerator;

class BuoyancyForceGenerator : public ForceGenerator
{
public:
	BuoyancyForceGenerator(const GravityForceGenerator& gravity, float surfaceY, float liquidDensity, float liquidDragK1PerArea = 0.0f, float liquidDragK2PerArea = 0.0f, float surfaceHalfSize = 20.0f, float liquidDepth = 20.0f, Vector4 surfaceColor = Vector4(0.0f, 0.3f, 1.0f, 0.5f), Vector4 liquidColor = Vector4(0.0f, 0.3f, 1.0f, 0.25f));

	void tick(double dt) noexcept override;

	void updateForce(Particle* p) override;

	void setLiquid(float density, float dragK1PerArea, float dragK2PerArea) noexcept;

	float getLiquidDensity() const noexcept;
	float getSurfaceY() const noexcept;

	// k1 (kg/s) y k2 (kg/m) para el objeto: su valor por unidad de área multiplicado por su sección.
	// Como los dos escalan igual con el área, la velocidad a la que se igualan (k1 / k2) es la misma para cualquier tamaño
	float getDragK1(const Particle* p) const;
	float getDragK2(const Particle* p) const;

	// Proporción del objeto que está bajo la superficie (0 = fuera, 1 = sumergido del todo)
	// Supone gravedad vertical
	float getImmersedFraction(const Particle* p) const;

	struct DragInfo {
		float coefficient; // Coeficiente que se aplica de verdad (kg/s): (k1 + k2 * |v|) * sumergido, limitado a m / dt
		float force; // Módulo de la fuerza de rozamiento (N): coefficient * |v|, en sentido contrario a la velocidad
		bool limited; // Indica si el límite m / dt ha recortado el rozamiento

	};

	// Lo que el generador aplica a una partícula en su posición y velocidad actuales
	struct ForceInfo {
		float immersed; // Proporción sumergida (0-1)
		float buoyancy; // Módulo del empuje (N): E = d_l * V * sumergido * g, en sentido contrario a la gravedad
		DragInfo drag;
	};

	ForceInfo getForceInfo(const Particle* p) const;

private:
	DragInfo getDragInfo(const Particle* p, float immersed) const;
	float getBuoyancyForce(const Particle* p, float immersed) const;

	float getDragLimit(const Particle* p) const noexcept;

	const GravityForceGenerator* gravity;
	float liquidDensity; // Densidad del líquido (kg/m^3)

	float liquidDragK1PerArea; // Rozamiento lineal por unidad de área (kg/(s * m^2))

	float liquidDragK2PerArea; // Rozamiento cuadrático por unidad de área, 1/2 * d_l * C_d (kg/m^3)

	double stepDt = 0.0;

	std::unique_ptr<Particle> liquidSurface; // Caja muy plana y estática que representa la superficie del líquido
	std::unique_ptr<Particle> liquidVolume; // Caja estática semitransparente bajo la superficie; solo es visual
};
