#include "Scene3.h"
#include "TextFormat.h"
#include "PhysicsConstants.h"
#include <array>

namespace {
	constexpr double IMPULSE_DURATION = 0.1;
	const Vector3D SETUP_IMPULSE_FORCE(20.0f, -100.0f, 0.0f);
	const Vector3D PAIR_IMPULSE_FORCE(100.0f, 0.0f, 0.0f);
	// Con gravedad, el par y la cadena con el anclaje suelto caen sin fin: si una de sus partículas baja de esta altura,
	// vuelven a su posición inicial
	constexpr float RESET_Y = -150.0f;
	const Vector3D CHAIN_IMPULSE_FORCE(0.0f, -100.0f, 50.0f);

	constexpr float WIND_K1 = 0.5f;
	const Vector3D WIND_CENTER(7.5f, 8.0f, 0.0f);
	constexpr float WIND_RADIUS = 1000.0f;
	constexpr float WIND_SPEED = 10.0f;
	const std::array<Vector3D, 4> WIND_DIRECTIONS = {
		Vector3D(-1.0f, 0.0f, 0.0f), Vector3D(1.0f, 0.0f, 0.0f), Vector3D(0.0f, 0.0f, -1.0f), Vector3D(0.0f, 0.0f, 1.0f)
	};
	const std::array<const char*, 4> WIND_DIRECTION_NAMES = { "-X", "+X", "-Z", "+Z" };

	constexpr std::array<float, 7> SPRING_K_VALUES = {{ 5.0f, 10.0f, 20.0f, 50.0f, 100.0f, 300.0f, 600.0f }};
	constexpr int INITIAL_ANCHORED_K_INDEX = 1;
	constexpr int INITIAL_PAIR_K_INDEX = 2;
	constexpr std::array<float, 3> SPACING_VALUES = {{ 0.5f, 1.0f, 2.0f }};
	constexpr std::array<float, 3> REST_VALUES = {{ 1.0f, 0.5f, 0.1f }};
	constexpr std::array<float, 5> CHAIN_K_VALUES = {{ 10.0f, 30.0f, 100.0f, 300.0f, 600.0f }};
	constexpr std::array<float, 5> ZETA_VALUES = {{ 0.0f, 0.05f, 0.25f, 1.0f, 2.0f }};

	template <typename Table>
	int nextIndex(int index, const Table& table) noexcept {
		return (index + 1) % static_cast<int>(table.size());
	}

	const char* dampingRegime(float zeta) noexcept {
		if (zeta < 1e-4f) {
			return "sin amort.";
		}
		if (zeta < 0.999f) {
			return "sub";
		}
		if (zeta <= 1.001f) {
			return "critico";
		}
		return "sobre";
	}
}

Scene3::~Scene3() {
	Scene3::cleanup();
}

void Scene3::init() {
	if (!setups.empty() || !pairs.empty()) {
		return;
	}

	gravity = std::make_unique<GravityForceGenerator>(Vector3D(0.0f, -EARTH_GRAVITY, 0.0f));

	wind = std::make_unique<WindForceGenerator>(WIND_DIRECTIONS.at(windDirIndex) * WIND_SPEED, WIND_K1, AIR_DRAG_K2_PER_AREA, WIND_CENTER, WIND_RADIUS);

	const Vector3D anchorP1 = Vector3D(-5.0f, 5.0f, 0.0f);
	constexpr float restingL1 = 5.0f;

	SpringSetup setup1;
	setup1.kIndex = INITIAL_ANCHORED_K_INDEX;
	const float k1 = SPRING_K_VALUES.at(setup1.kIndex);
	setup1.particle = std::make_unique<Particle>(
		anchorP1 + Vector3D(0.0f, -restingL1, 0.0f),
		Vector3D(0.0f, 0.0f, 0.0f),
		1.0f,
		physx::PxSphereGeometry(0.5f),
		Vector4(0.0f, 1.0f, 1.0f, 1.0f),
		0.0,
		1.5f
	);
	setup1.anchoredSpring = std::make_unique<AnchoredSpringForceGenerator>(
		k1,
		restingL1,
		anchorP1,
		setup1.particle.get(),
		0.8f,
		Vector4(0.0f, 0.0f, 1.0f, 1.0f),
		ZETA_VALUES.at(setup1.zetaIndex)
	);
	setup1.initialPos = setup1.particle->getPosition();

	if (gravityActive) {
		registry.add(setup1.particle.get(), gravity.get());
	}
	registry.add(setup1.particle.get(), setup1.anchoredSpring.get());
	setups.push_back(std::move(setup1));

	constexpr float restingL2 = 6.0f;

	SpringPair pair1;
	pair1.kIndex = INITIAL_PAIR_K_INDEX;
	const float k2 = SPRING_K_VALUES.at(pair1.kIndex);
	pair1.particleA = std::make_unique<Particle>(
		Vector3D(5.0f, 8.0f, 0.0f),
		Vector3D(0.0f, 0.0f, 0.0f),
		1.0f,
		physx::PxSphereGeometry(1.0f),
		Vector4(1.0f, 0.5f, 0.5f, 1.0f),
		0.0,
		1.0f
	);
	pair1.particleB = std::make_unique<Particle>(
		Vector3D(15.0f, 8.0f, 0.0f),
		Vector3D(0.0f, 0.0f, 0.0f),
		1.0f,
		physx::PxSphereGeometry(1.0f),
		Vector4(0.5f, 0.5f, 1.0f, 1.0f),
		0.0,
		3.0f
	);

	Particle* particleA = pair1.particleA.get();
	Particle* particleB = pair1.particleB.get();
	const float zeta2 = ZETA_VALUES.at(pair1.zetaIndex);

	pair1.spring = std::make_unique<SpringForceGenerator>(k2, restingL2, particleA, particleB, zeta2);
	pair1.band = std::make_unique<ElasticBandForceGenerator>(k2, restingL2, particleA, particleB, zeta2);

	pair1.initialPosA = particleA->getPosition();
	pair1.initialPosB = particleB->getPosition();

	registerPairSpring(pair1);
	if (gravityActive) {
		registry.add(pair1.particleA.get(), gravity.get());
		registry.add(pair1.particleB.get(), gravity.get());
	}
	pairs.push_back(std::move(pair1));

	ChainSetup chainSetup1;
	chainSetup1.config.anchor = Vector3D(0.0f, 15.0f, 20.0f);
	chainSetup1.config.numParticles = 8;
	chainSetup1.config.particleMass = 1.0f;
	chainSetup1.config.particleRadius = 0.2f;
	chainSetup1.config.particleColor = Vector4(0.3f, 0.6f, 1.0f, 1.0f);
	chainSetup1.config.spacing = SPACING_VALUES.at(chainSetup1.spacingIndex);
	chainSetup1.config.restLength = REST_VALUES.at(chainSetup1.restIndex);
	chainSetup1.config.k = CHAIN_K_VALUES.at(chainSetup1.kIndex);
	chainSetup1.config.dampingRatio = ZETA_VALUES.at(chainSetup1.zetaIndex);
	rebuildChain(chainSetup1);
	chains.push_back(std::move(chainSetup1));
}

void Scene3::update(double dt) {
	const bool applyingSetupImpulse = impulseTimerSetup > IMPULSE_TIMER_EPSILON;

	if (impulseTimerSetup > IMPULSE_TIMER_EPSILON) {
		impulseTimerSetup -= dt;
	}

	const bool applyingPairImpulse = impulseTimerPair > IMPULSE_TIMER_EPSILON;

	if (impulseTimerPair > IMPULSE_TIMER_EPSILON) {
		impulseTimerPair -= dt;
	}

	for (auto& s : setups) {
		s.particle->clearForces();
	}
	for (auto& pair : pairs) {
		pair.particleA->clearForces();
		pair.particleB->clearForces();
	}

	// Cada generador lo avanza en el tiempo su dueño, una vez por paso y antes de calcular las fuerzas
	// Los muelles y gomas de cada cadena son privados de SpringChain y los avanza ella en su update: no se avanzan aquí
	// El viento también actúa sobre la cadena, pero es de la escena, así que se avanza aquí una sola vez, antes de chain->update

	if (gravity) {
		gravity->tick(dt);
	}
	if (wind) {
		wind->tick(dt);
	}
	for (auto& s : setups) {
		s.anchoredSpring->tick(dt);
	}
	for (auto& pair : pairs) {
		pair.spring->tick(dt);
		pair.band->tick(dt);
	}
	registry.updateForces();

	for (auto& s : setups) {
		if (applyingSetupImpulse) {
			s.particle->addForce(SETUP_IMPULSE_FORCE);
		}
		s.particle->integrate(integrationMethod, dt);
	}

	for (auto& pair : pairs) {
		if (applyingPairImpulse) {
			pair.particleA->addForce(PAIR_IMPULSE_FORCE);
		}
		pair.particleA->integrate(integrationMethod, dt);
		pair.particleB->integrate(integrationMethod, dt);
	}

	for (const auto& pair : pairs) {
		if (pair.particleA->getPosition().y < RESET_Y || pair.particleB->getPosition().y < RESET_Y) {
			resetPair();
			break;
		}
	}

	for (auto& c : chains) {
		if (c.chain) {
			c.chain->update(dt, integrationMethod);
			// Se reconstruye igual que con la tecla L: conserva el muelle o la goma y el viento, y vuelve a fijar el anclaje
			if (c.chain->getLowestY() < RESET_Y) {
				rebuildChain(c);
				markTextDirty();
			}
		}
	}
}

void Scene3::keyPress(unsigned char key, const physx::PxTransform& camera) {
	PX_UNUSED(camera);
	markTextDirty();

	if (!setups.empty()) {
		auto& anchoredS = setups.at(0);

		switch (key) {
			case '+':
				anchoredS.kIndex = nextIndex(anchoredS.kIndex, SPRING_K_VALUES);
				anchoredS.anchoredSpring->setK(SPRING_K_VALUES.at(anchoredS.kIndex));
				break;

			case 'x':
			case 'X':
				anchoredS.zetaIndex = nextIndex(anchoredS.zetaIndex, ZETA_VALUES);
				anchoredS.anchoredSpring->setDampingRatio(ZETA_VALUES.at(anchoredS.zetaIndex));
				break;

			case 'i':
			case 'I':
				impulseTimerSetup = IMPULSE_DURATION;
				break;

			default:
				break;
		}
	}

	if (!pairs.empty()) {
		auto& pair = pairs.at(0);

		switch (key) {
			case 'k':
			case 'K': {
				pair.kIndex = nextIndex(pair.kIndex, SPRING_K_VALUES);
				const float nK = SPRING_K_VALUES.at(pair.kIndex);
				pair.spring->setK(nK);
				pair.band->setK(nK);
				break;
			}

			case 'u':
			case 'U': {
				pair.zetaIndex = nextIndex(pair.zetaIndex, ZETA_VALUES);
				const float nD = ZETA_VALUES.at(pair.zetaIndex);
				pair.spring->setDampingRatio(nD);
				pair.band->setDampingRatio(nD);
				break;
			}

			case 'b':
			case 'B':
				registry.removeGenerator(pair.active());
				pair.useBand = !pair.useBand;
				registerPairSpring(pair);
				break;

			case 'o':
			case 'O':
				impulseTimerPair = IMPULSE_DURATION;
				break;

			case 't':
			case 'T':
				windPairActive = !windPairActive;
				setPairForce(wind.get(), windPairActive);
				break;

			default:
				break;
		}
	}

	if (!chains.empty() && chains.at(0).chain) {
		auto& cs = chains.at(0);

		switch (key) {
			case 'r':
			case 'R':
				cs.spacingIndex = nextIndex(cs.spacingIndex, SPACING_VALUES);
				cs.config.spacing = SPACING_VALUES.at(cs.spacingIndex);
				rebuildChain(cs);
				break;

			case 'q':
			case 'Q':
				cs.restIndex = nextIndex(cs.restIndex, REST_VALUES);
				cs.config.restLength = REST_VALUES.at(cs.restIndex);
				rebuildChain(cs);
				break;

			case 'c':
			case 'C':
				cs.kIndex = nextIndex(cs.kIndex, CHAIN_K_VALUES);
				cs.config.k = CHAIN_K_VALUES.at(cs.kIndex);
				cs.chain->setK(cs.config.k);
				break;

			case 'p':
			case 'P':
				cs.zetaIndex = nextIndex(cs.zetaIndex, ZETA_VALUES);
				cs.config.dampingRatio = ZETA_VALUES.at(cs.zetaIndex);
				cs.chain->setDampingRatio(cs.config.dampingRatio);
				break;

			case 'g':
			case 'G':
				cs.chain->toggleBand();
				break;

			case 'f':
			case 'F':
				cs.chain->setAnchorStatic(!cs.chain->isAnchorStatic());
				break;

			case 'e':
			case 'E':
				cs.chain->applyImpulseToEnd(CHAIN_IMPULSE_FORCE, IMPULSE_DURATION);
				break;

			case 'j':
			case 'J':
				cs.windActive = !cs.windActive;
				if (cs.windActive) {
					cs.chain->addGlobalForce(wind.get());
				}
				else {
					cs.chain->removeGlobalForce(wind.get());
				}
				break;

			default:
				break;
		}
	}

	if ((key == 'n' || key == 'N') && wind) {
		windDirIndex = nextIndex(windDirIndex, WIND_DIRECTIONS);
		wind->setWindVel(WIND_DIRECTIONS.at(windDirIndex) * WIND_SPEED);
	}

	if (key == 'm' || key == 'M') {
		integrationMethod = static_cast<IntegrationMethod>((static_cast<int>(integrationMethod) + 1) % static_cast<int>(IntegrationMethod::Count));
	}

	switch (key) {
		case 'h':
		case 'H':
			setGravityActive(!gravityActive);
			break;

		case 'z':
		case 'Z':
			resetSetup();
			break;

		case 'y':
		case 'Y':
			resetPair();
			break;

		case 'l':
		case 'L':
			resetChain();
			break;

		default:
			break;
	}
}

void Scene3::registerPairSpring(const SpringPair& pair) {
	registry.add(pair.particleA.get(), pair.active());
	registry.add(pair.particleB.get(), pair.active());
}

void Scene3::setPairForce(ForceGenerator* fg, bool active) {
	for (auto& pair : pairs) {
		if (active) {
			registry.add(pair.particleA.get(), fg);
			registry.add(pair.particleB.get(), fg);
		}
		else {
			registry.remove(pair.particleA.get(), fg);
			registry.remove(pair.particleB.get(), fg);
		}
	}
}

void Scene3::setGravityActive(bool active) {
	if (!gravity || gravityActive == active) {
		return;
	}

	gravityActive = active;
	for (auto& s : setups) {
		if (active) {
			registry.add(s.particle.get(), gravity.get());
		}
		else {
			registry.remove(s.particle.get(), gravity.get());
		}
	}
	setPairForce(gravity.get(), active);
	for (auto& c : chains) {
		if (!c.chain) {
			continue;
		}
		if (active) {
			c.chain->addGlobalForce(gravity.get());
		}
		else {
			c.chain->removeGlobalForce(gravity.get());
		}
	}
}

void Scene3::resetSetup() {
	for (auto& s : setups) {
		s.particle->resetState(s.initialPos);
	}
	impulseTimerSetup = 0.0;
}

void Scene3::resetPair() {
	for (auto& pair : pairs) {
		pair.particleA->resetState(pair.initialPosA);
		pair.particleB->resetState(pair.initialPosB);
	}
	impulseTimerPair = 0.0;
}

void Scene3::resetChain() {
	for (auto& c : chains) {
		rebuildChain(c);
	}
}

void Scene3::cleanup() {
	registry.clear();

	setups.clear();
	pairs.clear();
	chains.clear();

	gravity.reset();
	wind.reset();

	impulseTimerSetup = 0.0;
	impulseTimerPair = 0.0;
	integrationMethod = IntegrationMethod::Verlet;
	windPairActive = false;
	gravityActive = false;
	windDirIndex = 0;

	Scene::cleanup();
}

void Scene3::rebuildChain(ChainSetup& c) {
	const bool band = c.chain && c.chain->isUsingBand();
	c.chain = std::make_unique<SpringChain>(c.config);
	if (gravityActive) {
		c.chain->addGlobalForce(gravity.get());
	}
	if (c.windActive) {
		c.chain->addGlobalForce(wind.get());
	}
	if (band) {
		c.chain->toggleBand();
	}
}

void Scene3::updateDisplayText() {
	std::string text;

	text += "Escena 3 | Integrador: ";
	switch (integrationMethod) {
		case IntegrationMethod::Euler:
			text += "Euler";
			break;
		case IntegrationMethod::SemiImplicitEuler:
			text += "Semi-Impl.";
			break;
		case IntegrationMethod::Verlet:
			text += "Verlet";
			break;
		case IntegrationMethod::Count:
		default:
			break;
	}
	text += " [M]\n";

	if (!setups.empty()) {
		const AnchoredSpringForceGenerator* s = setups.at(0).anchoredSpring.get();
		const float z = s->getDampingRatio();
		text += "Anclado: k = " + formatFloat(s->getK(), 1) + " [+]  z = " + formatFloat(z, 2) + " (" + dampingRegime(z) + ") [X] ";
		text += " imp [I]  rst [Z]\n";
	}

	if (!pairs.empty()) {
		const SpringPair& pair = pairs.at(0);
		const float z = pair.spring->getDampingRatio();
		text += std::string("Par: ") + (pair.useBand ? "Goma" : "Muelle") + " [B] ";
		text += " k = " + formatFloat(pair.spring->getK(), 1) + " [K]  z = " + formatFloat(z, 2) + " (" + dampingRegime(z) + ") [U] ";
		text += " imp [O]  rst [Y]\n";
	}

	if (!chains.empty() && chains.at(0).chain) {
		const ChainSetup& cs = chains.at(0);
		const SpringChain& ch = *cs.chain;
		const float z = ch.getDampingRatio();
		text += std::string("Cadena: ") + (ch.isUsingBand() ? "Goma" : "Muelle") + " [G] ";
		text += " k = " + formatFloat(ch.getK(), 0) + " [C]  z por enlace = " + formatFloat(z, 2) + " (" + dampingRegime(z) + ") [P] ";
		text += " rst [L]\n";

		text += "  sep = " + formatFloat(cs.config.spacing, 1) + " [R]  L0 = " + formatFloat(cs.config.restLength, 1) + " [Q] ";
		text += std::string(" ancla: ") + (ch.isAnchorStatic() ? "fija" : "libre") + " [F] ";
		text += " imp [E]\n";
	}

	text += std::string("Gravedad (anclado, par y cadena): ") + (gravityActive ? "ON" : "OFF") + " [H]\n";

	text += std::string("Viento: dir ") + WIND_DIRECTION_NAMES.at(windDirIndex) + " [N]";
	if (!pairs.empty()) {
		text += std::string("  par: ") + (windPairActive ? "ON" : "OFF") + " [T]";
	}
	if (!chains.empty() && chains.at(0).chain) {
		text += std::string("  cadena: ") + (chains.at(0).windActive ? "ON" : "OFF") + " [J]";
	}

	display_text = text;
}
