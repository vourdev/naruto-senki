#pragma once
#include "GenericShinobi.hpp"

/**
 * KonohamaruAdult — Sarutobi Konohamaru (Boruto era), package "Konohamaru Adult" by Asep Permadi
 * (slot Kisame, imported with ./narsen import). Own class (player and COM); AI is the data-driven
 * GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/KonohamaruAdult/KonohamaruAdult.xml):
 *   skill01 Rasengan charge-dash; skill02 Katon fire stream; skill03 Katon blast + shadow clone
 *   (Mon KonohamaruAdultFakeKisame, behaviour FakeKisame, firing Projectiles KonohamaruAdultSlash /
 *   KonohamaruAdultSmoke) and the kunai trap (Mon KonohamaruAdultStream, behaviour Stream);
 *   skill04 ougi 1 toad summon water stream; skill05 ougi 2 Big Ball Rasengan (setOugis).
 */
class KonohamaruAdult : public GenericShinobi
{
};
