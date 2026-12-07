#pragma once
#include "GenericShinobi.hpp"

/**
 * Uchiha Sarada — imported from Ninja Pixel 4 via `narsen import`.
 * Skill03 (cBuff 17) enters Sharingan-empowered stance replacing nAttack with skill10 (skillSPC1Array).
 */
class Sarada : public GenericShinobi
{
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		if (_skillChangeBuffValue == 17)
		{
			_skillChangeBuffValue = 0;
		}
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		restoreBaseActions();
		GenericShinobi::dead();
	}

	void attack(ABType type) override
	{
		if (type == NAttack && getName() == HeroEnum::Sarada &&
			_skillChangeBuffValue == 17 && !_spcAttackType1.empty())
		{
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
		if (getName() == HeroEnum::Sarada && _skillChangeBuffValue == 17 && skillSPC1Array)
		{
			setNAttackAction(createAnimation(skillSPC1Array, 10, false, true));
		}
	}

	void setActionResume() override
	{
		if (getName() == HeroEnum::Sarada || _skillChangeBuffValue == 17)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			restoreBaseActions();
		}
	}

	void resumeAction(float dt) override
	{
		if (getName() == HeroEnum::Sarada || _skillChangeBuffValue == 17)
			restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}

private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		if (nattackArray)
			setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
