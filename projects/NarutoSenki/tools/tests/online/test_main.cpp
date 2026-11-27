// Online core tests: built and run by tools/tests/test_online_core.py
#include "TestKit.h"

#include "Online/Core/Log.h"
#include "Online/Proto/Wire.h"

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
