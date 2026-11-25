#pragma once
#include "GenericShinobi.hpp"

/**
 * Izuna — own class (player and COM). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Izuna/Izuna.xml):
 *   Izuna: skill01: sAttack reach -15 cd 11.5; skill02: sAttack reach -10 cd 18.5; skill03: sAttack reach -30 cd 27.5; skill04: oAttack reach 72 cd 1 [setMon]; skill05: oAttack reach -20 cd 1 [setMon]
 */
class Izuna : public GenericShinobi
{
};
