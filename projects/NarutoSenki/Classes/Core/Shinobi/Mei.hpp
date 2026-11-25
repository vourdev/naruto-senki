#pragma once
#include "GenericShinobi.hpp"

/**
 * Mei — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Mei/Mei.xml):
 *   Mei: skill01: cAttack reach 32 cd 10; skill02: cAttack reach 60 cd 15; skill03: cAttack reach 100 cd 25; skill04: aAttack reach 64 cd 1; skill05: cAttack reach 48 cd 1 [setMon]
 */
class Mei : public GenericShinobi
{
};
