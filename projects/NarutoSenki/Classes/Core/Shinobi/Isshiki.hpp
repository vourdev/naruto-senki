#pragma once
#include "GenericShinobi.hpp"

/**
 * Isshiki — V5 kit (package "Otsutsuki Isshiki", shipped in the Pain slot; imported 2026-11-30 with
 * ./narsen import --replace). Own class (player and COM); AI is the data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/Isshiki/Isshiki.xml):
 *   skill01 purple chakra vortex strike that throws four black Shakujou stakes (Projectile
 *   IsshikiShakujou1-4); skill02 dashing purple chakra slash (reach 192); skill03 golden light
 *   burst that drops a Daikokuten cube on the target (Mon IsshikiJibaku); skill04 ougi 1 golden
 *   fire wave; skill05 ougi 2 (setOugis) Daikokuten cubes + giant explosion (Mon IsshikiStream lava
 *   ground, IsshikiShoryu blast). The pack's AnimalPath unit is not part of the kit and was not imported.
 * The previous kit's Mons IsshikiBox / IsshikiGudo were removed with it.
 */
class Isshiki : public GenericShinobi
{
};
