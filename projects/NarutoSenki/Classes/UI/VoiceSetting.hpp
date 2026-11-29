#pragma once
#include "Defines.h"

namespace nswos::options
{
static constexpr const char *kVoiceKey = "isVoice";

// Sound effects and voices (option "Voice"). Single source for the default: ON.
inline bool isVoiceEnabled() { return UserDefault::sharedUserDefault()->getBoolForKey(kVoiceKey, true); }
} // namespace nswos::options
