#ifndef WEATHER_PREVIEW_H
#define WEATHER_PREVIEW_H
#include "weather-simulation.h"
#include "colors.h"
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Box.H>
class Main_Window;
class Weather_Preview : public Fl_Double_Window {
    friend class Editor_Test;
    Main_Window *owner_;
    Weather_Simulation simulation_;
    Weather_Simulation::Frame background_{},frame_{};
    Weather_Simulation::PaletteMask mask_{};
    std::array<uint8_t,480*432*3> scaled_{};
    PalVec overcast_, extra_overcast_;
    bool ready_=false,dirty_=true;
    int camera_x_=-1,camera_y_=-1;
    Fl_Box *status_;
    void refresh_background();
    void compose();
public:
    Weather_Preview(Main_Window *owner);
    void configure(int weather);
    void tick();
    void invalidate() { dirty_=true; }
    void draw() override;
};
#endif
