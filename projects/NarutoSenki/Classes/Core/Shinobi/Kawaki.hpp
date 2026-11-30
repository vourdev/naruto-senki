#pragma once
#include "GenericShinobi.hpp"

/**
 * Kawaki — one class for the V6 base/Adult chain:
 *   Kawaki (Kawashiki package) -> KawakiAdult (TimeSkip Kawaki package)
 * The base ends skill05 with setTransform=40; KawakiAdult inherits the base HP.
 * AI is the data-driven GenericShinobi profile for the current form's XML.
 */
class Kawaki : public GenericShinobi
{
};
