#pragma once
#include "GenericShinobi.hpp"

/**
 * Kidomaru — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Kidomaru/Kidomaru.xml):
 *   Kidomaru: skill01: Summon reach 16 cd 10 [setMon]; skill02: Summon reach 0 cd 15 [setMon]; skill03: aAttack reach 0 cd 25 [setMon]; skill04: aAttack reach 0 cd 1 [setMon]; skill05: cAttack reach 0 cd 1 [setMon]
 */
class Kidomaru : public GenericShinobi
{

protected:
	/** Summon the spiders first, then fight from behind them. */
	bool aiEngageHero() override
	{
		Vec2 sp = getDistanceToTarget();
		if (abs(sp.x) >= 120.0f && aiCastIfReady(1, "summon", 320.0f))
			return true;
		if (abs(sp.x) >= 120.0f && aiCastIfReady(2, "summon", 320.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}
};
