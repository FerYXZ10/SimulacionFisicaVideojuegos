#pragma once

#include "Scene.h"
#include "RenderUtils.hpp"
#include <vector>

class Scene0 : public Scene
{
public:
	explicit Scene0(std::string name) : Scene(std::move(name)) {}

	void init() override;

	void update(double dt) override;

	void keyPress(unsigned char key, const physx::PxTransform& camera) override;

private:
	std::vector<physx::PxTransform> m_initialTransforms;

	void updateDisplayText() override;
};

