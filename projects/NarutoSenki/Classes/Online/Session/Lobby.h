// Lobby state owned by the host: players (ids 0..4, host = 0), mode and map. No networking.
#pragma once
#include "Online/Proto/Messages.h"

#include <string>

namespace online
{
// GameMode values used online (match enum GameMode in Classes/GameMode/IGameModeHandler.hpp)
enum OnlineMode : uint8_t
{
	ModeOneVsOne = 0,
	ModeClassic = 1,
	ModeFourVsFour = 2,
	ModeDeathmatch = 6, // 2 VS 2
};

constexpr uint8_t kMaxMapId = 30; // map 0 = random
constexpr uint8_t kNoPlayer = 255;

class Lobby
{
public:
	// lowest free id, or kNoPlayer when the room is full
	uint8_t addPlayer(const std::string &name, bool isHost);
	void removePlayer(uint8_t id);
	bool setMode(uint8_t mode, uint8_t mapId);
	static bool modeAllowed(uint8_t mode, size_t players);

	size_t playerCount() const { return _state.slots.size(); }
	const LobbyState &snapshot() const { return _state; }

private:
	void onPlayerCountChanged();
	void touch() { ++_state.rev; }

	LobbyState _state;
};
} // namespace online
