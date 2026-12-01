#pragma once
#include "GenericShinobi.hpp"

/**
 * Shisui — V5 kit (package "Shisui", shipped in the Shikamaru slot; imported 2026-11-30 with
 * ./narsen import --replace). Own class (player and COM); AI is the data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Shisui/Shisui.xml):
 *   skill01 Body Flicker dash strike; skill02 Katon fireball dropped from the air; skill03 flaming
 *   tanto slashes; skill04 ougi 1 Mangekyo eye flash (Mon ShisuiKageBom) then a Katon fire stream;
 *   skill05 ougi 2 = 12 s green Susanoo mode (cBuff 18): hand seals, the shared green Susanoo
 *   transform (raw_assets/branding/susanoo/green, frames ShisuiSusanoo_*), then idle/walk/nAttack
 *   swap to the Susanoo (skill09 idle / skill12 walk / skill11 drill slash) with +5000 DEF and
 *   ougi buttons locked, like ShindenSasuke's Susanoo.
 */
class Shisui : public GenericShinobi
{
	void changeAction() override
	{
		// re-casting while already in Susanoo only refreshes the duration (setBuff reschedules)
		if (_skillChangeBuffValue == 18 && !_inSusanoo)
		{
			_inSusanoo = true;
			setIdleAction(createAnimation(skillSPC4Array, 5, true, false));
			setWalkAction(createAnimation(skillSPC3Array, 10, true, false));
			setNAttackAction(createAnimation(skillSPC2Array, 10, false, true));
			setWalkSpeed(128);
			_originSpeed = 128;

			setTempAttackValue1(getNAttackValue());
			_susanooAttack = getSpcAttackValue2() ? getSpcAttackValue2() : 880;
			setNAttackValue(_susanooAttack);
			_nAttackRangeX = 180;
			_nAttackRangeY = 64;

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
			// keep level-up bonuses gained while in Susanoo
			int gained = MAX(0, (int)getNAttackValue() - _susanooAttack);
			setNAttackValue(getTempAttackValue1() + gained);
			setTempAttackValue1(0);
		}
		resetDefenseValue(5000);
		_isArmored = false;
		_nAttackRangeX = 10;
		_nAttackRangeY = 16;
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
