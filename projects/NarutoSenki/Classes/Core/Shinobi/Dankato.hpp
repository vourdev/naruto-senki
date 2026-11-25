#pragma once
#include "GenericShinobi.hpp"

/**
 * Dankato — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Dankato/Dankato.xml):
 *   Dankato: skill01: cAttack reach 32 cd 10; skill02: cAttack reach 48 cd 15; skill03: hsBuff reach 32 cd 25 [setBuff]; skill04: aAttack reach 64 cd 1; skill05: aAttack reach 48 cd 1
 */
class Dankato : public GenericShinobi
{
};
