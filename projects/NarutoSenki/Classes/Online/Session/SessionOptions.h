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
	double timeout = 5.0;		  // seconds without any packet = peer lost
	double heartbeatInterval = 0.25; // 4 Hz
	uint8_t protoVersion = kProtocolVersion; // tests only: simulate an older client
};
} // namespace online
