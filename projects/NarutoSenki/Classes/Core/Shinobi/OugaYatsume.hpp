#pragma once
#include "Hero.hpp"
#include "Kuchiyose/OugaYatsumeDog.hpp"

/**
 * Ouga Yatsume — V6 package "Ouga Yatsume" (Replace = Kiba), imported with its beast as its own
 * summon unit (Unit/Kuchiyose/OugaYatsumeDog). The pack keeps the stock Kiba layout (20 actions),
 * so the rider/beast mechanics mirror Kiba + Akamaru with their own names:
 *   Idle/Walk/nAttack = Yatsume riding Ouga; skill01 summons Ouga (setClone 0) and dismounts
 *   (buff 17 -> skill10 idle, skill11 walk, skill12 nAttack); skill02 charge with Ouga's Tsuga
 *   (setMonAttack 1 -> OugaYatsumeDog skill01); skill03 beast mode for attackRangeY s (buff 18 ->
 *   skill09 nAttack, Ouga's own beast mode); skill04/05 ougis. When Ouga dies, setActionResume
 *   mounts again. Beast-mode bonus damage per hit = skill03 attackValue (tools/balance.py counts it).
 * Engine hooks shared with Kiba: CharacterBase::setBuff (only buff 18 is timed), setMonAttack, setItem.
 */
class OugaYatsume : public Hero
{
	void setID(const string &name, Role role, Group group) override
	{
		Hero::setID(name, role, group);
		_isArmored = true; // riding: skill01 is the only skill until the beast is summoned

		getGameLayer()->onHUDInitialized(BIND(OugaYatsume::tryLockSkillButton));
	}

	void perform() override
	{
		_mainTarget = nullptr;
		findHeroHalf();

		tryBuyGear(GearType::Gear00, GearType::Gear04, GearType::Gear08);

		if (needBackToTowerToRestoreHP())
			return;

		if (_mainTarget && (battleCondiction >= 0 || _isCanOugis1 || _isCanOugis2))
		{
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (isFreeState())
			{
				if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game && !_powerUPBuffValue && _mainTarget->getDEF() < 5000 && !_mainTarget->_isArmored && _mainTarget->getState() != State::KNOCKDOWN && !_mainTarget->_isSticking)
				{
					if (abs(sp.x) > 32 || abs(sp.y) > 32)
					{
						if (_isCanGear00)
							useGear(GearType::Gear00);

						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					changeSide(sp);
					attack(OUGIS2);
					return;
				}
				else if (_isCanOugis1 && !_isControlled && _mainTarget->getDEF() < 5000 && !_powerUPBuffValue)
				{
					changeSide(sp);
					attack(OUGIS1);
					return;
				}
				else if (_isCanSkill1 && _isArmored)
				{
					attack(SKILL1);
					return;
				}
				else if (enemyCombatPoint > friendCombatPoint && abs(enemyCombatPoint - friendCombatPoint) > 3000 && !_isHealing && !_isControlled)
				{
					if (abs(sp.x) < 160)
						stepBack2();
					else
						idle();
					return;
				}
				else if (abs(sp.x) < 128)
				{
					if (abs(sp.x) > 32 || abs(sp.y) > 32)
					{
						if (_isCanGear00)
							useGear(GearType::Gear00);

						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					changeSide(sp);
					if (_isCanSkill3 && !_powerUPBuffValue && !_isArmored && getHpPercent() > 0.5f)
						attack(SKILL3);
					else if (_isCanSkill2 && !_isArmored && hasMonsterArrayAny())
						attack(SKILL2);
					else
						attack(NAttack);
					return;
				}
			}
		}

		if (battleCondiction >= 0)
		{
			_mainTarget = nullptr;
			if (notFindFlogHalf())
			{
				findTowerHalf();
			}
		}
		else
		{
			_mainTarget = nullptr;
			findTowerHalf();
		}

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
				if (_isCanSkill1 && _isArmored)
				{
					attack(SKILL1);
				}
				else if (_mainTarget->isTower() && _isCanSkill3 && !_powerUPBuffValue && !_isArmored)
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

	void changeAction() override
	{
		if (_skillChangeBuffValue == 17)
		{
			// dismount: Ouga fights on its own, Yatsume uses the on-foot actions
			_isArmored = false;

			if (isPlayer())
			{
				getGameLayer()->getHudLayer()->skill1Button->setLock();
				getGameLayer()->getHudLayer()->skill2Button->unLock();
				getGameLayer()->getHudLayer()->skill3Button->unLock();
			}

			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
			if (_hpBar)
			{
				_hpBar->setPositionY(65);
			}
			_skillChangeBuffValue = 0;
		}
		else if (_skillChangeBuffValue == 18)
		{
			for (auto mo : _monsterArray)
			{
				if (mo->getName() == SummonEnum::OugaYatsumeDog)
				{
					mo->attack(SKILL2);
				}
			}

			if (_powerUPBuffValue)
				setNAttackValue(getNAttackValue() - _powerUPBuffValue);
			_powerUPBuffValue = getSAttackValue3();
			setNAttackValue(getNAttackValue() + _powerUPBuffValue);
			if (skillSPC4Array)
				setNAttackAction(createAnimation(skillSPC4Array, 10, false, true));
		}
	}

	void resumeAction(float dt) override
	{
		if (_powerUPBuffValue)
		{
			setNAttackValue(getNAttackValue() - _powerUPBuffValue);
			if (!_isArmored && skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
			else
				setNAttackAction(createAnimation(nattackArray, 10, false, true));
			_powerUPBuffValue = 0;
		}

		if (isFreeState())
		{
			_state = State::WALK;
			idle();
		}
		CharacterBase::resumeAction(dt);
	}

	void setActionResume() override
	{
		// Ouga died: mount again
		if (_powerUPBuffValue)
		{
			unschedule(schedule_selector(OugaYatsume::resumeAction));
			setNAttackValue(getNAttackValue() - _powerUPBuffValue);
			_powerUPBuffValue = 0;
		}
		_isArmored = true;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));

		if (isPlayer())
		{
			getGameLayer()->getHudLayer()->skill1Button->unLock();
			getGameLayer()->getHudLayer()->skill2Button->setLock();
			getGameLayer()->getHudLayer()->skill3Button->setLock();
		}

		if (_hpBar)
		{
			_hpBar->setPositionY(getHeight());
		}

		if (isFreeState())
		{
			_state = State::WALK;
			idle();
		}

		_skillChangeBuffValue = 0;
	}

	Hero *createClone(int cloneTime) override
	{
		auto clone = createCloneHero<OugaYatsumeDog>(SummonEnum::OugaYatsumeDog);
		clone->_isArmored = true;
		_monsterArray.push_back(clone);
		return clone;
	}

private:
	void tryLockSkillButton()
	{
		if (isPlayer())
		{
			getGameLayer()->getHudLayer()->skill2Button->setLock();
			getGameLayer()->getHudLayer()->skill3Button->setLock();
		}
	}
};
