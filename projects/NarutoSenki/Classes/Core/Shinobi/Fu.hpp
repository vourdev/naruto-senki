#pragma once
#include "GenericShinobi.hpp"

/**
 * Fu — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Fu/Fu.xml):
 *   Fu: skill01: aAttack reach 0 cd 10 [setMon]; skill02: aAttack reach 20 cd 15; skill03: Summon reach 0 cd 20 [setBullet, setMon]; skill04: aAttack reach 0 cd 1; skill05: cAttack reach 58 cd ? [setBullet, setMon]
 */
class Fu : public GenericShinobi
{
};
