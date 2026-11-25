#pragma once
#include "Tenten.hpp"

/**
 * Temari — own class (player and COM). The original game drives Temari with Tenten's
 * weapon-thrower AI (same kit layout: ranged fan skills), so it is reused unchanged here;
 * override perform()/hooks in this class when Temari needs her own behaviour.
 */
class Temari : public Tenten
{
};
