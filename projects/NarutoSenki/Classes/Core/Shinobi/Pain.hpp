#pragma once
#include "GenericShinobi.hpp"

/**
 * Pain (Deva Path / Tendo) — V7 package "Pain Tendo" (Ultimate Ninja Legend Super), imported
 * 2026-12-01 into Resources/Unit/Ninja/Pain with --replace.
 *
 * Nagato is its own roster hero (Classes/Core/Shinobi/Nagato.hpp), and Pain now transforms into
 * PainBreakArmor (setTransform=40 at the end of skill05). The V7 kit uses Mon PainFakeKisame /
 * PainPaperRain / PainShoryu / PainTuji2 and PainJibaku, with GenericShinobi's data-driven AI.
 */
class Pain : public GenericShinobi
{
};
