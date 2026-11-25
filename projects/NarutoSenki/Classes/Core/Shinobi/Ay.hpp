#pragma once
#include "GenericShinobi.hpp"

/**
 * Ay — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Ay/Ay.xml):
 *   Ay: skill01: cAttack reach 32 cd 10; skill02: aAttack reach 48 cd 15; skill03: cAttack reach 48 cd 25; skill04: aAttack reach 32 cd 1; skill05: cAttack reach 45 cd 1
 */
class Ay : public GenericShinobi
{
};
