#include "Scene4.h"
#include "TextFormat.h"
#include "PhysicsConstants.h"
#include <array>
#include <cmath>

namespace {
	constexpr float SURFACE_Y = 0.0f;
	constexpr float SURFACE_HALF_SIZE = 20.0f;
	constexpr float LIQUID_DEPTH = 100.0f;
	const Vector4 SURFACE_COLOR(0.0f, 0.3f, 1.0f, 0.5f);
	const Vector4 LIQUID_COLOR(0.0f, 0.3f, 1.0f, 0.25f);

	const Vector3D BODY_START_POSITION(0.0f, SURFACE_Y + 3.0f, 0.0f);
	const Vector4 BODY_COLOR(0.6f, 0.4f, 0.2f, 1.0f);

	constexpr double IMPULSE_DURATION = 0.1;
	constexpr float IMPULSE_ACCELERATION = 60.0f; // Aceleración hacia abajo durante el impulso
	const Vector3D IMPULSE(0.0f, -IMPULSE_ACCELERATION, 0.0f);

	// Cubos de lado 0.5, 1, 1.5 y 2 m
	constexpr std::array<float, 4> VOLUME_VALUES = {{ 0.125f, 1.0f, 3.375f, 8.0f }};
	
	constexpr std::array<float, 4> MASS_VALUES = {{ 250.0f, 500.0f, 1000.0f, 2000.0f }};

	// Líquidos con su densidad (kg/m^3) y su rozamiento lineal (kg/(s * m^2)) y cuadrático (kg/m^3) por unidad de área.
	// El k1 y el k2 de cada cubo son esos valores multiplicados por su sección horizontal A
	struct LiquidType {
		const char* name;
		float density;
		float dragK1PerArea;
		float dragK2PerArea;
	};

	constexpr float CUBE_DRAG_COEFFICIENT = 1.05f; // C_d de un cubo que avanza de cara

	// El rozamiento lineal (k1) y el rozamiento cuadrático (k2 * |v|) son iguales a la velocidad k1 / k2: por debajo predomina el lineal.
	// Como k1 y k2 escalan igual con A, se fija en 2.5 m/s para todos los cubos: el lineal predomina mientras el cubo flota y oscila,
	// y el cuadrático solo un momento al entrar al líquido
	constexpr float LINEAR_DRAG_CROSSOVER_SPEED = 2.5f;

	// k2 sale de la fórmula k2 = 1/2 * d_l * C_d * A, con A la sección horizontal del cubo.
	// k1 se calcula para que predomine: k1 = v_cruce * (1/2 * d_l * C_d) * viscosidad relativa al agua * A.
	// La viscosidad relativa mantiene el orden real de los líquidos (cuanto más viscoso, mayor k1) y nunca baja de 1,
	// así que la velocidad de cruce es siempre de al menos 2.5 m/s, sea cual sea el tamaño del cubo.
	// Que k1 crezca con el área hace que se cumpla para cualquier cubo que en los líquidos predomine el rozamiento lineal
	constexpr LiquidType makeLiquid(const char* name, float density, float relativeViscosity) noexcept {
		const float k2PerArea = 0.5f * density * CUBE_DRAG_COEFFICIENT;
		return { name, density, LINEAR_DRAG_CROSSOVER_SPEED * k2PerArea * relativeViscosity, k2PerArea };
	}

	constexpr std::array<LiquidType, 4> LIQUIDS = {{
		makeLiquid("Agua", WATER_DENSITY, 1.0f), // k1 = 1313 kg/(s * m^2) * A, k2 = 525 kg/m^3 * A
		makeLiquid("Agua salada", 1025.0f, 1.1f), // k1 = 1480 kg/(s * m^2) * A, k2 = 538.1 kg/m^3 * A
		makeLiquid("Aceite", 900.0f, 10.0f), // k1 = 11813 kg/(s * m^2) * A, k2 = 472.5 kg/m^3 * A
		makeLiquid("Mercurio", 13600.0f, 1.5f) // k1 = 26775 kg/(s * m^2) * A, k2 = 7140 kg/m^3 * A
	}};

	// Tolerancia relativa para considerar iguales la densidad del objeto y la del líquido (caso límite Fg = E)
	constexpr float DENSITY_TOLERANCE = 1e-3f;

	template <typename Table>
	int nextIndex(int index, const Table& table) noexcept {
		return (index + 1) % static_cast<int>(table.size());
	}

	const char* dragModeName(DragMode m) noexcept {
		switch (m) {
			case DragMode::None:
				return "sin rozamiento";
			case DragMode::Linear:
				return "lineal";
			case DragMode::Quadratic:
				return "lineal + cuadratico";
			case DragMode::Count:
			default:
				return "";
		}
	}

	const char* integrationName(IntegrationMethod m) noexcept {
		switch (m) {
			case IntegrationMethod::Euler:
				return "Euler";
			case IntegrationMethod::SemiImplicitEuler:
				return "Semi-Impl.";
			case IntegrationMethod::Verlet:
				return "Verlet";
			case IntegrationMethod::Count:
			default:
				return "";
		}
	}
}

Scene4::~Scene4() {
	Scene4::cleanup();
}

void Scene4::init() {
	if (body) {
		return;
	}

	gravity = std::make_unique<GravityForceGenerator>(Vector3D(0.0f, -EARTH_GRAVITY, 0.0f));

	buoyancy = std::make_unique<BuoyancyForceGenerator>(*gravity, SURFACE_Y, LIQUIDS.at(liquidIndex).density, LIQUIDS.at(liquidIndex).dragK1PerArea, LIQUIDS.at(liquidIndex).dragK2PerArea, SURFACE_HALF_SIZE, LIQUID_DEPTH, SURFACE_COLOR, LIQUID_COLOR);
	applyLiquid();

	createBody(BODY_START_POSITION, Vector3D(0.0f, 0.0f, 0.0f));
}

void Scene4::update(double dt) {
	if (!body) {
		return;
	}

	// Cada generador lo avanza en el tiempo su dueño, una vez por paso
	gravity->tick(dt);
	buoyancy->tick(dt);
	body->clearForces();
	registry.updateForces();

	// Antes de integrar, la posición y la velocidad son las mismas con las que se han calculado las fuerzas
	const BuoyancyForceGenerator::ForceInfo info = buoyancy->getForceInfo(body.get());
	lastImmersed = info.immersed;
	lastBuoyancyForce = info.buoyancy;
	lastDragCoefficient = info.drag.coefficient;
	lastDragForce = info.drag.force;

	lastDragLimited = info.drag.limited;

	if (impulseTimer > IMPULSE_TIMER_EPSILON) {
		body->addForce(IMPULSE * body->getMass());
		impulseTimer -= dt;
	}

	body->integrate(integrationMethod, dt);

	if (body->getPosition().y < SURFACE_Y - LIQUID_DEPTH) {
		resetBody();
	}

	markTextDirty();
}

void Scene4::keyPress(unsigned char key, const physx::PxTransform& camera) {
	PX_UNUSED(camera);
	markTextDirty();

	if (!body) {
		return;
	}

	switch (key) {
		case 'p':
		case 'P':
			massIndex = nextIndex(massIndex, MASS_VALUES);
			body->setMass(MASS_VALUES.at(massIndex));
			break;

		case 'c':
		case 'C':
			volumeIndex = nextIndex(volumeIndex, VOLUME_VALUES);
			createBody(body->getPosition(), body->getVel());
			break;

		case 'l':
		case 'L':
			liquidIndex = nextIndex(liquidIndex, LIQUIDS);
			applyLiquid();
			break;

		case 'f':
		case 'F':
			dragMode = static_cast<DragMode>((static_cast<int>(dragMode) + 1) % static_cast<int>(DragMode::Count));
			applyLiquid();
			break;

		case 'i':
		case 'I':
			impulseTimer = IMPULSE_DURATION;
			break;

		case 'm':
		case 'M':
			integrationMethod = static_cast<IntegrationMethod>((static_cast<int>(integrationMethod) + 1) % static_cast<int>(IntegrationMethod::Count));
			break;

		case 'r':
		case 'R':
			resetBody();
			break;

		default:
			break;
	}
}

void Scene4::cleanup() {
	registry.clear();

	body.reset();
	buoyancy.reset();
	gravity.reset();

	massIndex = 1;
	volumeIndex = 1;
	liquidIndex = 0;
	dragMode = DragMode::None;
	integrationMethod = IntegrationMethod::Verlet;
	impulseTimer = 0.0;
	resetStepInfo();

	Scene::cleanup();
}

void Scene4::createBody(const Vector3D& position, const Vector3D& velocity) {
	const float volume = VOLUME_VALUES.at(volumeIndex);
	const float side = std::cbrt(volume);
	const float halfSide = side * 0.5f;

	if (body) {
		registry.removeParticle(body.get());
	}

	body = std::make_unique<Particle>(position, velocity, 1.0f, physx::PxBoxGeometry(halfSide, halfSide, halfSide), BODY_COLOR, 0.0, MASS_VALUES.at(massIndex));

	registry.add(body.get(), gravity.get());
	registry.add(body.get(), buoyancy.get());
}

void Scene4::resetBody() {
	body->resetState(BODY_START_POSITION);
	impulseTimer = 0.0;
	resetStepInfo();
}

void Scene4::resetStepInfo() noexcept {
	lastImmersed = 0.0f;
	lastBuoyancyForce = 0.0f;
	lastDragCoefficient = 0.0f;
	lastDragForce = 0.0f;
	lastDragLimited = false;
}

void Scene4::applyLiquid() {
	const LiquidType& liquid = LIQUIDS.at(liquidIndex);
	const float k1PerArea = dragMode != DragMode::None ? liquid.dragK1PerArea : 0.0f;
	const float k2PerArea = dragMode == DragMode::Quadratic ? liquid.dragK2PerArea : 0.0f;
	buoyancy->setLiquid(liquid.density, k1PerArea, k2PerArea);
}

void Scene4::updateDisplayText() {
	if (!body || !buoyancy || !gravity) {
		return;
	}

	const LiquidType& liquid = LIQUIDS.at(liquidIndex);
	const float mass = body->getMass();
	const float volume = body->getVolume();
	const float objectDensity = mass / volume;
	const float liquidDensity = buoyancy->getLiquidDensity();

	const float g = gravity->getGravity().magnitude(); // La misma g que usan la gravedad y el empuje
	const float weight = mass * g;

	std::string text;
	text += std::string("Escena 4 | Flotacion | Integrador: ") + integrationName(integrationMethod) + " [M]\n";
	text += "Cubo: m = " + formatFloat(mass, 0) + "kg [P]  V = " + formatFloat(volume, 3) + "m3 (lado " + formatFloat(body->getHeight(), 2) + "m) [C]  d_o = " + formatFloat(objectDensity, 0) + "kg/m3\n";
	text += std::string("Liquido: ") + liquid.name + " d_l = " + formatFloat(liquidDensity, 0) + "kg/m3 [L]  rozamiento " + dragModeName(dragMode) + ": k1 = " + formatFloat(buoyancy->getDragK1(body.get()), 0) + "kg/s  k2 = " + formatFloat(buoyancy->getDragK2(body.get()), 0) + "kg/m (A = "
 + formatFloat(body->getCrossSectionArea(), 2) + "m2) [F]\n";

	text += "Fg = m * g = " + formatFloat(weight, 0) + "N  E = d_l * V_s * g = " + formatFloat(lastBuoyancyForce, 0) + "N  sumergido = " + formatFloat(lastImmersed * 100.0f, 0) + "%\n";

	text += "Rozamiento real c = (k1 + k2 * |v|) * sumergido = " + formatFloat(lastDragCoefficient, 0) + "kg/s  F = c * |v| = " + formatFloat(lastDragForce, 0) + "N";
	if (lastDragLimited) {
		text += " (limitado a m / dt)";
	}
	text += "\n";

	text += "Caso: ";
	if (std::fabs(objectDensity - liquidDensity) <= DENSITY_TOLERANCE * liquidDensity) {
		text += "suspension (d_o = d_l, Fg = E sumergido del todo)";
	}
	else if (objectDensity > liquidDensity) {
		text += "se hunde (d_o > d_l, Fg > E)";
	}
	else {
		text += "flota (d_o < d_l), equilibrio con " + formatFloat(objectDensity / liquidDensity * 100.0f, 0) + "% sumergido";
	}
	const Vector3D impulseForce = IMPULSE * mass;
	text += "\nimpulso F = (" + formatFloat(impulseForce.x, 0) + ", " + formatFloat(impulseForce.y, 0) + ", " + formatFloat(impulseForce.z, 0) + ")N durante " + formatFloat(static_cast<float>(IMPULSE_DURATION), 1) + "s [I]  reinicio [R]";

	display_text = text;
}
