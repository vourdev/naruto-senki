#pragma once
#include "Kuchiyose/PainSummon.hpp"

/**
 * Sumire Kakei's Nue (skill03 setClone, timed). Imported from the "Sumire Kakei" pack, where it
 * replaced Tsunade's Slug. Chases enemies near Sumire like the Pain summons and, when its skill01
 * is ready and an enemy hero is close, spawns the small Nue Mon (SumireKakeiNueSmallSlug, max 3).
 */
class SumireKakeiNue : public PainSummon
{
	void perform() override
	{
		if (_master && _isCanSkill1 && isFreeState() && !notFindHero(kAttackRange - 32, true))
		{
			attack(SKILL1);
			scheduleOnce(schedule_selector(CharacterBase::enableSkill1), _sAttackCD1);
			return;
		}
		PainSummon::perform();
	}
};
