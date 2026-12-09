#include "SceneManager.h"
#include <iostream>
#include <algorithm>

// Solicita el cambio de escena. Si el nombre no está registrado, se escribe
// un error en stderr y la solicitud se ignora.
void SceneManager::changeScene(const std::string& name) {
	if (m_factories.find(name) == m_factories.end()) {
		std::cerr << "[SceneManager Error] Escena no registrada: " << name << "\n";
		return;
	}
	m_pendingSceneName = name;
	m_hasPendingChange = true;
}

void SceneManager::changeSceneRelative(int offset) {
	if (m_sceneOrder.empty()) {
		return;
	}

	// Si ya hay un cambio pendiente (Tab pulsado dos veces en el mismo fotograma), se avanza desde ese
	const std::string& reference = m_hasPendingChange ? m_pendingSceneName : m_currentSceneName;
	const auto it = std::find(m_sceneOrder.begin(), m_sceneOrder.end(), reference);
	if (it == m_sceneOrder.end()) {
		changeScene(m_sceneOrder.front());
		return;
	}

	const int count = static_cast<int>(m_sceneOrder.size());
	const int index = static_cast<int>(it - m_sceneOrder.begin());
	changeScene(m_sceneOrder.at(static_cast<size_t>(((index + offset) % count + count) % count)));
}

// Realiza la transición a la escena pendiente: limpia la escena actual,
// crea la nueva usando la fábrica y la inicializa.
void SceneManager::applyPendingSceneChange() {
	if (!m_hasPendingChange) return;

	if (m_currentScene) {
		m_currentScene->cleanup();
	}

	m_currentScene = m_factories[m_pendingSceneName]();
	m_currentSceneName = m_pendingSceneName;
	if (m_currentScene) {
		m_currentScene->init();
		std::cout << "[SceneManager] Escena cargada: " << m_pendingSceneName << "\n";
	}

	m_hasPendingChange = false;
	m_pendingSceneName.clear();
}

void SceneManager::shutdown() {
	if (m_currentScene) {
		m_currentScene->cleanup();
		m_currentScene.reset();
	}
	m_factories.clear();
	m_sceneOrder.clear();
	m_currentSceneName.clear();
	m_hasPendingChange = false;
	m_pendingSceneName.clear();
}

// Llamada por frame: aplica el cambio pendiente antes de actualizar la escena
// para evitar modificar la escena mientras está siendo usada.
void SceneManager::update(double dt) {
	if (m_hasPendingChange) {
		applyPendingSceneChange();
	}

	if (m_currentScene) {
		m_currentScene->update(dt);
	}
}

void SceneManager::updateFrame() {
	if (m_currentScene) {
		m_currentScene->updateFrame();
	}
}

// Reenvía eventos de teclado a la escena actual. Mantener este método simple
// permite centralizar atajos globales si se desea en el futuro.
void SceneManager::keyPress(unsigned char key, const physx::PxTransform& cameraTransform) {
	// Teclas globales de navegación entre prácticas: Tab pasa a la siguiente escena y Mayús + Tab a la anterior.
	// Así los números quedan libres para las escenas
	switch (key) {
		case 'V': changeScene("EscenaVacia"); return;
		case '\t': changeSceneRelative((glutGetModifiers() & GLUT_ACTIVE_SHIFT) ? -1 : 1); return;
		default:
			// Si no es una tecla de navegación global, se la pasamos a la escena activa
			if (m_currentScene != nullptr) {
				m_currentScene->keyPress(key, cameraTransform);
			}
			break;
	}
}