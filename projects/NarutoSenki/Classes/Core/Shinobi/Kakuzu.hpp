#pragma once
#include "GenericShinobi.hpp"

/**
 * Kakuzu — Edo Tensei kit (package "Kakuzu Edo Tensei", shipped in the Choji slot; imported
 * 2026-11-30 with ./narsen import --replace). Own class (player and COM); AI is the data-driven
 * GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Kakuzu/Kakuzu.xml), all melee/short-range aAttack:
 *   skill01 Raiton: Gian (lightning beam); skill02 Futon: Atsugai (wind pressure blast);
 *   skill03 Katon: Zukokku (fire stream); skill04 ougi 1 Katon + Futon combined blast;
 *   skill05 ougi 2 Raiton -> Futon -> Katon combination (setOugis).
 * The previous kit (hearts, Mask kugutsu summons, setTrade, revive ougi, armour buff) is gone,
 * together with its engine hooks (Heart_Effect HUD, heart gain on kill/catch, auto-cast ougi 2 at
 * 0 HP, skill4 lock) and the Mask preload in LoadLayer.
 */
class Kakuzu : public GenericShinobi
{
};
