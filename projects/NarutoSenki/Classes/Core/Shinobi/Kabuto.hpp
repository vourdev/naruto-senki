#pragma once
#include "GenericShinobi.hpp"

/**
 * Kabuto — Snake Cloak / Edo Tensei kit (package "Kabuto Snake Cloak By RPS", shipped in the Ino
 * slot; imported 2026-11-30 with ./narsen import --replace). Own class (player and COM); AI is the
 * data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Kabuto/Kabuto.xml): every skill opens an Edo Tensei coffin.
 *   skill01 Zabuza strike; skill02 Sasori puppet fire; skill03 Deidara clay owl + explosion
 *   (Projectile KabutoDeidaraOwl, Mon KabutoDeidaraEdo); skill04 ougi 1 Hanzo / Kakuzu summons;
 *   skill05 ougi 2 Itachi + Nagato summons and the light dragon (Mon KabutoItachiEdo,
 *   KabutoNagatoEdo, KabutoLighStun, Projectile KabutoDragonBigLight; setOugis).
 * The Mons are one-shot "Effect" spawns (behaviour=Effect, end on setDetonation).
 */
class Kabuto : public GenericShinobi
{
};
