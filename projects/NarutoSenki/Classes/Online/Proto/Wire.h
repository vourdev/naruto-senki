// Little-endian byte writer/reader for Online Battle packets. Readers never read past the
// buffer: a short read returns false and latches ok() == false.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace online
{
class ByteWriter
{
public:
	void u8(uint8_t v);
	void u16(uint16_t v);
	void u32(uint32_t v);
	void varint(uint32_t v);
	// float quantized to `step` (stored as zig-zag varint of round(v / step))
	void f32q(float v, float step);
	// length-prefixed (u8), longer strings are cut to 255 bytes
	void str(const std::string &s);
	void bytes(const uint8_t *p, size_t n);

	const std::vector<uint8_t> &data() const { return _data; }
	std::vector<uint8_t> &data() { return _data; }

private:
	std::vector<uint8_t> _data;
};

class ByteReader
{
public:
	ByteReader(const uint8_t *p, size_t n) : _p(p), _n(n) {}

	bool u8(uint8_t &v);
	bool u16(uint16_t &v);
	bool u32(uint32_t &v);
	bool varint(uint32_t &v);
	bool f32q(float &v, float step);
	bool str(std::string &s);

	bool ok() const { return _ok; }
	size_t remaining() const { return _n - _pos; }
	const uint8_t *cursor() const { return _p + _pos; }

private:
	bool need(size_t n);

	const uint8_t *_p;
	size_t _n;
	size_t _pos = 0;
	bool _ok = true;
};
} // namespace online
