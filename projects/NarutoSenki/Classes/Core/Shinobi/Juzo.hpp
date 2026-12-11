#pragma once
#include "GenericShinobi.hpp"

/**
 * Juzo Biwa (枇杷十蔵): Former Seven Ninja Swordsmen of the Mist and Itachi's first Akatsuki partner.
 * Wields Kubikiribōchō (Decapitating Carving Knife) and Suiton (Water Style).
 * - Skill01: Suiton Mizu Bunshin (Water Clone)
 * - Skill02: Suiton Suiryūdan no Jutsu (Water Dragon Bullet)
 * - Skill03: Kubikiribōchō Heavy Cleave
 * - Skill04: Kirigakure no Jutsu (Hidden Mist assassination strikes)
 * - Skill05 (Awakening, cBuff 18): Enters Berserk Stance with Kubikiribōchō multi-slashes:
 *   - Idle -> skill09 (skillSPC4Array)
 *   - Walk -> skill11 (skillSPC2Array, shadow walk)
 *   - nAttack -> skill12 (skillSPC3Array, high speed combo)
 */
class Juzo : public GenericShinobi
{
	bool _isAwakened = false;

	void attack(ABType type) override
	{
		if (type == NAttack && _isAwakened && !_spcAttackType3.empty())
		{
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
		if (_skillChangeBuffValue == 18)
		{
			_isAwakened = true;
			if (skillSPC4Array)
				setIdleAction(createAnimation(skillSPC4Array, 5, true, false));
			if (skillSPC2Array)
				setWalkAction(createAnimation(skillSPC2Array, 10, true, false));
			if (skillSPC3Array)
				setNAttackAction(createAnimation(skillSPC3Array, 10, false, true));

			setWalkSpeed(160);
			_originSpeed = 160;

			setTempAttackValue1(getNAttackValue());
			setNAttackValue(getSpcAttackValue3());

			_nAttackRangeX = 80;
			_nAttackRangeY = 48;

			_defense += 3000;
			_isArmored = true;
			lockOugisButtons();
		}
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
	/** Berserk stance (ougi 2) before the melee trade. */
	bool aiEngageHero() override
	{
		if (aiOpenStance(5, 220.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}
private:
	void restoreBaseActions()
	{
		if (_isAwakened)
		{
			_isAwakened = false;
			setWalkSpeed(224);
			_originSpeed = 224;
			if (hasTempAttackValue1())
			{
				setNAttackValue(getTempAttackValue1());
				setTempAttackValue1(0);
			}
			_nAttackRangeX = 10;
			_nAttackRangeY = 38;
			resetDefenseValue(3000);
			_isArmored = false;
			unlockOugisButtons();
		}
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
