#pragma once
#include "GenericShinobi.hpp"

/**
 * Cee — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Cee/Cee.xml):
 *   Cee: skill01: aAttack reach 32 cd 10; skill02: aAttack reach 32 cd 15; skill03: aAttack reach 32 cd 25; skill04: cAttack reach 32 cd 1; skill05: aAttack reach 36 cd 1
 */
class Cee : public GenericShinobi
{
};
