#ifndef WEATHER_SIMULATION_H
#define WEATHER_SIMULATION_H
#include <array>
#include <cstdint>
#include <string>
#include <vector>
// Native GBC camera and OAM budget, independent of map dimensions.
class Weather_Simulation {
public:
    static constexpr int width=160,height=144,capacity=24;
    using Frame=std::array<uint8_t,width*height*3>;
    using PaletteMask=std::array<uint8_t,width*height>;
    struct Particle { int x=0,y=0,tile=0,phase=0,life=0,fade=0; };
    std::array<Particle,capacity> particles{};
    bool load(const std::string &root,std::string &error);
    void reset(int weather);
    void advance(); // two 60 Hz game frames (one 30 Hz weather update)
    void render(const Frame &background,const PaletteMask &palettes,Frame &output) const;
    int weather() const { return weather_; }
    int intensity() const;
    int frame() const { return frame_; }
    int sprite_count() const;
private:
    struct Sprite { int x,y,tile; };
    std::array<std::array<uint8_t,64>,13> tiles_{};
    std::array<std::array<std::array<uint8_t,3>,4>,5> colors_{};
    int weather_=0,frame_=0,cooldown_=480,lightning_=0;
    uint32_t random_=0x49574d50;
    int random(int limit);
    void update();
    void move(Particle &p,int index);
    std::vector<Sprite> sprites() const;
};
#endif
