#pragma once
#include "Kuchiyose/PainBanteng.hpp"
#include "Kuchiyose/PainBadak.hpp"
#include "Kuchiyose/PainKadal.hpp"
#include "Kuchiyose/PainKepiting.hpp"
#include "GenericShinobi.hpp"

/**
 * Pain (Chikusudo / Animal Path) — V7 package "Chikusudo" ("Female Pain", ships in the Pain slot
 * but imported under its own name), imported 2026-12-01 into
 * Resources/Unit/Ninja/PainChikusudo + Unit/Kuchiyose/PainBanteng|PainBadak|PainKepiting|PainKadal.
 *
 * The pack drives its summons with setClone ids (Characters.lua):
 *   skill01 setClone 1 = Banteng, skill02 setClone 2 = Badak,
 *   skill04 setClone 4 = Kadal,   skill05 setClone 5 = Kepiting
 * This engine's setClone() takes the lifetime in seconds and asks createClone() for the unit, so
 * the XML carries the lifetimes and the species is selected from the active skill slot
 * (_currentActionSlot 1..5). skill05 also setSpawns PainChikusudoNaraka + PainDevaPath (2 s each,
 * CharacterBase::setSpawnHero).
 *
 * One summon per species: a recast kills the previous one first (replaceSummon). Every summon
 * (setClone and setSpawn) gets half the caster's max HP (initSummon).
 */
class PainChikusudo : public GenericShinobi
{
	Hero *createClone(int cloneTime) override
	{
		const int slot = _currentActionSlot > 0 ? _currentActionSlot : _masterSkillSlot;
		Hero *clone = nullptr;

		if (slot == 1)
		{
			replaceSummon(SummonEnum::PainBanteng);
			clone = createCloneHero<PainBanteng>(SummonEnum::PainBanteng);
		}
		else if (slot == 2)
		{
			replaceSummon(SummonEnum::PainBadak);
			clone = createCloneHero<PainBadak>(SummonEnum::PainBadak);
		}
		else if (slot == 4)
		{
			replaceSummon(SummonEnum::PainKadal);
			clone = createCloneHero<PainKadal>(SummonEnum::PainKadal);
		}
		else if (slot == 5)
		{
			replaceSummon(SummonEnum::PainKepiting);
			clone = createCloneHero<PainKepiting>(SummonEnum::PainKepiting);
		}

		if (clone)
			_monsterArray.push_back(clone);

		return clone;
	}

	void initSummon(Hero *summon) override
	{
		const uint32_t hp = getMaxHP() / 2;
		summon->setMaxHPValue(hp, false);
		summon->setHPValue(hp, false);
	}

protected:
	/** Rotate the four species summons (skill01/02/04/05) while the enemy is at mid range. */
	bool aiEngageHero() override
	{
		Vec2 sp = getDistanceToTarget();
		if (isFreeState() && _mainTarget && abs(sp.x) >= 96.0f && abs(sp.x) <= 280.0f)
		{
			for (int s = 1; s <= 5; ++s)
				if (aiFlag(s, AiProfiles::kSummon) && !aiIsStanceSkill(s) && aiCastIfReady(s, "summon", 280.0f))
					return true;
		}
		return GenericShinobi::aiEngageHero();
	}
};
