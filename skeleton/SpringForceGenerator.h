#pragma once
#include "ForceGenerator.h"
#include "Particle.h"
#include <cmath>
#include <algorithm>
class SpringForceGenerator : public ForceGenerator
{
public:
	SpringForceGenerator(float _k, float resting_length, Particle* a, Particle* b, float dampingRat = 0.025f) noexcept;
	virtual ~SpringForceGenerator() = default;

	virtual void updateForce(Particle* p) override;

	float getK() const noexcept;
	void setK(float _k) noexcept;

	float getDampingRatio() const noexcept;
	void setDampingRatio(float ratio) noexcept;

	Particle* getEndA() const noexcept;
	Particle* getEndB() const noexcept;

protected:
	float k;
	float restingLength;
	Particle* endA;
	Particle* endB;
	float dampingRatio;

	Particle* otherEnd(const Particle* p) const noexcept;

	float criticalDamping(float mEff) const noexcept;

	virtual bool isActive(float len) const;
};
