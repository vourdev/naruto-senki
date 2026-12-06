#pragma once
#include "GenericShinobi.hpp"

/**
 * Deepa — V10 sprite pack (authored in the Tsunade slot, Mon DeepaTuji).
 * Skill05 (Ougi 2, cBuff 18, 15s) activates Carbon Hardening Armor:
 *   _isArmored = true, Idle -> skill10 (skillSPC1Array),
 *   Walk -> skill11 (skillSPC2Array), nAttack -> skill12 (skillSPC3Array).
 */
class Deepa : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		_isArmored = false;
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		_isArmored = false;
		GenericShinobi::dead();
	}

	void attack(ABType type) override
	{
		if (type == NAttack && _skillChangeBuffValue == 18 && !_spcAttackType3.empty())
		{
			if (_state != State::IDLE && _state != State::WALK)
				return;
			if (isPlayer() && !getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
				return;
			_attackValue = getSpcAttackValue3() ? getSpcAttackValue3() : getNAttackValue();
			_attackType = _spcAttackType3;
			_attackRangeX = _spcAttackRangeX3;
			_attackRangeY = _spcAttackRangeY3;
			nAttack();
			return;
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue == 18)
		{
			_isArmored = true;
			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
		}
	}

	void setActionResume() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		restoreBaseActions();
	}

	void resumeAction(float dt) override
	{
		restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}


protected:
	/** Carbon armour (ougi 2 stance) as soon as an enemy is close. */
	bool aiEngageHero() override
	{
		if (aiOpenStance(5, 220.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}
private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		_isArmored = false;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
