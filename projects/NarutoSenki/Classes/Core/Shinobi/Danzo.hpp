#pragma once
#include "GenericShinobi.hpp"

/** Danzo: Skill03 (cBuff 17) enters enhanced Kenjutsu combo stance replacing nAttack. */
class Danzo : public GenericShinobi
{
	void attack(ABType type) override
	{
		if (type == NAttack && _skillChangeBuffValue == 17 && !_spcAttackType1.empty())
		{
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
		if (_skillChangeBuffValue == 17)
		{
			if (skillSPC1Array)
				setNAttackAction(createAnimation(skillSPC1Array, 10, false, true));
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
	/** Stance in melee range, transform into DanzoAwakened while winning. */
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
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
