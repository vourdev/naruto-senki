#pragma once
#include "GenericShinobi.hpp"

/**
 * Aoba — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Aoba/Aoba.xml):
 *   Aoba: skill01: aAttack reach 32 cd 10; skill02: cAttack reach 32 cd 15; skill03: bullet reach 48 cd 25 [setBullet]; skill04: aAttack reach 48 cd 1; skill05: oAttack reach 64 cd 1 [setBullet]
 */
class Aoba : public GenericShinobi
{
};
