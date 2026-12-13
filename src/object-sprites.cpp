#include "object-sprites.h"
#include "utils.h"
#include "colors.h"
#include <FL/Fl_PNG_Image.H>
#include <FL/fl_utf8.h>
#include <fstream>
#include <regex>
#include <sstream>
#include <algorithm>
#include <cctype>
static std::string key(std::string s) {
    std::string result;for(unsigned char c:s)if(std::isalnum(c))result+=char(std::toupper(c));return result;
}
static std::vector<std::string> lines(const std::string &path) {
    std::ifstream f;open_ifstream(f,path.c_str());std::vector<std::string> result;std::string s;
    while(std::getline(f,s))result.push_back(s);return result;
}
void Object_Sprites::load(const std::string &root) {
    root_=root;if(!root_.empty() && root_.back()!='/' && root_.back()!='\\')root_+='/';
    sprites_.clear();icons_.clear();berries_.clear();palettes_.clear();cache_.clear();
    std::map<std::string,std::string> graphics;
    std::regex gfx(R"re((\w+)::?\s+INCBIN\s+"([^"]+)")re");std::smatch m;
    for(auto file:{"gfx/sprites.asm","gfx/icons.asm"})for(auto &s:lines(root_+file))if(std::regex_search(s,m,gfx)) {
        graphics[m[1]]=m[2];std::string label=m[1];
        if(label.size()>4 && label.substr(label.size()-4)=="Icon")icons_[key(label.substr(0,label.size()-4))]={m[2],"BLUE",4};
    }
    std::vector<std::string> names;
    std::regex constant(R"(^\s*const\s+(SPRITE_\w+))");
    for(auto &s:lines(root_+"constants/sprite_constants.asm")) {
        if(s.find("NUM_OVERWORLD_SPRITES")!=std::string::npos)break;
        if(std::regex_search(s,m,constant) && m[1]!="SPRITE_NONE")names.push_back(m[1]);
    }
    std::vector<Sprite> berry_shapes;bool berry=false;size_t i=0;
    std::regex entry(R"(^\s*overworld_sprite\s+(\w+),\s*(\d+),\s*\w+,\s*PAL_OW_(\w+))");
    for(auto &s:lines(root_+"data/sprites/sprites.asm")) {
        if(s.find("BerrySprites:")!=std::string::npos)berry=true;
        if(std::regex_search(s,m,entry)) {
            Sprite sprite{graphics[m[1]],key(m[3]),std::stoi(m[2])};
            if(berry)berry_shapes.push_back(sprite);else if(i<names.size())sprites_[names[i++]]=sprite;
        }
    }
    std::regex berry_entry(R"(^\s*berry_tree_appearance\s+(\w+),\s*(\d+),\s*PAL_NPC_(\w+))");
    for(auto &s:lines(root_+"constants/berry_tree_constants.asm"))if(std::regex_search(s,m,berry_entry)) {
        int n=std::stoi(m[2]);if(n<int(berry_shapes.size())){auto sprite=berry_shapes[n];sprite.palette=key(m[3]);berries_[m[1]]=sprite;}
    }
    int time=1;
    for(auto &s:lines(root_+"gfx/overworld/npc_sprites.pal")) {
        auto semicolon=s.find(';');auto rgb=s.find("RGB");
        if(rgb==std::string::npos) {
            auto name=key(s);if(name=="MORN")time=0;else if(name=="DAY")time=1;else if(name=="NITE")time=2;else if(name=="INDOOR")time=4;else if(name=="EVE")time=int(Palettes::SUNSET);
            continue;
        }
        if(semicolon==std::string::npos)continue;
        auto values=s.substr(rgb+3,semicolon-rgb-3);std::replace(values.begin(),values.end(),',',' ');
        std::istringstream input(values);std::array<unsigned char,12> colors{};int n;bool valid=true;
        for(auto &c:colors){if(!(input>>n) || n<0 || n>31){valid=false;break;}c=static_cast<unsigned char>(n*255/31);}
        if(valid)palettes_[std::to_string(time)+key(s.substr(semicolon+1))]=colors;
    }
    std::vector<std::string> names_for_palettes;
    std::regex palette_const(R"(^\s*ow_npc_pal_const\s+(\w+))");
    for(auto &line:lines(root_+"constants/sprite_data_constants.asm")) {
        if(line.find("DEF NUM_OW_TIME_OF_DAY_PALS")!=std::string::npos)break;
        if(std::regex_search(line,m,palette_const))names_for_palettes.push_back(key(m[1]));
    }
    auto extra=Color::parse_palettes((root_+"gfx/overworld/outdoor_lighting.pal").c_str());
    if(!names_for_palettes.empty() && extra.size()==names_for_palettes.size()*3)for(int phase=0;phase<3;++phase)for(size_t p=0;p<names_for_palettes.size();++p) {
        std::array<unsigned char,12> colors{};
        for(int h=0;h<4;++h)for(int c=0;c<3;++c)colors[h*3+c]=RGB5C(extra[phase*names_for_palettes.size()+p][int(Color::ordered_hue(h))][c]);
        palettes_[std::to_string(int(Palettes::DAWN)+phase)+names_for_palettes[p]]=colors;
    }
}
Fl_RGB_Image *Object_Sprites::image(const std::vector<std::string> &args,int time,int size) {
    if(args.size()<7 || size<=0)return nullptr;
    std::string cachekey=std::to_string(time)+":"+std::to_string(size);for(auto &arg:args)cachekey+=':'+arg;
    if(args[6].find("COPY_BG_")!=std::string::npos || args[0]=="SPRITE_BIG_ONIX")
        for(int p=0;p<8;++p)for(int h=0;h<4;++h)for(int c=0;c<3;++c)cachekey+=char(Color::color(static_cast<Palettes>(time),static_cast<Palette>(p),static_cast<Hue>(h))[c]);
    auto found=cache_.find(cachekey);if(found!=cache_.end())return found->second.get();
    auto &result=cache_[cachekey];Sprite sprite;bool icon=false;
    if(args[0]=="SPRITE_MON_ICON") {
        auto it=icons_.find(key(args[3]));if(it==icons_.end())return nullptr;sprite=it->second;icon=true;
    } else if(args[0]=="SPRITE_BERRY_TREE") {
        auto it=berries_.find(args[3]);if(it==berries_.end())return nullptr;sprite=it->second;
    } else {
        auto it=sprites_.find(args[0]);if(it==sprites_.end())return nullptr;sprite=it->second;
    }
    if(sprite.path.empty())return nullptr;
    std::string palette=sprite.palette;
    if(args[6]!="PAL_NPC_DEFAULT" && args[6].find("PAL_NPC_")==0)palette=key(args[6].substr(8));
    if(palette.find("COPYBG")==0) {
        const std::vector<std::string> names={"GRAY","RED","GREEN","WATER","YELLOW","BROWN","ROOF","TEXT"};
        auto it=std::find(names.begin(),names.end(),palette.substr(6));
        if(it!=names.end()) {std::array<unsigned char,12> colors{};for(int h=0;h<4;++h)for(int c=0;c<3;++c)colors[h*3+c]=Color::color(static_cast<Palettes>(time),static_cast<Palette>(it-names.begin()),Color::ordered_hue(h))[c];palettes_[std::to_string(time)+palette]=colors;}
    }
    auto pal=palettes_.find(std::to_string(time)+palette);
    if(pal==palettes_.end())pal=palettes_.find("1"+palette);
    if(pal==palettes_.end())return nullptr;
    bool big=args[1].find("BIGDOLL")!=std::string::npos;
    bool symmetric=args[1]=="SPRITEMOVEDATA_BIGDOLLSYM" || (args[1]=="SPRITEMOVEDATA_BIGDOLL" && args[0]!="SPRITE_BIG_ONIX");
    int frame=0;bool flip=false;
    if(!big && !icon && sprite.tiles>=12) {
        if(args[1].find("UP")!=std::string::npos)frame=4;
        else if(args[1].find("LEFT")!=std::string::npos)frame=8;
        else if(args[1].find("RIGHT")!=std::string::npos){frame=8;flip=true;}
    }
    // Each standing frame is four row-major Game Boy tiles; color zero is transparent.
    std::vector<unsigned char> bytes;
    if(auto file=fl_fopen((root_+sprite.path).c_str(),"rb")) {
        unsigned char buffer[4096];size_t n;while((n=fread(buffer,1,sizeof(buffer),file)))bytes.insert(bytes.end(),buffer,buffer+n);fclose(file);
    }
    if(big) {
        if(bytes.size()<192) {
            std::string path=root_+sprite.path;path.replace(path.rfind('.'),std::string::npos,".png");Fl_PNG_Image png(path.c_str());
            if(png.fail() || png.w()%8 || png.h()%8 || png.d()<1)return nullptr;
            int stride=png.ld()?png.ld():png.w()*png.d();const auto data=reinterpret_cast<const unsigned char*>(png.data()[0]);
            bytes.assign((png.w()/8)*(png.h()/8)*16,0);
            for(int y=0;y<png.h();++y)for(int x=0;x<png.w();++x){int v=std::clamp((255-int(data[y*stride+x*png.d()])+42)/85,0,3);int at=((y/8)*(png.w()/8)+x/8)*16+(y%8)*2;bytes[at]|=(v&1)<<(7-x%8);bytes[at+1]|=(v>>1)<<(7-x%8);}
        }
        // Game facing tables: symmetric dolls mirror eight tiles; Onix assembles fourteen.
        const int asym[]={0,1,2,3,4,5,6,2,-1,7,8,9,-1,10,11,4};
        int output=size*2;auto pixels=new unsigned char[output*output*4]();
        for(int y=0;y<output;++y)for(int x=0;x<output;++x){int sx=x*32/output,sy=y*32/output,cell=(sy/8)*4+sx/8;
            int tile=symmetric?(sy/8)*2+(sx<16?sx/8:3-sx/8):asym[cell];if(tile<0 || size_t(tile*16+15)>=bytes.size())continue;
            bool mirror=symmetric?sx>=16:cell==7 || cell==15;int bit=mirror?sx%8:7-sx%8,at=tile*16+(sy%8)*2;
            int color=((bytes[at]>>bit)&1)|(((bytes[at+1]>>bit)&1)<<1),offset=(y*output+x)*4;
            for(int c=0;c<3;++c)pixels[offset+c]=pal->second[color*3+c];pixels[offset+3]=color?255:0;
        }
        result.reset(new Fl_RGB_Image(pixels,output,output,4));result->alloc_array=1;return result.get();
    }
    std::array<unsigned char,256> indices{};
    if(bytes.size()>=size_t((frame+4)*16)) {
        for(int y=0;y<16;++y)for(int x=0;x<16;++x){int tile=frame+(y/8)*2+x/8,offset=tile*16+(y%8)*2,bit=7-x%8;
            indices[y*16+x]=((bytes[offset]>>bit)&1)|(((bytes[offset+1]>>bit)&1)<<1);}
    } else {
        std::string path=root_+sprite.path;auto ext=path.rfind('.');if(ext==std::string::npos)return nullptr;path.replace(ext,std::string::npos,".png");
        Fl_PNG_Image png(path.c_str());if(png.fail() || png.w()!=16 || png.h()<(frame/2+2)*8 || png.d()<1)return nullptr;
        const auto pixels=reinterpret_cast<const unsigned char *>(png.data()[0]);int stride=png.ld()?png.ld():png.w()*png.d();
        for(int y=0;y<16;++y)for(int x=0;x<16;++x){auto p=pixels+(y+frame/2*8)*stride+x*png.d();indices[y*16+x]=std::clamp((255-int(p[0])+42)/85,0,3);}
    }
    auto pixels=new unsigned char[size*size*4];
    for(int y=0;y<size;++y)for(int x=0;x<size;++x){int sx=x*16/size,sy=y*16/size;if(flip)sx=15-sx;
        int color=indices[sy*16+sx],offset=(y*size+x)*4;
        for(int c=0;c<3;++c)pixels[offset+c]=pal->second[color*3+c];pixels[offset+3]=color?255:0;}
    result.reset(new Fl_RGB_Image(pixels,size,size,4));result->alloc_array=1;return result.get();
}
