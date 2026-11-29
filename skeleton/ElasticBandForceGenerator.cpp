#include "ElasticBandForceGenerator.h"

// La goma solo ejerce fuerza mientras está estirada (L > L0). En ese caso la parte elástica, -k * (L - L0), siempre tira de los extremos
// El amortiguamiento -b * v sí puede empujar mientras está estirada: si los extremos se acercan rápido, frena ese acercamiento
bool ElasticBandForceGenerator::isActive(float len) const noexcept {
	return len > restingLength;
}
