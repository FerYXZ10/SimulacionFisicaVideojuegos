#pragma once
#include "VientoSR.h"

// Campo de velocidades que gira en torno al eje Y que pasa por _centro, más un empuje hacia arriba.
// Fórmula del torbellino: v = K * (-(z - z_c), 50 - (y - y_c), x - x_c). La fuerza es la del viento con esa velocidad
class TorbellinoSR : public VientoSR {
public:
	// K por defecto: con K = 1 el aire da una vuelta cada 2 * pi = 6.3 s. Valores mucho mayores dan velocidades de cientos de m/s
	TorbellinoSR(Vector3 centro = Vector3(0.0f, 0.0f, 0.0f), float intensidad = 1.0f, float k1 = K1_POR_DEFECTO, float k2 = K2_POR_DEFECTO);

	inline void setCentro(Vector3 c) { _centro = c; }
	inline void setIntensidad(float i) noexcept { _intensidad = i; }

protected:
	Vector3 velocidadAire(const Vector3& posicion) const override;

	Vector3 _centro;
	float _intensidad; // K de la ecuación
};
