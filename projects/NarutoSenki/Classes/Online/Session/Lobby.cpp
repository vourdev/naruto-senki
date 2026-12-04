#include "Online/Session/Lobby.h"

#include <algorithm>

namespace online
{
bool Lobby::modeAllowed(uint8_t mode, size_t players)
{
	const uint8_t ts = teamSizeForOnlineMode(mode);
	return ts >= 2 && players <= size_t(ts) * 2;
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

// Host picks the battle mode (minimum 2v2, fitting all joined players) and stage.
bool Lobby::setMode(uint8_t mode, uint8_t mapId)
{
	if (!modeAllowed(mode, _state.slots.size()) || mapId > kMaxMapId)
		return false;
	if (_state.mode != mode || _state.mapId != mapId)
	{
		_state.mode = mode;
		_state.mapId = mapId;
		touch();
	}
	return true;
}

uint8_t Lobby::autoMode(size_t players)
{
	if (players <= 4)
		return ModeDeathmatch; // 2 VS 2 (minimum)
	if (players <= 6)
		return ModeClassic; // 3 VS 3
	if (players <= 8)
		return ModeFourVsFour; // 4 VS 4
	return ModeFiveVsFive; // 5 VS 5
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
	// Keep the host's chosen mode unless joined players exceed its capacity (empty slots stay COM).
	if (!modeAllowed(_state.mode, _state.slots.size()))
		_state.mode = autoMode(_state.slots.size());
}
} // namespace online
