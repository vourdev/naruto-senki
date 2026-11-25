#pragma once
#include "GenericShinobi.hpp"

/**
 * MadaraMusou — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/MadaraMusou/MadaraMusou.xml):
 *   MadaraMusou: skill01: cAttack reach 64 cd 0 [setBuff, setBullet]; skill02: aAttack reach 256 cd 0 [setBuff]; skill03: Summon reach 24 cd 0 [setBuff, setMon]; skill04: aAttack reach 480 cd 0 [setBuff]; skill05: Summon reach 24 cd 0 [setBuff, setMon]
 */
class MadaraMusou : public GenericShinobi
{
};
