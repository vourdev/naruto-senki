#pragma once
#include "GenericShinobi.hpp"

/**
 * Hashirama — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Hashirama/Hashirama.xml):
 *   Hashirama: skill01: cAttack reach 190 cd 10; skill02: aAttack reach 216 cd 15; skill03: spBuff reach 0 cd 25 [setBuff]; skill04: aAttack reach 216 cd 1; skill05: aAttack reach 232 cd 1 [setTransform]
 *   SageHashirama (transform): skill01: Summon reach 64 cd 10 [setMon]; skill02: cAttack reach 210 cd 15; skill03: aAttack reach 0 cd 25; skill04: aAttack reach 0 cd 1; skill05: aAttack reach 0 cd 1
 */
class Hashirama : public GenericShinobi
{
};
