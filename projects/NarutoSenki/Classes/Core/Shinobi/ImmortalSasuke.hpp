#pragma once
#include "Sasuke.hpp"

/**
 * ImmortalSasuke — own class of the selectable Sasuke chain (player and COM):
 *   ImmortalSasuke -> SasukeRinnegan -> ShindenSasuke (setTransform keeps this instance, so all
 *   three forms run this class). The per-form AI, stances and the ShindenSasuke Susanoo summon
 *   live in the Sasuke family implementation it derives from (Sasuke.hpp: setAIHandler per form,
 *   createClone). Base Sasuke left the roster.
 */
class ImmortalSasuke : public Sasuke
{
};
