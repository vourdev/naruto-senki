#pragma once
#include "GenericShinobi.hpp"

/**
 * Chojuro — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Chojuro/Chojuro.xml):
 *   Chojuro: skill01: hsBuff reach 35 cd 25 [setBuff]; skill02: aAttack reach 16 cd 10; skill03: aAttack reach 0 cd 20; skill04: aAttack reach 0 cd 1; skill05: aAttack reach 32 cd 1 [setBullet]
 */
class Chojuro : public GenericShinobi
{
};
