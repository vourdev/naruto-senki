#pragma once
#include "GenericShinobi.hpp"

/**
 * Muu — own class (player and COM), imported from the "Muu" kugutsu pack that used the
 * Kankuro slot (Karasu / Saso puppets). AI: data-driven GenericShinobi profile built from the
 * current form's XML (support skills cast from range, ranged skills from their reach, melee kit
 * otherwise). Override the GenericShinobi hooks here when the kit needs special handling.
 *
 * Kit (Resources/Unit/Ninja/Muu/Muu.xml, 13 actions; skill06-10 of the pack dropped):
 *   nAttack: nAttack dmg 90 reach 0x16 cd 0
 *   skill01: cBuff dmg 0 reach 0x10 cd 15
 *   skill02: cBuff dmg 400 reach 60x30 cd 10
 *   skill03: cAttack dmg 150 reach 70x30 cd 15
 *   skill04: cBuff dmg 0 reach 0x8 cd 10
 *   skill05: cAttack dmg 400 reach 60x40 cd 10
 * Summons: Mon/MuuSandBall, Mon/MuuDeidaraBom; Projectile/MuuRashiku, MuuUlala, MuuCC.
 * Audio: Audio/Muu/* (pack clips renamed from Audio/Kankuro + Audio/Mifune).
 */
class Muu : public GenericShinobi
{
};
