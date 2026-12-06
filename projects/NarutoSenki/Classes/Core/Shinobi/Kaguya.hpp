#pragma once
#include "GenericShinobi.hpp"

/**
 * Kaguya — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Kaguya/Kaguya.xml):
 *   Kaguya: skill01: sAttack reach -30 cd 14 [setMon]; skill02: sAttack reach -30 cd 17.5 [setBullet]; skill03: sAttack reach 96 cd 30 [setBullet]; skill04: sAttack reach 64 cd 1 [setMon]; skill05: sAttack reach -50 cd 1
 */
class Kaguya : public GenericShinobi
{

protected:
	/** Dimensional teleport to engage from 120-260 px; otherwise the generic profile. */
	bool aiEngageHero() override
	{
		Vec2 sp = getDistanceToTarget();
		if (isFreeState() && _mainTarget && abs(sp.x) >= 120.0f && abs(sp.x) <= 260.0f &&
			aiFlag(2, AiProfiles::kGapCloser) && aiCastIfReady(2, "gap", 260.0f))
			return true;
		return GenericShinobi::aiEngageHero();
	}
};
