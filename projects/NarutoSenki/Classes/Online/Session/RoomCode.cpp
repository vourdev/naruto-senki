#include "Online/Session/RoomCode.h"

#include <cctype>
#include <cstring>

namespace online
{
namespace room
{
std::string generate(uint32_t seed)
{
	// splitmix32-style mixing so consecutive seeds give unrelated codes
	uint32_t x = seed + 0x9E3779B9u;
	std::string code;
	for (size_t i = 0; i < kCodeLength; ++i)
	{
		x ^= x >> 16;
		x *= 0x7FEB352Du;
		x ^= x >> 15;
		x *= 0x846CA68Bu;
		x ^= x >> 16;
		code.push_back(kAlphabet[x % 32]);
	}
	return code;
}

bool normalize(const std::string &in, std::string &out)
{
	std::string s;
	for (char c : in)
	{
		if (c == ' ' || c == '-' || c == '\t')
			continue;
		s.push_back(char(std::toupper(static_cast<unsigned char>(c))));
	}
	if (s.size() != kCodeLength)
		return false;
	for (char c : s)
		if (!std::strchr(kAlphabet, c))
			return false;
	out = s;
	return true;
}
} // namespace room
} // namespace online
