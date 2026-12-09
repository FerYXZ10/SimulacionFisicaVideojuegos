#pragma once
#include <map>
#include "GeneradorFuerzaSR.h"
#include "SolidoRigido.h"

typedef std::pair<GeneradorFuerzaSR*, SolidoRigido*> RFSRPair;

// Empareja generadores de fuerza con los solidos que deben recibirlos (igual que ParticleForceRegistry
// para particulas). Permite que cada solido reciba de forma independiente solo las fuerzas que le
// correspondan, aunque varios solidos compartan el mismo generador (p.ej. el mismo viento).
class RegistroFuerzasSR : public std::multimap<GeneradorFuerzaSR*, SolidoRigido*> {
public:
	void updateForces() {
		for (auto it = begin(); it != end(); it++) {
			it->first->updateForce(it->second);
		}
	}

	// No registra dos veces la misma pareja: el sólido recibiría la fuerza el doble de veces
	void addRegistry(GeneradorFuerzaSR* gen, SolidoRigido* solido) {
		if (!contiene(gen, solido)) {
			insert(RFSRPair(gen, solido));
		}
	}

	bool contiene(GeneradorFuerzaSR* gen, const SolidoRigido* solido) const {
		const auto rango = equal_range(gen);
		for (auto it = rango.first; it != rango.second; ++it) {
			if (it->second == solido) {
				return true;
			}
		}
		return false;
	}

	// Deja de aplicar ese generador a ese sólido
	void deleteRegistry(GeneradorFuerzaSR* gen, const SolidoRigido* solido) {
		const auto rango = equal_range(gen);
		for (auto it = rango.first; it != rango.second; ++it) {
			if (it->second == solido) {
				erase(it);
				return;
			}
		}
	}

	void deleteSolidoRegistry(const SolidoRigido* solido) noexcept {
		for (auto it = begin(); it != end(); ) {
			if (it->second == solido) it = erase(it);
			else it++;
		}
	}

	void deleteGenerador(const GeneradorFuerzaSR* gen) noexcept {
		for (auto it = begin(); it != end();) {
			if (it->first == gen) it = erase(it);
			else it++;
		}
	}
};
