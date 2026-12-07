#include "Utils/QrCode.h"

#include "cocos2d.h"

USING_NS_CC;

namespace qr
{
bool writePng(const std::string &text, const std::string &path, int scale, int border)
{
	std::vector<uint8_t> modules;
	int size = 0;
	if (!encode(text, modules, size))
		return false;
	if (scale < 1)
		scale = 1;
	if (border < 0)
		border = 0;

	const int dim = (size + border * 2) * scale;
	std::vector<uint8_t> rgba(size_t(dim) * size_t(dim) * 4, 255);
	for (int y = 0; y < dim; ++y)
	{
		for (int x = 0; x < dim; ++x)
		{
			const int mx = x / scale - border;
			const int my = y / scale - border;
			const bool dark = mx >= 0 && my >= 0 && mx < size && my < size &&
							  modules[size_t(my) * size_t(size) + size_t(mx)] != 0;
			const uint8_t v = dark ? 0 : 255;
			const size_t i = (size_t(y) * size_t(dim) + size_t(x)) * 4;
			rgba[i + 0] = v;
			rgba[i + 1] = v;
			rgba[i + 2] = v;
			rgba[i + 3] = 255;
		}
	}

	CCImage image;
	if (!image.initWithImageData(rgba.data(), int(rgba.size()), CCImage::kFmtRawData, dim, dim, 8))
		return false;
	return image.saveToFile(path.c_str(), true);
}
} // namespace qr
