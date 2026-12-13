#pragma once
#include "tileset.h"
#include <array>
#include <map>
#include <vector>

class Yambera_Blossom {
	struct Piece { int x, y; Tile tile; bool brown; };
	using Pieces = std::map<int, std::vector<Piece>>;
	Pieces pieces[2];
	std::map<int, std::array<Tile,16>> night_blocks;
	std::array<ColorArray,4> night_colors{};
public:
	bool loaded() const { return !night_blocks.empty(); }
	void load(const char *metatiles);
	bool uses_tile(int index) const;
	const Tile *background(Palettes phase, int block, int cell, const Tile *base) const;
	const uchar *color(Palettes phase, Hue hue) const;
	const uchar *overlay(const Tileset &tiles, int block, int x, int y) const;
};
