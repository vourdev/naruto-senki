#pragma once
#include "Hero.hpp"

// ShindenSasuke ougi 2: a walking Susanoo summoned with setClone (lives cloneTime seconds,
// see CharacterBase::setClone). Walks to the closest enemy hero / minion / tower and
// swings its sword (nAttack in Unit/Kuchiyose/ShindenSusanoo/ShindenSusanoo.xml).
class ShindenSusanoo : public Hero
{
	void perform() override
	{
		if (notFindHero(0))
		{
			if (notFindFlog(0))
			{
				if (notFindTower(0))
					_mainTarget = nullptr;
			}
		}

		if (_mainTarget)
		{
			Vec2 sp = getDistanceToTarget();
			if (abs(sp.x) > 110 || abs(sp.y) > 32)
			{
				walk(sp.getNormalized());
			}
			else if (isFreeState())
			{
				changeSide(sp);
				attack(NAttack);
			}
			return;
		}

		stepOn();
	}
};
