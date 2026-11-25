#pragma once
#include "GenericShinobi.hpp"

/**
 * Jirobo — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Jirobo/Jirobo.xml):
 *   Jirobo: skill01: aAttack reach 32 cd 10 [setMon]; skill02: aAttack reach 16 cd 20 [setMon]; skill03: aAttack reach 0 cd 25 [setMon]; skill04: cAttack reach 100 cd 1 [setMon]; skill05: aAttack reach 120 cd 1 [setMon]
 */
class Jirobo : public GenericShinobi
{
};
