#pragma once
#include "GenericShinobi.hpp"

/**
 * Pain -> Nagato (setTransform 40 at the end of Pain's skill05). One instance for both forms.
 *
 * Pain keeps the stock kit and AI (perform_Pain). Nagato is the Edo Tensei kit from the V5 package
 * "Nagato Edo Tensei" (shipped in the Kisame slot; imported 2026-11-30 with ./narsen import --replace,
 * Resources/Unit/Ninja/Nagato) and plays with the data-driven GenericShinobi AI:
 *   skill01 blue chakra wind blast with ring shockwaves; skill02 Animal Path summons (chameleon,
 *   giant panda smash = Mon NagatoFakeKisame); skill03 chakra-rod lightning slash then a Shinra
 *   Tensei dome; skill04 ougi 1 Animal Path stampede (rhino, ox, crustacean drill);
 *   skill05 ougi 2 Chibaku Tensei black sphere and explosion (setOugis).
 * The old Nagato kit (Naraka Path revive clone, hearts, gBuff hurt swap, JibakuEX) and its engine
 * hooks are gone; Animal/Asura/Naraka Path units are no longer spawned or preloaded.
 */
class Pain : public GenericShinobi
{
	void setID(const string &name, Role role, Group group) override
	{
		Hero::setID(name, role, group);

		// Nagato: GenericShinobi::perform (Pain does not override perform)
		match_char_exp(HeroEnum::Pain, setAIHandler(Pain::perform_Pain),
					   HeroEnum::Nagato, setAIHandler(Pain::perform));
	}

	void perform_Pain()
	{
		_mainTarget = nullptr;
		findHeroHalf();

		tryUseGear6();
		tryBuyGear(GearType::Gear06, GearType::Gear05, GearType::Gear01);

		if (needBackToTowerToRestoreHP() ||
			needBackToDefendTower())
			return;

		if (_mainTarget && _mainTarget->isNotFlog())
		{
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (isFreeState())
			{
				if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game)
				{
					changeSide(sp);
					attack(OUGIS2);
					return;
				}
				else if (_isCanSkill1)
				{
					changeSide(sp);
					attack(SKILL1);
				}
				if (_isCanOugis1 && !_isControlled && _mainTarget->getDEF() < 5000)
				{
					if ((abs(sp.x) > 196 || abs(sp.y) > 64))
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}
					changeSide(sp);
					attack(OUGIS1);
					return;
				}
				else if ((_isCanSkill2 || _isCanSkill3) && _mainTarget->getDEF() < 5000 && _skillUPBuffValue)
				{
					if ((abs(sp.x) > 128 || abs(sp.y) > 32))
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}
					if (_isCanSkill2)
					{
						changeSide(sp);
						attack(SKILL2);
						return;
					}

					if (_isCanSkill3)
					{
						changeSide(sp);
						attack(SKILL3);
						return;
					}
				}
				else if (enemyCombatPoint > friendCombatPoint && abs(enemyCombatPoint - friendCombatPoint) > 3000 && !_isHealing && !_isControlled)
				{
					if (abs(sp.x) < 160)
					{
						stepBack2();
						return;
					}
					else
					{
						idle();
						return;
					}
				}
				else if (abs(sp.x) < 128)
				{
					if (abs(sp.x) > 32 || abs(sp.y) > 32)
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}
					else
					{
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
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (abs(sp.x) > 32 || abs(sp.y) > 32)
			{
				moveDirection = sp.getNormalized();
				walk(moveDirection);
				return;
			}

			if (isFreeState())
			{
				if (_isCanSkill2 && _mainTarget->isFlog() && isBaseDanger)
				{
					changeSide(sp);
					attack(SKILL2);
				}
				else if (_isCanSkill3 && _mainTarget->isFlog() && isBaseDanger)
				{
					changeSide(sp);
					attack(SKILL3);
				}
				else
				{
					changeSide(sp);
					attack(NAttack);
				}
			}

			return;
		}

		checkHealingState();
	}
};
