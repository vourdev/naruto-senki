#pragma once
#include "Sasuke.hpp"

/**
 * ShindenSasuke — standalone selectable character (Page 4 Extra).
 * Handles its own 12 s Susanoo cBuff transformation (sprite swap + defense parity)
 * and AI loop, delegating shared neutral combat to Sasuke::perform_SasukeRinnegan.
 */
class ShindenSasuke : public Sasuke
{
	void setID(const string &name, Role role, Group group) override
	{
		Hero::setID(name, role, group);
		setAIHandler(ShindenSasuke::perform);
	}

	void changeAction() override
	{
		// Re-casting ougi 2 while already in Susanoo only refreshes the duration (setBuff
		// reschedules resumeAction): applying the stats twice saved the Susanoo attack as the
		// "original" normal attack and stacked +5000 DEF for the rest of the match.
		if (_skillChangeBuffValue == 18 && !_inSusanoo)
		{
			_inSusanoo = true;
			setIdleAction(createAnimation(skillSPC4Array, 5, true, false));
			setWalkAction(createAnimation(skillSPC3Array, 10, true, false));
			setNAttackAction(createAnimation(skillSPC2Array, 10, false, true));
			setWalkSpeed(128);
			_originSpeed = 128;

			setTempAttackValue1(getNAttackValue());
			_susanooAttack = getSpcAttackValue2() ? getSpcAttackValue2() : 1540;
			setNAttackValue(_susanooAttack);

			_nAttackRangeX = _spcAttackRangeX2 ? _spcAttackRangeX2 : 220;
			_nAttackRangeY = _spcAttackRangeY2 ? _spcAttackRangeY2 : 84;

			// Keep _isVisable = true and hitbox active so incoming attacks still process damage & reduction.
			_defense += 5000;
			_isArmored = true;
			_isOnlySkillLocked = true;

			lockOugisButtons();
			setBuffEffect("tBuff");

			if (_hpBar)
				_hpBar->setVisible(false);
		}
	}

	void resumeAction(float dt) override
	{
		if (_skillChangeBuffValue == 18)
		{
			cleanupSusanooState();

			if (_state != State::DEAD)
			{
				setSkillEffect("smk2");
				setSkillEffect("pscreen");
				setSound("Audio/Effect/break_sound.ogg");

				CharacterBase::resumeAction(dt);
				if (_state != State::DEAD)
				{
					_state = State::WALK;
					idle();
				}
				return;
			}
		}
		CharacterBase::resumeAction(dt);
	}

	void setActionResume() override
	{
		if (_skillChangeBuffValue == 18)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			cleanupSusanooState();
		}
	}

	void perform() override
	{
		_mainTarget = nullptr;
		findHeroHalf();
		bool canSummon = _isCanOugis2;
		if (canSummon && !_isArmored && _mainTarget && _mainTarget->isNotFlog() && isFreeState() && !_isControlled &&
			getGameLayer()->_isOugis2Game)
		{
			Vec2 sp = getDistanceToTarget();
			if (abs(sp.x) < 300 && abs(sp.y) < 64)
			{
				changeSide(sp);
				attack(OUGIS2);
				return;
			}
		}
		_isCanOugis2 = false; // keep ougi 2 for when a hero is in reach
		perform_SasukeRinnegan();
		if (canSummon && !_isCanOugis2)
			_isCanOugis2 = true;
	}

private:
	inline void cleanupSusanooState()
	{
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));

		_isOnlySkillLocked = false;
		unlockOugisButtons();

		setWalkSpeed(224);
		_originSpeed = 224;
		if (hasTempAttackValue1())
		{
			// Keep level-up bonuses gained while in Susanoo (they were added to the Susanoo value).
			int gained = MAX(0, (int)getNAttackValue() - _susanooAttack);
			setNAttackValue(getTempAttackValue1() + gained);
			setTempAttackValue1(0);
		}
		resetDefenseValue(5000);
		_isArmored = false;

		_nAttackRangeX = 10;
		_nAttackRangeY = 16;

		// Only the Susanoo's own visuals: other buffs (heal/skill) and skill effects cast during
		// the transform keep running and end through their own logic.
		removeBuffEffect("sBuff");
		removeAllMonAndCleanup("ShindenSusano");

		if (_hpBar)
		{
			_hpBar->setVisible(true);
			updateHpBar();
			updateHpBarPosition(0);
		}

		_skillChangeBuffValue = 0;
		_inSusanoo = false;
	}

	int _susanooAttack = 0;
};
