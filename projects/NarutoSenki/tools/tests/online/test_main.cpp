// Online core tests: built and run by tools/tests/test_online_core.py
#include "TestKit.h"

#include "Online/Core/Log.h"
#include "Online/Proto/Messages.h"
#include "Online/Proto/Wire.h"
#include "Online/Session/RoomCode.h"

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
