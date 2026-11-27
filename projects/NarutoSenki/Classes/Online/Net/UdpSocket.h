// Non-blocking IPv4 UDP socket (POSIX). Addresses are in host byte order.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace online
{
struct NetAddr
{
	uint32_t ip = 0;
	uint16_t port = 0;
	bool operator==(const NetAddr &o) const { return ip == o.ip && port == o.port; }
	bool operator!=(const NetAddr &o) const { return !(*this == o); }
	std::string str() const;
};

struct IfaceInfo
{
	uint32_t ip = 0;
	uint32_t netmask = 0;
	std::string name;
};

// RFC1918 private ranges (10/8, 172.16/12, 192.168/16): Wi-Fi and hotspot LANs, never cellular
bool isPrivateIpv4(uint32_t ip);
// address to show to other players: private Wi-Fi/hotspot interface first, 0 when none
uint32_t pickLanAddress(const std::vector<IfaceInfo> &ifaces);

constexpr uint32_t ipv4(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
	return (uint32_t(a) << 24) | (uint32_t(b) << 16) | (uint32_t(c) << 8) | d;
}

// "192.168.1.5" -> ip (false on malformed input)
bool parseIpv4(const std::string &text, uint32_t &ip);

class UdpSocket
{
public:
	UdpSocket() = default;
	~UdpSocket();
	UdpSocket(const UdpSocket &) = delete;
	UdpSocket &operator=(const UdpSocket &) = delete;

	// port 0 = ephemeral; broadcast enables SO_BROADCAST; reuse allows several listeners
	bool open(uint16_t port, bool broadcast, bool reuse = false);
	void close();
	bool isOpen() const { return _fd >= 0; }

	bool sendTo(const NetAddr &to, const uint8_t *data, size_t n);
	// bytes received, or -1 when nothing is pending / on error
	int recvFrom(NetAddr &from, uint8_t *buf, size_t cap);
	uint16_t localPort() const { return _port; }

	// IPv4, up, non-loopback interfaces
	static std::vector<IfaceInfo> interfaces();

private:
	int _fd = -1;
	uint16_t _port = 0;
};
} // namespace online
