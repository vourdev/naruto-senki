#pragma once
#include "GenericShinobi.hpp"

/**
 * Motoi — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Motoi/Motoi.xml):
 *   Motoi: skill01: cBuff reach 0 cd 10 [setBuff, setMon]; skill02: cBuff reach 0 cd 15 [setMon]; skill03: stBuff reach 0 cd 25 [setMon]; skill04: aAttack reach 10 cd 1; skill05: oAttack reach 32 cd 1 [setMon]
 */
class Motoi : public GenericShinobi
{
};
