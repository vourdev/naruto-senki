#pragma once
#include "GenericShinobi.hpp"

/** HanJinchuriki: Skill01 (cBuff 17) enters Boil Release stance replacing nAttack with skill10 blasts. */
class HanJinchuriki : public GenericShinobi
{
	void attack(ABType type) override
	{
		if (type == NAttack && _skillChangeBuffValue == 17 && !_spcAttackType1.empty())
		{
			// Only start a blast from a free state: writing the attack values while a skill is
			// still playing would turn that skill's remaining hits into stance hits.
			if (_state != State::IDLE && _state != State::WALK)
				return;
			if (isPlayer() && !getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
				return;
			_attackValue = getSpcAttackValue1() ? getSpcAttackValue1() : getNAttackValue();
			_attackType = _spcAttackType1;
			_attackRangeX = _spcAttackRangeX1;
			_attackRangeY = _spcAttackRangeY1;
			nAttack();
			return;
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue == 17 && skillSPC1Array)
		{
			setNAttackAction(createAnimation(skillSPC1Array, 10, false, true));
		}
	}

	void setActionResume() override
	{
		// A pending stance timer would end a stance recast after respawn too early.
		unschedule(schedule_selector(CharacterBase::resumeAction));
		restoreBaseActions();
	}

	void resumeAction(float dt) override
	{
		restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}

private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
