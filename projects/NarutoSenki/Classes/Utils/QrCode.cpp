#include "Utils/QrCode.h"

#include <algorithm>
#include <cstdlib>

namespace qr
{
namespace
{
// Error correction level M, versions 1..10 (index 0 unused).
const int kEccPerBlockM[11] = {0, 10, 16, 26, 18, 24, 16, 18, 22, 22, 26};
const int kBlocksM[11] = {0, 1, 1, 1, 2, 2, 4, 4, 4, 5, 5};
// 18-bit version information for versions 7..10 (the only ones >= 7 we encode).
const int kVersionInfo[11] = {0, 0, 0, 0, 0, 0, 0, 0x07C94, 0x085BC, 0x09A99, 0x0A4D3};

struct BitBuffer
{
	std::vector<uint8_t> bits;
	void append(uint32_t value, int len)
	{
		for (int i = len - 1; i >= 0; --i)
			bits.push_back(uint8_t((value >> i) & 1u));
	}
};

int rawDataModules(int ver)
{
	int result = (16 * ver + 128) * ver + 64;
	if (ver >= 2)
	{
		const int numAlign = ver / 7 + 2;
		result -= (25 * numAlign - 10) * numAlign - 55;
		if (ver >= 7)
			result -= 36;
	}
	return result;
}

int dataCodewords(int ver) { return rawDataModules(ver) / 8 - kEccPerBlockM[ver] * kBlocksM[ver]; }

int charCountBits(int ver) { return ver <= 9 ? 8 : 16; }

uint8_t gfMul(uint8_t x, uint8_t y)
{
	int z = 0;
	for (int i = 7; i >= 0; --i)
	{
		z = (z << 1) ^ ((z >> 7) * 0x11D);
		z ^= ((y >> i) & 1) * x;
	}
	return uint8_t(z);
}

std::vector<uint8_t> rsDivisor(int degree)
{
	std::vector<uint8_t> result(size_t(degree), 0);
	result[size_t(degree) - 1] = 1;
	uint8_t root = 1;
	for (int i = 0; i < degree; ++i)
	{
		for (int j = 0; j < degree; ++j)
		{
			result[size_t(j)] = gfMul(result[size_t(j)], root);
			if (j + 1 < degree)
				result[size_t(j)] ^= result[size_t(j) + 1];
		}
		root = gfMul(root, 0x02);
	}
	return result;
}

std::vector<uint8_t> rsRemainder(const std::vector<uint8_t> &data, const std::vector<uint8_t> &divisor)
{
	std::vector<uint8_t> result(divisor.size(), 0);
	for (uint8_t b : data)
	{
		const uint8_t factor = uint8_t(b ^ result[0]);
		result.erase(result.begin());
		result.push_back(0);
		for (size_t i = 0; i < divisor.size(); ++i)
			result[i] ^= gfMul(divisor[i], factor);
	}
	return result;
}

struct Matrix
{
	int size;
	std::vector<uint8_t> mod;
	std::vector<uint8_t> fn;

	explicit Matrix(int s) : size(s), mod(size_t(s) * size_t(s), 0), fn(size_t(s) * size_t(s), 0) {}

	uint8_t &at(int x, int y) { return mod[size_t(y) * size + size_t(x)]; }
	uint8_t at(int x, int y) const { return mod[size_t(y) * size + size_t(x)]; }
	bool isFunction(int x, int y) const { return fn[size_t(y) * size + size_t(x)] != 0; }
	void setFunction(int x, int y, bool dark)
	{
		at(x, y) = dark ? 1 : 0;
		fn[size_t(y) * size + size_t(x)] = 1;
	}
};

void drawFormat(Matrix &m, int mask)
{
	// ECC level M has format bits 00; the mask id is the low 3 bits.
	const int data = (0 << 3) | mask;
	int rem = data;
	for (int i = 0; i < 10; ++i)
		rem = (rem << 1) ^ ((rem >> 9) * 0x537);
	const int bits = ((data << 10) | rem) ^ 0x5412;

	for (int i = 0; i <= 5; ++i)
		m.setFunction(8, i, ((bits >> i) & 1) != 0);
	m.setFunction(8, 7, ((bits >> 6) & 1) != 0);
	m.setFunction(8, 8, ((bits >> 7) & 1) != 0);
	m.setFunction(7, 8, ((bits >> 8) & 1) != 0);
	for (int i = 9; i < 15; ++i)
		m.setFunction(14 - i, 8, ((bits >> i) & 1) != 0);

	for (int i = 0; i < 8; ++i)
		m.setFunction(m.size - 1 - i, 8, ((bits >> i) & 1) != 0);
	for (int i = 8; i < 15; ++i)
		m.setFunction(8, m.size - 15 + i, ((bits >> i) & 1) != 0);
	m.setFunction(8, m.size - 8, true); // dark module
}

void drawFinder(Matrix &m, int cx, int cy)
{
	for (int dy = -4; dy <= 4; ++dy)
	{
		for (int dx = -4; dx <= 4; ++dx)
		{
			const int x = cx + dx, y = cy + dy;
			if (x < 0 || y < 0 || x >= m.size || y >= m.size)
				continue;
			const int dist = std::max(std::abs(dx), std::abs(dy));
			m.setFunction(x, y, dist != 2 && dist != 4);
		}
	}
}

void drawAlignment(Matrix &m, int cx, int cy)
{
	for (int dy = -2; dy <= 2; ++dy)
	{
		for (int dx = -2; dx <= 2; ++dx)
		{
			// Alignment patterns deliberately overwrite the timing line where they cross it;
			// skipping already-drawn modules produced a symbol scanners could not read.
			const int x = cx + dx, y = cy + dy;
			m.setFunction(x, y, std::max(std::abs(dx), std::abs(dy)) != 1);
		}
	}
}

std::vector<int> alignmentPositions(int ver)
{
	std::vector<int> result;
	const int numAlign = ver / 7 + 2;
	if (ver == 1)
		return result;
	const int step = (ver == 32) ? 26 : (ver * 4 + numAlign * 2 + 1) / (numAlign * 2 - 2) * 2;
	result.push_back(6);
	for (int pos = ver * 4 + 17 - 7; int(result.size()) < numAlign; pos -= step)
		result.insert(result.begin() + 1, pos);
	return result;
}

void drawFunctionPatterns(Matrix &m, int ver)
{
	const int size = m.size;
	for (int i = 0; i < size; ++i)
	{
		m.setFunction(6, i, i % 2 == 0);
		m.setFunction(i, 6, i % 2 == 0);
	}
	drawFinder(m, 3, 3);
	drawFinder(m, size - 4, 3);
	drawFinder(m, 3, size - 4);

	const std::vector<int> pos = alignmentPositions(ver);
	for (size_t i = 0; i < pos.size(); ++i)
	{
		for (size_t j = 0; j < pos.size(); ++j)
		{
			// The three finder corners already cover these alignment centres.
			if ((i == 0 && j == 0) || (i == 0 && j + 1 == pos.size()) || (i + 1 == pos.size() && j == 0))
				continue;
			drawAlignment(m, pos[i], pos[j]);
		}
	}

	if (ver >= 7)
	{
		for (int i = 0; i < 18; ++i)
		{
			const bool bit = ((kVersionInfo[ver] >> i) & 1) != 0;
			const int a = size - 11 + i % 3;
			const int b = i / 3;
			m.setFunction(a, b, bit);
			m.setFunction(b, a, bit);
		}
	}

	drawFormat(m, 0); // reserves the format area; the value is rewritten after masking
}

bool maskBit(int mask, int x, int y)
{
	switch (mask)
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
}

int penalty(const Matrix &m)
{
	const int size = m.size;
	int result = 0;

	// Rule 1: five or more equal modules in a row/column.
	for (int y = 0; y < size; ++y)
	{
		int run = 1;
		for (int x = 1; x < size; ++x)
		{
			if (m.at(x, y) == m.at(x - 1, y))
				++run;
			else
			{
				if (run >= 5) result += 3 + (run - 5);
				run = 1;
			}
		}
		if (run >= 5) result += 3 + (run - 5);
	}
	for (int x = 0; x < size; ++x)
	{
		int run = 1;
		for (int y = 1; y < size; ++y)
		{
			if (m.at(x, y) == m.at(x, y - 1))
				++run;
			else
			{
				if (run >= 5) result += 3 + (run - 5);
				run = 1;
			}
		}
		if (run >= 5) result += 3 + (run - 5);
	}

	// Rule 2: 2x2 blocks of one colour.
	for (int y = 0; y + 1 < size; ++y)
		for (int x = 0; x + 1 < size; ++x)
		{
			const uint8_t c = m.at(x, y);
			if (c == m.at(x + 1, y) && c == m.at(x, y + 1) && c == m.at(x + 1, y + 1))
				result += 3;
		}

	// Rule 3: finder-like 1:1:3:1:1 patterns with four light modules on one side.
	for (int y = 0; y < size; ++y)
	{
		int window = 0;
		for (int x = 0; x < size; ++x)
		{
			window = ((window << 1) & 0x7FF) | m.at(x, y);
			if (x >= 10 && (window == 0x05D || window == 0x5D0))
				result += 40;
		}
	}
	for (int x = 0; x < size; ++x)
	{
		int window = 0;
		for (int y = 0; y < size; ++y)
		{
			window = ((window << 1) & 0x7FF) | m.at(x, y);
			if (y >= 10 && (window == 0x05D || window == 0x5D0))
				result += 40;
		}
	}

	// Rule 4: deviation from a 50% dark ratio.
	int dark = 0;
	for (uint8_t v : m.mod)
		dark += v ? 1 : 0;
	const int total = size * size;
	const int k = std::abs(dark * 20 - total * 10) / total;
	result += k * 10;
	return result;
}

std::vector<uint8_t> buildCodewords(const std::string &text, int ver)
{
	const int capBits = dataCodewords(ver) * 8;
	BitBuffer bb;
	bb.append(0x4, 4);
	bb.append(uint32_t(text.size()), charCountBits(ver));
	for (unsigned char c : text)
		bb.append(c, 8);

	int term = std::min(4, capBits - int(bb.bits.size()));
	bb.append(0, term);
	while (bb.bits.size() % 8 != 0)
		bb.bits.push_back(0);

	std::vector<uint8_t> data;
	data.reserve(size_t(capBits / 8));
	for (size_t i = 0; i < bb.bits.size(); i += 8)
	{
		uint8_t b = 0;
		for (int j = 0; j < 8; ++j)
			b = uint8_t((b << 1) | bb.bits[i + size_t(j)]);
		data.push_back(b);
	}
	uint8_t pad = 0xEC;
	while (int(data.size()) * 8 < capBits)
	{
		data.push_back(pad);
		pad = (pad == 0xEC) ? 0x11 : 0xEC;
	}

	const int numBlocks = kBlocksM[ver];
	const int eccLen = kEccPerBlockM[ver];
	const int rawCodewords = rawDataModules(ver) / 8;
	const int shortBlockLen = rawCodewords / numBlocks;
	const int numShortBlocks = numBlocks - rawCodewords % numBlocks;
	const std::vector<uint8_t> divisor = rsDivisor(eccLen);

	std::vector<std::vector<uint8_t>> blocks;
	blocks.reserve(size_t(numBlocks));
	size_t offset = 0;
	for (int i = 0; i < numBlocks; ++i)
	{
		const int dataLen = shortBlockLen - eccLen + (i < numShortBlocks ? 0 : 1);
		std::vector<uint8_t> block(data.begin() + long(offset), data.begin() + long(offset) + dataLen);
		offset += size_t(dataLen);
		const std::vector<uint8_t> ecc = rsRemainder(block, divisor);
		block.insert(block.end(), ecc.begin(), ecc.end());
		blocks.push_back(std::move(block));
	}

	// Two phases, as the spec requires: data codewords interleaved column-wise (short blocks
	// skip the last data column), then every block's ECC codewords interleaved in full.
	// Doing both in one loop with a single skip dropped each block's first ECC byte, which
	// produced symbols scanners could not decode.
	const int shortDataLen = shortBlockLen - eccLen;
	std::vector<uint8_t> out;
	out.reserve(size_t(rawCodewords));
	for (int i = 0; i <= shortDataLen; ++i)
	{
		for (int j = 0; j < numBlocks; ++j)
		{
			const int dataLen = shortDataLen + (j < numShortBlocks ? 0 : 1);
			if (i < dataLen)
				out.push_back(blocks[size_t(j)][size_t(i)]);
		}
	}
	for (int i = 0; i < eccLen; ++i)
	{
		for (int j = 0; j < numBlocks; ++j)
		{
			const int dataLen = shortDataLen + (j < numShortBlocks ? 0 : 1);
			out.push_back(blocks[size_t(j)][size_t(dataLen + i)]);
		}
	}
	return out;
}

void drawCodewords(Matrix &m, const std::vector<uint8_t> &codewords)
{
	const int size = m.size;
	size_t bit = 0;
	const size_t totalBits = codewords.size() * 8;
	for (int right = size - 1; right >= 1; right -= 2)
	{
		if (right == 6)
			right = 5;
		for (int vert = 0; vert < size; ++vert)
		{
			for (int j = 0; j < 2; ++j)
			{
				const int x = right - j;
				const bool upward = ((right + 1) & 2) == 0;
				const int y = upward ? size - 1 - vert : vert;
				if (!m.isFunction(x, y) && bit < totalBits)
				{
					m.at(x, y) = uint8_t((codewords[bit >> 3] >> (7 - (bit & 7))) & 1);
					++bit;
				}
			}
		}
	}
}

void applyMask(Matrix &m, int mask)
{
	for (int y = 0; y < m.size; ++y)
		for (int x = 0; x < m.size; ++x)
			if (!m.isFunction(x, y) && maskBit(mask, x, y))
				m.at(x, y) = uint8_t(m.at(x, y) ^ 1);
}
} // namespace

std::string wifiPayload(const std::string &ssid, const std::string &pass, bool hidden)
{
	auto escape = [](const std::string &in) {
		std::string out;
		out.reserve(in.size() + 4);
		for (char c : in)
		{
			if (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"')
				out.push_back('\\');
			out.push_back(c);
		}
		return out;
	};
	if (pass.empty())
		return "WIFI:T:nopass;S:" + escape(ssid) + ";;";
	return "WIFI:T:WPA;S:" + escape(ssid) + ";P:" + escape(pass) +
		   (hidden ? ";H:true;;" : ";H:false;;");
}

bool encode(const std::string &text, std::vector<uint8_t> &modules, int &size)
{
	modules.clear();
	size = 0;
	if (text.empty() || text.size() > 213)
		return false;

	int ver = 0;
	for (int v = 1; v <= 10; ++v)
	{
		if (int(text.size()) * 8 + 4 + charCountBits(v) <= dataCodewords(v) * 8)
		{
			ver = v;
			break;
		}
	}
	if (ver == 0)
		return false;

	const int dim = ver * 4 + 17;
	Matrix m(dim);
	drawFunctionPatterns(m, ver);
	drawCodewords(m, buildCodewords(text, ver));

	Matrix best(dim);
	int bestScore = 0x7FFFFFFF;
	for (int mask = 0; mask < 8; ++mask)
	{
		Matrix candidate = m;
		applyMask(candidate, mask);
		drawFormat(candidate, mask);
		const int score = penalty(candidate);
		if (score < bestScore)
		{
			bestScore = score;
			best = std::move(candidate);
		}
	}

	size = dim;
	modules = std::move(best.mod);
	return true;
}
} // namespace qr
