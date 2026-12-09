#pragma once
#include <vector>
#include <random>
#include "SolidoRigido.h"
#include "GravedadSR.h"
#include "VientoSR.h"
#include "TorbellinoSR.h"
#include "RegistroFuerzasSR.hpp"

// Fuerzas que se pueden asignar a un sólido concreto al añadirlo, además de las activas para todo el sistema
enum class FuerzaSR { Viento, Torbellino };

// Gestiona un conjunto de sólidos rígidos: los genera automáticamente, les activa las fuerzas
// del sistema y los elimina cuando mueren. Es el equivalente a vuestro ParticleSystem.
class SistemaSolidoRigido {
public:
	SistemaSolidoRigido(PxPhysics* physics, PxScene* scene);
	~SistemaSolidoRigido();

	// Genera (si toca), aplica fuerzas y limpia los sólidos muertos. Llamadlo cada frame antes de gScene->simulate().
	void update(float t);

	// Añade un sólido creado fuera del sistema (p.ej. con una tecla) para que el sistema lo gestione:
	// lo registra con la gravedad y/o el viento SOLO si estan activos para el sistema (por defecto,
	// ninguno lo está: un sólido nuevo usa la gravedad automática de PhysX hasta que activéis la manual).
	void agregar(SolidoRigido* solido);

	// Igual que agregar(), pero además el sólido recibe la fuerza indicada aunque no esté activa para el sistema
	void agregarConFuerza(SolidoRigido* solido, FuerzaSR fuerza);

	void activarGeneracion(bool activa);
	void setDensidad(float densidad) noexcept;
	inline float getDensidad() const noexcept { return _densidad; }

	// La gravedad se trata como cualquier otro generador de fuerza: activarla o desactivarla aquí la pone o la quita
	// a los sólidos que ya están en el sistema y a los nuevos que se añadan; sois vosotros quiénes debéis aseguraros
	// de no tener a la vez la gravedad automática de PhysX (PxActorFlag::eDISABLE_GRAVITY) y esta activas,
	// o el sólido caerá con el doble de aceleración.
	void activarGravedad(bool activa);
	inline bool getGravedadActiva() const noexcept { return _gravedadActiva; }
	inline bool getGenerando() const noexcept { return _generando; }
	void activarViento(bool activa, Vector3 vel = Vector3(20.0f, 0.0f, 0.0f));

	inline const std::vector<SolidoRigido*>& getSolidos() const { return _solidos; }

	// Creación de sólidos rígidos (los generadores de fuerza solo se encargan de aplicarles fuerzas).
	static SolidoRigido* crearCajaDinamica(PxPhysics* physics, PxScene* scene, PxTransform pose, Vector3 mitades, float densidad, Vector4 color, float vidaMax = -1.0f);
	static SolidoRigido* crearCajaEstatica(PxPhysics* physics, PxScene* scene, PxTransform pose, Vector3 mitades, Vector4 color);
	static SolidoRigido* crearCajaDinamicaInerciaManual(PxPhysics* physics, PxScene* scene, PxTransform pose, Vector3 mitades, float masa, Vector3 inercia, Vector4 color, float vidaMax = -1.0f);

protected:
	// Genera un nuevo sólido en una posición con dispersión uniforme y con una velocidad que sigue una
	// distribución gaussiana (media y desviación típica definidas como constantes dentro de la función).
	void generadorSR();

	PxPhysics* _physics;
	PxScene* _scene;

	std::vector<SolidoRigido*> _solidos;

	RegistroFuerzasSR _registro;
	GravedadSR _gravedad;
	VientoSR _viento;
	TorbellinoSR _torbellino;

	bool _generando;
	float _frecuencia; // segundos entre generaciones
	float _tiempoDesdeUltimo;
	float _densidad;

	bool _gravedadActiva;
	bool _vientoActivo;

	Vector3 _origen;
	Vector3 _velocidadMedia;

	std::mt19937 _rng;
	std::uniform_real_distribution<float> _u;
};
