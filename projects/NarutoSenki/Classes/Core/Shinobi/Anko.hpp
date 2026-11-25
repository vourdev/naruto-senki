#pragma once
#include "GenericShinobi.hpp"

/**
 * Anko — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Anko/Anko.xml):
 *   Anko: skill01: cAttack reach -67 cd 10; skill02: cAttack reach 18 cd 15; skill03: cAttack reach 0 cd 25; skill04: cAttack reach 50 cd 1; skill05: cAttack reach 30 cd 1
 */
class Anko : public GenericShinobi
{
};
