#pragma once

#include "colors.h"
#include <array>
#include <string>
#include <FL/Fl_PNG_Image.H>

class Navel_Cable {
	std::array<unsigned char, 64> indices_{};
public:
	void load(const std::string &root) {
		indices_.fill(0);
		Fl_PNG_Image image((root + "/gfx/overworld/navel_cable.png").c_str());
		if (image.fail() || image.w() != 8 || image.h() != 8) return;
		const auto *data = reinterpret_cast<const unsigned char *>(image.data()[0]);
		int depth = image.d();
		int stride = image.ld() ? image.ld() : 8 * depth;
		for (int y = 0; y < 8; ++y) {
			for (int x = 0; x < 8; ++x) {
				auto pixel = data + y * stride + x * depth;
				if (depth % 2 || pixel[depth-1]) indices_[8*y+x] = (255-pixel[0]+42)/85;
			}
		}
	}

	template<typename Plot>
	void draw(Palettes phase, int left, int top, int width, int height, Plot plot) const {
		// Same tile origin and spacing as IslandWalker's PlaceNavelCable.
		for (int i = 0; i < 24; ++i) {
			int x = 13*32 + 4 - i*4 - left, y = 4*32 + 4 + i*8 - top;
			if (x+8 <= 0 || y+8 <= 0 || x >= width || y >= height) continue;
			for (int py = 0; py < 8; ++py) for (int px = 0; px < 8; ++px) {
				auto index = indices_[8*py+px];
				if (index && x+px >= 0 && y+py >= 0 && x+px < width && y+py < height) {
					auto rgb = Color::color(phase, Palette::GRAY, Color::ordered_hue(index));
					plot(x+px, y+py, rgb[0], rgb[1], rgb[2]);
				}
			}
		}
	}
};
