#pragma once
#include "GenericShinobi.hpp"

/**
 * Kakashi — Fourth Great Ninja War kit (package "Kakashi War - AR", imported 2026-11-30 with
 * ./narsen import --replace). Own class (player and COM); AI is the data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Kakashi/Kakashi.xml):
 *   skill01 Doton: Doryuheki (earth wall burst); skill02 Raikiri dash (findTarget + setTransport)
 *   ending in a Katon blast; skill03 Katon: Goukakyu then Mangekyo Kamui (Mon KakashiShenwei);
 *   skill04 ougi 1 Raikiri charge; skill05 ougi 2 Raikiri / Kamui finisher (setOugis).
 * The previous kit (Sharingan buff with skill SPC swap, Paku / dog wall summons) and its
 * per-class AI are gone; DogWall is no longer preloaded for Kakashi.
 */
class Kakashi : public GenericShinobi
{
};
