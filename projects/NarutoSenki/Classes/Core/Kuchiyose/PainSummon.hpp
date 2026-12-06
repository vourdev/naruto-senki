#pragma once
#include "Hero.hpp"

/**
 * Shared AI of PainChikusudo's summons (Banteng/Badak/Kepiting/Kadal via setClone, PainDevaPath and
 * PainChikusudoNaraka via setSpawn): stay near the master, chase the closest enemy hero / minion /
 * tower around it and hit it with nAttack. No skills, no further summons, no lane/tower retreat
 * (GenericShinobi gave them the full hero AI). Lifetime and stacking are handled by the master:
 * PainChikusudo::createClone + CharacterBase::replaceSummon (one alive per species).
 */
class PainSummon : public Hero
{
protected:
	void perform() override
	{
		if (_master == nullptr)
		{
			stepOn();
			return;
		}

		if (notFindHero(kAttackRange - 32, true))
		{
			if (notFindFlog(kAttackRange - 32, true))
			{
				if (notFindTower(kAttackRange - 32, true))
				{
					_mainTarget = nullptr;
				}
			}
		}

		Vec2 moveDirection;

		// leash: never wander further from the master than its attack range
		if (abs((_master->getPosition() - getPosition()).x) > kAttackRange - 48)
		{
			if (isFreeState())
			{
				moveDirection = getDirByMoveTo(_master);
				walk(moveDirection);
				return;
			}
		}

		if (_mainTarget)
		{
			Vec2 sp = getDistanceToTarget();

			if (abs(sp.x) > 48 || abs(sp.y) > 32)
			{
				moveDirection = sp.getNormalized();
				walk(moveDirection);
			}
			else if (isFreeState())
			{
				changeSide(sp);
				attack(NAttack);
			}

			return;
		}

		if (abs((_master->getPosition() - getPosition()).x) > kAttackRange - 64)
		{
			moveDirection = getDirByMoveTo(_master);
			walk(moveDirection);
			return;
		}

		stepOn();
	}
};
