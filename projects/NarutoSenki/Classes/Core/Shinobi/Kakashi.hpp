#pragma once
#include "SusanooShinobi.hpp"

/**
 * Kakashi — Fourth Great Ninja War kit (package "Kakashi War - AR", imported 2026-11-30 with
 * ./narsen import --replace). Own class (player and COM); AI is the data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Kakashi/Kakashi.xml):
 *   skill01 Doton: Doryuheki (earth wall burst); skill02 Raikiri dash (findTarget + setTransport)
 *   ending in a Katon blast; skill03 Katon: Goukakyu then Mangekyo Kamui (Mon KakashiShenwei);
 *   skill04 ougi 1 Raikiri charge; skill05 ougi 2 = 20 s blue Perfect Susanoo mode (cBuff 18):
 *   Mangekyo Sharingan awakening, shared blue Susanoo transform (raw_assets/branding/susanoo/blue,
 *   frames KakashiSusanoo_*), then idle/walk/nAttack swap to the Susanoo (skill09/skill12/skill11)
 *   with +5000 DEF and ougi buttons locked.
 * The previous kit (Sharingan buff with skill SPC swap, Paku / dog wall summons) and its
 * per-class AI are gone; DogWall is no longer preloaded for Kakashi.
 */
class Kakashi : public SusanooShinobi
{
protected:
	int baseNAttackRangeX() const override { return 16; }
	int baseNAttackRangeY() const override { return 48; }
};
