#include "weather-simulation.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <regex>
#include <filesystem>
namespace {
std::vector<uint8_t> bytes(const std::filesystem::path &path) {
    std::ifstream f(path,std::ios::binary);
    if(path.extension()!=".asm")return {std::istreambuf_iterator<char>(f),{}};
    std::vector<uint8_t> out;std::string line;
    while(std::getline(f,line)) {
        line=line.substr(0,line.find(';'));
        if(line.find("db")==std::string::npos)continue;
        std::regex value("%([01]{8})");
        for(auto i=std::sregex_iterator(line.begin(),line.end(),value);i!=std::sregex_iterator();++i)
            out.push_back(static_cast<uint8_t>(std::stoi((*i)[1],nullptr,2)));
    }
    return out;
}
const int pulse[]={0,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,2,2,1,1};
}
bool Weather_Simulation::load(const std::string &root,std::string &error) {
    error.clear();
    struct Asset {const char *name;int first,count;};
    // IDs: rain, splash, snow, sand, fog[4], star[3], bright trail, dim trail.
    const Asset assets[]={{"rain.2bpp",0,1},{"rain_splash.2bpp",1,1},{"snow.2bpp",2,1},{"sand.2bpp",3,1},
        {"fog.asm",4,4},{"shooting_stars.asm",8,4},{"shooting_star_trail.asm",12,1}};
    for(auto &asset:assets) {
        auto data=bytes(std::filesystem::path(root)/"gfx/overworld"/asset.name);
        if(data.size()<size_t(asset.count*16)) {error="Missing weather graphics: "+std::string(asset.name);return false;}
        for(int t=0;t<asset.count;++t)for(int y=0;y<8;++y)for(int x=0;x<8;++x)
            tiles_[asset.first+t][y*8+x]=((data[t*16+y*2]>>(7-x))&1)|(((data[t*16+y*2+1]>>(7-x))&1)<<1);
    }
    std::ifstream f(std::filesystem::path(root)/"gfx/overworld/weather.pal");std::string line;int p=0;
    while(p<5 && std::getline(f,line)) {
        line=line.substr(0,line.find(';'));auto pos=line.find("RGB");if(pos==std::string::npos)continue;
        line=line.substr(pos+3);std::replace(line.begin(),line.end(),',',' ');std::istringstream values(line);
        for(int c=0;c<12;++c) {int n;if(!(values>>n)||n<0||n>31){error="Invalid weather.pal";return false;}colors_[p][c/3][c%3]=uint8_t(n*33/4);}
        ++p;
    }
    if(p!=5){error="Missing weather palettes.";return false;}
    return true;
}
int Weather_Simulation::random(int limit) {
    random_^=random_<<13;random_^=random_>>17;random_^=random_<<5;
    return int(random_%unsigned(limit));
}
void Weather_Simulation::reset(int weather) {
    weather_=std::clamp(weather,0,8);frame_=0;cooldown_=480;lightning_=0;random_=0x49574d50;particles={};
}
void Weather_Simulation::advance() {
    for(int n=0;n<2;++n) {
        ++frame_;
        if(weather_ && weather_!=7 && (frame_&1))update();
        if(weather_==3) {
            if(lightning_)--lightning_;
            else if(cooldown_)--cooldown_;
            else if(random(256)<2){cooldown_=480;lightning_=29;}
        }
    }
}
void Weather_Simulation::move(Particle &p,int index) {
    int dx=0,dy=0;
    if(weather_==8)dy=1;
    else if(weather_==6)dx=-1;
    else if(weather_==5){dx=-3;dy=10;}
    else if(weather_==2) {
        if(random(256)<2 && random(256)<25){p.y=0;return;}
        dy=2+(index&1);dx=-random(2);
    } else if(weather_==4) {
        if(random(256)<12){p.y=0;return;}
        dy=-4+2*(index&1);dx=-12-2*(index&1);
    } else if(p.tile==1) {
        if(!(frame_&14))p.y=0;
        return;
    } else {
        if(random(256)<12){p.tile=1;return;}
        dy=8+2*(index&1);dx=-4-2*(index&1);
    }
    p.y=(p.y+dy)&255;p.x=(p.x+dx)&255;
    if(!p.y || p.y>=160 || !p.x || p.x>=(weather_>=5?168:176))p.y=0;
}
void Weather_Simulation::update() {
    if(weather_==6 || weather_==8) {
        for(int i=0;i<6;++i) {
            auto &p=particles[i*4];
            if(!p.y) {
                if(random(256)>=(weather_==6?64:10))continue;
                p.x=random(160)+8;p.y=weather_==6?random(144)+8:8;
                p.tile=weather_==6?4:8;p.phase=random(256);p.life=random(80)+24;p.fade=0;
            } else {
                move(p,i*4);if(!p.y)continue;
                if(weather_==8) {
                    if(p.life)--p.life;else ++p.fade;
                    p.phase=(p.phase+1)&255;
                    int phase=(p.phase>>4)&3;p.tile=8+(phase==3?1:phase);
                    if(p.fade>=32)p.y=0;
                    else if(p.fade>=16)p.tile=12;
                    else if(p.fade>=8)p.tile=8;
                    else if(p.fade && p.tile==10)p.tile=9;
                }
            }
        }
        return;
    }
    if(weather_==5) {
        for(int i=0;i<capacity;++i) {
            auto &p=particles[i];if(p.y)move(p,i);
            else if(random(256)<128){p.x=random(160)+8;p.y=8;p.tile=2;}
        }
        return;
    }
    for(int n=0;n<(weather_==2?2:3);++n) {
        auto it=std::find_if(particles.begin(),particles.end(),[](const Particle &p){return !p.y;});
        if(it==particles.end())break;
        if(weather_==2 && random(256)>=102)continue;
        bool right=weather_==2?random(4)==0:random(2)==0;
        it->y=right?random(159)+1:(weather_==4?152:1);
        it->x=right?168:random(167)+8;
        it->tile=weather_==2?2:weather_==4?3:0;
    }
    for(int i=0;i<capacity;++i)if(particles[i].y)move(particles[i],i);
}
int Weather_Simulation::intensity() const {
    if(weather_==7){int phase=(frame_%60)/6;return phase<6?phase:10-phase;}
    return weather_==3?pulse[lightning_]:0;
}
std::vector<Weather_Simulation::Sprite> Weather_Simulation::sprites() const {
    std::vector<Sprite> out;out.reserve(capacity);
    if(weather_==0 || weather_==7)return out;
    for(int i=0;i<capacity;i+=(weather_==6||weather_==8?4:1)) {
        auto &p=particles[i];if(!p.y)continue;
        out.push_back({p.x-8,p.y-16,p.tile});
        if(weather_==6)for(int t=1;t<4;++t)out.push_back({p.x-8+8*t,p.y-16,4+t});
        if(weather_==8)for(int t=1;t<4;++t) {
            int cutoff=t==1?28:t==2?24:16;
            if(p.y-8*t<=0 || p.fade>=cutoff)continue;
            int tile=p.fade?12:((p.phase+8*(t-1))&8)?11:12;
            out.push_back({p.x-8,p.y-16-8*t,tile});
        }
    }
    return out;
}
int Weather_Simulation::sprite_count() const {return int(sprites().size());}
void Weather_Simulation::render(const Frame &background,const PaletteMask &palettes,Frame &output) const {
    output=background;int add=intensity();
    if(add)for(size_t p=0;p<palettes.size();++p)if(palettes[p]<7)for(int c=0;c<3;++c)
        output[p*3+c]=uint8_t(std::min(31,int(background[p*3+c])/8+add)*33/4);
    auto list=sprites();
    // A native screen has at most ten OAM sprites on each scanline.
    std::array<int,height> scanlines{};std::vector<Sprite> visible;
    for(auto &s:list) {
        bool allowed=true;
        for(int y=std::max(0,s.y);y<std::min(height,s.y+8);++y)if(scanlines[y]>=10)allowed=false;
        if(!allowed)continue;
        for(int y=std::max(0,s.y);y<std::min(height,s.y+8);++y)++scanlines[y];
        visible.push_back(s);
    }
    int palette=weather_==4?1:(weather_==2||weather_==5)?2:weather_==6?3:weather_==8?4:0;
    // Earlier OAM entries have priority at overlapping nontransparent pixels.
    for(auto it=visible.rbegin();it!=visible.rend();++it)for(int y=0;y<8;++y)for(int x=0;x<8;++x) {
        int px=it->x+x,py=it->y+y,color=tiles_[it->tile][y*8+x];
        if(!color || px<0 || px>=width || py<0 || py>=height)continue;
        for(int c=0;c<3;++c)output[(py*width+px)*3+c]=colors_[palette][color][c];
    }
}
