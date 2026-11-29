#include "Online/Session/Lobby.h"

#include <algorithm>

namespace online
{
bool Lobby::modeAllowed(uint8_t mode, size_t players)
{
	const uint8_t ts = teamSizeForOnlineMode(mode);
	return ts > 0 && players <= size_t(ts) * 2;
}

uint8_t Lobby::addPlayer(const std::string &name, bool isHost)
{
	if (_state.slots.size() >= kMaxPlayers)
		return kNoPlayer;
	uint8_t id = 0;
	for (; id < kMaxPlayers; ++id)
	{
		bool used = false;
		for (const auto &s : _state.slots)
			used = used || s.playerId == id;
		if (!used)
			break;
	}
	LobbySlot slot;
	slot.playerId = id;
	slot.name = name.substr(0, 12);
	slot.isHost = isHost;
	slot.connected = true;
	_state.slots.push_back(slot);
	std::sort(_state.slots.begin(), _state.slots.end(),
			  [](const LobbySlot &a, const LobbySlot &b) { return a.playerId < b.playerId; });
	onPlayerCountChanged();
	touch();
	return id;
}

void Lobby::removePlayer(uint8_t id)
{
	const auto before = _state.slots.size();
	_state.slots.erase(std::remove_if(_state.slots.begin(), _state.slots.end(),
									  [id](const LobbySlot &s) { return s.playerId == id; }),
					   _state.slots.end());
	if (_state.slots.size() != before)
	{
		onPlayerCountChanged();
		touch();
	}
}

// The mode is chosen automatically from the player count (autoMode); the host only picks
// the stage. `mode` is kept for protocol compatibility and ignored.
bool Lobby::setMode(uint8_t mode, uint8_t mapId)
{
	(void)mode;
	if (mapId > kMaxMapId)
		return false;
	if (_state.mapId != mapId)
	{
		_state.mapId = mapId;
		touch();
	}
	return true;
}

uint8_t Lobby::autoMode(size_t players)
{
	if (players <= 2)
		return ModeOneVsOne;
	if (players <= 4)
		return ModeDeathmatch; // 2 VS 2
	if (players <= 6)
		return ModeClassic;
	if (players <= 8)
		return ModeFourVsFour;
	return ModeFiveVsFive;
}

void Lobby::setSlotConnected(uint8_t id, bool connected)
{
	for (auto &s : _state.slots)
	{
		if (s.playerId == id && s.connected != connected)
		{
			s.connected = connected;
			touch();
			break;
		}
	}
}

void Lobby::updateSlotName(uint8_t id, const std::string &name)
{
	const std::string clean = name.substr(0, 12);
	for (auto &s : _state.slots)
	{
		if (s.playerId == id)
		{
			if (s.name != clean || !s.connected)
			{
				s.name = clean;
				s.connected = true;
				touch();
			}
			break;
		}
	}
}

void Lobby::onPlayerCountChanged()
{
	// 2 -> 1v1, 3-4 -> 2v2, 5-6 -> 3v3, 7-8 -> 4v4, 9-10 -> 5v5 (up and down); empty slots
	// are filled with COM when the match starts
	_state.mode = autoMode(_state.slots.size());
}
} // namespace online
