#pragma once
#include "GenericShinobi.hpp"

/** Torune: Skill03 (cBuff 18) enters Rinkaichu Poison stance replacing Idle, Walk, and nAttack. */
class Torune : public GenericShinobi
{
	void attack(ABType type) override
	{
		if (type == NAttack && _skillChangeBuffValue == 18 && !_spcAttackType3.empty())
		{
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
			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 10, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
		}
	}

	void setActionResume() override
	{
		restoreBaseActions();
	}

	void resumeAction(float dt) override
	{
		restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}


protected:
	/** Rinkaichu poison stance before the melee trade. */
	bool aiEngageHero() override
	{
		if (aiOpenStance(3, 220.0f))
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
