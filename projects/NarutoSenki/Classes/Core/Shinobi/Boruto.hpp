#pragma once
#include "GenericShinobi.hpp"

/**
 * Boruto Uzumaki — one class for the 3-form chain (player and COM):
 *   Boruto (genin, V5) -> Borushiki (Karma possession) -> BorutoTBV (Two Blue Vortex, final)
 * Each base/mid form ends its skill05 (ougi 2) with setTransform; forms inherit the base HP.
 *
 * AI: data-driven GenericShinobi profile of the current form's XML, with a per-form handler set
 * in setID (Hero::doAI keeps it across respawns, AGENTS.md §12 #14).
 * BorutoTBV skill03 (cBuff 17, 10s) enters Flying Raijin blitz stance:
 *   Walk -> skill11 (skillSPC2Array), nAttack -> skill12 (skillSPC3Array).
 */
class Boruto : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		GenericShinobi::setID(name, role, group);

		match_char_exp3(HeroEnum::Boruto, setAIHandler(Boruto::perform_Boruto),
						HeroEnum::Borushiki, setAIHandler(Boruto::perform_Borushiki),
						HeroEnum::BorutoTBV, setAIHandler(Boruto::perform_BorutoTBV));
	}

	void dead() override
	{
		unschedule(schedule_selector(CharacterBase::resumeAction));
		GenericShinobi::dead();
	}

	void attack(ABType type) override
	{
		if (type == NAttack && getName() == HeroEnum::BorutoTBV &&
			_skillChangeBuffValue == 17 && !_spcAttackType3.empty())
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
		if (getName() == HeroEnum::BorutoTBV && _skillChangeBuffValue == 17)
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
		if (getName() == HeroEnum::BorutoTBV)
		{
			unschedule(schedule_selector(CharacterBase::resumeAction));
			restoreBaseActions();
		}
	}

	void resumeAction(float dt) override
	{
		if (getName() == HeroEnum::BorutoTBV)
			restoreBaseActions();
		CharacterBase::resumeAction(dt);
	}

protected:
	float aiMeleeRange() override
	{
		if (getName() == HeroEnum::Borushiki)
			return 80.0f;
		return GenericShinobi::aiMeleeRange();
	}

	void perform_Boruto() { GenericShinobi::perform(); }
	void perform_Borushiki() { GenericShinobi::perform(); }
	void perform_BorutoTBV() { GenericShinobi::perform(); }

private:
	void restoreBaseActions()
	{
		_skillChangeBuffValue = 0;
		setIdleAction(createAnimation(idleArray, 5, true, false));
		setWalkAction(createAnimation(walkArray, 10, true, false));
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
	}
};
