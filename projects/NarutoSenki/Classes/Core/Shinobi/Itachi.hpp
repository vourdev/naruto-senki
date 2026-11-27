#pragma once
#include "GenericShinobi.hpp"

/**
 * Itachi — Edo Tensei kit (package "Itachi ET", imported 2026-11-27 with ./narsen import --replace).
 * Own class (player and COM); AI is the data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Itachi/Itachi.xml):
 *   skill01 / skill02 cAttack; skill03 crow clone (Mon ItachiET_Bunshin -> ItachiET_BunshinSword1/2);
 *   skill04 Amaterasu (Mon ItachiET_Amaterasu); skill05 ougi. The Mons use the FakeItachi spawn
 *   behaviour (spawn at Itachi, teleport to the target, strike, vanish).
 * The previous kit (Tsukuyomi genjutsu, Susanoo summon) and its per-class AI are gone.
 */
class Itachi : public GenericShinobi
{
};
