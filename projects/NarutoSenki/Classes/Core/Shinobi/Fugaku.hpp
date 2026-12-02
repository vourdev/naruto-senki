#pragma once
#include "GenericShinobi.hpp"

/**
 * Uchiha Fugaku — V8 sprite pack ("Fugaku Uciha", authored in the Sasuke slot), imported
 * through `narsen import` (first 13 actions: the pack's optional skill08-12 frames are missing,
 * so the kit stops at skill05). Own class for player and COM; AI follows the data-driven
 * GenericShinobi profile.
 */
class Fugaku : public GenericShinobi
{
};
