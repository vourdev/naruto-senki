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
#include "Online/Battle/RemoteController.h"
#include "Online/Battle/SnapshotAssembler.h"
#include "Online/Battle/UnitMirror.h"
#include "Utils/QrCode.h"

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

TEST(reliable_survives_short_dropout_then_gives_up)
{
	ReliableChannel a, b;
	a.queueReliable(MsgType::Leave, {});
	std::mt19937 rng(7);
	std::vector<Delivered> got;
	double t = 0;
	for (; t < 10.0 && !a.failed(); t += 0.01) // a hotspot dropout of 10 s is not fatal
		pump(a, b, t, rng, 1.0, 0.0, got);
	CHECK(!a.failed());
	for (; t < 20.0 && !a.failed(); t += 0.01)
		pump(a, b, t, rng, 1.0, 0.0, got);
	CHECK(a.failed());
	CHECK(t > ReliableChannel::kGiveUpSec);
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
	for (int i = 0; i < 1100 && finder.state() == RoomFinder::Searching; ++i)
	{
		now += 0.01;
		finder.update(now);
		host.update();
		if (i % 20 == 0)
			sleepMs(1);
	}
	CHECK(finder.state() == RoomFinder::NotFound);
	CHECK(now >= opts.timeout);
}

TEST(lobby_mode_rules)
{
	// Host chooses mode (2v2..4v4); 1v1 is rejected, the room is full at 8 players,
	// and leaving preserves the host's chosen mode.
	Lobby l;
	CHECK_EQ(l.addPlayer("H", true), 0);
	CHECK_EQ(l.snapshot().mode, ModeDeathmatch);
	CHECK_EQ(l.addPlayer("A", false), 1);
	CHECK_EQ(l.snapshot().mode, ModeDeathmatch);
	CHECK(!l.setMode(ModeOneVsOne, 5)); // 1v1 is below minimum 2v2
	CHECK(l.setMode(ModeClassic, 5));     // host switches 2 players -> 3v3
	CHECK_EQ(l.snapshot().mode, ModeClassic);
	CHECK_EQ(l.snapshot().mapId, 5);
	CHECK(l.setMode(ModeFourVsFour, 5)); // host switches 2 players -> 4v4
	CHECK_EQ(l.snapshot().mode, ModeFourVsFour);
	CHECK(!l.setMode(ModeClassic, 99)); // invalid map
	l.addPlayer("B", false);
	l.addPlayer("C", false);
	l.addPlayer("D", false);
	l.addPlayer("E", false);
	l.addPlayer("F", false);
	l.addPlayer("G", false);
	CHECK_EQ(l.snapshot().mode, ModeFourVsFour); // 8 players fit 4v4
	CHECK(!l.setMode(ModeDeathmatch, 5));        // 8 players cannot shrink into 2v2
	CHECK_EQ(l.snapshot().slots.size(), size_t(kMaxPlayers));
	CHECK_EQ(l.addPlayer("I", false), kNoPlayer); // 4 VS 4 is the largest mode: room full at 8
	const uint32_t rev = l.snapshot().rev;
	l.removePlayer(2);
	l.removePlayer(3);
	CHECK(l.snapshot().rev > rev);
	CHECK_EQ(l.snapshot().mode, ModeFourVsFour); // preserves host mode on leave
	CHECK(l.setMode(ModeClassic, 5));            // now 6 players: host may shrink to 3v3
	CHECK_EQ(l.addPlayer("L", false), 2);        // lowest free id is reused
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
	for (int i = 0; i < kMaxPlayers - 1; ++i)
		rig.addClient("P" + std::to_string(i));
	rig.step(1.8);
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), size_t(kMaxPlayers));
	auto &late = rig.addClient("Late");
	rig.step(1.5);
	std::vector<ClientEvent> ev;
	drain(late, ev);
	bool rejectedFull = false;
	for (auto &e : ev)
		rejectedFull = rejectedFull || (e.type == ClientEvent::Rejected && e.reason == uint8_t(RejectReason::Full));
	CHECK(rejectedFull);
	CHECK_EQ(rig.host.lobby().snapshot().slots.size(), size_t(kMaxPlayers));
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
	CHECK_EQ(c.lobby().mode, ModeDeathmatch);
	CHECK(rig.host.setMode(ModeFourVsFour, 5));
	rig.step(0.5);
	CHECK_EQ(c.lobby().mode, ModeFourVsFour);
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

TEST(match_timeout_keeps_a_briefly_silent_joiner)
{
	Rig rig(65);
	CHECK(rig.host.start("Host", 6, rig.opts));
	rig.addClient("Ani");
	rig.step(1.0);
	std::vector<std::string> pool = {"A", "B", "C"};
	CHECK(rig.host.startSelect(3u, true, false, pool));
	rig.step(0.5);
	std::vector<HostEvent> ev;
	drain(rig.host, ev);
	rig.step(8.0, true, 0); // hotspot dropout longer than the lobby timeout
	drain(rig.host, ev);
	CHECK(!sawEvent(ev, HostEvent::PlayerTimedOut));
	rig.step(rig.opts.matchTimeout, true, 0);
	drain(rig.host, ev);
	CHECK(sawEvent(ev, HostEvent::PlayerTimedOut));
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
	gb.mode = ModeFourVsFour;
	gb.teamSize = kMaxTeamSize;
	gb.mapId = 12;
	gb.enemyGuardian = true;
	gb.teamGuardian = true;
	for (uint8_t i = 0; i < kMaxSlots; ++i)
		gb.lineup.push_back({i, i < 4 ? i : kNoPlayer, uint8_t(i % 2), "N" + std::to_string(i), "NarutoKuramaLink", true});
	auto gBytes = toBytes(gb);
	GoBattle gb2;
	CHECK(fromBytes(gBytes, gb2));
	CHECK_EQ(gb2.lineup.size(), size_t(kMaxSlots));
	CHECK_EQ(gb2.teamSize, kMaxTeamSize);
	CHECK(gb2.enemyGuardian && gb2.teamGuardian);

	BattleSnapshot snap;
	snap.tick = 1440;
	snap.gameSeconds = 325;
	snap.konohaKills = 14;
	snap.akatsukiKills = 9;
	for (uint8_t i = 0; i < kMaxSlots; ++i)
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
	CHECK_EQ(snap2.heroes.size(), size_t(kMaxSlots));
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
	CHECK(rig.host.setMode(ModeDeathmatch, 4)); // 2v2: 2 humans + 2 COMs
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

	CHECK_EQ(rig.host.selectState().slots.size(), 4u);
	// Slots 0,1 = Host, Ani (Konoha teammates); Slots 2,3 = COMs (Akatsuki, chosen by host)
	CHECK(rig.host.pickHero(0, "NarutoKuramaLink", 0));
	CHECK(rig.host.pickHero(2, "Sai", 0));
	CHECK(rig.host.pickHero(3, "Lee", 0));
	CHECK(c.sendPickHero(1, "Kakashi"));
	rig.step(0.4);
	CHECK(c.sendSelectReady(true));
	rig.step(0.3);
	CHECK(rig.host.setSelectReady(true, 0));
	rig.step(0.5);

	CHECK(rig.host.phase() == HostSession::Phase::Loading);
	CHECK_EQ(c.goBattleConfig().lineup.size(), 4u);
	CHECK_EQ(c.goBattleConfig().lineup[1].hero, std::string("Kakashi"));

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

// Stage 3: sync fixes (split snapshots, surrender, MatchEnd, teams, presses)

static BattleSnapshot worstCaseSnapshot(size_t flogCount, size_t unitCount)
{
	BattleSnapshot snap;
	snap.tick = 0x0FFFFFFFu; // 4-byte varint
	snap.gameSeconds = 65535;
	snap.konohaKills = 999;
	snap.akatsukiKills = 999;
	for (uint8_t i = 0; i < kMaxSlots; ++i)
	{
		HeroSnap h;
		h.slotIndex = i;
		h.x = 3100.0f; // widest quantized coordinates the maps use
		h.y = -400.0f;
		h.hp = h.maxHp = 0x0FFFFFFFu;
		h.ckr = h.ckr2 = h.coin = 0x0FFFFFFFu;
		h.lv = 6;
		h.state = 11;
		h.flags = 0xFFFF;
		h.actionSeq = 0xFFFF;
		h.nAttackSeq = 255;
		h.killNum = h.deadNum = h.flogNum = h.rebornSec = 255;
		h.gears[0] = h.gears[1] = h.gears[2] = 11;
		snap.heroes.push_back(h);
	}
	for (uint8_t i = 0; i < 16; ++i)
		snap.towers.push_back({i, 0x0FFFFFFFu, 0x0FFFFFFFu, false});
	for (size_t i = 0; i < flogCount; ++i)
		snap.flogs.push_back({uint16_t(60000 + i), uint8_t(i & 1), 3100.0f, -400.0f, 0x0FFFFFFFu, 0x0FFFFFFFu, 11, true});
	for (size_t i = 0; i < unitCount; ++i)
	{
		UnitSnap u;
		u.unitId = uint16_t(50000 + i);
		u.ownerSlot = uint8_t(i % 10);
		u.kind = uint8_t(i % 4);
		u.group = uint8_t(i & 1);
		u.name = "ThirdKazekagePuppetX" + std::to_string(i); // longer than any unit XML name
		u.action = 8;
		u.actionSeq = 255;
		u.x = 3100.0f;
		u.y = -400.0f;
		u.hp = u.maxHp = 0x0FFFFFFFu;
		u.state = 6;
		u.flipX = true;
		snap.units.push_back(u);
	}
	return snap;
}

TEST(snapshot_worst_case_splits_under_mtu_and_reassembles)
{
	// 10 heroes, 16 towers, two full waves per side alive on both lanes, 40 clones/summons/
	// puppets/guardians with their names and actions
	const BattleSnapshot full = worstCaseSnapshot(120, 40);
	bool truncated = true;
	const auto packets = HostSession::buildSnapshotPackets(full, &truncated);
	CHECK(!truncated);
	CHECK(packets.size() > 1);
	CHECK(packets.size() <= kMaxSnapshotParts);

	SnapshotAssembler asm1;
	SnapshotFrame frame;
	size_t heroes = 0, towers = 0, flogs = 0, units = 0, completes = 0;
	for (const auto &pkt : packets)
	{
		CHECK(pkt.size() <= kMaxPacket);
		ByteReader r(pkt.data(), pkt.size());
		PacketHeader h;
		CHECK(readHeader(r, h));
		CHECK_EQ(h.type, uint8_t(MsgType::BattleSnapshot));
		BattleSnapshot part;
		CHECK(decode(r, part));
		CHECK_EQ(r.remaining(), 0u);
		heroes += part.heroes.size();
		towers += part.towers.size();
		flogs += part.flogs.size();
		units += part.units.size();
		if (asm1.add(part, frame) == SnapshotAssembler::Result::Complete)
			++completes;
	}
	CHECK_EQ(heroes, size_t(kMaxSlots));
	CHECK_EQ(towers, 16u);
	CHECK_EQ(flogs, 120u);
	CHECK_EQ(units, 40u);
	CHECK_EQ(completes, 1u);
	CHECK_EQ(frame.flogIds.size(), 120u);
	CHECK_EQ(frame.unitIds.size(), 40u);

	// an encoder must refuse an unsplit oversize snapshot instead of truncating it on the wire
	ByteWriter w;
	CHECK(!encode(worstCaseSnapshot(300, 0), w));

	// a minion count past kMaxSnapshotParts parts is reported, never sent oversize
	bool cut = false;
	const auto huge = HostSession::buildSnapshotPackets(worstCaseSnapshot(2000, 0), &cut);
	CHECK(cut);
	CHECK(huge.size() <= kMaxSnapshotParts);
	for (const auto &pkt : huge)
		CHECK(pkt.size() <= kMaxPacket);
}

TEST(snapshot_assembler_needs_every_part_before_sweeping)
{
	const auto parts = splitSnapshot(worstCaseSnapshot(120, 0));
	CHECK(parts.size() >= 2);
	SnapshotAssembler a;
	SnapshotFrame f;
	// part 1 of the tick lost: never Complete, so the joiner must not remove anything
	for (size_t i = 0; i < parts.size(); ++i)
		if (i != 1)
			CHECK(a.add(parts[i], f) != SnapshotAssembler::Result::Complete);
	// duplicate part = stale
	CHECK(a.add(parts[0], f) == SnapshotAssembler::Result::Stale);

	// next tick arrives out of order: completes once all its parts are in
	auto next = parts;
	for (auto &p : next)
		p.tick += 1;
	SnapshotAssembler::Result last = SnapshotAssembler::Result::Stale;
	for (size_t i = next.size(); i-- > 0;)
		last = a.add(next[i], f);
	CHECK(last == SnapshotAssembler::Result::Complete);
	CHECK_EQ(f.tick, parts[0].tick + 1);
	CHECK_EQ(f.flogIds.size(), 120u);
	// a late part of the older tick is ignored
	CHECK(a.add(parts[1], f) == SnapshotAssembler::Result::Stale);
}

// Drives host + clients through Select and Loading into Battle. Returns false if any step stalls.
static bool reachBattle(Rig &rig)
{
	std::vector<std::string> pool = {"NarutoKuramaLink", "Sakura", "Sai", "Kakashi", "Lee", "Neji", "Guy",
									 "Gaara", "Kiba", "Shino", "Hinata", "Tenten"};
	if (!rig.host.startSelect(4242u, true, false, pool))
		return false;
	rig.step(0.4);
	for (const auto &s : rig.host.selectState().slots)
		if (s.playerId == 0 || s.playerId == kNoPlayer)
			rig.host.pickHero(s.slotIndex, "Hero" + std::to_string(s.slotIndex), 0);
	for (auto &c : rig.clients)
		for (const auto &s : c->selectState().slots)
			if (s.playerId == c->myId())
				c->sendPickHero(s.slotIndex, "Pick" + std::to_string(s.slotIndex));
	rig.step(0.4);
	for (auto &c : rig.clients)
		c->sendSelectReady(true);
	rig.host.setSelectReady(true, 0);
	rig.step(0.5);
	if (rig.host.phase() != HostSession::Phase::Loading)
		return false;
	for (auto &c : rig.clients)
		c->sendLoaded();
	rig.host.notifyLoaded(0);
	rig.step(0.5);
	return rig.host.phase() == HostSession::Phase::Battle;
}

static int lineupSlotOf(const GoBattle &gb, uint8_t playerId)
{
	for (const auto &s : gb.lineup)
		if (s.playerId == playerId)
			return int(s.slotIndex);
	return -1;
}

static size_t countEvents(const std::vector<BattleEvent> &evs, BattleEventKind kind)
{
	size_t n = 0;
	for (const auto &e : evs)
		n += e.kind == uint8_t(kind);
	return n;
}

TEST(teams_group_joiners_with_host_first)
{
	Rig rig(140);
	CHECK(rig.host.start("Host", 31, rig.opts));
	rig.addClient("Ani");
	rig.addClient("Bo");
	rig.step(1.0);
	CHECK(rig.host.setMode(ModeDeathmatch, 2)); // 3 humans in 2v2: 2 Konoha teammates + overflow Akatsuki + COM
	std::vector<std::string> pool = {"A", "B", "C", "D", "E"};
	CHECK(rig.host.startSelect(5u, true, false, pool));
	const auto &slots = rig.host.selectState().slots;
	CHECK_EQ(slots.size(), 4u);
	if (slots.size() == 4)
	{
		// lobby order Host, Ani, Bo -> Host+Ani on Konoha (group 0), Bo + COM on Akatsuki (group 1)
		CHECK_EQ(slots[0].playerId, 0);
		CHECK_EQ(slots[0].group, 0);
		CHECK_EQ(slots[1].playerId, rig.clients[0]->myId());
		CHECK_EQ(slots[1].group, 0);
		CHECK_EQ(slots[2].playerId, rig.clients[1]->myId());
		CHECK_EQ(slots[2].group, 1);
		CHECK_EQ(slots[3].playerId, kNoPlayer);
		CHECK_EQ(slots[3].group, 1);
		for (size_t i = 0; i < slots.size(); ++i)
			CHECK_EQ(slots[i].slotIndex, uint8_t(i));
	}

	// 2 humans in 3v3: both humans are teammates on Konoha, remaining 4 slots are COMs
	Rig rig2(144);
	CHECK(rig2.host.start("Host", 32, rig2.opts));
	rig2.addClient("Ani");
	rig2.step(1.0);
	CHECK(rig2.host.setMode(ModeClassic, 2));
	CHECK(rig2.host.startSelect(6u, true, false, pool));
	const auto &s2 = rig2.host.selectState().slots;
	CHECK_EQ(s2.size(), 6u);
	if (s2.size() == 6)
	{
		CHECK_EQ(s2[0].playerId, 0);
		CHECK_EQ(s2[0].group, 0);
		CHECK_EQ(s2[1].playerId, rig2.clients[0]->myId());
		CHECK_EQ(s2[1].group, 0);
		for (size_t i = 2; i < 6; ++i)
			CHECK_EQ(s2[i].playerId, kNoPlayer);
	}
}

TEST(surrender_hands_hero_to_com_on_host_and_peers)
{
	Rig rig(150);
	CHECK(rig.host.start("Host", 32, rig.opts));
	auto &c1 = rig.addClient("Ani");
	auto &c2 = rig.addClient("Bo");
	rig.step(1.0);
	CHECK(reachBattle(rig));
	const uint8_t id1 = c1.myId();
	const int slot1 = lineupSlotOf(rig.host.goBattleConfig(), id1);
	CHECK(slot1 >= 0);
	std::vector<HostEvent> hev;
	drain(rig.host, hev);
	c2.pollBattleEvents();

	CHECK(c1.surrender(rig.now));
	CHECK(!c1.active());
	rig.step(0.5);
	drain(rig.host, hev);
	CHECK(sawEvent(hev, HostEvent::PlayerSurrendered));
	CHECK_EQ(lineupSlotOf(rig.host.goBattleConfig(), id1), -1);
	if (slot1 >= 0)
		CHECK_EQ(rig.host.goBattleConfig().lineup[size_t(slot1)].playerId, kNoPlayer);

	const auto evs = c2.pollBattleEvents();
	CHECK_EQ(countEvents(evs, BattleEventKind::PlayerToCom), 1u); // Surrender then Leave: one conversion
	bool rightSlot = false;
	for (const auto &e : evs)
		rightSlot = rightSlot || (e.kind == uint8_t(BattleEventKind::PlayerToCom) && int(e.slotIndex) == slot1);
	CHECK(rightSlot);
}

TEST(match_end_is_sent_once_with_totals)
{
	Rig rig(160);
	CHECK(rig.host.start("Host", 33, rig.opts));
	auto &c = rig.addClient("Ani");
	rig.step(1.0);
	CHECK(reachBattle(rig));
	c.pollBattleEvents();
	CHECK(rig.host.finishMatch(true, 17, 9, 754));
	CHECK(!rig.host.finishMatch(false, 1, 1, 1));
	rig.step(0.5);
	const auto evs = c.pollBattleEvents();
	CHECK_EQ(countEvents(evs, BattleEventKind::MatchEnd), 1u);
	for (const auto &e : evs)
		if (e.kind == uint8_t(BattleEventKind::MatchEnd))
		{
			CHECK_EQ(e.flags, 1);
			CHECK_EQ(e.arg1, 17);
			CHECK_EQ(e.arg2, 9);
			CHECK_EQ(e.tick, 754u);
		}

	// MatchEnd immediately followed by the host leaving: the event is still delivered
	Rig rig2(165);
	CHECK(rig2.host.start("Host", 36, rig2.opts));
	auto &c2 = rig2.addClient("Ani");
	rig2.step(1.0);
	CHECK(reachBattle(rig2));
	c2.pollBattleEvents();
	CHECK(rig2.host.finishMatch(false, 3, 4, 100));
	rig2.host.update(rig2.now + 0.001); // flush the reliable MatchEnd
	rig2.host.stop(true);
	rig2.step(0.3, false);
	CHECK(!c2.active());
	CHECK_EQ(countEvents(c2.pollBattleEvents(), BattleEventKind::MatchEnd), 1u);
}

TEST(leaving_while_loading_updates_lineup_and_unblocks_barrier)
{
	Rig rig(170);
	CHECK(rig.host.start("Host", 34, rig.opts));
	auto &c1 = rig.addClient("Ani");
	auto &c2 = rig.addClient("Bo");
	rig.step(1.0);
	std::vector<std::string> pool = {"A", "B", "C", "D", "E", "F"};
	CHECK(rig.host.startSelect(9u, true, false, pool));
	rig.step(HostSession::kSelectTimeoutSec + 0.3); // timeout auto-picks for everyone
	CHECK(rig.host.phase() == HostSession::Phase::Loading);
	const uint8_t id1 = c1.myId();
	const int slot1 = lineupSlotOf(rig.host.goBattleConfig(), id1);
	CHECK(slot1 >= 0);
	rig.host.notifyLoaded(0);
	c2.sendLoaded();
	rig.step(0.3);
	CHECK(rig.host.phase() == HostSession::Phase::Loading); // still waiting for Ani
	c1.leave();
	rig.step(0.4);
	CHECK(rig.host.phase() == HostSession::Phase::Battle);
	if (slot1 >= 0)
		CHECK_EQ(rig.host.goBattleConfig().lineup[size_t(slot1)].playerId, kNoPlayer);
	CHECK_EQ(countEvents(c2.pollBattleEvents(), BattleEventKind::PlayerToCom), 1u);
}

TEST(load_timeout_tells_the_slow_player_why)
{
	Rig rig(180);
	CHECK(rig.host.start("Host", 35, rig.opts));
	auto &c = rig.addClient("Ani");
	rig.step(1.0);
	std::vector<std::string> pool = {"A", "B", "C"};
	CHECK(rig.host.startSelect(11u, true, false, pool));
	rig.step(HostSession::kSelectTimeoutSec + 0.3);
	CHECK(rig.host.phase() == HostSession::Phase::Loading);
	rig.host.notifyLoaded(0); // the joiner never reports loaded
	rig.step(HostSession::kLoadTimeoutSec + 0.5);
	CHECK(rig.host.phase() == HostSession::Phase::Battle);
	std::vector<ClientEvent> ev;
	drain(c, ev);
	bool kicked = false;
	for (auto &e : ev)
		kicked = kicked || (e.type == ClientEvent::Kicked && e.reason == uint8_t(KickReason::LoadTimeout));
	CHECK(kicked);
	CHECK(!c.active());
}

TEST(remote_controller_queues_every_press)
{
	RemoteController rc;
	// the joiner clears press bits after every sample: the same bit in consecutive samples = 2 taps
	rc.pushSamples({{1, 0, 0, kBtnSkill1}, {2, 0, 0, kBtnSkill1}, {3, 0, 0, uint16_t(kBtnSkill2 | kBtnNAttackClick)}},
				   1.0);
	rc.drainStep(1.0);
	// a redundant resend of the same ticks adds nothing
	rc.pushSamples({{2, 0, 0, kBtnSkill1}, {3, 0, 0, uint16_t(kBtnSkill2 | kBtnNAttackClick)}}, 1.01);
	rc.drainStep(1.01);
	std::vector<uint16_t> got;
	uint16_t b = 0;
	while (rc.popPress(b, 1.02))
		got.push_back(b);
	CHECK_EQ(got.size(), 4u);
	if (got.size() == 4)
	{
		CHECK_EQ(got[0], uint16_t(kBtnSkill1));
		CHECK_EQ(got[1], uint16_t(kBtnSkill1));
		CHECK_EQ(got[2], uint16_t(kBtnSkill2));
		CHECK_EQ(got[3], uint16_t(kBtnNAttackClick));
	}
	// presses older than kStaleSec are dropped; the held attack is never a press
	rc.pushSamples({{4, 0, 0, uint16_t(kBtnOugi1 | kBtnNAttackHold)}}, 2.0);
	rc.drainStep(2.0);
	CHECK(!rc.popPress(b, 2.0 + RemoteController::kStaleSec + 0.1));
	CHECK_EQ(rc.pendingPresses(), 0u);
}

TEST(reliable_channel_fails_instead_of_growing_unbounded)
{
	ReliableChannel ch;
	for (size_t i = 0; i < ReliableChannel::kMaxPending; ++i)
		ch.queueReliable(MsgType::BattleEvent, {1, 2, 3});
	CHECK(!ch.failed());
	CHECK_EQ(ch.pendingCount(), ReliableChannel::kMaxPending);
	ch.queueReliable(MsgType::BattleEvent, {1, 2, 3});
	CHECK(ch.failed());
	CHECK_EQ(ch.pendingCount(), 0u);
}

TEST(kicked_and_unit_snap_roundtrip)
{
	Kicked k{uint8_t(KickReason::LoadTimeout)}, k2;
	CHECK(fromBytes(toBytes(k), k2));
	CHECK_EQ(k2.reason, uint8_t(KickReason::LoadTimeout));
	UnitSnap u;
	u.unitId = 777;
	u.ownerSlot = 3;
	u.kind = uint8_t(UnitKind::Summon);
	u.group = 1;
	u.name = "Kurama";
	u.action = 7;
	u.actionSeq = 200;
	u.x = -12.0f;
	u.y = 96.0f;
	u.hp = 4000;
	u.maxHp = 9000;
	u.state = 3;
	u.flipX = true;
	UnitSnap u2;
	CHECK(fromBytes(toBytes(u), u2));
	CHECK_EQ(u2.unitId, 777);
	CHECK_EQ(u2.ownerSlot, 3);
	CHECK_EQ(u2.kind, uint8_t(UnitKind::Summon));
	CHECK_EQ(u2.group, 1);
	CHECK_EQ(u2.name, std::string("Kurama"));
	CHECK(u2.flipX);
	CHECK_EQ(u2.hp, 4000u);
	CHECK_EQ(u2.action, 7);
	CHECK_EQ(u2.actionSeq, 200);
	u.kind = uint8_t(UnitKind::Kugutsu);
	CHECK(fromBytes(toBytes(u), u2));
	CHECK_EQ(u2.kind, uint8_t(UnitKind::Kugutsu));
}

static UnitSnap unitSnap(uint16_t id, const std::string &name, uint8_t owner, UnitKind kind, float x, uint8_t seq)
{
	UnitSnap u;
	u.unitId = id;
	u.name = name;
	u.ownerSlot = owner;
	u.kind = uint8_t(kind);
	u.group = 0;
	u.x = x;
	u.y = 64.0f;
	u.action = 4; // SKILL1
	u.actionSeq = seq;
	return u;
}

TEST(unit_mirror_spawns_host_units_the_joiner_lacks)
{
	UnitMirror m;
	std::vector<UnitMirror::Local> locals;
	const std::vector<UnitSnap> snaps = {unitSnap(7, "Kurama", 2, UnitKind::Summon, 900.0f, 0)};
	// the puppet's own skill may still create it: wait kSpawnAfterSnaps snapshots first
	for (int i = 0; i < UnitMirror::kSpawnAfterSnaps; ++i)
	{
		const auto steps = m.plan(snaps, locals);
		CHECK(!steps[0].spawn);
		CHECK_EQ(steps[0].local, -1);
	}
	auto steps = m.plan(snaps, locals);
	CHECK(steps[0].spawn);
	m.onSpawned(snaps[0]);
	UnitMirror::Local spawned;
	spawned.boundId = 7;
	spawned.name = "Kurama";
	spawned.ownerSlot = 2;
	spawned.x = 900.0f;
	locals.push_back(spawned);
	steps = m.plan(snaps, locals);
	CHECK(!steps[0].spawn);
	CHECK_EQ(steps[0].local, 0);
	CHECK(!steps[0].replay); // spawn baseline: the counter it was created with is not replayed

	// a local copy with the right name/owner is bound instead of spawning a duplicate; a copy
	// owned by another hero or with another name is not
	UnitMirror m2;
	std::vector<UnitMirror::Local> locals2(3);
	locals2[0].name = "Kurama";
	locals2[0].ownerSlot = 5; // other owner
	locals2[1].name = "Centipede";
	locals2[1].ownerSlot = 2; // other unit
	locals2[2].name = "Kurama";
	locals2[2].ownerSlot = 2;
	locals2[2].x = 880.0f;
	steps = m2.plan(snaps, locals2);
	CHECK(!steps[0].spawn);
	CHECK(steps[0].bind);
	CHECK_EQ(steps[0].local, 2);
	CHECK_EQ(locals2[2].boundId, 7);

	// guardians spawn at once (GuardianSpawn is reliable: a missing one was lost)
	UnitMirror m3;
	std::vector<UnitMirror::Local> none;
	steps = m3.plan({unitSnap(9, "Han", 255, UnitKind::Guardian, 2800.0f, 0)}, none);
	CHECK(steps[0].spawn);

	// retain() forgets host units that are gone
	m.retain({});
	CHECK_EQ(m.trackedCount(), 0u);
}

TEST(unit_mirror_replays_every_action_counter_change)
{
	UnitMirror m;
	std::vector<UnitMirror::Local> locals(1);
	locals[0].name = "Kurama";
	locals[0].ownerSlot = 2;
	auto snap = unitSnap(7, "Kurama", 2, UnitKind::Summon, 0.0f, 254);
	auto steps = m.plan({snap}, locals);
	CHECK(steps[0].bind);
	CHECK(!steps[0].replay); // binding: its own animation already runs
	steps = m.plan({snap}, locals);
	CHECK(!steps[0].replay); // same counter: nothing new
	snap.actionSeq = 255;	 // same skill cast again: counter moves, so it replays
	steps = m.plan({snap}, locals);
	CHECK(steps[0].replay);
	snap.actionSeq = 0; // u8 wrap is a new cast too
	steps = m.plan({snap}, locals);
	CHECK(steps[0].replay);
	steps = m.plan({snap}, locals);
	CHECK(!steps[0].replay);
	locals[0].dead = true; // a dying copy is left alone
	snap.actionSeq = 1;
	steps = m.plan({snap}, locals);
	CHECK_EQ(steps[0].local, -1);
	CHECK(!steps[0].replay);
}

TEST(damage_batch_roundtrip)
{
	DamageBatch in;
	in.tick = 420;
	in.popups.push_back({1234.0f, 96.0f, 350u, 0, 1, 5});
	in.popups.push_back({1500.0f, 80.0f, 1280u, 2 | 0x04, 255, 255});
	const auto bytes = toBytes(in);
	DamageBatch out;
	CHECK(fromBytes(bytes, out));
	CHECK_EQ(out.tick, 420u);
	CHECK_EQ(out.popups.size(), 2u);
	CHECK_EQ(out.popups[0].value, 350u);
	CHECK_EQ(out.popups[0].style, 0u);
	CHECK_EQ(out.popups[0].attackerSlot, 1u);
	CHECK_EQ(out.popups[0].targetSlot, 5u);
	CHECK_EQ(out.popups[1].value, 1280u);
	CHECK_EQ(out.popups[1].style, uint8_t(2 | 0x04));
	CHECK_EQ(out.popups[1].attackerSlot, 255u);
	CHECK_EQ(out.popups[1].targetSlot, 255u);
}

TEST(wifi_qr_payload_escapes_and_uses_wpa)
{
	CHECK_EQ(qr::wifiPayload("NARSen;5G", "pa:ss"),
			 std::string("WIFI:T:WPA;S:NARSen\\;5G;P:pa\\:ss;H:false;;"));
	CHECK_EQ(qr::wifiPayload("Open", ""), std::string("WIFI:T:nopass;S:Open;;"));
}

TEST(wifi_qr_encode_has_valid_finders_and_format)
{
	std::vector<uint8_t> mod;
	int n = 0;
	CHECK(qr::encode("WIFI:T:WPA;S:NARSEN-1234;P:abcdefghij;H:false;;", mod, n));
	CHECK_EQ(n, 33); // version 4 for this payload
	CHECK_EQ(int(mod.size()), n * n);
	CHECK(mod[3 * n + 3]);   // finder centre dark
	CHECK(!mod[1 * n + 1]);  // light ring inside the finder
	CHECK(mod[0 * n + 1]); // top border of the finder is dark

	// The top-left format copy must decode to ECC level M with a valid BCH remainder.
	int bits = 0;
	for (int i = 0; i <= 5; ++i) bits |= (mod[i * n + 8] & 1) << i;
	bits |= (mod[7 * n + 8] & 1) << 6;
	bits |= (mod[8 * n + 8] & 1) << 7;
	bits |= (mod[8 * n + 7] & 1) << 8;
	for (int i = 9; i < 15; ++i) bits |= (mod[8 * n + (14 - i)] & 1) << i;
	const int format = bits ^ 0x5412;
	const int data = (format >> 10) & 0x1F;
	CHECK_EQ(data >> 3, 0); // ecc bits for level M
	int rem = data;
	for (int i = 0; i < 10; ++i) rem = (rem << 1) ^ ((rem >> 9) * 0x537);
	CHECK_EQ(format & 0x3FF, rem & 0x3FF);
}

TEST(wifi_qr_rejects_text_too_long)
{
	std::vector<uint8_t> mod;
	int n = 0;
	CHECK(!qr::encode(std::string(400, 'a'), mod, n));
	CHECK(mod.empty());
	CHECK_EQ(n, 0);
}

namespace
{
uint8_t qrGfMul(uint8_t x, uint8_t y)
{
	int z = 0;
	for (int i = 7; i >= 0; --i)
	{
		z = (z << 1) ^ ((z >> 7) * 0x11D);
		z ^= ((y >> i) & 1) * x;
	}
	return uint8_t(z);
}

std::vector<uint8_t> qrRsDivisor(int degree)
{
	std::vector<uint8_t> result(size_t(degree), 0);
	result[size_t(degree) - 1] = 1;
	uint8_t root = 1;
	for (int i = 0; i < degree; ++i)
	{
		for (int j = 0; j < degree; ++j)
		{
			result[size_t(j)] = qrGfMul(result[size_t(j)], root);
			if (j + 1 < degree)
				result[size_t(j)] ^= result[size_t(j) + 1];
		}
		root = qrGfMul(root, 0x02);
	}
	return result;
}

std::vector<uint8_t> qrRsRemainder(const std::vector<uint8_t> &data, const std::vector<uint8_t> &divisor)
{
	std::vector<uint8_t> result(divisor.size(), 0);
	for (uint8_t b : data)
	{
		const uint8_t factor = uint8_t(b ^ result[0]);
		result.erase(result.begin());
		result.push_back(0);
		for (size_t i = 0; i < divisor.size(); ++i)
			result[i] ^= qrGfMul(divisor[i], factor);
	}
	return result;
}
} // namespace

TEST(wifi_qr_codewords_keep_every_ecc_byte)
{
	// Regression: the block interleave used to skip each block's first ECC byte, which left
	// the symbol undecodable even though the finders and format bits looked right.
	std::vector<uint8_t> mod;
	int n = 0;
	CHECK(qr::encode("HELLO", mod, n));
	CHECK_EQ(n, 21);

	int mask = 0;
	{
		int bits = 0;
		for (int i = 0; i <= 5; ++i) bits |= (mod[i * n + 8] & 1) << i;
		bits |= (mod[7 * n + 8] & 1) << 6;
		bits |= (mod[8 * n + 8] & 1) << 7;
		bits |= (mod[8 * n + 7] & 1) << 8;
		for (int i = 9; i < 15; ++i) bits |= (mod[8 * n + (14 - i)] & 1) << i;
		mask = ((bits ^ 0x5412) >> 10) & 7;
	}

	std::vector<uint8_t> fn(size_t(n) * n, 0);
	auto mark = [&](int x, int y) {
		if (x >= 0 && y >= 0 && x < n && y < n) fn[size_t(y) * n + size_t(x)] = 1;
	};
	const int finders[3][2] = {{3, 3}, {n - 4, 3}, {3, n - 4}};
	for (auto &c : finders)
		for (int dy = -4; dy <= 4; ++dy)
			for (int dx = -4; dx <= 4; ++dx) mark(c[0] + dx, c[1] + dy);
	for (int i = 0; i < n; ++i) { mark(6, i); mark(i, 6); }
	for (int i = 0; i <= 5; ++i) mark(8, i);
	mark(8, 7); mark(8, 8); mark(7, 8);
	for (int i = 9; i < 15; ++i) mark(14 - i, 8);
	for (int i = 0; i < 8; ++i) mark(n - 1 - i, 8);
	for (int i = 8; i < 15; ++i) mark(8, n - 15 + i);
	mark(8, n - 8);

	auto maskBit = [](int m, int x, int y) {
		switch (m)
		{
		case 0: return (x + y) % 2 == 0;
		case 1: return y % 2 == 0;
		case 2: return x % 3 == 0;
		case 3: return (x + y) % 3 == 0;
		case 4: return (x / 3 + y / 2) % 2 == 0;
		case 5: return (x * y) % 2 + (x * y) % 3 == 0;
		case 6: return ((x * y) % 2 + (x * y) % 3) % 2 == 0;
		default: return ((x + y) % 2 + (x * y) % 3) % 2 == 0;
		}
	};

	std::vector<uint8_t> bits;
	for (int right = n - 1; right >= 1; right -= 2)
	{
		if (right == 6) right = 5;
		for (int vert = 0; vert < n; ++vert)
		{
			for (int j = 0; j < 2; ++j)
			{
				const int x = right - j;
				const bool upward = ((right + 1) & 2) == 0;
				const int y = upward ? n - 1 - vert : vert;
				if (!fn[size_t(y) * n + size_t(x)])
					bits.push_back(uint8_t(mod[size_t(y) * n + size_t(x)] ^ (maskBit(mask, x, y) ? 1 : 0)));
			}
		}
	}
	std::vector<uint8_t> cw;
	for (size_t i = 0; i + 7 < bits.size(); i += 8)
	{
		uint8_t b = 0;
		for (int k = 0; k < 8; ++k) b = uint8_t((b << 1) | bits[i + size_t(k)]);
		cw.push_back(b);
	}
	CHECK_EQ(cw.size(), 26u); // v1-M: 16 data + 10 ECC
	CHECK_EQ(cw[0], 0x40);    // 0100 mode + length 5 + 'H'
	CHECK_EQ(cw[6], 0xF0);
	const std::vector<uint8_t> data(cw.begin(), cw.begin() + 16);
	const std::vector<uint8_t> ecc(cw.begin() + 16, cw.end());
	CHECK(qrRsRemainder(data, qrRsDivisor(10)) == ecc);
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
