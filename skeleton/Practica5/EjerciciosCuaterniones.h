#pragma once
#include <vector>
#include <string>
#include <PxPhysicsAPI.h>
#include "../RenderUtils.hpp"
#include "../core.hpp"
#include "SolidoRigido.h"

using namespace physx;

// Módulo independiente y autoincluido para practicar cuaterniones (no depende del resto de la Práctica 5).
// Se activa con la tecla C. Con la escena activa, cada tecla numérica (1-9) resetea la escena (borra los
// marcadores del ejercicio anterior) y comprueba la solución de ese ejercicio: crea un sólido con la
// orientación/posición que devuelva vuestra función, en verde si es correcta y en rojo si no lo es (en ese
// caso aparece además un sólido semitransparente en la orientación/posición correcta).
class EjerciciosCuaterniones {
public:
	EjerciciosCuaterniones();
	~EjerciciosCuaterniones();

	void init(PxPhysics* physics, PxScene* scene) noexcept;
	void cleanup() noexcept;
	void keyPress(unsigned char key);

	// Texto para la pantalla mientras está activo (vacío si no lo está): sus teclas y el resultado del último ejercicio
	std::string getTexto() const;

	inline bool isActiva() const noexcept { return _activa; }
	// Desactiva el módulo igual que pulsar C estando activo: borra las flechas
	void desactivar() noexcept;

	// TODO: completa cada ejercicio (ver el enunciado de la Práctica 5). Devuelve el cuaternión que da la solución.
	static PxQuat ejercicio1a();
	static PxQuat ejercicio1b();
	static PxQuat ejercicio1c();
	static PxQuat ejercicio2();
	static PxQuat ejercicio3();
	static PxQuat ejercicio4();
	static PxQuat ejercicio5();
	static PxQuat ejercicio6();
	static PxQuat ejercicio7();
	static PxQuat ejercicio8();
	static Vector3 ejercicio9_1();
	static Vector3 ejercicio9_2();

protected:
	void comprobarRotacion(int numero, int subindice, PxQuat respuesta, PxQuat esperado);
	void comprobarPosicion(int numero, int subindice, Vector3 respuesta, Vector3 esperado);

	void crearFlecha(Vector3 pos, PxQuat orientacion, Vector4 color);

	void limpiar() noexcept;

	bool _activa;
	PxPhysics* _physics;
	PxScene* _scene;
	std::vector<SolidoRigido*> _marcadores;

	int _ultimoEjercicio = 0; // 0 = ninguno comprobado todavía
	std::vector<bool> _resultados; // Si es correcta cada comprobación del último ejercicio
};
