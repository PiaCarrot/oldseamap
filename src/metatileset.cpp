#include <cstdio>
#include <fstream>
#include <sstream>
#include <iterator>

#pragma warning(push, 0)
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_draw.H>
#pragma warning(pop)

#include "config.h"
#include "metatileset.h"

// 8x8 translucent zigzag pattern for tile priority
static uchar small_priority_png_buffer[] = {
	0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52,
	0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x08, 0x02, 0x03, 0x00, 0x00, 0x00, 0xb9, 0x61, 0x56,
	0x18, 0x00, 0x00, 0x00, 0x0c, 0x50, 0x4c, 0x54, 0x45, 0x68, 0xd8, 0xd8, 0x56, 0xba, 0xba, 0x32,
	0x7e, 0x7e, 0x20, 0x60, 0x60, 0xb4, 0x24, 0x6a, 0xe6, 0x00, 0x00, 0x00, 0x04, 0x74, 0x52, 0x4e,
	0x53, 0x60, 0x60, 0x60, 0x60, 0xe8, 0x2d, 0x50, 0x46, 0x00, 0x00, 0x00, 0x16, 0x49, 0x44, 0x41,
	0x54, 0x78, 0x5e, 0x63, 0x90, 0x90, 0x60, 0xa8, 0xab, 0x63, 0x78, 0xfe, 0x9c, 0xa1, 0xb1, 0x11,
	0x99, 0x0d, 0x00, 0x55, 0xe0, 0x07, 0xf9, 0x01, 0x25, 0x72, 0xd2, 0x00, 0x00, 0x00, 0x00, 0x49,
	0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82
};

static Fl_PNG_Image small_priority_png(NULL, small_priority_png_buffer, sizeof(small_priority_png_buffer));

// 16x16 translucent zigzag pattern for tile priority
static uchar large_priority_png_buffer[] = {
	0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52,
	0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x02, 0x03, 0x00, 0x00, 0x00, 0x62, 0x9d, 0x17,
	0xf2, 0x00, 0x00, 0x00, 0x0c, 0x50, 0x4c, 0x54, 0x45, 0x20, 0x60, 0x60, 0x32, 0x7e, 0x7e, 0x56,
	0xba, 0xba, 0x68, 0xd8, 0xd8, 0xdc, 0xe3, 0x64, 0x6e, 0x00, 0x00, 0x00, 0x04, 0x74, 0x52, 0x4e,
	0x53, 0x60, 0x60, 0x60, 0x60, 0xe8, 0x2d, 0x50, 0x46, 0x00, 0x00, 0x00, 0x2e, 0x49, 0x44, 0x41,
	0x54, 0x78, 0x5e, 0x63, 0xf8, 0x57, 0xff, 0xaf, 0x9e, 0xe1, 0x87, 0xfc, 0x0f, 0x79, 0x86, 0x07,
	0xec, 0x0f, 0xd8, 0x19, 0x1a, 0x18, 0x1b, 0x18, 0x19, 0x80, 0xb8, 0x81, 0x01, 0xc8, 0x7b, 0xc0,
	0x20, 0x0f, 0x94, 0x61, 0x00, 0xaa, 0xf8, 0x47, 0xac, 0x3a, 0x00, 0xfb, 0x8c, 0x1f, 0xe1, 0x3f,
	0x4c, 0xa1, 0xea, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82
};

static Fl_PNG_Image large_priority_png(NULL, large_priority_png_buffer, sizeof(large_priority_png_buffer));

Metatileset::Metatileset() : _tileset(), _metatiles(), _num_metatiles(0), _result(Result::META_NULL), _modified(false),
	_bin_collisions(false), _mod_time(0), _mod_time_attr(0), _mod_time_coll(0) {
	for (size_t i = 0; i < MAX_NUM_METATILES; i++) {
		_metatiles[i] = new Metatile((uint8_t)i);
	}
}

Metatileset::~Metatileset() {
	clear();
	for (Metatile *mt : _metatiles) {
		delete mt;
	}
}

void Metatileset::clear() {
	_blossom = {};
	_roof_overlays.clear();
    invalidate_render_cache();
	_tileset.clear();
	for (Metatile *mt : _metatiles) {
		mt->clear();
	}
	_num_metatiles = 0;
	_result = Result::META_NULL;
	_modified = false;
	_bin_collisions = false;
	_mod_time = _mod_time_attr = _mod_time_coll = 0;
}

void Metatileset::size(size_t n) {
    invalidate_render_cache();
	size_t low = std::min(n, _num_metatiles), high = std::max(n, _num_metatiles);
	for (size_t i = low; i < high; i++) {
		_metatiles[i]->clear();
	}
	_num_metatiles = n;
	_modified = true;
}

bool Metatileset::uses_tile(int idx) const {
	if (_blossom.uses_tile(idx)) return true;
	for (const auto &block : _roof_overlays)
		for (const auto &piece : block)
			if (piece.tile.index() == idx) return true;
	for (size_t i = 0; i < _num_metatiles; i++) {
		if (_metatiles[i]->uses_tile(idx)) {
			return true;
		}
	}
	return false;
}

void Metatileset::trim_tileset() {
    invalidate_render_cache();
	for (int i = 0; i < MAX_NUM_TILES; i++) {
		Deep_Tile *dt = _tileset.tile(i);
		if (!dt->undefined() && dt->is_blank() && !uses_tile(i)) {
			dt->undefined(true);
		}
	}
}

void Metatileset::draw_metatile(int x,int y,uint8_t id,bool zoom,bool show_priority) const {
    int scale=zoom?ZOOM_FACTOR:1,size=METATILE_PX_SIZE*scale;
    if(id>=this->size()) {fl_color(EMPTY_RGB);fl_rectf(x,y,size,size);return;}
    auto &image=_render_cache[zoom?1:0][id];
    auto mt=_metatiles[id];
    if(!image) {
        auto pixels=new uchar[size*size*3];
        for(int py=0;py<size;++py)for(int px=0;px<size;++px) {
            int mx=px/scale,my=py/scale;
            const auto rgb=block_pixel(id, mx, my);
            for(int c=0;c<3;++c)pixels[(py*size+px)*3+c]=rgb[c];
        }
        image.reset(new Fl_RGB_Image(pixels,size,size,3));
        image->alloc_array=1;
    }
    image->draw(x,y);
    if(show_priority)for(int ty=0;ty<4;++ty)for(int tx=0;tx<4;++tx)if(mt->tile(tx,ty)->priority())
        (zoom?large_priority_png:small_priority_png).draw(x+tx*8*scale,y+ty*8*scale,8*scale,8*scale);
}

uchar *Metatileset::print_rgb(const Map &map) const {
	int w = map.width(), h = map.height();
	int bw = w * METATILE_PX_SIZE, bh = h * METATILE_PX_SIZE;
	uchar *buffer = new uchar[bw * bh * NUM_CHANNELS]();
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			Block *b = map.block((uint8_t)x, (uint8_t)y);
			for (int py = 0; py < METATILE_PX_SIZE; ++py) {
				for (int px = 0; px < METATILE_PX_SIZE; ++px) {
					const auto rgb = block_pixel(b->id(), px, py);
					size_t offset = ((y * METATILE_PX_SIZE + py) * bw + x * METATILE_PX_SIZE + px) * NUM_CHANNELS;
					std::copy_n(rgb, NUM_CHANNELS, buffer + offset);
				}
			}
		}
	}
	return buffer;
}

const uchar *Metatileset::block_pixel(uint8_t id, int x, int y) const {
	const int tx = x / TILE_SIZE, ty = y / TILE_SIZE;
	const int px = x % TILE_SIZE, py = y % TILE_SIZE;
	if (const auto rgb = _blossom.overlay(_tileset, id, x, y)) return rgb;
	if (id >= _first_overlay && id - _first_overlay < _roof_overlays.size()) {
		for (const RoofPiece &piece : _roof_overlays[id - _first_overlay]) {
			int sx = x - int(piece.x), sy = y - int(piece.y);
			if (sx < 0 || sx >= TILE_SIZE || sy < 0 || sy >= TILE_SIZE) continue;
			if (piece.tile.x_flip()) sx = TILE_SIZE - 1 - sx;
			if (piece.tile.y_flip()) sy = TILE_SIZE - 1 - sy;
			const Deep_Tile *gfx = _tileset.const_tile(piece.tile.index());
			if (gfx->undefined() || gfx->hue(sx, sy) == Hue::WHITE) continue;
			if (piece.white_mask)
				return gfx->const_colored_pixel(_blossom.loaded() ? Palette::BROWN : Palette::GRAY, sx, sy);
			return gfx->const_colored_pixel(Palette::ROOF, sx, sy);
		}
	}
	const Tile *tile = _metatiles[id]->tile(tx, ty);
	tile = _blossom.background(_tileset.palettes(), id, ty * 4 + tx, tile);
	const Deep_Tile *gfx = _tileset.const_tile_or_roof(tile->index());
	if (_blossom.loaded() && tile->palette() == Palette::GRAY && !gfx->undefined()) {
		auto hue = gfx->hue(tile->x_flip() ? 7-px : px, tile->y_flip() ? 7-py : py);
		return _blossom.color(_tileset.palettes(), hue);
	}
	return gfx->rgb(tile->palette()) + TILE_PIXEL_OFFSET(
		(tile->x_flip() ? TILE_SIZE - 1 - px : px), (tile->y_flip() ? TILE_SIZE - 1 - py : py));
}

bool Metatileset::read_roof_overlays(const char *metatiles_path) {
	_roof_overlays.clear();
	std::string path(metatiles_path);
	const std::string suffix = "_metatiles.bin";
	if (path.size() < suffix.size() || path.compare(path.size() - suffix.size(), suffix.size(), suffix))
		return true;
	path.replace(path.size() - suffix.size(), suffix.size(), "_overlays.bin");
	if (!file_exists(path.c_str())) return true;
	std::ifstream file(path, std::ios::binary);
	std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), {});
	if (bytes.size() < 2) return false;
	unsigned first = bytes[0], count = bytes[1];
	size_t header = 2 + 2 * count;
	if (header > bytes.size() || first + count > _num_metatiles) return false;
	decltype(_roof_overlays) blocks(count);
	for (unsigned i = 0; i < count; ++i) {
		size_t pos = bytes[2 + 2*i] | (bytes[3 + 2*i] << 8);
		if (pos < header) return false;
		while (pos < bytes.size() && bytes[pos] != 0xff) {
			if (bytes.size() - pos < 4) return false;
			unsigned x = bytes[pos], y = bytes[pos+1];
			if (x > METATILE_PX_SIZE - TILE_SIZE || y > METATILE_PX_SIZE - TILE_SIZE)
				return false;
			Tile tile;
			tile.offset(bytes[pos+2]);
			tile.attribute(BANK_1_MASK | (bytes[pos+3] & (X_FLIP_MASK | Y_FLIP_MASK)));
			blocks[i].push_back({x, y, tile, bool(bytes[pos+3] & 0x10)});
			pos += 4;
		}
		if (pos == bytes.size()) return false;
	}
	_first_overlay = first;
	_roof_overlays.swap(blocks);
	return true;
}

Metatileset::Result Metatileset::read_metatiles(const char *f) {
    invalidate_render_cache();
	if (!_tileset.num_tiles()) { return (_result = Result::META_NO_GFX); } // no graphics

	FILE *file = fl_fopen(f, "rb");
	if (file == NULL) { return (_result = Result::META_BAD_FILE); } // cannot load file

	uchar data[METATILE_SIZE * METATILE_SIZE] = {};
	while (!feof(file)) {
		size_t c = fread(data, 1, METATILE_SIZE * METATILE_SIZE, file);
		if (!c) { break; } // end of file
		if (c < METATILE_SIZE * METATILE_SIZE) { fclose(file); return (_result = Result::META_TOO_SHORT); }
		if (_num_metatiles == MAX_NUM_METATILES) { fclose(file); return (_result = Result::META_TOO_LONG); }
		Metatile *mt = _metatiles[_num_metatiles++];
		for (int y = 0; y < METATILE_SIZE; y++) {
			for (int x = 0; x < METATILE_SIZE; x++) {
				uchar v = data[y * METATILE_SIZE + x];
				mt->offset(x, y, v);
			}
		}
	}

	fclose(file);
	_mod_time = file_modified(f);
	_blossom.load(f);
	return (_result = read_roof_overlays(f) ? Result::META_OK : Result::META_BAD_FILE);
}

bool Metatileset::write_metatiles(const char *f) {
	FILE *file = fl_fopen(f, "wb");
	if (!file) { return false; }
	for (size_t i = 0; i < _num_metatiles; i++) {
		Metatile *mt = _metatiles[i];
		for (int y = 0; y < METATILE_SIZE; y++) {
			for (int x = 0; x < METATILE_SIZE; x++) {
				uchar t = mt->offset(x, y);
				fputc(t, file);
			}
		}
	}
	fclose(file);
	_mod_time = file_modified(f);
	return true;
}

Metatileset::Result Metatileset::read_attributes(const char *f) {
    invalidate_render_cache();
	if (!_tileset.num_tiles()) { return (_result = Result::META_NO_GFX); } // no graphics

	FILE *file = fl_fopen(f, "rb");
	if (file == NULL) { return (_result = Result::META_BAD_FILE); } // cannot load file

	uchar data[METATILE_SIZE * METATILE_SIZE] = {};
	size_t i = 0;
	while (!feof(file)) {
		size_t c = fread(data, 1, METATILE_SIZE * METATILE_SIZE, file);
		if (!c) { break; } // end of file
		if (c < METATILE_SIZE * METATILE_SIZE) { fclose(file); return (_result = Result::META_TOO_SHORT); }
		if (i >= _num_metatiles) { fclose(file); return (_result = Result::META_TOO_LONG); }
		Metatile *mt = _metatiles[i++];
		for (int y = 0; y < METATILE_SIZE; y++) {
			for (int x = 0; x < METATILE_SIZE; x++) {
				uchar a = data[y * METATILE_SIZE + x];
				mt->attribute(x, y, a);
				if (mt->index(x, y) > 0x100) {
					Config::allow_512_tiles(true);
				}
			}
		}
	}

	fclose(file);
	_mod_time_attr = file_modified(f);
	return (_result = Result::META_OK);
}

bool Metatileset::write_attributes(const char *f) {
	FILE *file = fl_fopen(f, "wb");
	if (!file) { return false; }
	for (size_t i = 0; i < _num_metatiles; i++) {
		Metatile *mt = _metatiles[i];
		for (int y = 0; y < METATILE_SIZE; y++) {
			for (int x = 0; x < METATILE_SIZE; x++) {
				uchar a = mt->attribute(x, y);
				fputc(a, file);
			}
		}
	}
	fclose(file);
	_mod_time_attr = file_modified(f);
	return true;
}

Metatileset::Result Metatileset::read_asm_collisions(const char *f) {
	if (!_tileset.num_tiles()) { return (_result = Result::META_NO_GFX); } // no graphics

	std::ifstream ifs;
	open_ifstream(ifs, f);
	if (!ifs.is_open()) { return (_result = Result::META_BAD_FILE); } // cannot load file

	size_t i = 0;
	while (ifs.good()) {
		std::string line;
		std::getline(ifs, line);
		std::istringstream lss(line);
		std::string token;
		if (!leading_macro(lss, token, "tilecoll")) { continue; }
		std::string c1, c2, c3, c4;
		std::getline(lss, c1, ','); trim(c1);
		std::getline(lss, c2, ','); trim(c2);
		std::getline(lss, c3, ','); trim(c3);
		std::getline(lss, c4, ';'); trim(c4);
		_metatiles[i]->collision(Quadrant::TOP_LEFT, c1);
		_metatiles[i]->collision(Quadrant::TOP_RIGHT, c2);
		_metatiles[i]->collision(Quadrant::BOTTOM_LEFT, c3);
		_metatiles[i]->collision(Quadrant::BOTTOM_RIGHT, c4);
		if (++i == _num_metatiles) { break; }
	}

	_bin_collisions = false;
	_mod_time_coll = file_modified(f);
	return (_result = Result::META_OK);
}

Metatileset::Result Metatileset::read_bin_collisions(const char *f) {
	if (!_tileset.num_tiles()) { return (_result = Result::META_NO_GFX); } // no graphics

	FILE *file = fl_fopen(f, "rb");
	if (file == NULL) { return (_result = Result::META_BAD_FILE); } // cannot load file

	size_t i = 0;
	uchar data[NUM_QUADRANTS] = {};
	while (!feof(file)) {
		size_t c = fread(data, 1, NUM_QUADRANTS, file);
		if (!c) { break; } // end of file
		if (c < NUM_QUADRANTS) { fclose(file); return (_result = Result::META_TOO_SHORT); }
		for (int j = 0; j < NUM_QUADRANTS; j++) {
			_metatiles[i]->bin_collision((Quadrant)j, data[j]);
		}
		if (++i == _num_metatiles) { break; }
	}

	fclose(file);
	_bin_collisions = true;
	_mod_time_coll = file_modified(f);
	return (_result = Result::META_OK);
}

bool Metatileset::write_asm_collisions(const char *f) {
	FILE *file = fl_fopen(f, "wb");
	if (!file) { return false; }
	for (size_t i = 0; i < _num_metatiles; i++) {
		Metatile *mt = _metatiles[i];
		fprintf(file, "\ttilecoll %s, %s, %s, %s ; %02x\n",
			mt->collision(Quadrant::TOP_LEFT).c_str(), mt->collision(Quadrant::TOP_RIGHT).c_str(),
			mt->collision(Quadrant::BOTTOM_LEFT).c_str(), mt->collision(Quadrant::BOTTOM_RIGHT).c_str(), (uint32_t)i);
	}
	fclose(file);
	_mod_time_coll = file_modified(f);
	return true;
}

bool Metatileset::write_bin_collisions(const char *f) {
	FILE *file = fl_fopen(f, "wb");
	if (!file) { return false; }
	for (size_t i = 0; i < _num_metatiles; i++) {
		Metatile *mt = _metatiles[i];
		fwrite(mt->bin_collisions(), 1, NUM_QUADRANTS, file);
	}
	fclose(file);
	_mod_time_coll = file_modified(f);
	return true;
}

const char *Metatileset::error_message(Result result) {
	switch (result) {
	case Result::META_OK:
		return "OK.";
	case Result::META_NO_GFX:
		return "No corresponding graphics file chosen.";
	case Result::META_BAD_FILE:
		return "Cannot open file.";
	case Result::META_TOO_SHORT:
		return "The last block is incomplete.";
	case Result::META_TOO_LONG:
		return "More than 256 blocks defined.";
	case Result::META_NULL:
		return "No blockset file chosen.";
	default:
		return "Unspecified error.";
	}
}
