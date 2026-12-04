#pragma once
#include "GenericShinobi.hpp"

/**
 * Nagato Kid — Amegakure Rinnegan orphan training under Jiraiya (replaces PainRoninSamurai).
 * - Skill01: Futon Wind Push + Tornado (NagatoKidShenwei); empowered in cBuff 20 -> skill10 (Doton/Raiton Repuso)
 * - Skill02: Suiton Water Vortex (NagatoKidC3); empowered in cBuff 20 -> skill11 (Katon + NagatoKidSuiRyuDan)
 * - Skill03: Rinnegan Chakra Pulse (AoE violet burst + knockback)
 * - Skill04 (Ougi 1, cBuff 20, cd 1): Elemental Awakening — swaps Skill 1 & Skill 2 + HUD icons for 15s
 * - Skill05 (Ougi 2, cd 1): Rinnegan Domain (setOugis 10 + NagatoKidHasan)
 */
class NagatoKid : public GenericShinobi
{
	bool _isElementMode = false;
	uint32_t _origSAttackValue1 = 0;
	string _origSAttackType1;
	int _origSAttackRangeX1 = 0;
	int _origSAttackRangeY1 = 0;
	uint32_t _origSAttackValue2 = 0;
	string _origSAttackType2;
	int _origSAttackRangeX2 = 0;
	int _origSAttackRangeY2 = 0;

public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		_isElementMode = false;
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		restoreBaseActions();
		GenericShinobi::dead();
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue != 20 || _isElementMode)
			return;
		_isElementMode = true;

		if (skillSPC3Array)
			setIdleAction(createAnimation(skillSPC3Array, 5, true, false));

		if (skillSPC1Array)
		{
			_origSAttackValue1 = getSAttackValue1();
			_origSAttackType1 = _sAttackType1;
			_origSAttackRangeX1 = _sAttackRangeX1;
			_origSAttackRangeY1 = _sAttackRangeY1;
			setSkill1Action(createAnimation(skillSPC1Array, 10, false, true));
			if (getSpcAttackValue1() > 0)
				setSAttackValue1(getSpcAttackValue1());
			if (!_spcAttackType1.empty())
				_sAttackType1 = _spcAttackType1;
			if (_spcAttackRangeX1 > 0 || _spcAttackRangeY1 > 0)
			{
				_sAttackRangeX1 = _spcAttackRangeX1;
				_sAttackRangeY1 = _spcAttackRangeY1;
			}
		}

		if (skillSPC2Array)
		{
			_origSAttackValue2 = getSAttackValue2();
			_origSAttackType2 = _sAttackType2;
			_origSAttackRangeX2 = _sAttackRangeX2;
			_origSAttackRangeY2 = _sAttackRangeY2;
			setSkill2Action(createAnimation(skillSPC2Array, 10, false, true));
			setSAttackValue2(getSpcAttackValue2());
			if (!_spcAttackType2.empty())
				_sAttackType2 = _spcAttackType2;
			if (_spcAttackRangeX2 > 0 || _spcAttackRangeY2 > 0)
			{
				_sAttackRangeX2 = _spcAttackRangeX2;
				_sAttackRangeY2 = _spcAttackRangeY2;
			}
		}

		updateSkillButtonIcons(true);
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

		bool targetOpen = _mainTarget->getDEF() < 5000;

		if (abs(sp.x) < aiSupportRange() && abs(sp.y) < 64)
		{
			for (int s = 5; s >= 1; --s)
			{
				if (s == 4 && _skillChangeBuffValue)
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
				if (s == 4 && _skillChangeBuffValue)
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

		if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game && targetOpen &&
			!_mainTarget->_isArmored && _mainTarget->getState() != State::KNOCKDOWN && !_mainTarget->_isSticking)
		{
			if (checkMove(32, 32))
				return true;
			changeSide(sp);
			attack(OUGIS2);
		}
		else if (_isCanOugis1 && !_isControlled && !_skillChangeBuffValue && targetOpen && isTargetSafeForOugi(_mainTarget))
		{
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
	void updateSkillButtonIcons(bool empowered)
	{
		if (!isPlayer() || !getGameLayer() || !getGameLayer()->getHudLayer())
			return;
		auto *hud = getGameLayer()->getHudLayer();
		hud->setSkillIcon(1, empowered ? "NagatoKid_skill1_1.png" : "NagatoKid_skill1.png");
		hud->setSkillIcon(2, empowered ? "NagatoKid_skill2_1.png" : "NagatoKid_skill2.png");
	}

	void restoreBaseActions()
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setSkill1Action(createAnimation(skill1Array, 10, false, true));
		setSkill2Action(createAnimation(skill2Array, 10, false, true));

		if (_isElementMode)
		{
			_isElementMode = false;
			if (_origSAttackValue1 > 0)
			{
				setSAttackValue1(_origSAttackValue1);
				_origSAttackValue1 = 0;
			}
			if (!_origSAttackType1.empty())
			{
				_sAttackType1 = _origSAttackType1;
				_sAttackRangeX1 = _origSAttackRangeX1;
				_sAttackRangeY1 = _origSAttackRangeY1;
			}
			if (_origSAttackValue2 > 0)
			{
				setSAttackValue2(_origSAttackValue2);
				_origSAttackValue2 = 0;
			}
			if (!_origSAttackType2.empty())
			{
				_sAttackType2 = _origSAttackType2;
				_sAttackRangeX2 = _origSAttackRangeX2;
				_sAttackRangeY2 = _origSAttackRangeY2;
			}
			updateSkillButtonIcons(false);
		}
	}
};
