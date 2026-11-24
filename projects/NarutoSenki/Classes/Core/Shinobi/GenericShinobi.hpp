#pragma once
#include "Hero.hpp"

// Data-driven melee/skill AI for imported characters that have no hand-written class
// (Anko, Anko3, Kabuto, Kurenai, Ay, Yagura, Toneri). It only relies on the 13 standard actions
// (Idle..skill05) and does not override changeAction(), so it is safe for unit XMLs
// that carry no skillSPC* actions.
class GenericShinobi : public Hero
{
	void perform() override
	{
		_mainTarget = nullptr;
		findHeroHalf();

		tryUseGear6();
		tryBuyGear(GearType::Gear06, GearType::Gear01, GearType::Gear02);

		if (needBackToTowerToRestoreHP() ||
			needBackToDefendTower())
			return;

		if (_mainTarget && _mainTarget->isNotFlog())
		{
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (isFreeState())
			{
				if (enemyCombatPoint > friendCombatPoint && abs(enemyCombatPoint - friendCombatPoint) > 3000 && !_isHealing && !_isControlled)
				{
					if (abs(sp.x) < 160)
						stepBack2();
					else
						idle();
					return;
				}

				if (abs(sp.x) < 128)
				{
					if (abs(sp.x) > 96 || abs(sp.y) > 32)
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					bool targetOpen = _mainTarget->getDEF() < 5000 && !_skillChangeBuffValue;

					if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game && targetOpen &&
						!_mainTarget->_isArmored && _mainTarget->getState() != State::KNOCKDOWN && !_mainTarget->_isSticking)
					{
						if (checkMove(32, 32))
							return;
						changeSide(sp);
						attack(OUGIS2);
					}
					else if (_isCanOugis1 && !_isControlled && targetOpen)
					{
						if (checkMove(32, 32))
							return;
						changeSide(sp);
						attack(OUGIS1);
					}
					else if (_isCanSkill3 && targetOpen)
					{
						changeSide(sp);
						attack(SKILL3);
					}
					else if (_isCanSkill2 && targetOpen)
					{
						changeSide(sp);
						attack(SKILL2);
					}
					else if (_isCanSkill1 && targetOpen)
					{
						changeSide(sp);
						attack(SKILL1);
					}
					else
					{
						if (checkMove(48, 32))
							return;
						changeSide(sp);
						attack(NAttack);
					}
					return;
				}
			}
		}

		_mainTarget = nullptr;
		if (notFindFlogHalf())
			findTowerHalf();

		if (_mainTarget)
		{
			Vec2 sp = getDistanceToTarget();

			if (checkMove(32, 32))
				return;

			if (isFreeState())
			{
				changeSide(sp);
				if (_mainTarget->isFlog() && _isCanSkill1 && !_skillChangeBuffValue)
					attack(SKILL1);
				else
					attack(NAttack);
			}
			return;
		}

		checkHealingState();
	}
};
