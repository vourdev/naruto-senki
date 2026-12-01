#pragma once
#include "GenericShinobi.hpp"

/**
 * Nagato (Edo Tensei) — V7 package "NAGATO EDO TENSEI" (ships in the Konan slot), imported
 * 2026-12-01 into Resources/Unit/Ninja/Nagato with --replace. Nagato is now a standalone roster
 * hero; the old Pain -> Nagato transform is gone (AGENTS.md §11 roster notes).
 *
 * Kit: 18 actions, Mon NagatoCaiDi (King of Hell, behaviour Effect) and setOugis in skill05.
 * Data-driven GenericShinobi AI plays it like every other imported kit.
 */
class Nagato : public GenericShinobi
{
};
