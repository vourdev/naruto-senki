#pragma once
#include "Kuchiyose/PainSummon.hpp"

/**
 * Naraka Path cameo of PainChikusudo skill05 (setSpawn, 2 s). Unit/Kuchiyose/PainChikusudoNaraka
 * is the stock NarakaPath unit re-imported under its own namespace (frames, audio) without its
 * setClone events; unlike the stock NarakaPath class it never touches the caster's skill state
 * (_skillChangeBuffValue / skill 5 lock) and never summons Animal/Asura Paths.
 */
class PainChikusudoNaraka : public PainSummon
{
};
