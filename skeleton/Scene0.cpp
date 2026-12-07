#include "Scene0.h"
#include "Vector3D.h"

namespace {
	// Reto A
	const Vector3D AXIS_U(3.0f, 1.0f, 0.0f);
	const Vector3D AXIS_V(0.0f, 4.0f, 0.0f);
	constexpr float AXIS_LENGTH = 5.0f;

	// Reto B
	const Vector3D VIEW_DIRECTION(0.0f, 0.0f, 1.0f);
	const Vector3D VIEW_ORIGIN(0.0f, 0.0f, 0.0f);

	// Reto C
	const Vector3D SEGMENT_START(-8.0f, 1.0f, -8.0f);
	const Vector3D SEGMENT_END(8.0f, 8.0f, 8.0f);
	constexpr int SEGMENT_POINTS = 10;
}

void Scene0::init() {
	physx::PxShape* shape = CreateShape(physx::PxSphereGeometry(1.0f));
	m_transforms.push_back(physx::PxTransform(physx::PxVec3(0.0f, 0.0f, 0.0f)));

	m_renderItems.push_back(new RenderItem(shape, &m_transforms.back(), Vector4(1.0f, 0.0f, 1.0f, 1.0f)));

	shape->release();

	// Reto A
	Vector3D axisU = AXIS_U;
	Vector3D axisV = AXIS_V;
	Vector3D axisW = AXIS_U.cross(AXIS_V);

	axisU.normalize();
	axisV.normalize();
	axisW.normalize();

	axisU *= AXIS_LENGTH;
	axisV *= AXIS_LENGTH;
	axisW *= AXIS_LENGTH;

	physx::PxShape* shapeA = CreateShape(physx::PxSphereGeometry(1.0f));

	m_transforms.push_back(physx::PxTransform(axisU));
	m_renderItems.push_back(new RenderItem(shapeA, &m_transforms.back(), Vector4(1.0f, 0.0f, 0.0f, 1.0f)));

	m_transforms.push_back(physx::PxTransform(axisV));
	m_renderItems.push_back(new RenderItem(shapeA, &m_transforms.back(), Vector4(0.0f, 1.0f, 0.0f, 1.0f)));

	m_transforms.push_back(physx::PxTransform(axisW));
	m_renderItems.push_back(new RenderItem(shapeA, &m_transforms.back(), Vector4(0.0f, 0.0f, 1.0f, 1.0f)));

	shapeA->release();

	// Reto B
	Vector3D objetivos[] = {
		Vector3D(2.0f, 0.0f,  3.0f),
		Vector3D(-4.0f, 0.0f,  1.0f),
		Vector3D(0.0f, 0.0f, -5.0f),
		Vector3D(3.0f, 0.0f,  0.0f)
	};

	for (const Vector3D& P : objetivos) {
		const Vector3D toTarget = P - VIEW_ORIGIN;

		const float dot = VIEW_DIRECTION.dot(toTarget);

		Vector4 color;
		if (dot > 0.0f) {
			color = Vector4(0.0f, 1.0f, 0.0f, 1.0f);
		}
		else if (dot < 0.0f) {
			color = Vector4(1.0f, 0.0f, 0.0f, 1.0f);
		}
		else {
			color = Vector4(1.0f, 1.0f, 0.0f, 1.0f);
		}

		physx::PxShape* targetShape = CreateShape(physx::PxSphereGeometry(1.0f));
		m_transforms.push_back(physx::PxTransform(P.x, P.y, P.z));
		m_renderItems.push_back(new RenderItem(targetShape, &m_transforms.back(), color));
		targetShape->release();
	}

	// Reto C
	for (int i = 0; i < SEGMENT_POINTS; ++i) {
		const float t = static_cast<float>(i) / static_cast<float>(SEGMENT_POINTS - 1);

		const Vector3D P = SEGMENT_START + (SEGMENT_END - SEGMENT_START) * t;

		physx::PxShape* shapeC = CreateShape(physx::PxSphereGeometry(0.3f));
		m_transforms.push_back(physx::PxTransform(P.x, P.y, P.z));
		m_renderItems.push_back(new RenderItem(shapeC, &m_transforms.back(), Vector4(1.0f, 1.0f, 0.0f, 1.0f)));
		shapeC->release();
	}

	m_initialTransforms.assign(m_transforms.begin(), m_transforms.end());
}

void Scene0::update(double dt) {
	PX_UNUSED(dt);
}

void Scene0::keyPress(unsigned char key, const physx::PxTransform& camera) {
	PX_UNUSED(camera);

	if (key == 'r' || key == 'R') {
		for (size_t i = 0; i < m_transforms.size() && i < m_initialTransforms.size(); ++i) {
			m_transforms.at(i) = m_initialTransforms.at(i);
		}
	}
}

void Scene0::updateDisplayText() {
	display_text = "Scene 0";
}