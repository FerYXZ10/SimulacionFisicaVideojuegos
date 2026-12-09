#include <ctype.h>
#include <cmath>
#include "EjerciciosCuaterniones.h"

EjerciciosCuaterniones::EjerciciosCuaterniones()
{
	_activa = false;
	_physics = nullptr;
	_scene = nullptr;
}

EjerciciosCuaterniones::~EjerciciosCuaterniones()
{
}

void EjerciciosCuaterniones::init(PxPhysics* physics, PxScene* scene) noexcept
{
	_physics = physics;
	_scene = scene;
}

void EjerciciosCuaterniones::cleanup() noexcept
{
	limpiar();
}

void EjerciciosCuaterniones::desactivar() noexcept
{
	if (!_activa) {
		return;
	}
	_activa = false;
	// Al desactivarlo se borran las flechas, que si no se seguirían viendo en cualquier escena
	limpiar();
	_ultimoEjercicio = 0;
}

void EjerciciosCuaterniones::limpiar() noexcept
{
	for (auto m : _marcadores) delete m;
	_marcadores.clear();
	_resultados.clear();
}

// Coloca una flecha en la orientación "respuesta". Verde si coincide con "esperado", rojo si no (recordad
// que un cuaternión y su opuesto representan la misma rotación). Si está mal, añade una flecha
// semitransparente en la orientación correcta para poder comparar. A partir del ejercicio 2, todos parten
// del mismo punto y también se dibuja su orientación inicial (identidad) en gris, para comparar antes/después.
void EjerciciosCuaterniones::comprobarRotacion(int numero, int subindice, PxQuat respuesta, PxQuat esperado)
{
	PxQuat r = respuesta.getNormalized();
	PxQuat e = esperado.getNormalized();
	bool correcto = fabsf(r.dot(e)) > 0.999f;
	_resultados.push_back(correcto);

	// El ejercicio 1 muestra sus tres sub-casos (1a/1b/1c) a la vez, cada uno en su propio hueco por
	// subíndice. Del 2 en adelante, todos usan el mismo punto: la escena se resetea entre teclas, así que
	// no hace falta separarlos, y usar siempre el mismo sitio hace más fácil comparar.
	Vector3 base = (numero == 1) ? Vector3(5.0f, 5.0f + static_cast<float>(subindice) * 3.0f, 0.0f) : Vector3(0.0f, 10.0f, 0.0f);
	Vector4 color = correcto ? Vector4(0.0f, 1.0f, 0.0f, 1.0f) : Vector4(1.0f, 0.0f, 0.0f, 1.0f);

	if (numero != 1) {
		crearFlecha(base, PxQuat(PxIdentity), Vector4(0.6f, 0.6f, 0.6f, 1.0f));
	}

	crearFlecha(base, r, color);

	if (!correcto) {
		crearFlecha(base, e, Vector4(0.0f, 0.0f, 1.0f, 0.35f));
	}
}

void EjerciciosCuaterniones::crearFlecha(Vector3 pos, PxQuat orientacion, Vector4 color)
{
	PxTransform poseVara(pos, orientacion.getNormalized());

	PxRigidStatic* vara = _physics->createRigidStatic(poseVara);
	PxShape* formaVara = CreateShape(PxBoxGeometry(0.15f, 0.15f, 1.5f));
	vara->attachShape(*formaVara);
	_scene->addActor(*vara);
	_marcadores.push_back(new SolidoRigido(vara, new RenderItem(formaVara, vara, color), "flecha"));
	formaVara->release();

	PxTransform poseAleta = poseVara.transform(PxTransform(Vector3(0.35f, 0.0f, 1.1f)));
	PxRigidStatic* aleta = _physics->createRigidStatic(poseAleta);
	PxShape* formaAleta = CreateShape(PxBoxGeometry(0.5f, 0.12f, 0.3f));
	aleta->attachShape(*formaAleta);
	_scene->addActor(*aleta);
	_marcadores.push_back(new SolidoRigido(aleta, new RenderItem(formaAleta, aleta, color), "flecha_aleta"));
	formaAleta->release();
}

// Igual que comprobarRotacion pero comparando una posición (Actividad 4, ejercicio 9).
void EjerciciosCuaterniones::comprobarPosicion(int numero, int subindice, Vector3 respuesta, Vector3 esperado)
{
	bool correcto = (respuesta - esperado).magnitude() < 0.1f;
	_resultados.push_back(correcto);
	Vector4 color = correcto ? Vector4(0.0f, 1.0f, 0.0f, 1.0f) : Vector4(1.0f, 0.0f, 0.0f, 1.0f);
	Vector3 offset(static_cast<float>(numero) * 5.0f, 0.0f, static_cast<float>(subindice) * 8.0f);

	PxRigidStatic* actor = _physics->createRigidStatic(PxTransform(respuesta + offset));
	PxShape* forma = CreateShape(PxSphereGeometry(0.5f));
	actor->attachShape(*forma);
	_scene->addActor(*actor);
	_marcadores.push_back(new SolidoRigido(actor, new RenderItem(forma, actor, color), "ejercicio"));
	forma->release();

	if (!correcto) {
		PxRigidStatic* fantasma = _physics->createRigidStatic(PxTransform(esperado + offset));
		PxShape* formaFantasma = CreateShape(PxSphereGeometry(0.5f));
		fantasma->attachShape(*formaFantasma);
		_scene->addActor(*fantasma);
		_marcadores.push_back(new SolidoRigido(fantasma, new RenderItem(formaFantasma, fantasma, Vector4(0.0f, 0.0f, 1.0f, 0.35f)), "esperado"));
		formaFantasma->release();
	}
}

void EjerciciosCuaterniones::keyPress(unsigned char key)
{
	const PxQuat ROT_30_X(PxPi / 6.0f, Vector3(1.0f, 0.0f, 0.0f));

	switch (toupper(key)) {
	case 'C':
		if (_activa) {
			desactivar();
		}
		else {
			_activa = true;
		}
		break;

	case '1':
		if (!_activa) break;
		limpiar();
		comprobarRotacion(1, 0, ejercicio1a(), PxQuat(PxPi / 6.0f, Vector3(1.0f, 0.0f, 0.0f)));
		comprobarRotacion(1, 1, ejercicio1b(), PxQuat(PxPi / 3.0f, Vector3(0.0f, 1.0f, 0.0f)));
		comprobarRotacion(1, 2, ejercicio1c(), PxQuat(PxPi, Vector3(0.0f, 0.0f, 1.0f)));
		break;

	case '2':
		if (!_activa) break;
		limpiar();
		comprobarRotacion(2, 0, ejercicio2(), ROT_30_X);
		break;

	case '3':
		if (!_activa) break;
		limpiar();
		comprobarRotacion(3, 0, ejercicio3(), ROT_30_X);
		break;

	case '4':
		if (!_activa) break;
		limpiar();
		comprobarRotacion(4, 0, ejercicio4(), ROT_30_X);
		break;

	case '5':
		if (!_activa) break;
		limpiar();
		comprobarRotacion(5, 0, ejercicio5(), ROT_30_X);
		break;

	case '6':
		if (!_activa) break;
		limpiar();
		comprobarRotacion(6, 0, ejercicio6(), PxQuat(PxPi / 4.0f, Vector3(0.0f, 0.0f, 1.0f)));
		break;

	case '7':
	{
		if (!_activa) break;
		limpiar();
		PxQuat esperado7 = PxQuat(50.0f * PxPi / 180.0f, Vector3(1.0f, 0.0f, 0.0f)) * PxQuat(25.0f * PxPi / 180.0f, Vector3(0.0f, 1.0f, 0.0f));
		comprobarRotacion(7, 0, ejercicio7(), esperado7);
		break;
	}

	case '8':
	{
		if (!_activa) break;
		limpiar();
		PxQuat esperado8 = PxQuat(50.0f * PxPi / 180.0f, Vector3(1.0f, 0.0f, 0.0f)) * PxQuat(25.0f * PxPi / 180.0f, Vector3(0.0f, 1.0f, 0.0f));
		comprobarRotacion(8, 0, ejercicio8(), esperado8);
		break;
	}

	case '9':
	{
		if (!_activa) break;
		limpiar();
		PxQuat q(0.0f, 0.22f, 0.0f, 0.98f); // x,y,z,w segun el constructor de PxQuat
		Vector3 esperado9_1 = q.getNormalized().rotate(Vector3(10.0f, 20.0f, 30.0f));
		comprobarPosicion(9, 0, ejercicio9_1(), esperado9_1);
		comprobarPosicion(9, 1, ejercicio9_2(), Vector3(0.0f, 0.0f, 0.0f));
		break;
	}

	default:
		break;
	}

	if (_activa && key >= '1' && key <= '9') {
		_ultimoEjercicio = key - '0';
	}
}

std::string EjerciciosCuaterniones::getTexto() const
{
	if (!_activa) {
		return "";
	}

	std::string texto = "Practica 5 | Cuaterniones [C] | ";
	if (_ultimoEjercicio == 0) {
		texto += "pulsa un numero para comprobar ese ejercicio";
	}
	else {
		texto += "ejercicio " + std::to_string(_ultimoEjercicio) + ":";
		for (const bool correcto : _resultados) {
			texto += correcto ? " correcto" : " incorrecto";
		}
	}
	texto += "\n1 matrices (1a, 1b, 1c)  2 Euler z-x-z  3 eje y angulo  4 cuaternion  5 Euler z-y-z  6 matriz R  7 matriz extrinseca  8 cuaternion del 7  9 rotar un punto\n";
	texto += "Verde = correcto, rojo = incorrecto (en azul, la solucion)";
	return texto;
}

// ------------------------------------------------------------------
// TODO: implementad cada ejercicio. De momento devuelven la identidad (sin rotación), por lo que se pintarán en rojo.
// ------------------------------------------------------------------

PxQuat EjerciciosCuaterniones::ejercicio1a()
{
	// TODO: matriz de rotación de 30 grados respecto al eje "x".
	float a = PxPi / 6.0f; // 30 grados
	PxMat33 m(Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f)); // Cambia la matriz a la que hayas calculado
	return PxQuat(m);
}

PxQuat EjerciciosCuaterniones::ejercicio1b()
{
	// TODO: matriz de rotación de 60 grados respecto al eje "y".
	return PxQuat(PxIdentity); // Cambia PxIdentity por m cuando la tengas definida (ver ejemplo arriba)
}

PxQuat EjerciciosCuaterniones::ejercicio1c()
{
	// TODO: matriz de rotación de 180 grados respecto al eje "z".
	return PxQuat(PxIdentity); // Cambia PxIdentity por m cuando la tengas definida (ver ejemplo arriba)
}

PxQuat EjerciciosCuaterniones::ejercicio2()
{
	// TODO: ángulos de Euler intrínsecos z-x-z equivalentes al ejercicio 1a.
	float z1 = 0.0f, x = 0.0f, z2 = 0.0f; //Cambiar a los ángulos de rotación correspondientes
	// Aquí los cuaterniones se definen como pares de rotación (w, (nx,ny,nz)) como los vistos en clase.
	// Los ejes ya son los de la convencion Z-X-Z; PxQuat exige que el eje sea unitario incluso con ángulo 0,
	// por eso no pueden ser (0,0,0).
	PxQuat qz1(z1, Vector3(0.0f, 0.0f, 1.0f));
	PxQuat qx(x, Vector3(1.0f, 0.0f, 0.0f));
	PxQuat qz2(z2, Vector3(0.0f, 0.0f, 1.0f));
	// Si tenemos rotaciones intrínsecas z-x-z, la rotación final es qz1 * qx * qz2 (el orden de multiplicación es importante). 
	return qz1 * qx * qz2;
}

PxQuat EjerciciosCuaterniones::ejercicio3()
{
	// TODO: eje y ángulo de rotación equivalentes al ejercicio 1a.
	return PxQuat(PxIdentity); //Cambiar PxIdentity por el cuaternión definido.
}

PxQuat EjerciciosCuaterniones::ejercicio4()
{
	// TODO: cuaternión (calculado a mano con la fórmula del ángulo mitad) equivalente al ejercicio 1a.
	// En este ejercicio construiremos el cuaternión usando directamente la definición de cuaternión.
	// PxQuat(q.x, q.y, q.z, cos(theta/2.0f))
	return PxQuat(PxIdentity); //Cambiar PxIdentity por el cuaternión definido.
}

PxQuat EjerciciosCuaterniones::ejercicio5()
{
	// TODO: ángulos de Euler intrínsecos z-y-z equivalentes al ejercicio 1a (Ver ejercicio 2)
	return PxQuat(PxIdentity); //Cambiar PxIdentity por el cuaternión definido.
}

PxQuat EjerciciosCuaterniones::ejercicio6()
{
	// TODO: cuaternión equivalente a la matriz de rotación R del enunciado.
	// Una forma de hacerlo sería construir directamente un cuaternión con dicha matriz de rotación como en el ejercicio 1.
	// Sin embargo en este ejercicio el objetivo es calcular el cuaternión a mano y luego comprobarlo aquí.
	// PxQuat(q.x, q.y, q.z, cos(theta/2.0f))
	return PxQuat(PxIdentity); //Cambiar PxIdentity por el cuaternión definido.
}

PxQuat EjerciciosCuaterniones::ejercicio7()
{
	// TODO: matriz de rotación extrínseca: 25 grados respecto al eje "y" seguido de 50 grados respecto al eje "x".
	// Viendo los apuntes una matriz de rotación extrínseca es equivalente a R' = R2*R1
	// Definir las matrices de rotación como el Ejercicio 1 y luego:
	// PxMat33 mTotal = m2 * m1; //Usar mTotal para construir el cuaternión final.
	return PxQuat(PxIdentity);
}

PxQuat EjerciciosCuaterniones::ejercicio8()
{
	// TODO: cuaternión que representa la misma rotación que el ejercicio 7.
	return PxQuat(PxIdentity);
}

Vector3 EjerciciosCuaterniones::ejercicio9_1()
{
	// TODO: dónde queda P=(10,20,30) tras rotarlo con el cuaternión Q=(0.98,0,0.22,0) del enunciado (w,x,y,z).
	return Vector3(0.0f, 0.0f, 0.0f); //Devolver P rotado
}

Vector3 EjerciciosCuaterniones::ejercicio9_2()
{
	// TODO: dónde queda P=(0,0,0) tras la misma rotación? Piensa por qué pasa esto.
	return Vector3(0.0f, 0.0f, 0.0f); //Devolver P rotado
}
