// Online core tests: built and run by tools/tests/test_online_core.py
#include "TestKit.h"

#include "Online/Core/Log.h"
#include "Online/Proto/Messages.h"
#include "Online/Proto/Wire.h"
#include "Online/Session/RoomCode.h"
#include "Online/Session/Discovery.h"
#include "Online/Net/ReliableChannel.h"
#include "Online/Net/UdpSocket.h"

#include <random>
#include <unistd.h>

#include <chrono>
#include <thread>

using namespace online;

static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

TEST(wire_roundtrip_all_types)
{
	ByteWriter w;
	w.u8(7);
	w.u16(65000);
	w.u32(4000000000u);
	w.varint(300);
	w.f32q(123.375f, 0.125f);
	w.str("Player 1");
	ByteReader r(w.data().data(), w.data().size());
	uint8_t a = 0;
	uint16_t b = 0;
	uint32_t c = 0, d = 0;
	float e = 0;
	std::string s;
	CHECK(r.u8(a) && r.u16(b) && r.u32(c) && r.varint(d) && r.f32q(e, 0.125f) && r.str(s));
	CHECK_EQ(a, 7);
	CHECK_EQ(b, 65000);
	CHECK_EQ(c, 4000000000u);
	CHECK_EQ(d, 300u);
	CHECK_EQ(e, 123.375f);
	CHECK_EQ(s, std::string("Player 1"));
}

TEST(wire_negative_quantized_float)
{
	ByteWriter w;
	w.f32q(-42.5f, 0.125f);
	ByteReader r(w.data().data(), w.data().size());
	float v = 0;
	CHECK(r.f32q(v, 0.125f));
	CHECK_EQ(v, -42.5f);
}

TEST(wire_truncated_read_fails_safely)
{
	ByteWriter w;
	w.u32(1);
	ByteReader r(w.data().data(), 2);
	uint32_t v = 0;
	CHECK(!r.u32(v));
	CHECK(!r.ok());
}

TEST(wire_string_length_capped_255)
{
	ByteWriter w;
	w.str(std::string(300, 'x'));
	ByteReader r(w.data().data(), w.data().size());
	std::string s;
	CHECK(r.str(s));
	CHECK_EQ(s.size(), 255u);
}

TEST(room_code_uses_alphabet_and_len4)
{
	const std::string alphabet = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
	for (uint32_t seed = 0; seed < 200; ++seed)
	{
		const auto code = room::generate(seed);
		CHECK_EQ(code.size(), 4u);
		for (char ch : code)
			CHECK(alphabet.find(ch) != std::string::npos);
	}
	CHECK(room::generate(1) != room::generate(2));
}

TEST(normalize_code_uppercases_and_strips)
{
	std::string out;
	CHECK(room::normalize(" k7-qx ", out));
	CHECK_EQ(out, std::string("K7QX"));
}

TEST(normalize_code_rejects_ambiguous_and_length)
{
	std::string out;
	CHECK(!room::normalize("K0QX", out));
	CHECK(!room::normalize("KIQX", out));
	CHECK(!room::normalize("K1QX", out));
	CHECK(!room::normalize("KOQX", out));
	CHECK(!room::normalize("K7Q", out));
	CHECK(!room::normalize("K7QXZ", out));
}

TEST(messages_lobby_state_roundtrip)
{
	LobbyState in;
	in.rev = 9;
	in.mode = 1;
	in.mapId = 7;
	in.slots = {{0, "Host", true, true}, {1, "Ani", false, true}, {3, "Budi", false, false}};
	ByteWriter w;
	CHECK(encode(in, w));
	ByteReader r(w.data().data(), w.data().size());
	LobbyState out;
	CHECK(decode(r, out));
	CHECK_EQ(out.rev, 9u);
	CHECK_EQ(out.mode, 1);
	CHECK_EQ(out.mapId, 7);
	CHECK_EQ(out.slots.size(), 3u);
	CHECK_EQ(out.slots[2].playerId, 3);
	CHECK_EQ(out.slots[2].name, std::string("Budi"));
	CHECK(out.slots[0].isHost && !out.slots[2].connected);
}

TEST(messages_beacon_and_join_roundtrip)
{
	Beacon b{"K7QX", "Host", 2, 5, 47801};
	ByteWriter w;
	CHECK(encode(b, w));
	JoinRequest j{"K7QX", "Ani", kProtocolVersion};
	CHECK(encode(j, w));
	ByteReader r(w.data().data(), w.data().size());
	Beacon b2;
	JoinRequest j2;
	CHECK(decode(r, b2) && decode(r, j2));
	CHECK_EQ(b2.code, std::string("K7QX"));
	CHECK_EQ(b2.gamePort, 47801);
	CHECK_EQ(j2.protoVersion, kProtocolVersion);
}

TEST(header_rejects_wrong_magic)
{
	PacketHeader h;
	h.type = uint8_t(MsgType::Heartbeat);
	ByteWriter w;
	writeHeader(h, w);
	w.data()[0] = 'X';
	ByteReader r(w.data().data(), w.data().size());
	PacketHeader out;
	CHECK(!readHeader(r, out));
}

TEST(header_roundtrip)
{
	PacketHeader h;
	h.type = uint8_t(MsgType::LobbyState);
	h.seq = 513;
	h.ack = 77;
	h.ackBits = 0xF0F0F0F0u;
	h.channel = 1;
	ByteWriter w;
	writeHeader(h, w);
	ByteReader r(w.data().data(), w.data().size());
	PacketHeader out;
	CHECK(readHeader(r, out));
	CHECK_EQ(out.seq, 513);
	CHECK_EQ(out.ack, 77);
	CHECK_EQ(out.ackBits, 0xF0F0F0F0u);
	CHECK_EQ(out.channel, 1);
}

TEST(udp_loopback_send_recv)
{
	UdpSocket a, b;
	CHECK(a.open(0, false) && b.open(0, false));
	NetAddr to{0x7f000001u, b.localPort()};
	uint8_t msg[3] = {1, 2, 3};
	CHECK(a.sendTo(to, msg, 3));
	NetAddr from{};
	uint8_t buf[16];
	int n = -1;
	for (int i = 0; i < 40 && n < 0; ++i)
	{
		n = b.recvFrom(from, buf, sizeof(buf));
		if (n < 0)
			sleepMs(5);
	}
	CHECK_EQ(n, 3);
	CHECK_EQ(from.port, a.localPort());
	CHECK_EQ(int(buf[2]), 3);
}

// Feeds packets between two channels over a lossy, duplicating in-memory link.
static void pump(ReliableChannel &from, ReliableChannel &to, double now, std::mt19937 &rng, double drop, double dup,
				 std::vector<Delivered> &delivered)
{
	std::vector<std::vector<uint8_t>> packets;
	from.buildOutgoing(now, packets);
	std::uniform_real_distribution<double> u(0, 1);
	for (auto &p : packets)
	{
		int copies = u(rng) < drop ? 0 : (u(rng) < dup ? 2 : 1);
		for (int c = 0; c < copies; ++c)
		{
			ByteReader r(p.data(), p.size());
			PacketHeader h;
			CHECK(readHeader(r, h));
			to.onReceive(h, r, delivered);
		}
	}
}

TEST(reliable_delivers_once_under_loss)
{
	ReliableChannel a, b;
	for (uint32_t i = 0; i < 100; ++i)
	{
		ByteWriter w;
		w.u32(i);
		a.queueReliable(MsgType::LobbyState, w.data());
	}
	std::mt19937 rng(1234);
	std::vector<Delivered> gotB, gotA;
	for (double t = 0; t < 5.0; t += 0.01)
	{
		pump(a, b, t, rng, 0.2, 0.1, gotB);
		pump(b, a, t, rng, 0.2, 0.1, gotA);
	}
	CHECK_EQ(gotB.size(), 100u);
	bool inOrder = true;
	for (size_t i = 0; i < gotB.size(); ++i)
	{
		ByteReader r(gotB[i].payload.data(), gotB[i].payload.size());
		uint32_t v = 0;
		r.u32(v);
		inOrder = inOrder && v == i && gotB[i].type == MsgType::LobbyState;
	}
	CHECK(inOrder);
	bool onlyAcks = true; // B only ever sends ack-only Heartbeats back
	for (auto &d : gotA)
		onlyAcks = onlyAcks && d.type == MsgType::Heartbeat;
	CHECK(onlyAcks);
	CHECK(!a.failed());
	CHECK_EQ(a.pendingCount(), 0u);
}

TEST(reliable_marks_failed_after_50_tries)
{
	ReliableChannel a, b;
	a.queueReliable(MsgType::Leave, {});
	std::mt19937 rng(7);
	std::vector<Delivered> got;
	for (double t = 0; t < 10.0 && !a.failed(); t += 0.01)
		pump(a, b, t, rng, 1.0, 0.0, got);
	CHECK(a.failed());
}

TEST(unreliable_carries_acks)
{
	ReliableChannel a, b;
	a.queueReliable(MsgType::JoinAccept, {5});
	std::mt19937 rng(3);
	std::vector<Delivered> got;
	pump(a, b, 0.0, rng, 0.0, 0.0, got);
	CHECK_EQ(got.size(), 1u);
	auto pkt = b.wrapUnreliable(MsgType::Heartbeat, {});
	ByteReader r(pkt.data(), pkt.size());
	PacketHeader h;
	CHECK(readHeader(r, h));
	std::vector<Delivered> none;
	a.onReceive(h, r, none);
	CHECK_EQ(a.pendingCount(), 0u);
	CHECK_EQ(none.size(), 1u); // the unreliable Heartbeat itself is delivered
	CHECK(none[0].type == MsgType::Heartbeat);
}

static bool hasAddr(const std::vector<NetAddr> &v, uint32_t ip)
{
	for (auto &a : v)
		if (a.ip == ip)
			return true;
	return false;
}

static uint16_t testPort(int offset)
{
	return uint16_t(47900 + (getpid() % 200) * 4 + offset);
}

TEST(discovery_targets_include_gateway_and_subnet_broadcast)
{
	auto t = discoveryTargets({{ipv4(192, 168, 43, 57), ipv4(255, 255, 255, 0)}}, 47800);
	CHECK(hasAddr(t, ipv4(255, 255, 255, 255)));
	CHECK(hasAddr(t, ipv4(192, 168, 43, 255)));
	CHECK(hasAddr(t, ipv4(192, 168, 43, 1)));
	for (auto &a : t)
		CHECK_EQ(a.port, 47800);
}

TEST(finder_finds_host_on_loopback)
{
	const uint16_t port = testPort(0);
	BeaconResponder host;
	CHECK(host.start(Beacon{"K7QX", "Host", 1, kMaxPlayers, 47801}, port));
	RoomFinder finder;
	DiscoveryOptions opts;
	opts.port = port;
	opts.overrideTargets = {NetAddr{ipv4(127, 0, 0, 1), port}};
	CHECK(finder.start("K7QX", 0.0, opts));
	double now = 0;
	for (int i = 0; i < 200 && finder.state() == RoomFinder::Searching; ++i)
	{
		now += 0.01;
		finder.update(now);
		host.update();
		sleepMs(2);
	}
	CHECK(finder.state() == RoomFinder::Found);
	CHECK_EQ(finder.hostAddr().port, 47801);
	CHECK_EQ(finder.hostAddr().ip, ipv4(127, 0, 0, 1));
	CHECK_EQ(finder.beacon().hostName, std::string("Host"));
}

TEST(finder_ignores_other_codes_and_times_out)
{
	const uint16_t port = testPort(1);
	BeaconResponder host;
	CHECK(host.start(Beacon{"AAAA", "Other", 1, kMaxPlayers, 47801}, port));
	RoomFinder finder;
	DiscoveryOptions opts;
	opts.port = port;
	opts.overrideTargets = {NetAddr{ipv4(127, 0, 0, 1), port}};
	CHECK(finder.start("K7QX", 0.0, opts));
	double now = 0;
	for (int i = 0; i < 600 && finder.state() == RoomFinder::Searching; ++i)
	{
		now += 0.01;
		finder.update(now);
		host.update();
		if (i % 20 == 0)
			sleepMs(1);
	}
	CHECK(finder.state() == RoomFinder::NotFound);
	CHECK(now >= 5.0);
}

int main()
{
	int failed = 0;
	for (auto &c : testkit::registry())
	{
		testkit::currentFailed() = false;
		c.fn();
		if (testkit::currentFailed())
		{
			std::printf("FAIL %s\n", c.name);
			++failed;
		}
		else
			std::printf("PASS %s\n", c.name);
	}
	std::printf("%d test(s), %d failed\n", (int)testkit::registry().size(), failed);
	(void)sleepMs;
	return failed ? 1 : 0;
}
