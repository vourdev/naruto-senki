#pragma once
#include "GenericShinobi.hpp"

/**
 * Raido — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Raido/Raido.xml):
 *   Raido: skill01: cAttack reach 0 cd 10 [setBullet]; skill02: cAttack reach 0 cd 15; skill03: aAttack reach 0 cd 25; skill04: aAttack reach 0 cd 1; skill05: cAttack reach 0 cd 1
 */
class Raido : public GenericShinobi
{
};
