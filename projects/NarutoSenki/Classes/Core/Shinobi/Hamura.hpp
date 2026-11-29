#pragma once
#include "GenericShinobi.hpp"

/**
 * Hamura Otsutsuki — Lunar Otsutsuki sage with Truth-Seeking Orbs & Vacuum Blades.
 * Skill05 (cBuff 20, 15s) enters Tenseigan Chakra Mode replacing:
 *   Idle -> skill10 (skillSPC1Array)
 *   Walk -> skill11 (skillSPC2Array)
 *   nAttack -> skill12 (skillSPC3Array)
 */
class Hamura : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		GenericShinobi::dead();
	}

	void attack(ABType type) override
	{
		if (type == NAttack && _skillChangeBuffValue == 20 && !_spcAttackType3.empty())
		{
			if (_state != State::IDLE && _state != State::WALK)
				return;
			if (isPlayer() && !getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
				return;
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
		if (_skillChangeBuffValue == 20)
		{
			if (skillSPC1Array)
				setIdleAction(createAnimation(skillSPC1Array, 5, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));
		}
	}

	void setActionResume() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		restoreBaseActions();
	}

	void resumeAction(float dt) override
	{
		restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}

protected:
	bool aiEngageHero() override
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

		// Keep Skill1-3 and Ougi1 active during Tenseigan Mode (cBuff 20)
		bool targetOpen = _mainTarget->getDEF() < 5000;
		bool tenseiganActive = (_skillChangeBuffValue == 20);

		if (abs(sp.x) < aiSupportRange() && abs(sp.y) < 64)
		{
			for (int s = 5; s >= 1; --s)
			{
				if (s == 5 && tenseiganActive)
					continue;
				if (aiIsSupportSkill(s) && aiCanCast(s))
				{
					changeSide(sp);
					attack(aiButton(s));
					return true;
				}
			}
		}

		if (targetOpen)
		{
			for (int s = 5; s >= 1; --s)
			{
				if (s == 5 && tenseiganActive)
					continue;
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

		if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game && !tenseiganActive && targetOpen &&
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

private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
