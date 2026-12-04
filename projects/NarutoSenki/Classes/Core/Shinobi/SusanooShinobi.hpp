#pragma once
#include "GenericShinobi.hpp"

/**
 * Shared Susanoo ougi 2 transform mode (cBuff 18) for GenericShinobi characters
 * (Kakashi). Swaps Idle / Walk / nAttack to skill09 / skill12 / skill11
 * with +5000 DEF, super-armor, giant movement speed, and locked ougi buttons.
 */
class SusanooShinobi : public GenericShinobi
{
protected:
	virtual int baseNAttackRangeX() const { return 10; }
	virtual int baseNAttackRangeY() const { return 16; }
	virtual int defaultSusanooAttack() const { return 880; }

	void changeAction() override
	{
		// Re-casting while already in Susanoo only refreshes the duration (setBuff reschedules).
		if (_skillChangeBuffValue == 18 && !_inSusanoo)
		{
			_inSusanoo = true;
			setIdleAction(createAnimation(skillSPC4Array, 5, true, false));
			setWalkAction(createAnimation(skillSPC3Array, 10, true, false));
			setNAttackAction(createAnimation(skillSPC2Array, 10, false, true));
			setWalkSpeed(128);
			_originSpeed = 128;

			setTempAttackValue1(getNAttackValue());
			_susanooAttack = getSpcAttackValue2() ? getSpcAttackValue2() : defaultSusanooAttack();
			setNAttackValue(_susanooAttack);
			_nAttackRangeX = _spcAttackRangeX2 ? _spcAttackRangeX2 : 220;
			_nAttackRangeY = _spcAttackRangeY2 ? _spcAttackRangeY2 : 84;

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
			// Keep level-up bonuses gained while in Susanoo.
			int gained = MAX(0, (int)getNAttackValue() - _susanooAttack);
			setNAttackValue(getTempAttackValue1() + gained);
			setTempAttackValue1(0);
		}
		resetDefenseValue(5000);
		_isArmored = false;
		_nAttackRangeX = baseNAttackRangeX();
		_nAttackRangeY = baseNAttackRangeY();
		removeBuffEffect("sBuff");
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
	bool _inSusanoo = false;
};
