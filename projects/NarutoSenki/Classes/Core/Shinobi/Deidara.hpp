#pragma once
#include "GenericShinobi.hpp"

/**
 * Deidara — Edo Tensei kit (package "Deidara ET", imported 2026-11-27 with ./narsen import --replace).
 * Own class (player and COM); AI is the data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Deidara/Deidara.xml):
 *   skill01 summon: clay bomb (Mon DeidaraTanahLiatPeledak); skill02 cAttack; skill03 aAttack;
 *   skill04 / skill05 aAttack ougis (invincible while casting).
 * The previous kit (clay birds, centipede clone, C0) and its per-class timers are gone.
 */
class Deidara : public GenericShinobi
{
};
