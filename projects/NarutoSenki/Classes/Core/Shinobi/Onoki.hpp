#pragma once
#include "GenericShinobi.hpp"

/**
 * Onoki — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Onoki/Onoki.xml):
 *   Onoki: skill01: cAttack reach 32 cd 8; skill02: cAttack reach 48 cd 10; skill03: aAttack reach 0 cd 20; skill04: aAttack reach 64 cd 1; skill05: aAttack reach 96 cd 1 [setMon]
 */
class Onoki : public GenericShinobi
{
};
