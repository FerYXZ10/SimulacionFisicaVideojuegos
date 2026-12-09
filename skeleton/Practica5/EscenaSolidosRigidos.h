#pragma once
#include <string>
#include "SolidoRigido.h"
#include "SistemaSolidoRigido.h"

class EscenaSolidosRigidos {
public:
	EscenaSolidosRigidos();
	~EscenaSolidosRigidos();

	void init(PxPhysics* physics, PxScene* scene);
	void update(float t);
	void cleanup() noexcept;
	void keyPress(unsigned char key);

	// Texto para la pantalla mientras está activa (vacío si no lo está): su estado y sus teclas
	std::string getTexto() const;

	inline bool isActiva() const noexcept { return _activa; }
	// Desactiva la escena igual que pulsar Y estando activa: borra sus sólidos
	void desactivar();

protected:
	// Borra todos los sólidos y crea un sistema vacío (tecla 0 y al desactivar la escena)
	void reiniciar();

	bool _activa;
	PxPhysics* _physics;
	PxScene* _scene;

	SistemaSolidoRigido* _sistema;
	SolidoRigido* _suelo;
	SolidoRigido* _bloqueado; // Actividad 3: solido con la traslacion bloqueada, inercia automatica de PhysX
	SolidoRigido* _bloqueadoInerciaManual; // Actividad 3: igual que _bloqueado pero con inercia calculada a mano
};
