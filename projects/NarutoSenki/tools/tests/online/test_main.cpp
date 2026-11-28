// Online core tests: built and run by tools/tests/test_online_core.py
#include "TestKit.h"

#include "Online/Core/Log.h"
#include "Online/Proto/Messages.h"
#include "Online/Proto/Wire.h"
#include "Online/Session/RoomCode.h"
#include "Online/Session/Discovery.h"
#include "Online/Session/ClientSession.h"
#include "Online/Session/HostSession.h"
#include "Online/Session/Lobby.h"
#include "Online/Net/ReliableChannel.h"
#include "Online/Net/UdpSocket.h"

#include <memory>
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
	auto t = discoveryTargets({{ipv4(192, 168, 43, 57), ipv4(255, 255, 255, 0), "wlan0"}}, 47800);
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

TEST(lobby_mode_rules)
{
	Lobby l;
	CHECK_EQ(l.addPlayer("H", true), 0);
	CHECK_EQ(l.addPlayer("A", false), 1);
	CHECK(l.setMode(0, 1));
	CHECK_EQ(l.snapshot().mode, 0);
	CHECK(l.setMode(6, 1)); // 2 players: 2v2 (Deathmatch) is allowed
	CHECK_EQ(l.snapshot().mode, 6);
	l.addPlayer("B", false);
	CHECK_EQ(l.snapshot().mode, 6); // 3 players: 2v2 still allowed (max 4), 1v1 not allowed
	CHECK(!l.setMode(0, 1));
	CHECK(l.setMode(2, 5));
	CHECK(l.setMode(6, 5));
	CHECK(!l.setMode(7, 1));
	CHECK(!l.setMode(1, 99));
	l.addPlayer("C", false);
	CHECK(l.setMode(6, 5)); // 4 players: 2v2 still allowed
	l.addPlayer("D", false);
	CHECK_EQ(l.snapshot().mode, 1); // 5 players: 2v2 falls back to Classic (3v3)
	CHECK(!l.setMode(6, 5));
	// 5 players can also pick 4v4 (2) or 5v5 (10)
	CHECK(l.setMode(10, 1));
	for (int k = 0; k < 5; ++k)
		CHECK(l.addPlayer("X" + std::to_string(k), false) != kNoPlayer);
	CHECK_EQ(l.snapshot().slots.size(), 10u);
	CHECK(!l.setMode(2, 1)); // 10 players: 4v4 disallowed, only 5v5 allowed
	CHECK_EQ(l.addPlayer("E", false), 255);
	const uint32_t rev = l.snapshot().rev;
	l.removePlayer(2);
	CHECK(l.snapshot().rev > rev);
	CHECK_EQ(l.addPlayer("F", false), 2); // lowest free id is reused
	// Drop down to 8 players so 4v4 is valid, then add back to 9 -> auto-upscales to 5v5
	l.removePlayer(2);
	l.removePlayer(3);
	CHECK_EQ(l.snapshot().slots.size(), 8u);
	CHECK(l.setMode(2, 1));
	CHECK(l.addPlayer("G", false) != kNoPlayer);
	CHECK_EQ(l.snapshot().mode, 10); // 9 players forces 4v4 up to 5v5
}

// Loopback rig: one host and N clients on 127.0.0.1 with test ports and a fake clock.
struct Rig
{
	SessionOptions opts;
	HostSession host;
	std::vector<std::unique_ptr<ClientSession>> clients;
	double now = 0;

	explicit Rig(int portOffset)
	{
		opts.gamePort = testPort(portOffset);
		opts.discoveryPort = testPort(portOffset + 1);
		opts.discoveryTargets = {NetAddr{ipv4(127, 0, 0, 1), opts.discoveryPort}};
	}
	ClientSession &addClient(const std::string &name, uint8_t protoVersion = kProtocolVersion)
	{
		clients.emplace_back(new ClientSession());
		SessionOptions o = opts;
		o.protoVersion = protoVersion;
		clients.back()->join(host.code(), name, now, o);
		return *clients.back();
	}
	void step(double seconds, bool hostRuns = true, int frozenClient = -1)
	{
		for (double t = 0; t < seconds; t += 0.01)
		{
			now += 0.01;
			if (hostRuns)
				host.update(now);
			for (size_t i = 0; i < clients.size(); ++i)
				if (int(i) != frozenClient)
					clients[i]->update(now);
			sleepMs(1);
		}
	}
};

template <typename E>
static bool sawEvent(std::vector<E> &log, typename E::Type type)
{
	for (auto &e : log)
		if (e.type == type)
			return true;
	return false;
}

static void drain(ClientSession &c, std::vector<ClientEvent> &log)
{
	for (auto &e : c.pollEvents())
		log.push_back(e);
}

static void drain(HostSession &h, std::vector<HostEvent> &log)
{
	for (auto &e : h.pollEvents())
		log.push_back(e);
}

TEST(join_flow_shows_both_players)
{
	Rig rig(10);
	CHECK(rig.host.start("Host", 42, rig.opts));
	auto &c = rig.addClient("Ani");
	rig.step(1.5);
	std::vector<ClientEvent> ev;
	drain(c, ev);
	CHECK(sawEvent(ev, ClientEvent::Joined));
	CHECK_EQ(c.lobby().slots.size(), 2u);
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), 2u);
	CHECK_EQ(c.myId(), 1);
	bool names = c.lobby().slots.size() == 2 && c.lobby().slots[0].name == "Host" && c.lobby().slots[1].name == "Ani";
	CHECK(names);
}

TEST(join_rejected_when_full)
{
	Rig rig(20);
	CHECK(rig.host.start("Host", 1, rig.opts));
	for (int i = 0; i < 9; ++i)
		rig.addClient("P" + std::to_string(i));
	rig.step(1.8);
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), 10u);
	auto &late = rig.addClient("Late");
	rig.step(1.5);
	std::vector<ClientEvent> ev;
	drain(late, ev);
	bool rejectedFull = false;
	for (auto &e : ev)
		rejectedFull = rejectedFull || (e.type == ClientEvent::Rejected && e.reason == uint8_t(RejectReason::Full));
	CHECK(rejectedFull);
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), 10u);
}

TEST(join_rejected_on_version_mismatch)
{
	Rig rig(30);
	CHECK(rig.host.start("Host", 2, rig.opts));
	auto &old = rig.addClient("Old", 99);
	rig.step(1.5);
	std::vector<ClientEvent> ev;
	drain(old, ev);
	bool rejectedVersion = false;
	for (auto &e : ev)
		rejectedVersion = rejectedVersion || (e.type == ClientEvent::Rejected && e.reason == uint8_t(RejectReason::Version));
	CHECK(rejectedVersion);
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), 1u);
}

TEST(host_mode_change_reaches_clients)
{
	Rig rig(40);
	CHECK(rig.host.start("Host", 3, rig.opts));
	auto &c = rig.addClient("Ani");
	rig.step(1.0);
	CHECK(rig.host.setMode(2, 5));
	rig.step(0.5);
	CHECK_EQ(c.lobby().mode, 2);
	CHECK_EQ(c.lobby().mapId, 5);
}

TEST(peer_timeout_removes_player)
{
	Rig rig(50);
	CHECK(rig.host.start("Host", 4, rig.opts));
	rig.addClient("Ani");
	rig.step(1.0);
	std::vector<HostEvent> ev;
	drain(rig.host, ev);
	rig.step(5.5, true, 0); // client 0 stops sending
	drain(rig.host, ev);
	CHECK(sawEvent(ev, HostEvent::PlayerTimedOut));
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), 1u);
}

TEST(client_reports_host_lost)
{
	Rig rig(60);
	CHECK(rig.host.start("Host", 5, rig.opts));
	auto &c = rig.addClient("Ani");
	rig.step(1.0);
	rig.host.stop(false); // crash: no Leave
	rig.step(5.5, false);
	std::vector<ClientEvent> ev;
	drain(c, ev);
	CHECK(sawEvent(ev, ClientEvent::HostLost));
}

TEST(host_leave_is_immediate_for_clients)
{
	Rig rig(70);
	CHECK(rig.host.start("Host", 6, rig.opts));
	auto &c = rig.addClient("Ani");
	rig.step(1.0);
	rig.host.stop(true);
	rig.step(0.5, false);
	std::vector<ClientEvent> ev;
	drain(c, ev);
	CHECK(sawEvent(ev, ClientEvent::HostLost));
}

TEST(leave_is_immediate)
{
	Rig rig(80);
	CHECK(rig.host.start("Host", 7, rig.opts));
	auto &c = rig.addClient("Ani");
	rig.step(1.0);
	c.leave();
	rig.step(0.5);
	std::vector<HostEvent> ev;
	drain(rig.host, ev);
	CHECK(sawEvent(ev, HostEvent::PlayerLeft));
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), 1u);
}

TEST(discovery_targets_use_real_gateway)
{
	// Android 11+ hotspots use a random host suffix: the DHCP gateway must be probed, not x.x.x.1
	auto t = discoveryTargets({{ipv4(192, 168, 135, 57), ipv4(255, 255, 255, 0), "wlan0"}}, 47800, {ipv4(192, 168, 135, 94)});
	CHECK(hasAddr(t, ipv4(192, 168, 135, 94)));
}

TEST(discovery_skips_non_private_interfaces)
{
	// cellular (CGNAT 100.64/10 or public) must not receive subnet broadcasts / gateway probes
	auto t = discoveryTargets({{ipv4(100, 72, 10, 5), ipv4(255, 255, 255, 0), "wlan0"}, {ipv4(10, 0, 0, 7), ipv4(255, 255, 255, 0), "wlan0"}}, 47800);
	CHECK(!hasAddr(t, ipv4(100, 72, 10, 255)));
	CHECK(!hasAddr(t, ipv4(100, 72, 10, 1)));
	CHECK(hasAddr(t, ipv4(10, 0, 0, 255)));
}

TEST(sweep_targets_cover_private_slash24)
{
	auto t = sweepTargets({{ipv4(192, 168, 43, 57), ipv4(255, 255, 255, 0), "wlan0"}, {ipv4(100, 72, 10, 5), ipv4(255, 255, 255, 0), "wlan0"}}, 47800);
	CHECK_EQ(t.size(), 253u); // .1-.254 minus our own address, cellular skipped
	CHECK(hasAddr(t, ipv4(192, 168, 43, 94)));
	CHECK(!hasAddr(t, ipv4(192, 168, 43, 57)));
}

TEST(lan_address_prefers_private_wifi)
{
	std::vector<IfaceInfo> ifs = {{ipv4(100, 72, 10, 5), ipv4(255, 255, 255, 0), "rmnet_data0"},
								  {ipv4(192, 168, 43, 57), ipv4(255, 255, 255, 0), "wlan0"}};
	CHECK_EQ(pickLanAddress(ifs), ipv4(192, 168, 43, 57));
	std::vector<IfaceInfo> ap = {{ipv4(10, 20, 0, 3), ipv4(255, 0, 0, 0), "rmnet1"},
								 {ipv4(192, 168, 135, 94), ipv4(255, 255, 255, 0), "swlan0"}};
	CHECK_EQ(pickLanAddress(ap), ipv4(192, 168, 135, 94));
	CHECK_EQ(pickLanAddress({}), 0u);
}

TEST(finder_sweeps_after_quick_probes_fail)
{
	RoomFinder f;
	DiscoveryOptions o;
	o.port = testPort(90);
	o.overrideTargets = {NetAddr{ipv4(127, 0, 0, 1), o.port}};
	o.sweepTargets = {NetAddr{ipv4(127, 0, 0, 1), uint16_t(o.port + 1)}};
	BeaconResponder host;
	CHECK(host.start(Beacon{"K7QX", "Host", 1, kMaxPlayers, 47801}, uint16_t(o.port + 1))); // only reachable by the sweep
	CHECK(f.start("K7QX", 0.0, o));
	double now = 0;
	for (int i = 0; i < 400 && f.state() == RoomFinder::Searching; ++i)
	{
		now += 0.01;
		f.update(now);
		host.update();
		if (i % 10 == 0)
			sleepMs(1);
	}
	CHECK(f.state() == RoomFinder::Found);
	CHECK(now >= 1.5); // sweep starts after the quick probes had their chance
}

TEST(reliable_wraps_cleanly_across_65535)
{
	ReliableChannel a, b;
	a.seedSeqForTest(65520, 65520);
	b.seedSeqForTest(65520, 65520);
	for (uint32_t i = 0; i < 80; ++i)
	{
		ByteWriter w;
		w.u32(i);
		a.queueReliable(MsgType::BattleEvent, w.data());
	}
	std::mt19937 rng(9876);
	std::vector<Delivered> gotB, gotA;
	for (double t = 0; t < 8.0; t += 0.01)
	{
		pump(a, b, t, rng, 0.25, 0.15, gotB);
		pump(b, a, t, rng, 0.25, 0.15, gotA);
	}
	CHECK_EQ(gotB.size(), 80u);
	bool inOrder = true;
	for (size_t i = 0; i < gotB.size(); ++i)
	{
		ByteReader r(gotB[i].payload.data(), gotB[i].payload.size());
		uint32_t v = 0;
		r.u32(v);
		inOrder = inOrder && v == i;
	}
	CHECK(inOrder);
	CHECK(!a.failed());
	CHECK_EQ(a.pendingCount(), 0u);
}

TEST(stage2_messages_roundtrip_and_snapshot_fits_mtu)
{
	GoBattle gb;
	gb.seed = 0x12345678u;
	gb.mode = ModeFiveVsFive;
	gb.teamSize = 5;
	gb.mapId = 12;
	gb.enemyGuardian = true;
	gb.teamGuardian = true;
	for (uint8_t i = 0; i < 10; ++i)
		gb.lineup.push_back({i, i < 4 ? i : kNoPlayer, uint8_t(i % 2), "N" + std::to_string(i), "NarutoKuramaLink", true});
	auto gBytes = toBytes(gb);
	GoBattle gb2;
	CHECK(fromBytes(gBytes, gb2));
	CHECK_EQ(gb2.lineup.size(), 10u);
	CHECK_EQ(gb2.teamSize, 5);
	CHECK(gb2.enemyGuardian && gb2.teamGuardian);

	BattleSnapshot snap;
	snap.tick = 1440;
	snap.gameSeconds = 325;
	snap.konohaKills = 14;
	snap.akatsukiKills = 9;
	for (uint8_t i = 0; i < 10; ++i)
	{
		HeroSnap h;
		h.slotIndex = i;
		h.x = 1200.0f + i * 25.0f;
		h.y = 64.0f;
		h.hp = 6500;
		h.maxHp = 8000;
		h.ckr = 25000;
		h.ckr2 = 12000;
		h.coin = 3450;
		h.lv = 5;
		h.state = 2;
		h.flags = 0x07;
		h.gears[0] = 1;
		snap.heroes.push_back(h);
	}
	for (uint8_t i = 0; i < 6; ++i)
		snap.towers.push_back({i, 30000, 50000, false});
	for (uint16_t i = 0; i < 12; ++i)
		snap.flogs.push_back({i, uint8_t(i & 1), 1500.0f, 80.0f, 900, 1000, 1, false});

	auto sBytes = toBytes(snap);
	CHECK(sBytes.size() < kMaxPacket - 32);
	BattleSnapshot snap2;
	CHECK(fromBytes(sBytes, snap2));
	CHECK_EQ(snap2.heroes.size(), 10u);
	CHECK_EQ(snap2.towers.size(), 6u);
	CHECK_EQ(snap2.flogs.size(), 12u);
	CHECK_EQ(snap2.konohaKills, 14);
}

TEST(start_select_rejects_late_join_and_completes_load_barrier)
{
	Rig rig(100);
	CHECK(rig.host.start("Host", 12, rig.opts));
	auto &c = rig.addClient("Ani");
	rig.step(1.0);
	CHECK(rig.host.setMode(ModeClassic, 4)); // 2 humans in 3v3 -> 4 COM slots for host
	std::vector<std::string> pool = {"NarutoKuramaLink", "Sakura", "Sai", "Kakashi", "Lee", "Neji", "Guy"};
	CHECK(rig.host.startSelect(777u, true, false, pool));
	rig.step(0.5);

	ClientSession late;
	CHECK(late.joinAddr(NetAddr{ipv4(127, 0, 0, 1), rig.opts.gamePort}, rig.host.code(), "Late", rig.now, rig.opts));
	for (int i = 0; i < 60; ++i)
	{
		rig.now += 0.01;
		rig.host.update(rig.now);
		late.update(rig.now);
		c.update(rig.now);
	}
	std::vector<ClientEvent> lateEv;
	drain(late, lateEv);
	bool rejectedStarted = false;
	for (auto &e : lateEv)
		rejectedStarted = rejectedStarted || (e.type == ClientEvent::Rejected && e.reason == uint8_t(RejectReason::Started));
	CHECK(rejectedStarted);

	CHECK_EQ(rig.host.selectState().slots.size(), 6u);
	// Slot 0 = Host, Slot 1 = Ani, Slots 2..5 = COM
	CHECK(rig.host.pickHero(0, "NarutoKuramaLink", 0));
	CHECK(c.sendPickHero(1, "Kakashi"));
	CHECK(rig.host.pickHero(2, "Sakura", 0));
	CHECK(rig.host.pickHero(3, "Sai", 0));
	CHECK(rig.host.pickHero(4, "Lee", 0));
	CHECK(rig.host.pickHero(5, "Neji", 0));
	rig.step(0.4);
	CHECK(c.sendSelectReady(true));
	rig.step(0.3);
	CHECK(rig.host.setSelectReady(true, 0));
	rig.step(0.5);

	CHECK(rig.host.phase() == HostSession::Phase::Loading);
	CHECK_EQ(c.goBattleConfig().lineup.size(), 6u);
	CHECK_EQ(c.goBattleConfig().lineup[5].hero, std::string("Neji"));

	CHECK(c.sendLoaded());
	rig.step(0.3);
	CHECK(rig.host.notifyLoaded(0));
	rig.step(0.4);
	CHECK(rig.host.phase() == HostSession::Phase::Battle);

	std::vector<ClientEvent> cEv;
	drain(c, cEv);
	CHECK(sawEvent(cEv, ClientEvent::SelectStarted));
	CHECK(sawEvent(cEv, ClientEvent::GoBattle));
	CHECK(sawEvent(cEv, ClientEvent::BeginMatch));
}

TEST(rejoin_with_same_client_id_dedups_ghost_slot)
{
	Rig rig(120);
	CHECK(rig.host.start("Host", 99, rig.opts));
	ClientSession c1;
	SessionOptions o1 = rig.opts;
	CHECK(c1.joinAddr(NetAddr{ipv4(127, 0, 0, 1), rig.opts.gamePort}, rig.host.code(), "Ani", rig.now, o1, 0xCAFEu));
	for (int i = 0; i < 40; ++i)
	{
		rig.now += 0.01;
		rig.host.update(rig.now);
		c1.update(rig.now);
	}
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), 2u);

	ClientSession c2;
	CHECK(c2.joinAddr(NetAddr{ipv4(127, 0, 0, 1), rig.opts.gamePort}, rig.host.code(), "AniNew", rig.now, o1, 0xCAFEu));
	for (int i = 0; i < 40; ++i)
	{
		rig.now += 0.01;
		rig.host.update(rig.now);
		c2.update(rig.now);
	}
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), 2u);
	CHECK_EQ(rig.host.lobby().snapshot().slots[1].name, std::string("AniNew"));
	c2.leave();
}

TEST(remote_controller_orders_inputs_and_drops_stale)
{
	RemoteController rc;
	rc.pushSamples({{10, 100, 0, kBtnSkill1}, {9, 50, 0, kBtnNAttackHold}}, 1.0);
	// At t=1.2s (<500ms), drains in tick order: tick 9 then tick 10
	DecodedStep s1 = rc.drainStep(1.2);
	CHECK(s1.hasInput);
	CHECK_EQ(rc.lastTick(), 10u);
	CHECK_EQ(s1.joyX, 100);
	CHECK((s1.edgePressed & kBtnSkill1) != 0);
	CHECK((s1.edgePressed & kBtnNAttackHold) != 0);

	// Stale samples (>500ms) are discarded
	rc.pushSamples({{11, -100, 0, kBtnSkill2}}, 1.0);
	DecodedStep s2 = rc.drainStep(1.7);
	CHECK(!s2.hasInput);
	CHECK_EQ(rc.lastTick(), 10u);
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
