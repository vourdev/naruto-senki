#pragma once
#include "GenericShinobi.hpp"

/**
 * Menma — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Menma/Menma.xml):
 *   Menma: skill01: aAttack reach 32 cd 9 [setMon]; skill02: aAttack reach 136 cd 15 [setMon]; skill03: cBuff reach 140 cd 23; skill04: cAttack reach 0 cd 1 [setMon]; skill05: aAttack reach 48 cd 1
 */
class Menma : public GenericShinobi
{
};
