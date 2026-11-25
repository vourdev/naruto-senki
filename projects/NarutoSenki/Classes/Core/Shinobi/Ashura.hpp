#pragma once
#include "GenericShinobi.hpp"

/**
 * Ashura — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Ashura/Ashura.xml):
 *   Ashura: skill01: Summon reach 0 cd 14 [setMon]; skill02: aAttack reach -30 cd 18.5; skill03: sAttack reach -30 cd 27.5; skill04: oAttack reach -25 cd 1; skill05: oAttack reach -90 cd 1
 */
class Ashura : public GenericShinobi
{
};
