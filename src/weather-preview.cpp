#include "weather-preview.h"
#include "navel-cable.h"
#include "main-window.h"
#include <FL/fl_draw.H>
#include <algorithm>
#include <filesystem>
static const char *weather_names[]={"None","Rain","Snow","Thunderstorm","Sandstorm","Hail","Fog","Sunlight","Shooting stars"};
Weather_Preview::Weather_Preview(Main_Window *owner):Fl_Double_Window(504,488,"Weather preview"),owner_(owner) {
    status_=new Fl_Box(12,450,480,32);
    status_->labelsize(12);status_->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
    end();resizable(nullptr);
    callback([](Fl_Widget *,void *v){auto owner=static_cast<Weather_Preview *>(v)->owner_;owner->set_weather(0);owner->save_view_settings();},this);
}
void Weather_Preview::configure(int weather) {
    std::string error;ready_=simulation_.load(owner_->_directory,error);
    simulation_.reset(weather);dirty_=true;
    overcast_=Color::parse_palettes((std::filesystem::path(owner_->_directory)/"gfx/tilesets/bg_tiles_overcast.pal").string().c_str());
    extra_overcast_=Color::parse_palettes((std::filesystem::path(owner_->_directory)/"gfx/tilesets/outdoor_lighting_overcast.pal").string().c_str());
    copy_label((std::string("Weather preview - ")+weather_names[weather]).c_str());
    status_->copy_label(ready_?"160 x 144 game pixels. Move over the map to position the camera.":error.c_str());
    refresh_background();compose();
}
void Weather_Preview::refresh_background() {
    auto &map=owner_->_map;
    if(!map.size())return;
    int cx=owner_->_status_event_x,cy=owner_->_status_event_y;
    if(cx==INT_MIN || cy==INT_MIN) {
        if(camera_x_>=0 && !dirty_)return;
        cx=map.width();cy=map.height();
    }
    int x=std::clamp(cx*16-72,0,std::max(0,int(map.width())*32-160));
    int y=std::clamp(cy*16-64,0,std::max(0,int(map.height())*32-144));
    if(!dirty_ && x==camera_x_ && y==camera_y_)return;
    camera_x_=x;camera_y_=y;dirty_=false;
    // Sample only one native screen. No full-map image, palette mutation or disk reads per frame.
    bool overcast=simulation_.weather()>0 && simulation_.weather()!=7 && simulation_.weather()!=8 && map.is_outside();
    int period=owner_->palettes()==Palettes::MORN?0:owner_->palettes()==Palettes::NITE?2:1;
    bool extra=owner_->palettes()>=Palettes::DAWN && owner_->palettes()<=Palettes::DUSK;
    if(extra)period=int(owner_->palettes())-int(Palettes::DAWN);
    else if(owner_->palettes()==Palettes::SUNSET)period=3;
    const auto &weather_colors=extra?extra_overcast_:overcast_;
    for(int py=0;py<144;++py)for(int px=0;px<160;++px) {
        size_t p=py*160+px;int mx=x+px,my=y+py;
        if(mx>=map.width()*32 || my>=map.height()*32){mask_[p]=7;for(int c=0;c<3;++c)background_[p*3+c]=32;continue;}
        auto id=map.block(mx/32,my/32)->id();
        if(id>=owner_->_metatileset.size())continue;
        auto tile=owner_->_metatileset.metatile(id)->tile((mx%32)/8,(my%32)/8);
        auto dt=owner_->_metatileset.const_tileset().const_tile_or_roof(tile->index());
        int tx=mx%8,ty=my%8;if(tile->x_flip())tx=7-tx;if(tile->y_flip())ty=7-ty;
        int pal=int(tile->palette());mask_[p]=uint8_t(pal);
        const auto rgb=dt->const_colored_pixel(tile->palette(),tx,ty);
        for(int c=0;c<3;++c) background_[p*3+c]=overcast && weather_colors.size()>=size_t((period+1)*8)?
            uint8_t(weather_colors[period*8+pal][int(dt->hue(tx,ty))][c]*33/4):rgb[c];
    }
    if(owner_->has_navel_cable()) owner_->navel_cable().draw(owner_->palettes(), x,y,160,144,
        [&](int px,int py,unsigned char r,unsigned char g,unsigned char b){ auto dest=&background_[3*(py*160+px)]; dest[0]=r; dest[1]=g; dest[2]=b; });
}
void Weather_Preview::compose() {
    simulation_.render(background_,mask_,frame_);
    // Integer nearest-neighbor scaling into reusable storage; no per-frame image allocation.
    for(int y=0;y<432;++y)for(int x=0;x<480;++x)for(int c=0;c<3;++c)
        scaled_[(y*480+x)*3+c]=frame_[((y/3)*160+x/3)*3+c];
}
void Weather_Preview::tick() {
    if(!ready_)return;
    refresh_background();simulation_.advance();compose();
    damage(FL_DAMAGE_USER1);
}
void Weather_Preview::draw() {
    // Animation dirties just this small window. The editor/connection canvases stay untouched.
    if(damage() & ~FL_DAMAGE_USER1)Fl_Double_Window::draw();
    fl_draw_image(scaled_.data(),12,12,480,432,3);
}
