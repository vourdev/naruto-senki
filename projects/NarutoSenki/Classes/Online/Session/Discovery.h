// Room discovery on the local network. The joiner probes for a room code; the host answers
// with a unicast Beacon. Probes go to the limited broadcast, every interface's subnet
// broadcast and the likely gateway (hotspots often drop broadcasts but the host phone is
// the gateway, usually x.x.x.1).
#pragma once
#include "Online/Net/UdpSocket.h"
#include "Online/Proto/Messages.h"

#include <string>
#include <vector>

namespace online
{
// limited broadcast + for each private (Wi-Fi/hotspot) interface: its subnet broadcast, the
// real DHCP gateways (hotspot phone) and the x.x.x.1 guess. Cellular interfaces are skipped.
std::vector<NetAddr> discoveryTargets(const std::vector<IfaceInfo> &ifaces, uint16_t port,
									  const std::vector<uint32_t> &gateways = {});
// every other host of the /24 around each private interface (last resort when broadcasts are dropped)
std::vector<NetAddr> sweepTargets(const std::vector<IfaceInfo> &ifaces, uint16_t port);

class BeaconResponder
{
public:
	bool start(const Beacon &beacon, uint16_t port = kDiscoveryPort);
	void setBeacon(const Beacon &beacon) { _beacon = beacon; }
	void update(); // answers pending probes
	void stop() { _socket.close(); }

private:
	UdpSocket _socket;
	Beacon _beacon;
};

struct DiscoveryOptions
{
	uint16_t port = kDiscoveryPort;
	std::vector<NetAddr> overrideTargets; // tests / manual IP; empty = discoveryTargets()
	std::vector<NetAddr> sweepTargets;	  // tests; empty = sweepTargets() unless overrideTargets is set
	std::vector<uint32_t> gateways;		  // DHCP gateway(s) of the Wi-Fi the phone is on
	double sweepAfter = 1.5;			  // seconds of quick probes before the /24 sweep joins in
	double timeout = 9.0; // the subnet sweep starts at 1.5 s; slow hotspots answer late
	double probeInterval = 0.5;
};

class RoomFinder
{
public:
	enum State
	{
		Idle,
		Searching,
		Found,
		NotFound,
	};

	bool start(const std::string &code, double now, const DiscoveryOptions &opts = DiscoveryOptions());
	void update(double now);
	void stop();

	State state() const { return _state; }
	NetAddr hostAddr() const { return _host; }
	const Beacon &beacon() const { return _beacon; }

private:
	UdpSocket _socket;
	DiscoveryOptions _opts;
	std::vector<NetAddr> _targets;
	std::vector<NetAddr> _sweep;
	std::string _code;
	State _state = Idle;
	double _started = 0;
	double _lastProbe = -1;
	NetAddr _host;
	Beacon _beacon;
};
} // namespace online
