#pragma once
#include "GenericShinobi.hpp"

/**
 * Ao — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Ao/Ao.xml):
 *   Ao: skill01: hsBuff reach 32 cd 25 [setBuff]; skill02: cAttack reach 48 cd 15; skill03: aAttack reach 0 cd 25; skill04: bAttack reach 64 cd 1; skill05: aAttack reach 32 cd 1
 */
class Ao : public GenericShinobi
{
};
