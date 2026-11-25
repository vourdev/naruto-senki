#pragma once
#include "GenericShinobi.hpp"

/**
 * Shisui — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Shisui/Shisui.xml):
 *   Shisui: skill01: aAttack reach 32 cd 10; skill02: cAttack reach 48 cd 15; skill03: aAttack reach 32 cd 25; skill04: aAttack reach 64 cd 1 [setBullet, setMon]; skill05: aAttack reach 48 cd 1
 */
class Shisui : public GenericShinobi
{
};
