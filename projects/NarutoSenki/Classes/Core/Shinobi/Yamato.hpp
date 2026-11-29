#pragma once
#include "GenericShinobi.hpp"
#include "Core/Mon/MokutonPrison.hpp"

/**
 * Yamato (Tenzo) — Wood Style Specialist.
 * - Skill01: Wood Hammer Strike (empowered in cBuff 17 -> skill10 Wood Dragon spikes)
 * - Skill02: Wood Clone Blitz (FakeYamato1, empowered in cBuff 17 -> skill11 MokutonShu barrier)
 * - Skill03 (cBuff 17): Tenth Edict on Enlightenment (15s empowered Idle/Skill1/Skill2 + HUD swap)
 * - Skill04 (Ougi 1): Mokuton Pillar Smash (MokutonPillar -> MokutonPillar2)
 * - Skill05 (Ougi 2): Mokuton Prison + Wood Dome Slam (MokutonPrison trap + YamatoBom)
 */
class Yamato : public GenericShinobi
{
	bool _isEnlightened = false;
	string _origSAttackType1;
	int _origSAttackRangeX1 = 0;
	int _origSAttackRangeY1 = 0;
	string _origSAttackType2;
	uint32_t _origSAttackValue2 = 0;
	int _origSAttackRangeX2 = 0;
	int _origSAttackRangeY2 = 0;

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

		// Keep Skill1/Skill2/Ougis available while Tenth Edict (cBuff 17) is active
		bool targetOpen = _mainTarget->getDEF() < 5000;

		if (abs(sp.x) < aiSupportRange() && abs(sp.y) < 64)
		{
			for (int s = 5; s >= 1; --s)
			{
				if (s == 3 && _skillChangeBuffValue)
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
				if (s == 3 && _skillChangeBuffValue)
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
		else if (_isCanOugis1 && !_isControlled && targetOpen && isTargetSafeForOugi(_mainTarget))
		{
			if (checkMove(32, 32))
				return true;
			changeSide(sp);
			attack(OUGIS1);
		}
		else if (_isCanSkill3 && targetOpen && !aiIsSupportSkill(3) && !_skillChangeBuffValue)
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

	void changeAction() override
	{
		if (_skillChangeBuffValue != 17 || _isEnlightened)
			return;
		_isEnlightened = true;

		if (skillSPC3Array)
			setIdleAction(createAnimation(skillSPC3Array, 5, true, false));

		if (skillSPC1Array)
		{
			setTempAttackValue1(getSAttackValue1());
			_origSAttackType1 = _sAttackType1;
			_origSAttackRangeX1 = _sAttackRangeX1;
			_origSAttackRangeY1 = _sAttackRangeY1;
			setSkill1Action(createAnimation(skillSPC1Array, 10, false, true));
			setSAttackValue1(getSpcAttackValue1());
			_sAttackType1 = _spcAttackType1;
			_sAttackRangeX1 = _spcAttackRangeX1;
			_sAttackRangeY1 = _spcAttackRangeY1;
		}

		if (skillSPC2Array)
		{
			_origSAttackValue2 = getSAttackValue2();
			_origSAttackType2 = _sAttackType2;
			_origSAttackRangeX2 = _sAttackRangeX2;
			_origSAttackRangeY2 = _sAttackRangeY2;
			setSkill2Action(createAnimation(skillSPC2Array, 10, false, true));
			setSAttackValue2(getSpcAttackValue2());
			_sAttackType2 = _spcAttackType2;
			_sAttackRangeX2 = _spcAttackRangeX2;
			_sAttackRangeY2 = _spcAttackRangeY2;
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

	void onSetTrap(const string &trapType) override
	{
		if (trapType != "MokutonPrison")
			return;

		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() != hero->getGroup() && hero->isPlayerOrCom() && hero->getState() != State::DEAD && hero->_isVisable && !hero->_isSticking)
			{
				float distanceX = (hero->getPosition() - getPosition()).x;
				if (abs(distanceX) <= kAttackRange)
				{
					auto trap = MokutonPrison::create();
					trap->setID(trapType, Role::Mon, getGroup());
					trap->spawnTrapOnTarget(this, hero);
				}
			}
		}
	}

private:
	void updateSkillButtonIcons(bool empowered)
	{
		if (!isPlayer() || !getGameLayer() || !getGameLayer()->getHudLayer())
			return;
		auto *hud = getGameLayer()->getHudLayer();
		if (hud->skill1Button)
		{
			if (auto *f = getSpriteFrame(empowered ? "Yamato_skill1_1.png" : "Yamato_skill1.png"))
				hud->skill1Button->setDisplayFrame(f);
		}
		if (hud->skill2Button)
		{
			if (auto *f = getSpriteFrame(empowered ? "Yamato_skill2_1.png" : "Yamato_skill2.png"))
				hud->skill2Button->setDisplayFrame(f);
		}
	}

	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setSkill1Action(createAnimation(skill1Array, 10, false, true));
		setSkill2Action(createAnimation(skill2Array, 10, false, true));

		if (_isEnlightened)
		{
			_isEnlightened = false;
			if (hasTempAttackValue1())
			{
				setSAttackValue1(getTempAttackValue1());
				setTempAttackValue1(0);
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
