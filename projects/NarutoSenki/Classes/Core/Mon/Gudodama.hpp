#pragma once
#include "MonCommon.hpp"

/**
 * Gudodama — FinalNaruto's Truth-Seeking Ball (skill03 stance, launched by the stance's basic
 * attack or automatically when the stance ends). Flies to the nearest enemy (hero, then minion,
 * then tower) and explodes (nAttack hitboxes + setDetonation) with the ground splash
 * (Mon FinalNarutoFakeNaruto) at the impact point. Without a target it flies a short
 * distance forward and explodes there.
 */
class Gudodama : public CustomSpawnMonster
{
public:
	CREATE_FUNC(Gudodama);

	static constexpr float kSpeed = 520.0f;		// px / s
	static constexpr float kMaxFlight = 1.2f;	// s
	static constexpr float kNoTargetRange = 160; // px

	void onSpawn(CharacterBase *caster) override
	{
		setPosition(Vec2(caster->getPositionX() + (caster->_isFlipped ? -48 : 48),
						 caster->_originY ? caster->_originY : caster->getPositionY()));
		_originY = getPositionY();
		caster->addMonEntry(this);
		getGameLayer()->addChild(this, -getPositionY());

		if (notFindHero(0) && notFindFlog(0) && notFindTower(0))
			_mainTarget = nullptr;
		if (!_mainTarget)
			_goal = Vec2(getPositionX() + (_isFlipped ? -kNoTargetRange : kNoTargetRange), _originY);
		_flight = 0;
		schedule(schedule_selector(Gudodama::fly), 0.0f);
	}

private:
	void fly(float dt)
	{
		_flight += dt;
		Vec2 goal = _goal;
		if (_mainTarget && _mainTarget->getState() != State::DEAD)
			goal = Vec2(_mainTarget->getPositionX(),
						_mainTarget->_originY ? _mainTarget->_originY : _mainTarget->getPositionY());
		const Vec2 d = goal - getPosition();
		const float step = kSpeed * dt;
		if (d.getLength() <= MAX(step, 24.0f) || _flight >= kMaxFlight)
		{
			unschedule(schedule_selector(Gudodama::fly));
			if (d.x != 0)
				changeSide(d);
			spawnSplash();
			attack(NAttack); // explosion; setDetonation in nAttack removes the ball
			return;
		}
		setPosition(getPosition() + d.getNormalized() * step);
		_originY = getPositionY();
		setZOrder(-getPositionY());
	}

	// ground splash where the ball lands (was spawned at the caster by skill12)
	void spawnSplash()
	{
		auto owner = _master ? _master : this;
		auto fx = Monster::create();
		fx->setID("FinalNarutoFakeNaruto", Role::Mon, getGroup());
		fx->setMaster(owner);
		fx->_masterSkillSlot = _masterSkillSlot;
		fx->idle();
		fx->setPosition(Vec2(getPositionX(), _originY ? _originY : getPositionY()));
		fx->setFlipX(_isFlipped);
		fx->_isFlipped = _isFlipped;
		owner->addMonEntry(fx);
		fx->attack(NAttack);
		getGameLayer()->addChild(fx, -fx->getPositionY());
	}

	Vec2 _goal;
	float _flight = 0;
};
