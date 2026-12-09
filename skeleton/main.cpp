#if defined(_DEBUG) && defined(NDEBUG)
#pragma message("⚠️ ¡ALERTA! Ambas macros (_DEBUG y NDEBUG) están definidas a la vez.")
#elif defined(_DEBUG)
#pragma message("ℹ️ Solo _DEBUG está definida.")
#elif defined(NDEBUG)
#pragma message("ℹ️ Solo NDEBUG está definida.")
#else
#pragma message("⚠️ ¡ALERTA! Ninguna macro está definida.")
#endif


#include <ctype.h>

#include <PxPhysicsAPI.h>
#include <vector>
#include <algorithm>

#include "core.hpp"
#include "RenderUtils.hpp"
#include "callbacks.hpp"

#include <iostream>
// Para las escenas del curso, se incluyen los headers de las prácticas y la escena vacía
#include "SceneManager.h"
#include "EmptyScene.h"
#include "Scene0.h"
#include "Scene1.h"
#include "Scene2.h"
#include "Scene3.h"
#include "Scene4.h"

#include "Practica5/EscenaSolidosRigidos.h"
#include "Practica5/EjerciciosCuaterniones.h"
#include "Practica5/EscenaJoints.h"

#include <foundation/PxSimpleTypes.h>
#include <PxPhysicsVersion.h> // <- Macros for PhysX version checking

//#include "Projectile.h"

#define PVD_HOST "127.0.0.1" // IP localhost for PVD connection


std::string display_text = "This is a test";

//Projectile* projectile = nullptr;


using namespace physx;

PxDefaultAllocator		gAllocator;
PxDefaultErrorCallback	gErrorCallback;

PxFoundation*			gFoundation = NULL;
PxPhysics*				gPhysics	= NULL;


PxMaterial*				gMaterial	= NULL;

PxPvd*                  gPvd        = NULL;

PxDefaultCpuDispatcher*	gDispatcher = NULL;
PxScene*				gScene      = NULL;
ContactReportCallback gContactReportCallback;

EscenaSolidosRigidos gEscenaP5;
EjerciciosCuaterniones gEjerciciosP5;
EscenaJoints gJointsP5;

// Global variables for physics timing. We use a fixed timestep for physics simulation, and accumulate time to determine when to step the physics simulation.
double gPhysicsTimeAccumulator = 0.0;
const double gMaxAccumulatedTime = 0.25;
const double gFixedTimestep = 1.0 / 60.0;


void initPhysics(bool interactive)
{
	PX_UNUSED(interactive);

	gFoundation = PxCreateFoundation(PX_PHYSICS_VERSION, gAllocator, gErrorCallback);

	if (!gFoundation)
	{
		std::cerr << "PxCreateFoundation failed!" << std::endl;
		exit(1);
	}

	gPvd = PxCreatePvd(*gFoundation);
	PxPvdTransport* transport = PxDefaultPvdSocketTransportCreate(PVD_HOST, 5425, 10);
	
	if(transport){
		gPvd->connect(*transport, PxPvdInstrumentationFlag::eALL);
	}
	

	gPhysics = PxCreatePhysics(PX_PHYSICS_VERSION, *gFoundation, PxTolerancesScale(),true,gPvd);

	if (!gPhysics)
	{
		std::cerr << "PxCreatePhysics failed!" << std::endl;
		exit(1);
	}

	PxInitExtensions(*gPhysics, gPvd);

	gMaterial = gPhysics->createMaterial(0.5f, 0.5f, 0.6f);

	PxSceneDesc sceneDesc(gPhysics->getTolerancesScale());
	sceneDesc.gravity = PxVec3(0.0f, -9.8f, 0.0f);

	gDispatcher = PxDefaultCpuDispatcherCreate(2);
	sceneDesc.cpuDispatcher = gDispatcher;
	
	
	sceneDesc.filterShader = contactReportFilterShader;
	sceneDesc.simulationEventCallback = &gContactReportCallback;
	gScene = gPhysics->createScene(sceneDesc);

	gEscenaP5.init(gPhysics, gScene);
	gEjerciciosP5.init(gPhysics, gScene);
	gJointsP5.init(gPhysics, gScene);

	//projectile = new Projectile(Vector3D(0.0f, 10.0f, 0.0f), Vector3D(300.0f, 0.0f, 0.0f), 1.0f, 15.0f, 0.008f, 9.81f);

	// Registrar las prácticas/escenas del curso
	SceneManager::instance().registerScene<EmptyScene>("EscenaVacia");
	SceneManager::instance().registerScene<Scene0>("Escena0");
	SceneManager::instance().registerScene<Scene1>("Escena1");
	SceneManager::instance().registerScene<Scene2>("Escena2");
	SceneManager::instance().registerScene<Scene3>("Escena3");
	SceneManager::instance().registerScene<Scene4>("Escena4");
	// Cargar la escena inicial
	SceneManager::instance().changeScene("EscenaVacia");
	
}


// Los módulos de la Práctica 5 no son escenas del SceneManager: mientras alguno está activo, su texto sustituye al de
// la escena (si hay varios activos, salen todos). Al desactivarlos todos, la escena vuelve a escribir el suyo
static void mostrarTextoPractica5()
{
	static bool mostrandoTexto = false;

	std::string texto;
	for (const std::string& parte : { gEscenaP5.getTexto(), gEjerciciosP5.getTexto(), gJointsP5.getTexto() }) {
		if (parte.empty()) {
			continue;
		}
		if (!texto.empty()) {
			texto += "\n";
		}
		texto += parte;
	}

	if (!texto.empty()) {
		display_text = texto;
		mostrandoTexto = true;
	}
	else if (mostrandoTexto) {
		if (Scene* escena = SceneManager::instance().getCurrentScene()) {
			escena->markTextDirty();
			escena->updateFrame();
		}
		mostrandoTexto = false;
	}
}

// Function to configure what happens in each step of physics
// interactive: true if the game is rendering, false if it offline
void stepPhysics(bool interactive, double t)
{
	PX_UNUSED(interactive);
	
	if (!gScene) return;

	// Accumulate time and step the physics simulation in fixed timesteps
	gPhysicsTimeAccumulator += t;

	gPhysicsTimeAccumulator = std::min<double>(gPhysicsTimeAccumulator, gMaxAccumulatedTime);

	// Step the physics simulation in fixed timesteps
	// This loop allows for multiple physics steps if the accumulated time exceeds the fixed timestep
	while (gPhysicsTimeAccumulator >= gFixedTimestep)
	{
		gEscenaP5.update(static_cast<float>(gFixedTimestep));
		gJointsP5.update(static_cast<float>(gFixedTimestep));

		// simulate() arranca la simulación de forma asíncrona en el hilo de físicas
		gScene->simulate(static_cast<PxReal>(gFixedTimestep));

		/*if (projectile) {
			projectile->integrateVerlet(gFixedTimestep);
		}*/

		// fetchResults(true) bloquea el hilo de renderizado hasta que la física termine.
		// En prácticas avanzadas es vital para que el renderizado no lea datos corruptos.
		gScene->fetchResults(true);

		gPhysicsTimeAccumulator -= gFixedTimestep;

		SceneManager::instance().update(gFixedTimestep);
	}

	SceneManager::instance().updateFrame();
	// Después del texto de la escena, para que el de la Práctica 5 se vea
	mostrarTextoPractica5();
}


// Add custom code to the begining of the function
void cleanupPhysics(bool interactive)
{
	PX_UNUSED(interactive);

	/*if (projectile) {
		delete projectile;
		projectile = nullptr;
	}*/

	SceneManager::instance().shutdown();

	gEscenaP5.cleanup();
	gEjerciciosP5.cleanup();
	gJointsP5.cleanup();
	 
	// Clean scene and dispatcher first to avoid memory leaks
	if (gScene) {
		gScene->release();
		gScene = nullptr;
	}
	if (gDispatcher) {
		gDispatcher->release();
		gDispatcher = nullptr;
	}
	
	//Clean extensions before releasing physics
	PxCloseExtensions();
	
	// Clean material and physics
	if (gMaterial) {
		gMaterial->release();
		gMaterial = nullptr;
	}
	if (gPhysics) {
		gPhysics->release();
		gPhysics = nullptr;
	}

	// Clean PVD and transport
	if (gPvd) {
		PxPvdTransport* transport = gPvd->getTransport();
		gPvd->release();
		gPvd = nullptr;
		if (transport) {
			transport->release();
		}
	}

	// Clean foundation
	if (gFoundation) {
		gFoundation->release();
		gFoundation = nullptr;
	}
}

// Function called when a key is pressed
void keyPress(unsigned char key, const PxTransform& camera)
{
	PX_UNUSED(camera);

	SceneManager::instance().keyPress(key, camera);

	// La escena de sólidos (Y) y los cuaterniones (C) usan los dos las teclas 1-9: solo puede estar activo uno.
	// Al activar uno se desactiva el otro. La bisagra (U) solo usa su tecla y puede convivir con los dos
	const unsigned char tecla = static_cast<unsigned char>(toupper(key));
	if (tecla == 'Y' && !gEscenaP5.isActiva()) {
		gEjerciciosP5.desactivar();
	}
	else if (tecla == 'C' && !gEjerciciosP5.isActiva()) {
		gEscenaP5.desactivar();
	}

	gEscenaP5.keyPress(key);
	gEjerciciosP5.keyPress(key);
	gJointsP5.keyPress(key);

	/*switch (key) {
		case 'u':
			projectile->setRealVel(15.0f);
			break;
		default:
			break;
	}*/
}

void onCollision(physx::PxActor* actor1, physx::PxActor* actor2)
{
	PX_UNUSED(actor1);
	PX_UNUSED(actor2);
}


int main(int, const char*const*)
{
#ifndef OFFLINE_EXECUTION 
	extern void renderLoop();
	renderLoop();
#else
	static const PxU32 frameCount = 100;
	initPhysics(false);
	for(PxU32 i=0; i<frameCount; i++)
		stepPhysics(false);
	cleanupPhysics(false);
#endif

	return 0;
}