#pragma once
#include "GenericShinobi.hpp"

/**
 * Metal Lee — imported from the "MetalLee" pack (Kisame slot) via `narsen import`.
 * skill03 (cBuff 17, duration = its attackRangeY) opens the gates stance: the three positional
 * "skill10" actions become Idle -> skillSPC1, Walk -> skillSPC2, nAttack -> skillSPC3.
 */
class MetalLee : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		GenericShinobi::dead();
	}

	void attack(ABType type) override
	{
		if (type == NAttack && _skillChangeBuffValue == 17 && !_spcAttackType3.empty())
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
		if (_skillChangeBuffValue != 17)
			return;
		if (skillSPC1Array)
			setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
		if (skillSPC2Array)
			setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
		if (skillSPC3Array)
			setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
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
	/** Open the gates before the fight, then fight inside the stance (nAttack = skillSPC3). */
	bool aiEngageHero() override
	{
		if (aiOpenStance(3, 240.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}
private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
