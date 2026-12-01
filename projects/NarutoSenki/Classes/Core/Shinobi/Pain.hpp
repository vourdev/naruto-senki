#pragma once
#include "GenericShinobi.hpp"

/**
 * Pain (Deva Path / Tendo) — V7 package "Pain Tendo" (Ultimate Ninja Legend Super), imported
 * 2026-12-01 into Resources/Unit/Ninja/Pain with --replace.
 *
 * The old stock kit (Jibaku ougi + setTransform to Nagato) is gone: Nagato is now its own roster
 * hero (Classes/Core/Shinobi/Nagato.hpp) and Pain no longer transforms. The V7 kit is fully
 * data-driven (18 actions: five skills, Mon PainFakeKisame/PainPaperRain/PainShoryu/PainTuji2 and
 * the PainJibaku sphere), so GenericShinobi's data-driven AI is the whole class.
 */
class Pain : public GenericShinobi
{
};
