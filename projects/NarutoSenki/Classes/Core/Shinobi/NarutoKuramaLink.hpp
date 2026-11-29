#pragma once
#include "GenericShinobi.hpp"

/**
 * NarutoKuramaLink — own class (player and COM). AI: data-driven GenericShinobi profile built
 * from the current form's XML across the 3-form chain:
 *   NarutoKuramaLink -> FinalNaruto -> NarutoRikudou
 *
 * FinalNaruto skill03 (cBuff 17, NSWOS design): Naruto turns into the floating Truth-Seeking
 * Ball for attackRangeY seconds. Idle / Walk / basic attack become skill10 / skill11 / skill12
 * (skillSPC1-3). The basic attack launches the ball (Mon FinalNarutoGudodamaYa, Gudodama
 * behaviour) at the nearest enemy and ends the stance; when the time runs out the ball is
 * launched automatically if an enemy is in range, otherwise the stance just ends.
 */
class NarutoKuramaLink : public GenericShinobi
{
public:
	~NarutoKuramaLink() override
	{
		CC_SAFE_RELEASE_NULL(_rikudouHoldAction);
	}

	void setID(const string &name, Role role, Group group) override
	{
		_nAttackHoldTime = 0.0f;
		_inRikudouHold = false;
		_triggeredRikudouHold = false;
		CC_SAFE_RELEASE_NULL(_rikudouHoldAction);
		GenericShinobi::setID(name, role, group);
		// setID just loaded the form's XML nAttack; transforms restore the carried value afterwards.
		if (name == HeroEnum::NarutoKuramaLink || _chainBaseNAttack == 0)
			_chainBaseNAttack = getNAttackValue();
	}

	void dead() override
	{
		_nAttackHoldTime = 0.0f;
		_inRikudouHold = false;
		_triggeredRikudouHold = false;
		GenericShinobi::dead();
	}

	float getAttackExtentHalfWidth() override
	{
		if (getName() == HeroEnum::NarutoRikudou && _state == State::O2ATTACK)
			return 145.0f;
		return GenericShinobi::getAttackExtentHalfWidth();
	}

	bool canCancelNAttackOnRelease() const override
	{
		return !_inRikudouHold;
	}

	void update(float dt) override
	{
		GenericShinobi::update(dt);
		// the hold slash returns to idle on its own: clear the flag then, or a second hold slash
		// never fires and releasing the button stops cancelling normal attacks
		if (_inRikudouHold && _state != State::NATTACK)
			_inRikudouHold = false;
		if (getName() != HeroEnum::FinalNaruto || inGudodamaStance() || !isHumanPlayer() || _isAI)
			return;
		if (_isAttackButtonRelease)
		{
			_nAttackHoldTime = 0.0f;
			_triggeredRikudouHold = false;
			return;
		}
		if (_state == State::NATTACK && !_inRikudouHold)
		{
			_nAttackHoldTime += dt;
			if (_nAttackHoldTime >= 0.35f && !_triggeredRikudouHold && skill6Array && !_isOnlySkillLocked)
			{
				launchRikudouHoldSlash();
			}
		}
	}

	void attack(ABType type) override
	{
		if (type != NAttack)
			_inRikudouHold = false;
		if (type == NAttack && inGudodamaStance() && skillSPC3Array)
		{
			if (isPlayer() && !getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
				return;
			if (_state != State::IDLE && _state != State::WALK)
				return;
			launchGudodama();
			return;
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (inGudodamaStance())
		{
			_gudodamaArmed = true;
			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 10, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
			return;
		}
		GenericShinobi::changeAction();
	}

	// skill12 ends with setActionResume: the ball has been thrown
	void setActionResume() override
	{
		if (getName() == HeroEnum::FinalNaruto)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			endGudodamaStance();
			return;
		}
		GenericShinobi::setActionResume();
	}

	// stance time is up: throw the ball at the nearest enemy, if any
	void resumeAction(float dt) override
	{
		if (_inRikudouHold)
		{
			_inRikudouHold = false;
			_nAttackHoldTime = 0.0f;
			_triggeredRikudouHold = false;
		}
		if (inGudodamaStance() && _gudodamaArmed && _state != State::DEAD)
		{
			if (!(notFindHero(0) && notFindFlog(0) && notFindTower(0)) && _mainTarget && skillSPC3Array &&
				(_state == State::IDLE || _state == State::WALK))
			{
				changeSide(_mainTarget->getPosition() - getPosition());
				launchGudodama(); // skill12's setActionResume ends the stance
				return;
			}
		}
		if (getName() == HeroEnum::FinalNaruto && _skillChangeBuffValue == 17)
		{
			endGudodamaStance();
			return;
		}
		GenericShinobi::resumeAction(dt);
	}

private:
	bool inGudodamaStance() { return getName() == HeroEnum::FinalNaruto && _skillChangeBuffValue == 17; }

	void launchGudodama()
	{
		_gudodamaArmed = false;
		_attackValue = getSpcAttackValue3();
		_attackType = _spcAttackType3;
		_attackRangeX = _spcAttackRangeX3;
		_attackRangeY = _spcAttackRangeY3;
		nAttack();
	}

	void endGudodamaStance()
	{
		_gudodamaArmed = false;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
		CharacterBase::resumeAction(0);
		if (_state == State::IDLE)
		{
			_state = State::WALK; // idle() only restarts the animation when leaving another state
			idle();
		}
	}

	void launchRikudouHoldSlash()
	{
		if (!skill6Array)
			return;
		if (!_rikudouHoldAction)
		{
			_rikudouHoldAction = createAnimation(skill6Array, 10, false, true);
			if (_rikudouHoldAction)
				_rikudouHoldAction->retain();
		}
		if (!_rikudouHoldAction)
			return;
		_inRikudouHold = true;
		_triggeredRikudouHold = true;
		_nAttackHoldTime = 0.0f;
		if (isPlayer() && getGameLayer())
			getGameLayer()->setSkillFinish(false);
		stopAllActions();
		_state = State::NATTACK;
		_attackValue = holdSlashValue();
		_attackType = _sAttackType6;
		_attackRangeX = _sAttackRangeX6;
		_attackRangeY = _sAttackRangeY6;
		runAction(_rikudouHoldAction);
	}

	// The hold slash gets the same flat bonuses as a basic hit (level, Gear04/Gear10, mode buffs):
	// everything the basic attack gained over the chain's base nAttack from the XML.
	uint32_t holdSlashValue()
	{
		const uint32_t nAttack = getNAttackValue();
		const uint32_t bonus = nAttack > _chainBaseNAttack ? nAttack - _chainBaseNAttack : 0;
		return _sAttackValue6 + bonus;
	}

	bool _gudodamaArmed = false;
	uint32_t _chainBaseNAttack = 0;
	FiniteTimeAction *_rikudouHoldAction = nullptr;
	float _nAttackHoldTime = 0.0f;
	bool _inRikudouHold = false;
	bool _triggeredRikudouHold = false;
};
