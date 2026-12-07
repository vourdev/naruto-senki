#pragma once
#include "Hero.hpp"

class Suigetsu : public Hero
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		if (_skillChangeBuffValue)
			setActionResume();
		Hero::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		if (_skillChangeBuffValue)
			setActionResume();
		Hero::dead();
	}

	void perform() override
	{
		_mainTarget = nullptr;
		findHeroHalf();

		tryBuyGear(GearType::Gear00, GearType::Gear05, GearType::Gear01);

		if (needBackToTowerToRestoreHP() ||
			needBackToDefendTower())
			return;

		if (_mainTarget && _mainTarget->isNotFlog())
		{
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (isFreeState())
			{
				if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game && !_isArmored && _mainTarget->getDEF() < 5000 && !_mainTarget->_isArmored && _mainTarget->getState() != State::KNOCKDOWN && !_mainTarget->_isSticking)
				{
					if (abs(sp.x) > 48 || abs(sp.y) > 16)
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
				else if (_isCanOugis1 && !_isControlled && _mainTarget->getDEF() < 5000 && !_isArmored)
				{
					if (abs(sp.x) > 48 || abs(sp.y) > 16)
					{
						if (_isCanGear00)
							useGear(GearType::Gear00);

						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					changeSide(sp);
					attack(OUGIS1);
					return;
				}
				else if (_isCanSkill3 && _mainTarget->getDEF() < 5000 && !_isArmored && !_skillChangeBuffValue)
				{
					changeSide(sp);
					attack(SKILL3);
					return;
				}
				else if (aiShouldBackOff() && !_isHealing && !_isControlled)
				{
					if (abs(sp.x) < 160)
						stepBack2();
					else
						idle();
					return;
				}
				else if (abs(sp.x) < 128)
				{
					if (abs(sp.x) > 96 || abs(sp.y) > 32)
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}
					else if ((abs(sp.x) > 32 || abs(sp.y) > 32) && !_isArmored)
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					if (_isCanSkill2 && _mainTarget->getDEF() < 5000 && !_isArmored)
					{
						changeSide(sp);
						attack(SKILL2);
					}
					else if (_isCanSkill1 && _mainTarget->getDEF() < 5000 && !_isArmored)
					{
						changeSide(sp);
						attack(SKILL1);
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
				if (_mainTarget->isFlog() && _isCanSkill1 && !_isArmored)
				{
					changeSide(sp);
					attack(SKILL1);
				}
				else if (_isCanSkill2 && _mainTarget->getDEF() < 5000 && !_isArmored && _mainTarget->isFlog() && isBaseDanger)
				{
					changeSide(sp);
					attack(SKILL2);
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

public:
	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? (_inWaterStance ? 140.0f : 120.0f) : 40.0f);
		return MIN(drawn, front ? 190.0f : 72.0f);
	}

protected:
	bool aiCanCast(int skill) override
	{
		if (_inWaterStance)
			return false;
		return Hero::aiCanCast(skill);
	}

	void changeAction() override
	{
		if (_inWaterStance)
			return;
		_inWaterStance = true;
		setTempAttackValue1(getNAttackValue());
		_waterAttack = getSpcAttackValue3() ? getSpcAttackValue3() : getNAttackValue();
		setNAttackValue(_waterAttack);

		_isOnlySkillLocked = true;

		_nAttackRangeX = 0;
		_nAttackRangeY = 48;

		_isArmored = true;

		if (skillSPC1Array)
			setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
		if (skillSPC2Array)
			setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
		if (skillSPC3Array)
			setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));

		lockAllSkillButtons();
	}

	void setActionResume() override
	{
		_isArmored = false;
		if (hasTempAttackValue1())
		{
			int gained = MAX(0, (int)getNAttackValue() - _waterAttack);
			setNAttackValue(getTempAttackValue1() + gained);
			setTempAttackValue1(0);
		}
		_isOnlySkillLocked = false;
		unlockAllSkillButtons();
		removeActiveBuff("cBuff");

		_nAttackRangeX = 0;
		_nAttackRangeY = 48;

		if (idleArray)
			setIdleAction(createAnimation(idleArray, 5, true, false));
		if (walkArray)
			setWalkAction(createAnimation(walkArray, 10, true, false));
		if (nattackArray)
			setNAttackAction(createAnimation(nattackArray, 10, false, true));

		_skillChangeBuffValue = 0;
		_inWaterStance = false;
	}

private:
	int _waterAttack = 0;
	bool _inWaterStance = false;
};
