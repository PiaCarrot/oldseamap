#include "yambera-blossom.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
using Tables = std::map<std::string,std::vector<int>>;
// Read the literal data rows. Consecutive local labels alias the same list.
Tables data_rows(const std::filesystem::path &path) {
	std::ifstream file(path);
	Tables result;
	std::vector<std::string> labels;
	std::string line;
	bool have_data = false;
	while (std::getline(file,line)) {
		line = line.substr(0,line.find(';'));
		std::istringstream in(line);
		std::string op;
		if (!(in >> op)) continue;
		if (op.front()=='.') {
			if (have_data) labels.clear();
			labels.push_back(op);
			have_data=false;
			continue;
		}
		if (op!="db" && op!="RGB") { labels.clear(); continue; }
		std::string rest;
		std::getline(in,rest);
		std::replace(rest.begin(),rest.end(),',',' ');
		std::istringstream values(rest);
		std::string token;
		while (values >> token) {
			char *end=nullptr;
			bool hex=token.front()=='$';
			auto v=std::strtol(token.c_str()+int(hex),&end,hex?16:10);
			if (*end || v < -128 || v > 255) break;
			for (const auto &label:labels) result[label].push_back(int(v));
		}
		have_data=true;
	}
	return result;
}
constexpr int centers[]={0x2c,0x62,0x63,0x66};
constexpr int garden[3][3]={{0x69,0x6a,0x6b},{0x6c,0x2c,0x6d},{0x6e,0x6f,0x70}};
}

void Yambera_Blossom::load(const char *metatiles) {
	*this={};
	auto path=std::filesystem::u8path(metatiles);
	if (path.filename()!="yambera_metatiles.bin") return;
	auto dir=path.parent_path().parent_path().parent_path()/"engine"/"overworld";
	auto terrain=data_rows(dir/"dyna_tree_glow.asm");
	auto sprites=data_rows(dir/"yambera_roof.asm");
	const auto &core=terrain[".Night"], &ground=terrain[".NightGarden"], &rgb=terrain[".nightBlossom"];
	if (core.size()!=129 || ground.size()!=256 || rgb.size()!=12) return;
	Yambera_Blossom result;
	for (int i=0;i<4;++i)
		for (int c=0;c<3;++c) result.night_colors[int(Color::ordered_hue(i))][c]=RGB5C(rgb[3*i+c]);
	auto block=[&](int id,const int *tiles,const int *attrs) {
		for (int j=0;j<16;++j) {
			auto &t=result.night_blocks[id][j];
			t.offset(tiles[j]); t.attribute(attrs[j]);
		}
	};
	for (int i=0;i<4;++i) block(centers[i],&core[1+i*32],&core[17+i*32]);
	for (int i=0;i<8;++i) block(0x69+i,&ground[i*16],&ground[128+i*16]);
	for (int night=0;night<2;++night) for (int pose=0;pose<4;++pose) {
		const auto &rows=sprites[std::string(night?".night":".day")+std::to_string(pose)];
		if (rows.empty() || rows.back()!=-1 || rows.size()%4!=1) return;
		for (size_t i=0;i+3<rows.size();i+=4) {
			int x=rows[i],y=rows[i+1];
			if (x < -32 || x>56 || y < -32 || y>56 || x%8 || y%8) return;
			int bx=(x+32)/32,by=(y+32)/32;
			bool center=bx==1 && by==1;
			if (!center && pose!=0) continue; // neighboring garden blocks show the resting canopy
			Tile tile;
			tile.offset(rows[i+2]); tile.attribute(BANK_1_MASK|(rows[i+3]&(X_FLIP_MASK|Y_FLIP_MASK)));
			result.pieces[night][center?centers[pose]:garden[by][bx]].push_back(
				{(x+32)%32,(y+32)%32,tile,bool(rows[i+3]&16)});
		}
	}
	*this=std::move(result);
}

bool Yambera_Blossom::uses_tile(int index) const {
	for (const auto &b:night_blocks) for (const auto &t:b.second) if (t.index()==index) return true;
	for (const auto &phase:pieces) for (const auto &b:phase)
		for (const auto &p:b.second) if (p.tile.index()==index) return true;
	return false;
}

const Tile *Yambera_Blossom::background(Palettes phase,int id,int cell,const Tile *base) const {
	if (phase!=Palettes::NITE) return base;
	auto it=night_blocks.find(id);
	return it==night_blocks.end()?base:&it->second[cell];
}

const uchar *Yambera_Blossom::color(Palettes phase,Hue hue) const {
	return phase==Palettes::NITE ? night_colors[int(hue)].data() : Color::color(phase,Palette::RED,hue);
}

const uchar *Yambera_Blossom::overlay(const Tileset &tiles,int id,int x,int y) const {
	const auto &list=pieces[tiles.palettes()==Palettes::NITE];
	auto it=list.find(id);
	if (it==list.end()) return nullptr;
	for (const auto &p:it->second) {
		int sx=x-p.x,sy=y-p.y;
		if (sx<0 || sy<0 || sx>=8 || sy>=8) continue;
		if (p.tile.x_flip()) sx=7-sx;
		if (p.tile.y_flip()) sy=7-sy;
		const auto gfx=tiles.const_tile(p.tile.index());
		auto h=gfx->hue(sx,sy);
		if (gfx->undefined() || h==Hue::WHITE) continue;
		if (p.brown) return gfx->const_colored_pixel(Palette::BROWN,sx,sy);
		return color(tiles.palettes(),h==Hue::BLACK?Hue::WHITE:h==Hue::DARK?Hue::LIGHT:Hue::DARK);
	}
	return nullptr;
}
