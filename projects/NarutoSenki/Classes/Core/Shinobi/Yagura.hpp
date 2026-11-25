#pragma once
#include "GenericShinobi.hpp"

/**
 * Yagura — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Yagura/Yagura.xml):
 *   Yagura: skill01: cAttack reach 40 cd 10; skill02: cAttack reach 16 cd 10 [setMon]; skill03: cAttack reach 30 cd 25 [setMon]; skill04: cAttack reach 40 cd 1; skill05: aAttack reach 30 cd 1 [setMon]
 */
class Yagura : public GenericShinobi
{
};
