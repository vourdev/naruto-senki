#pragma once
#include "GenericShinobi.hpp"

/**
 * Menma — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Menma/Menma.xml):
 *   Menma: skill01: cAttack reach 64 cd 10 [setBullet MenmaEFX01/MenmaBrock]; skill02: aAttack reach 110 cd 15 [setMon MenmaMaS2]; skill03: aAttack reach 115 cd 25 [setMon MenmaMaS3]; skill04: aAttack reach 130 cd 1 [setMon MenmaMaS4]; skill05: aAttack reach 160 cd 1 [setBullet MenmaEnd5]
 */
class Menma : public GenericShinobi
{
};
