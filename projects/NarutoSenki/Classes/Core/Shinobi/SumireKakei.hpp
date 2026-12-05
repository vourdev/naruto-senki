#pragma once
#include "GenericShinobi.hpp"

/**
 * Sumire Kakei — imported from the "Sumire Kakei" pack (Tsunade slot) via `narsen import`.
 * Own class for player and COM; AI follows the data-driven GenericShinobi profile.
 * skill03 summons a Nue clone (setClone); skill05 ends with cBuff 18 (BeastNue stance,
 * skill10-12: idle/walk/nAttack arrays) plus the Gozu Tenou effect Mon.
 */
class SumireKakei : public GenericShinobi
{
};
