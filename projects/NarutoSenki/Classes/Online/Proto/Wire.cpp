#include "Online/Proto/Wire.h"

#include <cmath>

namespace online
{
void ByteWriter::u8(uint8_t v) { _data.push_back(v); }

void ByteWriter::u16(uint16_t v)
{
	_data.push_back(uint8_t(v));
	_data.push_back(uint8_t(v >> 8));
}

void ByteWriter::u32(uint32_t v)
{
	for (int i = 0; i < 4; ++i)
		_data.push_back(uint8_t(v >> (8 * i)));
}

void ByteWriter::varint(uint32_t v)
{
	while (v >= 0x80)
	{
		_data.push_back(uint8_t(v | 0x80));
		v >>= 7;
	}
	_data.push_back(uint8_t(v));
}

void ByteWriter::f32q(float v, float step)
{
	const int32_t q = int32_t(std::lround(v / step));
	varint((uint32_t(q) << 1) ^ uint32_t(q >> 31));
}

void ByteWriter::str(const std::string &s)
{
	const size_t n = s.size() > 255 ? 255 : s.size();
	u8(uint8_t(n));
	_data.insert(_data.end(), s.begin(), s.begin() + n);
}

void ByteWriter::bytes(const uint8_t *p, size_t n) { _data.insert(_data.end(), p, p + n); }

bool ByteReader::need(size_t n)
{
	if (!_ok || _n - _pos < n)
	{
		_ok = false;
		return false;
	}
	return true;
}

bool ByteReader::u8(uint8_t &v)
{
	if (!need(1))
		return false;
	v = _p[_pos++];
	return true;
}

bool ByteReader::u16(uint16_t &v)
{
	if (!need(2))
		return false;
	v = uint16_t(_p[_pos] | (_p[_pos + 1] << 8));
	_pos += 2;
	return true;
}

bool ByteReader::u32(uint32_t &v)
{
	if (!need(4))
		return false;
	v = 0;
	for (int i = 0; i < 4; ++i)
		v |= uint32_t(_p[_pos + i]) << (8 * i);
	_pos += 4;
	return true;
}

bool ByteReader::varint(uint32_t &v)
{
	v = 0;
	for (int shift = 0; shift < 35; shift += 7)
	{
		uint8_t b;
		if (!u8(b))
			return false;
		v |= uint32_t(b & 0x7f) << shift;
		if (!(b & 0x80))
			return true;
	}
	_ok = false; // over-long varint
	return false;
}

bool ByteReader::f32q(float &v, float step)
{
	uint32_t z;
	if (!varint(z))
		return false;
	const int32_t q = int32_t((z >> 1) ^ (~(z & 1) + 1));
	v = float(q) * step;
	return true;
}

bool ByteReader::str(std::string &s)
{
	uint8_t n;
	if (!u8(n) || !need(n))
		return false;
	s.assign(reinterpret_cast<const char *>(_p + _pos), n);
	_pos += n;
	return true;
}
} // namespace online
