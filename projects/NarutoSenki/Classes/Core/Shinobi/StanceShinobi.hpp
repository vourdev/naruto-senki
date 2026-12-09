#pragma once
#include "GenericShinobi.hpp"

/**
 * Shared implementation for "stance" kits: the skill applies setBuff 17 and the pack ships the
 * buffed animation as the positional actions 17/18/19 (skillSPC1 = idle, skillSPC2 = walk,
 * skillSPC3 = nAttack). MetalLee/RoshiEdo/SumireKakei keep their own copy; new stance kits
 * (Hashirama, PainRoninSamurai) derive from this so the restore path is written once.
 *
 * The stance lasts `attackRangeY` of the casting skill seconds (CharacterBase::setBuff); keep it
 * <= the skill's cd (`narsen check`: stance-duration).
 */
class StanceShinobi : public GenericShinobi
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
		if (type == NAttack && isStanceActive() && !_spcAttackType3.empty())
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
		if (!isStanceActive())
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
		removeActiveBuff("cBuff");
	}

	void resumeAction(float dt) override
	{
		restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}

protected:
	virtual bool isStanceActive() const { return _skillChangeBuffValue == 17; }

private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
