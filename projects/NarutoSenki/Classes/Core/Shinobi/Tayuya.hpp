#pragma once
#include "GenericShinobi.hpp"

/** Tayuya: Skill01 (cBuff 17) enters Curse Tune melody stance replacing nAttack with ranged flute notes. */
class Tayuya : public GenericShinobi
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
	/** Curse Tune stance first (ranged flute nAttack), then the two summons, then the generic kit. */
	bool aiEngageHero() override
	{
		if (aiOpenStance(1, 220.0f))
			return true;
		if (aiCastIfReady(2, "summon", 240.0f) || aiCastIfReady(3, "summon", 240.0f))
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
