#pragma once
#include "GenericShinobi.hpp"

/**
 * Toneri — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Toneri/Toneri.xml):
 *   Toneri: skill01: fAttack reach 32 cd 10; skill02: fAttack reach 60 cd 10; skill03: cAttack reach 30 cd 20; skill04: cAttack reach 32 cd 1; skill05: cAttack reach 52 cd 1
 */
class Toneri : public GenericShinobi
{
};
