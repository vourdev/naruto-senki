#pragma once
#include "GenericShinobi.hpp"

/**
 * Menma — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Menma/Menma.xml):
 *   Menma: skill01: cAttack reach 0 cd 10; skill02: cAttack reach 0 cd 15 [setMon]; skill03: aAttack reach 0 cd 25 [setMon]; skill04: aAttack reach 0 cd 1 [setMon]; skill05: cAttack reach 0 cd 1
 */
class Menma : public GenericShinobi
{
};
