#pragma once
#include "GenericShinobi.hpp"

/**
 * Isshiki — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Isshiki/Isshiki.xml):
 *   Isshiki: skill01: aAttack reach 32 cd 10 [setBullet IsshikiShakujou1]; skill02: aAttack reach 40 cd 15 [setMon IsshikiBox]; skill03: cAttack reach 48 cd 20 [setTransport]; skill04: aAttack reach 100 cd 1 [setMon IsshikiGudo]; skill05: cAttack reach 100 cd 1 [setMon IsshikiStream]
 */
class Isshiki : public GenericShinobi
{
};
