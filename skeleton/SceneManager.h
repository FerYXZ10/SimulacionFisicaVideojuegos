#pragma once

#include "Scene.h"
#include <memory>
#include <unordered_map>
#include <string>
#include <functional>
#include <vector>

// Gestor global de escenas (singleton).
// Permite registrar fábricas de escenas por nombre, solicitar cambios de
// escena de forma diferida y delegar llamadas de actualización y teclado.
class SceneManager {
public:
	// Acceso a la instancia única.
	static SceneManager& instance() {
		static SceneManager* inst = new SceneManager();
		return *inst;
	}

	// Registra una escena concreta T con un identificador de nombre.
	// T debe derivar de Scene y exponer un constructor T(const std::string&).
	template <typename T>
	void registerScene(const std::string& name) {
		if (m_factories.find(name) == m_factories.end()) {
			m_sceneOrder.push_back(name);
		}
		m_factories[name] = [name]() { return std::make_unique<T>(name); };
	}

	// Solicita el cambio de escena. El cambio se aplicará de forma diferida
	// durante la próxima llamada a update() para evitar modificar la escena
	// actual mientras se itera sobre ella.
	void changeScene(const std::string& name);

	// Cambia a la escena que está offset posiciones más adelante (o atrás, si es negativo) en el orden
	// de registro. Al pasar de la última vuelve a la primera, y al revés
	void changeSceneRelative(int offset);

	// Actualiza la escena actual (y aplica cambios pendientes antes de ello).
	// dt es el tiempo en segundos desde la última actualización.
	void update(double dt);

	// Llamada una vez por fotograma, después de todos los update() de ese fotograma.
	void updateFrame();

	// Reenvía eventos de teclado a la escena actual.
	void keyPress(unsigned char key, const physx::PxTransform& cameraTransform);

	// Devuelve un puntero a la escena actual (no toma propiedad).
	[[nodiscard]] Scene* getCurrentScene() const { return m_currentScene.get(); }

	void shutdown();

private:
	SceneManager() = default;

	// Map de fábricas que crean instancias de Scene identificadas por nombre.
	std::unordered_map<std::string, std::function<std::unique_ptr<Scene>()>> m_factories;
	// Nombres de las escenas en el orden en que se registraron.
	std::vector<std::string> m_sceneOrder;
	// Escena actualmente activa y su nombre.
	std::unique_ptr<Scene> m_currentScene{ nullptr };
	std::string m_currentSceneName;
	// Nombre de la escena pendiente de cargar y flag para indicar cambio.
	std::string m_pendingSceneName;
	bool m_hasPendingChange{ false };

	// Aplica el cambio pendiente (limpia la escena actual y crea la nueva).
	void applyPendingSceneChange();
};
