#include "Online/Net/UdpSocket.h"

#include "Online/Core/Log.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <ifaddrs.h>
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
	ifaddrs *list = nullptr;
	if (getifaddrs(&list) != 0)
		return out;
	for (ifaddrs *i = list; i; i = i->ifa_next)
	{
		if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_UP) ||
			(i->ifa_flags & IFF_LOOPBACK) || !i->ifa_netmask)
			continue;
		IfaceInfo info;
		info.ip = ntohl(reinterpret_cast<sockaddr_in *>(i->ifa_addr)->sin_addr.s_addr);
		info.netmask = ntohl(reinterpret_cast<sockaddr_in *>(i->ifa_netmask)->sin_addr.s_addr);
		out.push_back(info);
	}
	freeifaddrs(list);
	return out;
}
} // namespace online
