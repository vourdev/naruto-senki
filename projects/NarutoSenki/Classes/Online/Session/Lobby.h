// Lobby state owned by the host: players (ids 0..9, host = 0), mode and map. No networking.
#pragma once
#include "Online/Proto/Messages.h"

#include <string>

namespace online
{
// GameMode values used online (matches enum GameMode for 1..4v4, 10 = Online/5v5)
enum OnlineMode : uint8_t
{
	ModeOneVsOne = 0,
	ModeClassic = 1,
	ModeFourVsFour = 2,
	ModeDeathmatch = 6,	 // 2 VS 2
	ModeFiveVsFive = 10, // 5 VS 5
};

constexpr uint8_t kMaxMapId = 30; // map 0 = random
constexpr uint8_t kNoPlayer = 255;

inline uint8_t teamSizeForOnlineMode(uint8_t mode)
{
	switch (mode)
	{
	case ModeOneVsOne: return 1;
	case ModeDeathmatch: return 2;
	case ModeClassic: return 3;
	case ModeFourVsFour: return 4;
	case ModeFiveVsFive: return 5;
	default: return 0;
	}
}

class Lobby
{
public:
	// lowest free id, or kNoPlayer when the room is full
	uint8_t addPlayer(const std::string &name, bool isHost);
	void removePlayer(uint8_t id);
	bool setMode(uint8_t mode, uint8_t mapId);
	static uint8_t autoMode(size_t players);
	void setSlotConnected(uint8_t id, bool connected);
	void updateSlotName(uint8_t id, const std::string &name);
	static bool modeAllowed(uint8_t mode, size_t players);

	size_t playerCount() const { return _state.slots.size(); }
	const LobbyState &snapshot() const { return _state; }

private:
	void onPlayerCountChanged();
	void touch() { ++_state.rev; }

	LobbyState _state;
};
} // namespace online
