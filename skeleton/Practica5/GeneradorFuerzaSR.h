#pragma once
#include "SolidoRigido.h"

// Base de los generadores de fuerza para sólidos rígidos (equivalente a ForceGenerator para partículas).
class GeneradorFuerzaSR {
public:
	virtual void updateForce(SolidoRigido* solido) = 0;
	virtual ~GeneradorFuerzaSR() {}

	// Avanza en el tiempo el estado propio del generador. La llama su dueño una vez por paso, antes de calcular
	// las fuerzas (igual que tick() en ForceGenerator)
	virtual void tick(float t) { PX_UNUSED(t); }
};
