#pragma once
#include "GenericShinobi.hpp"

/**
 * Pain (Shurado / Asura Path) — V8 sprite pack ("Pain Shurado Akatsuki", authored in the Lee slot),
 * imported through `narsen import` (first 13 actions). skill04 spawns the pack's rocket Mon
 * (Mon/PainShuradoRocket, one-shot Effect behaviour). Own class for player and COM; AI follows the
 * data-driven GenericShinobi profile.
 */
class PainShurado : public GenericShinobi
{
};
