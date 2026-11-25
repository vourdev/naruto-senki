#pragma once
#include "GenericShinobi.hpp"

/**
 * ObitoUnmask — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/ObitoUnmask/ObitoUnmask.xml):
 *   ObitoUnmask: skill01: cAttack reach 32 cd 10; skill02: cAttack reach 0 cd 15 [setBullet]; skill03: cAttack reach 32 cd 20; skill04: cAttack reach 32 cd 25; skill05: cAttack reach 32 cd 1 [setBullet, setMon, setTransform]
 *   ObitoRikudou (transform): skill01: Summon reach 0 cd 10 [setBullet, setMon]; skill02: abAttack reach 16 cd 15 [setBullet]; skill03: aAttack reach 160 cd 25 [setBullet, setMon]; skill04: aAttack reach 48 cd 1 [setBullet, setMon]; skill05: aAttack reach 48 cd 1
 */
class ObitoUnmask : public GenericShinobi
{
};
