#pragma once
#include "Sasuke.hpp"

/**
 * ImmortalSasuke — own class of the selectable Sasuke chain (player and COM):
 *   ImmortalSasuke -> SasukeRinnegan (setTransform keeps this instance, so both forms run this
 *   class). ShindenSasuke is now a standalone selectable hero on Page 4 (ShindenSasuke.hpp).
 */
class ImmortalSasuke : public Sasuke
{
};
