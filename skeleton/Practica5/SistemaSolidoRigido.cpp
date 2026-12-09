#include "SistemaSolidoRigido.h"

SistemaSolidoRigido::SistemaSolidoRigido(PxPhysics* physics, PxScene* scene) : _rng(std::random_device{}()), _u(-1.0f, 1.0f)
{
	_physics = physics;
	_scene = scene;

	_generando = false;
	_frecuencia = 1.0f;
	_tiempoDesdeUltimo = 0.0f;
	_densidad = 1.0f;

	_gravedadActiva = false;
	_vientoActivo = false;

	_origen = Vector3(0.0f, 20.0f, 0.0f);
	_velocidadMedia = Vector3(0.0f, 0.0f, 0.0f);
}

SistemaSolidoRigido::~SistemaSolidoRigido()
{
	for (auto s : _solidos) delete s;
	_solidos.clear();
}

void SistemaSolidoRigido::update(float t)
{
	_tiempoDesdeUltimo += t;
	if (_generando && _tiempoDesdeUltimo > _frecuencia) {
		generadorSR();
		_tiempoDesdeUltimo = 0.0f;
	}

	// El sistema es el dueño de sus generadores: los avanza en el tiempo una vez por paso, antes de calcular las fuerzas
	_gravedad.tick(t);
	_viento.tick(t);
	_torbellino.tick(t);

	// Aplica todas las fuerzas registradas (gravedad, viento, torbellino) ANTES de que main.cpp
	// llame a gScene->simulate(), para que PhysX las tenga en cuenta en este paso.
	_registro.updateForces();

	for (auto it = _solidos.begin(); it != _solidos.end();) {
		(*it)->actualizarVida(t);
		if ((*it)->debeMorir() || (*it)->getPosicion().y < -50.0f) {
			_registro.deleteSolidoRegistry(*it);
			delete *it;
			it = _solidos.erase(it);
		} else {
			++it;
		}
	}
}

void SistemaSolidoRigido::agregar(SolidoRigido* solido)
{
	_solidos.push_back(solido);
	if (_gravedadActiva) {
		_registro.addRegistry(&_gravedad, solido);
	}
	if (_vientoActivo) {
		_registro.addRegistry(&_viento, solido);
	}
}

void SistemaSolidoRigido::agregarConFuerza(SolidoRigido* solido, FuerzaSR fuerza)
{
	agregar(solido);

	switch (fuerza) {
		case FuerzaSR::Viento:
			// Si el viento ya está activo para todo el sistema, agregar() ya lo ha registrado y addRegistry no lo repite
			_registro.addRegistry(&_viento, solido);
			break;
		case FuerzaSR::Torbellino:
			_registro.addRegistry(&_torbellino, solido);
			break;
		default:
			break;
	}
}

void SistemaSolidoRigido::activarGeneracion(bool activa)
{
	_generando = activa;
}

void SistemaSolidoRigido::setDensidad(float densidad) noexcept
{
	_densidad = densidad > 0.05f ? densidad : 0.05f;
}

void SistemaSolidoRigido::activarGravedad(bool activa)
{
	_gravedadActiva = activa;

	for (SolidoRigido* solido : _solidos) {
		if (activa) {
			_registro.addRegistry(&_gravedad, solido);
		}
		else {
			_registro.deleteRegistry(&_gravedad, solido);
		}
	}
}

void SistemaSolidoRigido::activarViento(bool activa, Vector3 vel)
{
	_vientoActivo = activa;
	_viento.setVelocidad(vel);
}

void SistemaSolidoRigido::generadorSR()
{
	// Probad a cambiar estas dos constantes para ver cómo afecta.
	const float media = 0.0f;
	const float desviacion = 2.0f;
	std::normal_distribution<float> gauss(media, desviacion);

	const Vector3 pos = _origen + Vector3(_u(_rng), 0.0f, _u(_rng)) * 5.0f;
	const Vector3 vel = _velocidadMedia + Vector3(gauss(_rng), gauss(_rng), gauss(_rng));
	const Vector4 color(0.2f, 0.6f, 1.0f, 1.0f);

	SolidoRigido* nuevo = crearCajaDinamica(_physics, _scene, PxTransform(pos), Vector3(1.0f, 1.0f, 1.0f), _densidad, color, 15.0f);
	nuevo->comprobarDinamico()->setLinearVelocity(vel);

	agregar(nuevo);
}

SolidoRigido* SistemaSolidoRigido::crearCajaDinamica(PxPhysics* physics, PxScene* scene, PxTransform pose, Vector3 mitades, float densidad, Vector4 color, float vidaMax)
{
	// Creamos el sólido rígido (SR) de Physx según lo visto en la teoría.
	PxRigidDynamic* actor = physics->createRigidDynamic(pose);
	PxShape* forma = CreateShape(PxBoxGeometry(mitades));
	actor->attachShape(*forma);
	PxRigidBodyExt::updateMassAndInertia(*actor, densidad);
	actor->setActorFlag(PxActorFlag::eDISABLE_GRAVITY, true); // Si queremos usar la nuestra desactivar
	scene->addActor(*actor);

	// Generamos un renderizado visual del SR dentro de nuestro espacio de renderizado.
	RenderItem* ri = new RenderItem(forma, actor, color);
	forma->release();
	return new SolidoRigido(actor, ri, "caja", vidaMax);
}

SolidoRigido* SistemaSolidoRigido::crearCajaEstatica(PxPhysics* physics, PxScene* scene, PxTransform pose, Vector3 mitades, Vector4 color)
{
	// Genero un sólido rígido estático (SR) de Physx según lo visto en la teoría.
	PxRigidStatic* actor = physics->createRigidStatic(pose);
	PxShape* forma = CreateShape(PxBoxGeometry(mitades));
	actor->attachShape(*forma);
	scene->addActor(*actor);

	// Genero un renderizado visual del SR dentro de nuestro espacio de renderizado.
	RenderItem* ri = new RenderItem(forma, actor, color);
	forma->release();
	return new SolidoRigido(actor, ri, "suelo", -1.0f);
}

SolidoRigido* SistemaSolidoRigido::crearCajaDinamicaInerciaManual(PxPhysics* physics, PxScene* scene, PxTransform pose, Vector3 mitades, float masa, Vector3 inercia, Vector4 color, float vidaMax)
{
	PxRigidDynamic* actor = physics->createRigidDynamic(pose);
	PxShape* forma = CreateShape(PxBoxGeometry(mitades));
	actor->attachShape(*forma);
	actor->setMass(masa);
	actor->setMassSpaceInertiaTensor(inercia);
	actor->setActorFlag(PxActorFlag::eDISABLE_GRAVITY, true);
	scene->addActor(*actor);

	RenderItem* ri = new RenderItem(forma, actor, color);
	forma->release();
	return new SolidoRigido(actor, ri, "caja_inercia", vidaMax);
}
