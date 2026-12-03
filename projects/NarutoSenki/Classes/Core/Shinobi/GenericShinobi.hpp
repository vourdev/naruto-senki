#pragma once
#include "Hero.hpp"

// Shared, data-driven AI base for characters ported from other projects.
//
// Every such character has its OWN class (Classes/Core/Shinobi/<Name>.hpp) deriving from this one,
// so it can be found when debugging and can override any hook below. Player and COM use the same
// class: the player drives attack() from the HUD, the COM runs perform() (Hero::doAI).
//
// The AI profile is read from the unit's current XML data (attackType / attackRangeX of skill01-05,
// loaded by Hero::setID), so a transformed form automatically plays with its own kit:
//   - "...Buff" skills (cBuff, spBuff, hBuff, ...) and "Summon" skills are cast when an enemy hero
//     comes within aiSupportRange(), before closing in;
//   - skills whose reach (attackRangeX) is >= kRangedReach are cast from that distance;
//   - everything else is used in melee, ougi 2 > ougi 1 > skill3 > skill2 > skill1 > normal attack.
// It only relies on the 13 standard actions and does not override changeAction(), so it is safe
// for unit XMLs without skillSPC* actions.
class GenericShinobi : public Hero
{
protected:
	static constexpr int kRangedReach = 150;

	void perform() override
	{
		_mainTarget = nullptr;
		findHeroHalf();

		tryUseGear6();
		tryBuyGear(GearType::Gear06, GearType::Gear01, GearType::Gear02);

		if (needBackToTowerToRestoreHP() ||
			needBackToDefendTower() ||
			retreatIfAloneUnderEnemyTower())
			return;

		if (_mainTarget && _mainTarget->isNotFlog() && !shouldAvoidEnemyTower(_mainTarget) && aiEngageHero())
			return;

		aiFarmLane();
	}

	// ---- hooks (override per character when the kit needs it) ----

	/** Range in which buffs / summons are worth casting. */
	virtual float aiSupportRange() { return 220.0f; }
	/** Melee distance the hero walks to before using melee skills. */
	virtual float aiMeleeRange() { return 96.0f; }
	/** Distance at which the hero starts engaging an enemy hero. */
	virtual float aiSightRange() { return 128.0f; }

	/** Skill type helpers built on the XML data of the current form. */
	const string &aiSkillType(int skill) const
	{
		switch (skill)
		{
		case 1: return _sAttackType1;
		case 2: return _sAttackType2;
		case 3: return _sAttackType3;
		case 4: return _sAttackType4;
		default: return _sAttackType5;
		}
	}
	int aiSkillReach(int skill) const
	{
		switch (skill)
		{
		case 1: return _sAttackRangeX1;
		case 2: return _sAttackRangeX2;
		case 3: return _sAttackRangeX3;
		case 4: return _sAttackRangeX4;
		default: return _sAttackRangeX5;
		}
	}
	bool aiIsSupportSkill(int skill) const
	{
		const string &t = aiSkillType(skill);
		return t == "Summon" || (t.size() >= 4 && t.compare(t.size() - 4, 4, "Buff") == 0);
	}
	bool aiIsRangedSkill(int skill) const { return !aiIsSupportSkill(skill) && aiSkillReach(skill) >= kRangedReach; }

	/** Whether skill N (1-5) can be cast right now (cooldown/chakra flags, ougi rules). */
	virtual bool aiCanCast(int skill)
	{
		switch (skill)
		{
		case 1: return _isCanSkill1;
		case 2: return _isCanSkill2;
		case 3: return _isCanSkill3;
		case 4: return _isCanOugis1 && !_isControlled;
		default: return _isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game;
		}
	}
	static ABType aiButton(int skill)
	{
		switch (skill)
		{
		case 1: return SKILL1;
		case 2: return SKILL2;
		case 3: return SKILL3;
		case 4: return OUGIS1;
		default: return OUGIS2;
		}
	}

	/** Engage the enemy hero in _mainTarget. Return true when an action was taken. */
	virtual bool aiEngageHero()
	{
		Vec2 sp = getDistanceToTarget();
		if (!isFreeState())
			return false;

		if (enemyCombatPoint > friendCombatPoint && abs(enemyCombatPoint - friendCombatPoint) > 3000 && !_isHealing && !_isControlled)
		{
			if (abs(sp.x) < 160)
				stepBack2();
			else
				idle();
			return true;
		}

		if (tryFollowUpTarget(_mainTarget))
			return true;

		bool targetOpen = _mainTarget->getDEF() < 5000 && !_skillChangeBuffValue;

		// buffs / summons first, from mid range (skip while a stance buff is already running)
		if (abs(sp.x) < aiSupportRange() && abs(sp.y) < 64 && !_skillChangeBuffValue)
		{
			for (int s = 5; s >= 1; --s)
			{
				if (aiIsSupportSkill(s) && aiCanCast(s))
				{
					changeSide(sp);
					attack(aiButton(s));
					return true;
				}
			}
		}

		// ranged skills from their own reach
		if (targetOpen)
		{
			for (int s = 5; s >= 1; --s)
			{
				int reach = aiSkillReach(s);
				if (aiIsRangedSkill(s) && aiCanCast(s) && abs(sp.x) <= reach && abs(sp.y) < 48)
				{
					changeSide(sp);
					attack(aiButton(s));
					return true;
				}
			}
		}

		if (abs(sp.x) >= aiSightRange())
			return false;

		if (abs(sp.x) > aiMeleeRange() || abs(sp.y) > 32)
		{
			walk(sp.getNormalized());
			return true;
		}

		if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game && targetOpen &&
			!_mainTarget->_isArmored && _mainTarget->getState() != State::KNOCKDOWN && !_mainTarget->_isSticking)
		{
			if (checkMove(32, 32))
				return true;
			changeSide(sp);
			attack(OUGIS2);
		}
		else if (_isCanOugis1 && !_isControlled && targetOpen && isTargetSafeForOugi(_mainTarget))
		{
			if (checkMove(32, 32))
				return true;
			changeSide(sp);
			attack(OUGIS1);
		}
		else if (_isCanSkill3 && targetOpen && !aiIsSupportSkill(3))
		{
			changeSide(sp);
			attack(SKILL3);
		}
		else if (_isCanSkill2 && targetOpen && !aiIsSupportSkill(2))
		{
			changeSide(sp);
			attack(SKILL2);
		}
		else if (_isCanSkill1 && targetOpen && !aiIsSupportSkill(1))
		{
			changeSide(sp);
			attack(SKILL1);
		}
		else
		{
			if (checkMove(48, 32))
				return true;
			changeSide(sp);
			attack(NAttack);
		}
		return true;
	}

	/** Push the lane: minions, then towers; otherwise follow the healing/step-on routine. */
	virtual void aiFarmLane()
	{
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
				if (_mainTarget->isFlog() && _isCanSkill1 && !_skillChangeBuffValue && !aiIsSupportSkill(1))
					attack(SKILL1);
				else
					attack(NAttack);
			}
			return;
		}

		checkHealingState();
	}
};
