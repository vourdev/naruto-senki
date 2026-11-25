#pragma once
#include "GenericShinobi.hpp"

/**
 * Omoi — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Omoi/Omoi.xml):
 *   Omoi: skill01: cAttack reach 32 cd 10; skill02: aAttack reach 32 cd 15; skill03: aAttack reach 32 cd 20; skill04: aAttack reach 32 cd 1; skill05: aAttack reach 45 cd 1
 */
class Omoi : public GenericShinobi
{
};
