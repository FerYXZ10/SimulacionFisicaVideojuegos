#include "TorbellinoSR.h"

namespace {
	constexpr float ALTURA_EMPUJE = 50.0f; // Término 50 - (y - y_c) de la ecuación del torbellino vista en clase
}

TorbellinoSR::TorbellinoSR(Vector3 centro, float intensidad, float k1, float k2) : VientoSR(Vector3(0.0f, 0.0f, 0.0f), k1, k2)
{
	_centro = centro;
	_intensidad = intensidad;
}

Vector3 TorbellinoSR::velocidadAire(const Vector3& posicion) const
{
	// v = K * (-(z - z_c), 50 - (y - y_c), x - x_c)
	const Vector3 rel = posicion - _centro;
	return Vector3(-rel.z, ALTURA_EMPUJE - rel.y, rel.x) * _intensidad;
}
