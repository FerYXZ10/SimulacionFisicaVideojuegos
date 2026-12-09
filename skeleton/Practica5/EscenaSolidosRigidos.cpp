#include <ctype.h>
#include <string>
#include "EscenaSolidosRigidos.h"
#include "../TextFormat.h"

EscenaSolidosRigidos::EscenaSolidosRigidos()
{
	_activa = false;
	_physics = nullptr;
	_scene = nullptr;
	_sistema = nullptr;
	_suelo = nullptr;
	_bloqueado = nullptr;
	_bloqueadoInerciaManual = nullptr;
}

EscenaSolidosRigidos::~EscenaSolidosRigidos()
{
}

void EscenaSolidosRigidos::init(PxPhysics* physics, PxScene* scene)
{
	_physics = physics;
	_scene = scene;
	_sistema = new SistemaSolidoRigido(physics, scene);
}

void EscenaSolidosRigidos::update(float t)
{
	if (!_activa) return;

	_sistema->update(t);
}

void EscenaSolidosRigidos::desactivar()
{
	if (!_activa) {
		return;
	}
	_activa = false;
	// Al desactivarla se borran sus sólidos, que si no se seguirían viendo y simulando en cualquier escena
	reiniciar();
}

void EscenaSolidosRigidos::reiniciar()
{
	delete _sistema;
	delete _suelo;
	delete _bloqueado;
	delete _bloqueadoInerciaManual;
	_sistema = new SistemaSolidoRigido(_physics, _scene);
	_suelo = nullptr;
	_bloqueado = nullptr;
	_bloqueadoInerciaManual = nullptr;
}

std::string EscenaSolidosRigidos::getTexto() const
{
	if (!_activa || !_sistema) {
		return "";
	}

	const auto onOff = [](bool activo) noexcept { return activo ? "ON" : "OFF"; };
	std::string texto = "Practica 5 | Solidos rigidos [Y] | solidos: " + std::to_string(_sistema->getSolidos().size());
	texto += "  densidad: " + formatFloat(_sistema->getDensidad(), 2) + " [5]/[6]";
	texto += std::string("  gravedad: ") + onOff(_sistema->getGravedadActiva()) + " [1]";
	texto += std::string("  generador: ") + onOff(_sistema->getGenerando()) + " [4]\n";
	texto += "caja [2]  suelo [3]  caja con viento [B]  caja con torbellino [T]  reiniciar [0]\n";
	texto += "Par: caja bloqueada [7]  par puro [8]  caja con inercia manual [9]";
	return texto;
}

void EscenaSolidosRigidos::cleanup() noexcept
{
	delete _sistema; _sistema = nullptr;
	delete _suelo; _suelo = nullptr;
	delete _bloqueado; _bloqueado = nullptr;
	delete _bloqueadoInerciaManual; _bloqueadoInerciaManual = nullptr;
}

void EscenaSolidosRigidos::keyPress(unsigned char key)
{
	switch (toupper(key)) {
		case 'Y':
			if (_activa) {
				desactivar();
			}
			else {
				_activa = true;
			}
			break;

		case '1':
			if (!_activa) {
				break;
			}
			// Activa o desactiva la gravedad para todos los sólidos del sistema, también los que ya existen
			_sistema->activarGravedad(!_sistema->getGravedadActiva());
			break;

		case '2':
			if (!_activa) {
				break;
			}
			_sistema->agregar(SistemaSolidoRigido::crearCajaDinamica(_physics, _scene, PxTransform(Vector3(0.0f, 20.0f, 0.0f)), Vector3(1.0f, 1.0f, 1.0f), _sistema->getDensidad(), Vector4(0.9f, 0.2f, 0.2f, 1.0f), 8.0f));
			break;

		case '3':
			if (!_activa) {
				break;
			}
			delete _suelo;
			_suelo = SistemaSolidoRigido::crearCajaEstatica(_physics, _scene, PxTransform(Vector3(0.0f, 0.0f, 0.0f)), Vector3(20.0f, 0.5f, 20.0f), Vector4(0.6f, 0.6f, 0.6f, 1.0f));
			break;

		case '4':
			if (!_activa) {
				break;
			}
			_sistema->activarGeneracion(!_sistema->getGenerando());
			break;

		// Sólidos con distintas fuerzas: además de la gravedad (si se ha activado con 1), cada uno recibe la fuerza
		// de su tecla. Se crean con la densidad actual del sistema, así que 5 y 6 cambian cómo les afecta la fuerza
		case 'B': // Viento: sale a un lado de la escena y el viento, de 20 m/s en +x, lo arrastra
			if (!_activa) {
				break;
			}
			_sistema->agregarConFuerza(SistemaSolidoRigido::crearCajaDinamica(_physics, _scene, PxTransform(Vector3(-15.0f, 20.0f, 0.0f)), Vector3(1.0f, 1.0f, 1.0f), _sistema->getDensidad(), Vector4(0.2f, 0.8f, 0.9f, 1.0f), 10.0f), FuerzaSR::Viento);
			break;

		case 'T': // Torbellino: sale a 5 m del eje para que gire, además de subir hacia la altura 50 del torbellino
			if (!_activa) {
				break;
			}
			_sistema->agregarConFuerza(SistemaSolidoRigido::crearCajaDinamica(_physics, _scene, PxTransform(Vector3(5.0f, 5.0f, 0.0f)), Vector3(1.0f, 1.0f, 1.0f), _sistema->getDensidad(), Vector4(0.7f, 0.3f, 0.9f, 1.0f), 10.0f), FuerzaSR::Torbellino);
			break;

		case '5':
			if (!_activa) {
				break;
			}
			_sistema->setDensidad(_sistema->getDensidad() * 1.5f);
			break;

		case '6':
			if (!_activa) {
				break;
			}
			_sistema->setDensidad(_sistema->getDensidad() / 1.5f);
			break;

		case '7':
			if (!_activa) {
				break;
			}
			delete _bloqueado;
			_bloqueado = SistemaSolidoRigido::crearCajaDinamica(_physics, _scene, PxTransform(Vector3(0.0f, 15.0f, 0.0f)), Vector3(3.0f, 0.3f, 1.0f), 1.0f, Vector4(0.2f, 0.9f, 0.2f, 1.0f));
			// No lo añadimos al sistema (_sistema->agregar), así que no queda registrado con ningún generador
			// de fuerza: no recibirá gravedad ni ninguna otra fuerza continua salvo lo que le apliquemos aquí.
			_bloqueado->bloquearTraslacion();
			break;

		case '8':
			if (!_activa || !_bloqueado) {
				break;
			}
			_bloqueado->aplicarParPuro(Vector3(0.0f, 300.0f, 0.0f));
			if (_bloqueadoInerciaManual) {
				_bloqueadoInerciaManual->aplicarParPuro(Vector3(0.0f, 300.0f, 0.0f));
			}
			break;

		case '9':
			if (!_activa) {
				break;
			}
			delete _bloqueadoInerciaManual;
			{
				// Si calcularInerciaCaja está bien, este sólido girará igual que aquel.
				Vector3 mitades(3.0f, 0.3f, 1.0f);
				float masa = 7.2f;
				Vector3 inercia = SolidoRigido::calcularInerciaCaja(masa, mitades);
				_bloqueadoInerciaManual = SistemaSolidoRigido::crearCajaDinamicaInerciaManual(_physics, _scene, PxTransform(Vector3(10.0f, 15.0f, 0.0f)), mitades, masa, inercia, Vector4(0.9f, 0.9f, 0.2f, 1.0f));
			}
			// Tampoco se añade al sistema: sin gravedad ni ninguna otra fuerza continua salvo el par de la tecla 8.
			_bloqueadoInerciaManual->bloquearTraslacion();
			break;

		case '0':
			if (!_activa) {
				break;
			}
			reiniciar();
			break;

		default:
			break;
	}
}
