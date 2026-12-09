#pragma once
#include "GeneradorFuerzaSR.h"

// Fuerza proporcional a la velocidad del sólido relativa al aire (a mayor diferencia de velocidad, más empuje).
// Fórmula del viento: F = k1 * (v_viento - v) + k2 * |v_viento - v| * (v_viento - v)
class VientoSR : public GeneradorFuerzaSR {
public:
	// Rozamiento lineal (kg/s) y cuadrático (kg/m) por defecto
	static constexpr float K1_POR_DEFECTO = 2.0f;
	// k2 = 1/2 * d_aire * C_d * A para los cubos de 2 m de lado que crea el sistema (C_d = 1.05, A = 4 m^2)
	static constexpr float K2_POR_DEFECTO = 0.5f * 1.225f * 1.05f * 4.0f;

	VientoSR(Vector3 vel = Vector3(20.0f, 0.0f, 0.0f), float k1 = K1_POR_DEFECTO, float k2 = K2_POR_DEFECTO);

	// Guarda el paso de tiempo, que hace falta para limitar el rozamiento
	void tick(float t) noexcept override;
	void updateForce(SolidoRigido* solido) override;

	inline void setVelocidad(Vector3 v) { _vel = v; }
	inline Vector3 getVelocidad() const { return _vel; }

protected:
	// Velocidad del aire en una posición. En el viento es la misma en todas partes; el torbellino la redefine
	virtual Vector3 velocidadAire(const Vector3& posicion) const;

	Vector3 _vel;
	float _k1;
	float _k2;
	float _paso = 0.0f;
};
