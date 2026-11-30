#pragma once
#include "GenericShinobi.hpp"

/**
 * Boruto Uzumaki — one class for the 3-form chain (player and COM):
 *   Boruto (genin, V5 package) -> Borushiki (Karma possession) -> BorutoAdult (Jougan, final)
 * Each base/mid form ends its skill05 (ougi 2) with setTransform; forms inherit the base HP.
 *
 * AI: data-driven GenericShinobi profile of the current form's XML, with a per-form handler set
 * in setID (Hero::doAI keeps it across respawns, AGENTS.md §12 #14):
 *   - Boruto: Shadow-Clone Rasengan (Summon) and the water bullet (spBuff) from mid range;
 *   - Borushiki: close-range blitz;
 *   - BorutoAdult: throws the Rasenshuriken (Summon, Mon BorutoAdultFudonSRK) from range.
 */
class Boruto : public GenericShinobi
{
public:
	void setID(const string &name, Role role, Group group) override
	{
		GenericShinobi::setID(name, role, group);

		match_char_exp3(HeroEnum::Boruto, setAIHandler(Boruto::perform_Boruto),
						HeroEnum::Borushiki, setAIHandler(Boruto::perform_Borushiki),
						HeroEnum::BorutoAdult, setAIHandler(Boruto::perform_BorutoAdult));
	}

protected:
	float aiSupportRange() override
	{
		if (getName() == HeroEnum::BorutoAdult)
			return 260.0f;
		return GenericShinobi::aiSupportRange();
	}

	float aiMeleeRange() override
	{
		if (getName() == HeroEnum::Borushiki)
			return 80.0f;
		return GenericShinobi::aiMeleeRange();
	}

	float aiSightRange() override
	{
		if (getName() == HeroEnum::BorutoAdult)
			return 160.0f;
		return GenericShinobi::aiSightRange();
	}

	void perform_Boruto() { GenericShinobi::perform(); }
	void perform_Borushiki() { GenericShinobi::perform(); }
	void perform_BorutoAdult() { GenericShinobi::perform(); }
};
