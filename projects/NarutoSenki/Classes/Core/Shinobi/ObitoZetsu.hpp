#pragma once
#include "GenericShinobi.hpp"

/**
 * ObitoZetsu — Obito under Zetsu control (package "Obito Under Zetsu Control", imported with
 * ./narsen import). Own class (player and COM); AI is the data-driven GenericShinobi profile.
 *
 * Kit (Resources/Unit/Ninja/ObitoZetsu/ObitoZetsu.xml):
 *   skill01 cAttack melee; skill02/03 cAttack combos (setChargeB); skill04 aAttack teleport
 *   strike (findTarget + setTransport); skill05 ougi: Gedo bullets (ObitoZetsuBijiKau,
 *   ObitoZetsuPrimitip -> Mon ObitoZetsuJibaku, ObitoZetsuNgebulGoblok).
 */
class ObitoZetsu : public GenericShinobi
{
};
