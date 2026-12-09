#include "VientoSR.h"
#include <algorithm>

VientoSR::VientoSR(Vector3 vel, float k1, float k2)
{
	_vel = vel;
	_k1 = k1;
	_k2 = k2;
}

void VientoSR::tick(float t) noexcept
{
	_paso = t;
}

void VientoSR::updateForce(SolidoRigido* solido)
{
	PxRigidDynamic* d = solido->comprobarDinamico();
	if (!d) return;

	// F = (k1 + k2 * |v_aire - v|) * (v_aire - v)
	const Vector3 velRelativa = velocidadAire(d->getGlobalPose().p) - d->getLinearVelocity();
	float coeficiente = _k1 + _k2 * velRelativa.magnitude();

	// Con un coeficiente mayor que m / dt el sólido pasaría de largo la velocidad del aire en un paso y la
	// simulación explotaría. Con este límite, como mucho la iguala en ese paso
	if (_paso > 0.0f) {
		coeficiente = std::min<float>(coeficiente, d->getMass() / _paso);
	}

	d->addForce(velRelativa * coeficiente);
}

Vector3 VientoSR::velocidadAire(const Vector3& posicion) const
{
	PX_UNUSED(posicion);
	return _vel;
}
