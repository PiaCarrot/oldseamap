#include "weather-simulation.h"
#include <cassert>
#include <chrono>
#include <iostream>
int main(int argc,char **argv) {
    assert(argc==2);Weather_Simulation simulation;std::string error;
    assert(simulation.load(argv[1],error));
    Weather_Simulation::Frame background{},out{};background.fill(80);
    Weather_Simulation::PaletteMask mask{};mask.fill(0);mask[0]=7;
    auto start=std::chrono::steady_clock::now();
    for(int weather=1;weather<=8;++weather) {
        simulation.reset(weather);int seen=0;
        for(int frame=0;frame<600;++frame) {
            simulation.advance();simulation.render(background,mask,out);
            assert(simulation.sprite_count()<=24);
            if(simulation.sprite_count())++seen;
            if(weather==3 && simulation.frame()<480)assert(simulation.intensity()==0);
            if(weather==3)assert(simulation.intensity()<=3);
            if(weather==7) {assert(simulation.sprite_count()==0);assert(simulation.intensity()<=5);assert(out[0]==80);}
        }
        assert(weather==7 || seen>0);
    }
    simulation.reset(7);
    for(int i=0;i<15;++i)simulation.advance();
    assert(simulation.intensity()==5);
    simulation.render(background,mask,out);
    assert(out[0]==80 && out[3]==123); // +5 in 5-bit RGB, text palette unchanged.
    for(int i=0;i<15;++i)simulation.advance();assert(simulation.intensity()==0);
    simulation.reset(6);simulation.particles[0]={80,80,4};simulation.advance();
    assert(simulation.particles[0].x==79 && simulation.particles[0].y==80);
    simulation.reset(5);simulation.particles[0]={80,80,2};simulation.advance();
    assert(simulation.particles[0].x==77 && simulation.particles[0].y==90);
    simulation.reset(8);simulation.particles[0]={80,80,8,0,40,0};simulation.advance();
    assert(simulation.particles[0].x==80 && simulation.particles[0].y==81);
    double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"PASS: project weather graphics/palettes, OAM budget, motion, pulses, 4800 native frames in "<<seconds<<" s\n";
}
