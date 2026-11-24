#pragma once
#include "GenericShinobi.hpp"

/** Zetsu: Skill03 (cBuff 17) enters Underground Mayu/Kagerou stance replacing Idle, Walk, and nAttack. */
class Zetsu : public GenericShinobi
{
	void attack(ABType type) override
	{
		if (type == NAttack && _skillChangeBuffValue == 17 && !_spcAttackType3.empty())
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
		if (_skillChangeBuffValue == 17)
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

private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
