#pragma once
#include "GenericShinobi.hpp"

/**
 * Genma — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Genma/Genma.xml):
 *   Genma: skill01: Summon reach 48 cd 10 [setBullet]; skill02: aAttack reach 48 cd 15; skill03: aAttack reach 10 cd 25; skill04: aAttack reach 32 cd 1 [setMon]; skill05: cAttack reach 80 cd 1
 */
class Genma : public GenericShinobi
{
};
