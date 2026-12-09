#include "Scene.h"

void Scene::updateFrame() {
	if (!m_textDirty) {
		return;
	}
	m_textDirty = false;
	updateDisplayText();
}

void Scene::cleanup() {
	m_textDirty = true;

	for (const auto& renderItem : m_renderItems) {
		if (renderItem) {
			renderItem->release();
		}
	}
	m_renderItems.clear();

	m_transforms.clear();
}

void Scene::markTextDirty() noexcept {
	m_textDirty = true;
}