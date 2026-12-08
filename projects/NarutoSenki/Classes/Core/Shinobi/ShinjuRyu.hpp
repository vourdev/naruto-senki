#pragma once
#include "GenericShinobi.hpp"

/**
 * Shinju Ryu — sprite-pack hero ("Shinju Ryu" art set, replace Shino, author Vaydra),
 * imported through `narsen import` as ShinjuRyu.
 *
 * Kit (Resources/Unit/Ninja/ShinjuRyu/ShinjuRyu.xml):
 *   skill01: stance buff (cBuff 17, 6s) — empowers nAttack to skill10 (fires ShinjuRyuPakuBesi)
 *   skill02: ranged oAttack
 *   skill03: cAttack + spawns Mon ShinjuRyuBebegig
 *   skill04: cAttack
 *   skill05: ougi (aAttack)
 *   skill10: Summon — fires Projectile ShinjuRyuPakuBesi (active during cBuff 17)
 * AI follows the data-driven GenericShinobi profile.
 */
class ShinjuRyu : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		if (_skillChangeBuffValue == 17)
			_skillChangeBuffValue = 0;
		GenericShinobi::setID(name, role, group);
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		restoreBaseActions();
		GenericShinobi::dead();
	}

	void attack(ABType type) override
	{
		if (type == NAttack && _skillChangeBuffValue == 17 && !_spcAttackType1.empty())
		{
			if (_state != State::IDLE && _state != State::WALK)
				return;
			if (isPlayer() && !getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
				return;
			_attackValue = getSpcAttackValue1() ? getSpcAttackValue1() : getNAttackValue();
			_attackType = _spcAttackType1;
			_attackRangeX = _spcAttackRangeX1;
			_attackRangeY = _spcAttackRangeY1;
			nAttack();
			return;
		}
		GenericShinobi::attack(type);
	}

	void changeAction() override
	{
		if (_skillChangeBuffValue == 17 && skillSPC1Array)
			setNAttackAction(createAnimation(skillSPC1Array, 10, false, true));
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
			return MIN(drawn, front ? 90.0f : 40.0f);
		return MIN(drawn, front ? 200.0f : 80.0f);
	}

private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		if (nattackArray)
			setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
