// Room codes: 4 characters from an alphabet without look-alikes (no 0/O, 1/I/L).
#pragma once
#include <cstdint>
#include <string>

namespace online
{
namespace room
{
constexpr const char *kAlphabet = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
constexpr size_t kCodeLength = 4;

std::string generate(uint32_t seed);
// uppercases, drops spaces and '-', then requires exactly 4 alphabet characters
bool normalize(const std::string &in, std::string &out);
} // namespace room
} // namespace online
