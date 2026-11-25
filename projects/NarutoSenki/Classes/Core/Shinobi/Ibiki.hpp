#pragma once
#include "GenericShinobi.hpp"

/**
 * Ibiki — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Ibiki/Ibiki.xml):
 *   Ibiki: skill01: dcBuff reach 0 cd 25 [setBuff]; skill02: cAttack reach 32 cd 15; skill03: cAttack reach 32 cd 20 [setMon]; skill04: oAttack reach 32 cd 1 [setMon]; skill05: Summon reach 48 cd 1 [setMon]
 */
class Ibiki : public GenericShinobi
{
};
