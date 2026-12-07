#include "Online/Net/UdpSocket.h"

#include "Online/Core/Log.h"

#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#if defined(__ANDROID__)
#include <sys/ioctl.h>
#else
#include <ifaddrs.h>
#endif
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace online
{
std::string NetAddr::str() const
{
	char buf[32];
	std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u:%u", (ip >> 24) & 255, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255,
				  unsigned(port));
	return buf;
}

bool isPrivateIpv4(uint32_t ip)
{
	return (ip >> 24) == 10 || (ip >> 20) == ((172u << 4) | 1) || (ip >> 16) == ((192u << 8) | 168);
}

uint32_t pickLanAddress(const std::vector<IfaceInfo> &ifaces)
{
	auto wifiName = [](const std::string &n) {
		for (const char *p : {"wlan", "swlan", "ap", "softap", "wl"})
			if (n.compare(0, std::strlen(p), p) == 0)
				return true;
		return false;
	};
	for (const auto &i : ifaces)
		if (isPrivateIpv4(i.ip) && wifiName(i.name))
			return i.ip;
	for (const auto &i : ifaces)
		if (isPrivateIpv4(i.ip))
			return i.ip;
	return 0;
}

bool parseIpv4(const std::string &text, uint32_t &ip)
{
	in_addr a{};
	if (inet_pton(AF_INET, text.c_str(), &a) != 1)
		return false;
	ip = ntohl(a.s_addr);
	return true;
}

UdpSocket::~UdpSocket() { close(); }

bool UdpSocket::open(uint16_t port, bool broadcast, bool reuse)
{
	close();
	_fd = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (_fd < 0)
	{
		log("socket() failed: %s", std::strerror(errno));
		return false;
	}
	int one = 1;
	// Keep bursty 30 Hz snapshots out of a tiny default socket buffer and ask the
	// stack for low delay (Wi-Fi still decides, but this helps on loaded devices).
	int big = 256 * 1024;
	setsockopt(_fd, SOL_SOCKET, SO_RCVBUF, &big, sizeof(big));
	setsockopt(_fd, SOL_SOCKET, SO_SNDBUF, &big, sizeof(big));
#ifdef IP_TOS
	int lowDelay = 0x10; // IPTOS_LOWDELAY
	setsockopt(_fd, IPPROTO_IP, IP_TOS, &lowDelay, sizeof(lowDelay));
#endif
	if (broadcast)
		setsockopt(_fd, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one));
	if (reuse)
	{
		setsockopt(_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
#ifdef SO_REUSEPORT
		setsockopt(_fd, SOL_SOCKET, SO_REUSEPORT, &one, sizeof(one));
#endif
	}
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(port);
	if (::bind(_fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0)
	{
		log("bind(%u) failed: %s", unsigned(port), std::strerror(errno));
		close();
		return false;
	}
	fcntl(_fd, F_SETFL, fcntl(_fd, F_GETFL, 0) | O_NONBLOCK);
	socklen_t len = sizeof(addr);
	getsockname(_fd, reinterpret_cast<sockaddr *>(&addr), &len);
	_port = ntohs(addr.sin_port);
	return true;
}

void UdpSocket::close()
{
	if (_fd >= 0)
		::close(_fd);
	_fd = -1;
	_port = 0;
}

bool UdpSocket::sendTo(const NetAddr &to, const uint8_t *data, size_t n)
{
	if (_fd < 0)
		return false;
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(to.ip);
	addr.sin_port = htons(to.port);
	const ssize_t sent = ::sendto(_fd, data, n, 0, reinterpret_cast<sockaddr *>(&addr), sizeof(addr));
	return sent == ssize_t(n);
}

int UdpSocket::recvFrom(NetAddr &from, uint8_t *buf, size_t cap)
{
	if (_fd < 0)
		return -1;
	sockaddr_in addr{};
	socklen_t len = sizeof(addr);
	const ssize_t n = ::recvfrom(_fd, buf, cap, 0, reinterpret_cast<sockaddr *>(&addr), &len);
	if (n < 0)
		return -1;
	from.ip = ntohl(addr.sin_addr.s_addr);
	from.port = ntohs(addr.sin_port);
	return int(n);
}

std::vector<IfaceInfo> UdpSocket::interfaces()
{
	std::vector<IfaceInfo> out;
#if defined(__ANDROID__)
	// getifaddrs needs API 24 (minSdk is 21): enumerate with SIOCGIFCONF instead
	const int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
	if (fd < 0)
		return out;
	std::vector<ifreq> reqs(64);
	ifconf conf{};
	conf.ifc_len = int(reqs.size() * sizeof(ifreq));
	conf.ifc_req = reqs.data();
	if (ioctl(fd, SIOCGIFCONF, &conf) == 0)
	{
		const int count = std::min(int(reqs.size()), conf.ifc_len / int(sizeof(ifreq)));
		for (int i = 0; i < count; ++i)
		{
			ifreq req = reqs[i];
			if (req.ifr_addr.sa_family != AF_INET)
				continue;
			const uint32_t ip = ntohl(reinterpret_cast<sockaddr_in *>(&req.ifr_addr)->sin_addr.s_addr);
			if (ioctl(fd, SIOCGIFFLAGS, &req) != 0 || !(req.ifr_flags & IFF_UP) || (req.ifr_flags & IFF_LOOPBACK))
				continue;
			if (ioctl(fd, SIOCGIFNETMASK, &req) != 0)
				continue;
			IfaceInfo info;
			info.ip = ip;
			info.name = reqs[i].ifr_name;
			info.netmask = ntohl(reinterpret_cast<sockaddr_in *>(&req.ifr_netmask)->sin_addr.s_addr);
			out.push_back(info);
		}
	}
	::close(fd);
#else
	ifaddrs *list = nullptr;
	if (getifaddrs(&list) != 0)
		return out;
	for (ifaddrs *i = list; i; i = i->ifa_next)
	{
		if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_UP) ||
			(i->ifa_flags & IFF_LOOPBACK) || !i->ifa_netmask)
			continue;
		IfaceInfo info;
		info.name = i->ifa_name ? i->ifa_name : "";
		info.ip = ntohl(reinterpret_cast<sockaddr_in *>(i->ifa_addr)->sin_addr.s_addr);
		info.netmask = ntohl(reinterpret_cast<sockaddr_in *>(i->ifa_netmask)->sin_addr.s_addr);
		out.push_back(info);
	}
	freeifaddrs(list);
#endif
	return out;
}
} // namespace online
