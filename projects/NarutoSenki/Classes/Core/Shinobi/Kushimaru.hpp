#pragma once
#include "GenericShinobi.hpp"

/**
 * Kushimaru — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Kushimaru/Kushimaru.xml):
 *   Kushimaru: skill01: aAttack reach 32 cd 10; skill02: bAttack reach 48 cd 15; skill03: cAttack reach 48 cd 25; skill04: stBuff reach 32 cd 1 [setBuff, setBullet]; skill05: aAttack reach 48 cd 1
 */
class Kushimaru : public GenericShinobi
{
};
