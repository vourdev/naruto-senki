#pragma once
#include "GenericShinobi.hpp"

/**
 * Iruka — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Iruka/Iruka.xml):
 *   Iruka: skill01: stBuff reach 21 cd 25 [setBuff]; skill02: cAttack reach 15 cd 15; skill03: aAttack reach 45.5 cd 15; skill04: cAttack reach 32.2 cd 1; skill05: aAttack reach 36 cd 1
 */
class Iruka : public GenericShinobi
{
};
