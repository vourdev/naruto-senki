#pragma once
#include "GenericShinobi.hpp"

/**
 * Sakon&Ukon — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Sakon&Ukon/Sakon&Ukon.xml):
 *   Sakon&Ukon: skill01: cAttack reach 0 cd 10 [setMon]; skill02: Summon reach 48 cd 15 [setMon]; skill03: aAttack reach 24 cd 25 [setMon]; skill04: aAttack reach 30 cd 1 [setMon]; skill05: cAttack reach 70 cd 1 [setMon]
 */
class SakonUkon : public GenericShinobi
{

protected:
	/** Keep the brother summon up before closing in. */
	bool aiEngageHero() override
	{
		if (aiCastIfReady(2, "summon", 240.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}
};
