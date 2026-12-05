#pragma once
#include "Online/Net/UdpSocket.h"
#include "Online/Proto/Messages.h"

#include <vector>

namespace online
{
struct SessionOptions
{
	uint16_t gamePort = kGamePort;
	uint16_t discoveryPort = kDiscoveryPort;
	std::vector<NetAddr> discoveryTargets; // empty = broadcast + subnet + gateway
	std::vector<uint32_t> gateways;		 // DHCP gateway of the joined Wi-Fi (hotspot phone)
	double timeout = 5.0;		  // seconds without any packet = peer lost (lobby)
	// select / loading / battle: phone hotspots drop out for a few seconds (power save, walls,
	// a busy 2.4 GHz band); keep the player instead of handing the hero to the AI for good
	double matchTimeout = 15.0;
	double heartbeatInterval = 0.25; // 4 Hz
	uint8_t protoVersion = kProtocolVersion; // tests only: simulate an older client
};
} // namespace online
