#include "Online/Session/Lobby.h"

#include <algorithm>

namespace online
{
bool Lobby::modeAllowed(uint8_t mode, size_t players)
{
	switch (mode)
	{
	case ModeOneVsOne:
		return players <= 2;
	case ModeDeathmatch:
		return players <= 4;
	case ModeClassic:
	case ModeFourVsFour:
		return players <= kMaxPlayers;
	default:
		return false;
	}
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

void Lobby::onPlayerCountChanged()
{
	if (!modeAllowed(_state.mode, _state.slots.size()))
		_state.mode = ModeClassic;
}
} // namespace online
