#pragma once
#include "MonCommon.hpp"

/**
 * Traveling Rasenshuriken summon (NarutoHokage skill03).
 * Spins continuously across the lane at 60 FPS with gentle Y-homing toward enemies ahead,
 * then detonates into its full Dead vortex dome & wind pillar explosion on contact or max range.
 */
class NarutoHokageFudonSRK : public CustomSpawnMonster
{
public:
	CREATE_FUNC(NarutoHokageFudonSRK);

	static constexpr float kFlightSpeed = 400.0f;	// px / s
	static constexpr float kMinFlightTime = 0.08f;	// guarantee visible throw away from caster's hand
	static constexpr float kMaxFlightTime = 0.90f;	// ~360 px max travel before airburst

	void onSpawn(CharacterBase *caster) override
	{
		if (!caster || !getGameLayer())
		{
			Monster::dealloc();
			return;
		}
		_isFlipped = caster->_isFlipped;
		setFlipX(_isFlipped);
		setPosition(Vec2(caster->getPositionX() + (_isFlipped ? -44.0f : 44.0f),
						 caster->_originY ? caster->_originY : caster->getPositionY()));
		_originY = getPositionY();
		caster->addMonEntry(this);
		getGameLayer()->addChild(this, -getPositionY());

		// Arm nAttack damage stats without starting nAttack's premature setDetonation sequence
		// and stay in State::NATTACK so CharacterBase::update (State::WALK) never overrides position.
		_attackType = _nAttackType;
		_attackValue = getNAttackValue();
		_attackRangeX = _nAttackRangeX;
		_attackRangeY = _nAttackRangeY;
		_state = State::NATTACK;

		if (auto *spinAct = getWalkAction())
		{
			runAction(spinAct);
		}
		const char *throwSfx = spawnSound();
		if (throwSfx && *throwSfx)
			setSound(throwSfx);
		schedule(schedule_selector(NarutoHokageFudonSRK::stepFlight), 0.0f);
	}

	bool shouldReturnAfterNAttack() override { return false; }

	/** Throw sound played when the shuriken leaves the caster's hand (subclasses reuse the flight). */
	virtual const char *spawnSound() const { return "Audio/NarutoHokage/3.ogg"; }

	void dealloc() override
	{
		if (_detonated)
		{
			Monster::dealloc();
			return;
		}
		detonate();
	}

protected:
	void stepFlight(float dt)
	{
		if (_detonating || _detonated)
			return;

		_flightElapsed += dt;

		float vx = _isFlipped ? -kFlightSpeed : kFlightSpeed;
		float vy = 0.0f;
		if (!notFindHero(0) || !notFindFlog(0))
		{
			if (_mainTarget && _mainTarget->getState() != State::DEAD)
			{
				const float ty = _mainTarget->_originY ? _mainTarget->_originY : _mainTarget->getPositionY();
				const float cy = _originY ? _originY : getPositionY();
				const float dx = _mainTarget->getPositionX() - getPositionX();
				const float dy = ty - cy;
				if ((_isFlipped ? dx <= 24.0f : dx >= -24.0f) && std::abs(dx) <= 360.0f && std::abs(dy) <= 84.0f)
				{
					vy = std::max(-110.0f, std::min(110.0f, dy * 3.2f));
				}
			}
		}

		const float nextX = getPositionX() + vx * dt;
		const float nextY = getPositionY() + vy * dt;
		setPosition(Vec2(nextX, nextY));
		_originY = nextY;
		if (auto *gl = getGameLayer())
			gl->reorderChild(this, -nextY);

		bool hit = false;
		if (_flightElapsed >= kMinFlightTime)
		{
			auto checkTargets = [&](const auto &list) -> bool
			{
				const float cy = _originY ? _originY : getPositionY();
				for (auto *t : list)
				{
					if (!t || t->getGroup() == getGroup() || t->getState() == State::DEAD || t->_isInvincible)
						continue;
					const float ty = t->_originY ? t->_originY : t->getPositionY();
					if (std::abs(t->getPositionX() - getPositionX()) <= 40.0f && std::abs(ty - cy) <= 36.0f)
						return true;
				}
				return false;
			};

			if (auto *gl = getGameLayer())
			{
				hit = checkTargets(gl->_CharacterArray) || checkTargets(gl->_KonohaFlogArray) ||
				      checkTargets(gl->_AkatsukiFlogArray) || checkTargets(gl->_TowerArray);
			}
		}

		if (hit || _flightElapsed >= kMaxFlightTime)
		{
			detonate();
		}
	}

private:
	void detonate()
	{
		if (_detonating || _detonated)
			return;
		_detonating = true;
		unschedule(schedule_selector(NarutoHokageFudonSRK::stepFlight));
		stopAllActions();
		_originY = getPositionY();
		_state = State::NATTACK;
		_attackType = _nAttackType;
		_attackValue = getNAttackValue();
		_attackRangeX = _nAttackRangeX;
		_attackRangeY = _nAttackRangeY;

		if (auto *deadAct = dynamic_cast<ActionInterval *>(getDeadAction()))
		{
			auto finish = CallFunc::create([this]()
			{
				_detonated = true;
				Monster::dealloc();
			});
			runAction(newSequence(deadAct, finish));
		}
		else
		{
			_detonated = true;
			Monster::dealloc();
		}
	}

	float _flightElapsed = 0.0f;
	bool _detonating = false;
	bool _detonated = false;
};
