#pragma once
#include "GenericShinobi.hpp"

/**
 * Kurenai — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Kurenai/Kurenai.xml):
 *   Kurenai: skill01: stBuff reach 0 cd 20 [setBuff]; skill02: aAttack reach 0 cd 15; skill03: cAttack reach 20 cd 20; skill04: cAttack reach 30 cd 1; skill05: aAttack reach 0 cd 1
 */
class Kurenai : public GenericShinobi
{
};
