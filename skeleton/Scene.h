#pragma once

#include <string>
#include <vector>
#include <deque>
#include "PxPhysicsAPI.h"
#include "RenderUtils.hpp"

// Clase base para las distintas escenas de la aplicación.
// Provee la interfaz mínima que debe implementar cualquier escena:
// inicialización, limpieza, actualización por frame y manejo de teclado.
class Scene {
public:
	// Construye la escena con un nombre identificador.
	explicit Scene(std::string name) : m_name(std::move(name)) {}
	virtual ~Scene() = default;

	// Inicializa recursos de la escena (físicos, gráficos, datos, ...).
	virtual void init() = 0;

	// Libera los recursos asignados en init().
	virtual void cleanup();

	// Actualiza la lógica de la escena.
	// dt: tiempo en segundos transcurrido desde la última actualización.
	virtual void update(double dt) = 0;

	// Se llama una vez por fotograma, después de todos los pasos de física de ese fotograma.
	// Si el texto en pantalla se ha marcado con markTextDirty(), lo vuelve a montar con updateDisplayText().
	virtual void updateFrame();

	// Manejo de pulsación de tecla.
	// Se recibe la tecla pulsada y la transformada de la cámara para
	// permitir respuestas dependientes de la orientación/posición de la cámara.
	// Método opcional que puede ser sobrescrito por escenas que lo necesiten.
	virtual void keyPress(unsigned char key, const physx::PxTransform& cameraTransform) { PX_UNUSED(key); PX_UNUSED(cameraTransform); }

	// Devuelve el nombre identificador de la escena.
	[[nodiscard]] const std::string& getName() const { return m_name; }

	// Marca el texto en pantalla para que se vuelva a montar en el próximo updateFrame().
	// Cada escena lo llama donde cambia algo de lo que muestra. Es público para que otros módulos que escriben
	// en display_text (la Práctica 5) puedan devolverle el texto a la escena al terminar
	void markTextDirty() noexcept;

protected:
	// Nombre de la escena (útil para identificarla en menús o logs).
	std::string m_name;
	std::vector<RenderItem*> m_renderItems;
	std::deque<physx::PxTransform> m_transforms;

	// Monta el texto en pantalla de la escena. Solo lo llama updateFrame() cuando el texto está marcado.
	virtual void updateDisplayText() {}

private:
	bool m_textDirty = true;
};