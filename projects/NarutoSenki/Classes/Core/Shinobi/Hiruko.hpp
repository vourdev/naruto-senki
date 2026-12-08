#pragma once
#include "GenericShinobi.hpp"

/**
 * Hiruko (Chimera Kekkei Genkai, Naruto Shippuden: The Will of Fire).
 *
 * Kit (Resources/Unit/Ninja/Hiruko/Hiruko.xml):
 *   skill01: Water Dragon Release + spawns HirukoShenwei (Tiger spawner firing HirukoWaterCanon)
 *   skill02: Dark Release / Hell Flame surge
 *   skill03: Chimera Absorption Stance (cBuff 17, 15 s) — upgrades SKILL1 -> skill10 (Lightning Dash)
 *            and SKILL2 -> skill11 (Storm Wave) until expired or interrupted.
 *   skill04: Storm Release Laser Circus barrage
 *   skill05: Chimera Summon Storm Ougi
 */
class Hiruko : public GenericShinobi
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
		if (_skillChangeBuffValue == 17 && (type == SKILL1 || type == SKILL2))
		{
			const bool isS1 = (type == SKILL1);
			auto *frames = isS1 ? skillSPC1Array : skillSPC2Array;
			const auto &atkType = isS1 ? _spcAttackType1 : _spcAttackType2;
			if (frames && !atkType.empty())
			{
				if (_state != State::IDLE && _state != State::WALK)
					return;
				if (isPlayer() && !getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
					return;
				const int spcVal = isS1 ? getSpcAttackValue1() : getSpcAttackValue2();
				_attackValue = spcVal ? spcVal : (isS1 ? getSAttackValue1() : getSAttackValue2());
				_attackType = atkType;
				_attackRangeX = isS1 ? _spcAttackRangeX1 : _spcAttackRangeX2;
				_attackRangeY = isS1 ? _spcAttackRangeY1 : _spcAttackRangeY2;
				sAttack(type);
				return;
			}
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue != 17)
			return;
		if (skillSPC1Array)
			setSkill1Action(createAnimation(skillSPC1Array, 10, false, true));
		if (skillSPC2Array)
			setSkill2Action(createAnimation(skillSPC2Array, 10, false, true));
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

	float getAttackReach(bool front) override
	{
		const float drawn = getDrawnAttackReach(front);
		if (_state == State::NATTACK)
			return MIN(drawn, front ? 76.0f : 32.0f);
		return MIN(drawn, front ? 190.0f : 72.0f);
	}

protected:
	bool aiEngageHero() override
	{
		if (aiOpenStance(3, 240.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}

private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		setSkill1Action(createAnimation(skill1Array, 10, false, true));
		setSkill2Action(createAnimation(skill2Array, 10, false, true));
	}
};
