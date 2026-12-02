#pragma once
#include "GenericShinobi.hpp"

/**
 * Kashin Koji — V8 sprite pack ("Kashin Koji", authored in the Karin slot), imported through
 * `narsen import` (cheat stats and the Idle setCounter/addHP loop removed by the importer, skill05
 * got the missing setOugis). Own class for player and COM; AI follows the data-driven
 * GenericShinobi profile.
 */
class KashinKoji : public GenericShinobi
{
};
