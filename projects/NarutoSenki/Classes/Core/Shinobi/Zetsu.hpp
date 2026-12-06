#pragma once
#include "GenericShinobi.hpp"

/** Zetsu: Skill03 (cBuff 17) enters Underground Mayu stance matching Suigetsu.hpp
 *  (moves underground with super armor & locked skills until attacking to emerge). */
class Zetsu : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		resetBurrowState();
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		resetBurrowState();
		GenericShinobi::dead();
	}

protected:
	bool aiCanCast(int skill) override
	{
		return !_isOnlySkillLocked && GenericShinobi::aiCanCast(skill);
	}

	void attack(ABType type) override
	{
		if (_isOnlySkillLocked && type != NAttack)
			return;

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
		if (_skillChangeBuffValue == 17)
		{
			setTempAttackValue1(getNAttackValue());
			setNAttackValue(getSpcAttackValue3() ? getSpcAttackValue3() : 1960);

			_isOnlySkillLocked = true;
			_nAttackRangeX = _spcAttackRangeX3 ? _spcAttackRangeX3 : 40;
			_nAttackRangeY = _spcAttackRangeY3 ? _spcAttackRangeY3 : 48;
			_isArmored = true;

			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));

			lockOugisButtons();
		}
	}

	void setActionResume() override
	{
		restoreBaseActions();
		removeActiveBuff("cBuff");
	}

	void resumeAction(float dt) override
	{
		restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}

private:
	void resetBurrowState()
	{
		_isArmored = false;
		if (hasTempAttackValue1())
		{
			setNAttackValue(getTempAttackValue1());
			setTempAttackValue1(0);
		}
		_isOnlySkillLocked = false;
		unlockOugisButtons();
		_nAttackRangeX = 16;
		_nAttackRangeY = 48;
		_skillChangeBuffValue = 0;
	}

	void restoreBaseActions()
	{
		resetBurrowState();
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
