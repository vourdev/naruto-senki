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
 *   skill01 setClone 1 = Banteng (closes on timer)
 *   skill02 setClone 2 = Badak   (closes on timer)
 *   skill04 setClone 4 = Kadal   (closes when killed)
 *   skill05 setClone 5 = Kepiting(closes when killed)
 * This engine's setClone() takes the lifetime in seconds and asks createClone() for the unit, so
 * the XML values were changed to 8/10/0/0 and the species is selected from the active skill slot
 * (_currentActionSlot 1..5). The pack's `setSpawn` events are handled by CharacterBase::setSpawnHero.
 */
class PainChikusudo : public GenericShinobi
{
	Hero *createClone(int cloneTime) override
	{
		const int slot = _currentActionSlot > 0 ? _currentActionSlot : _masterSkillSlot;
		Hero *clone = nullptr;

		if (slot == 1)
			clone = createCloneHero<PainBanteng>(SummonEnum::PainBanteng);
		else if (slot == 2)
			clone = createCloneHero<PainBadak>(SummonEnum::PainBadak);
		else if (slot == 4)
			clone = createCloneHero<PainKadal>(SummonEnum::PainKadal);
		else if (slot == 5)
			clone = createCloneHero<PainKepiting>(SummonEnum::PainKepiting);

		if (clone)
			_monsterArray.push_back(clone);

		return clone;
	}
};
