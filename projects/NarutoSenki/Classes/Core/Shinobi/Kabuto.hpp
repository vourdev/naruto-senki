#pragma once
#include "GenericShinobi.hpp"

/**
 * Kabuto — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Kabuto/Kabuto.xml):
 *   Kabuto: skill01: stBuff reach 12.5 cd 10 [setBuff]; skill02: cAttack reach 43 cd 15; skill03: cAttack reach 107 cd 25; skill04: cBuff reach 28.5 cd 1; skill05: aAttack reach 49.5 cd 1
 */
class Kabuto : public GenericShinobi
{
};
