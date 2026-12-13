#include "island-project.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
static std::string read(const std::filesystem::path &p) {std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static void write(const std::filesystem::path &p,const std::string &s) {std::ofstream f(p,std::ios::binary);f<<s;}
int main(int argc,char **argv) {
    Island_Project real;std::string error;
    assert(argc==2 && real.load(argv[1],error));
    assert(error.empty() || error.find("Unsupported connection expression")!=std::string::npos);assert(real.maps.at("ValenciaIsland").width==24);
    assert(real.by_id("VALENCIA_ISLAND")->name=="ValenciaIsland");
    bool fly=false,home=false;
    for(auto &p:real.points) {
        if(p.name=="SPAWN_VALENCIA") {assert(p.fly && p.x==15 && p.y==6);fly=true;}
        if(p.name=="SPAWN_HOME") {assert(!p.fly && p.x==3 && p.y==3);home=true;}
    }
    assert(fly&&home);
    auto root=std::filesystem::current_path()/"tmp/island-editor-source-tests";
    std::filesystem::create_directories(root/"data/maps"); std::filesystem::create_directories(root/"constants");
    auto attr=root/"data/maps/attributes.asm";
    std::string original="MACRO connection\r\n\tconnection \\1, \\2, \\3, (\\4)-(\\5)\r\nENDM\r\n"
        "\tmap_attributes A, A_ID, $10, NORTH ; map comment\r\n"
        "\tconnection north, B, B_ID, -2 ; edge comment\r\n; keep this\r\n"
        "\tmap_attributes B, B_ID, $20, 0\r\n";
    write(attr,original);write(root/"constants/map_constants.asm","\tmap_const A_ID, 10, 8\n\tmap_const B_ID, 6, 12\n");
    Island_Project p; assert(p.load(root.string(),error));assert(p.maps.size()==2);
    assert(p.maps.at("A").border==16 && p.maps.at("B").border==32);
    assert(p.save_connections("A",p.maps.at("A").connections,error,42));
    auto border_expected=original;border_expected.replace(border_expected.find("$10"),3,"$2A");
    assert(read(attr)==border_expected && read(attr.string()+".bak")==original);
    assert(p.maps.at("A").border==42);
    assert(p.save_connections("A",p.maps.at("A").connections,error,42));assert(read(attr)==border_expected);
    assert(!p.save_connections("A",p.maps.at("A").connections,error,256));assert(read(attr)==border_expected);
    write(attr,border_expected+"; external change\n");assert(!p.save_connections("A",p.maps.at("A").connections,error,43));assert(read(attr)==border_expected+"; external change\n");
    write(attr,original);assert(p.load(root.string(),error));
    assert(p.save_connections("A",{{"east","B","B_ID",2},{"north","B","B_ID",-1}},error));
    auto saved=read(attr);assert(saved.find("NORTH | EAST ; map comment")!=std::string::npos);
    assert(saved.find("; edge comment")!=std::string::npos && saved.find("; keep this")!=std::string::npos);
    assert(saved.find("\tmap_attributes B, B_ID, $20, 0\r\n")!=std::string::npos);
    assert(read(attr.string()+".bak")==original);
    for(int i=0;i<12;++i) {
        auto previous=read(attr);
        if(!p.save_connections("A",{{"east","B","B_ID",i%6}},error)){std::cerr<<error<<std::endl;assert(false);}
        assert(read(attr.string()+".bak")==previous);
    }
    assert(p.save_connections("A",{},error));assert(read(attr).find("A_ID, $10, 0")!=std::string::npos);
    auto prior_backup=read(attr.string()+".bak"),unchanged=read(attr);
    auto timestamp=std::filesystem::last_write_time(attr.string()+".bak");
    assert(p.save_connections("A",{},error));assert(read(attr)==unchanged && read(attr.string()+".bak")==prior_backup);
    assert(std::filesystem::last_write_time(attr.string()+".bak")==timestamp);
    // If a backup cannot be written, preserve the actual source file.
    std::filesystem::remove(attr.string()+".bak");std::filesystem::create_directory(attr.string()+".bak");
    assert(!p.save_connections("A",{{"east","B","B_ID",1}},error));assert(read(attr)==unchanged);
    std::filesystem::remove(attr.string()+".bak");
    assert(!p.save_connections("A",{{"north","Missing","MISSING",0}},error));
    write(attr,read(attr)+"; external change\n");
    assert(!p.save_connections("A",{},error) && error.find("changed on disk")!=std::string::npos);
    // Unsupported expressions must never be silently lost on save.
    write(attr,"\tmap_attributes A, A_ID, $10, NORTH\n\tconnection north, B, B_ID, 1 + 2\n\tmap_attributes B, B_ID, $20, 0\n");
    assert(p.load(root.string(),error));assert(!error.empty());assert(!p.save_connections("A",{},error));
    write(attr,original);auto spawns=root/"data/maps/spawn_points.asm";
    std::string spawn_original="MACRO spawn\r\n; leave macro intact\r\nENDM\r\nSpawnPoints:\r\n\tspawn A_ID,  1,  2 ; first\r\n\tspawn B_ID, 3, 4 ; second\r\n\tspawn N_A, -1, -1 ; sentinel\r\n";
    write(spawns,spawn_original);write(root/"constants/map_data_constants.asm","\tconst SPAWN_A\n\tconst SPAWN_B\n");
    assert(p.load(root.string(),error));Island_Project q;assert(q.load(root.string(),error));
    assert(!p.move_point("SPAWN_A",20,0) && !p.points_modified());assert(p.move_point("SPAWN_A",5,6));assert(p.points_modified());assert(read(spawns)==spawn_original);
    assert(q.move_point("SPAWN_B",7,8) && q.save_points(error));assert(p.save_points(error));
    auto expected=spawn_original;expected.replace(expected.find("1,  2"),5,"5,  6");expected.replace(expected.find("3, 4"),4,"7, 8");assert(read(spawns)==expected && !p.points_modified());
    assert(p.move_point("SPAWN_A",9,10));assert(q.move_point("SPAWN_A",11,12));assert(!q.save_points(error));assert(read(spawns)==expected);assert(p.save_points(error));assert(p.save_points(error));
    Island_Project reload;assert(reload.load(root.string(),error));assert(reload.points[0].x==9 && reload.points[0].y==10 && reload.points[1].x==7);
    auto weather=root/"data/maps/weather.asm";std::string weather_original="; keep header\r\nMACRO map_weather\r\nENDM\r\nMapWeather:\r\n\tmap_weather A_ID, OW_WEATHER_RAIN ; keep comment\r\n\tdb -1\r\n; keep trailer\r\n";
    write(weather,weather_original);write(root/"constants/map_data_constants.asm",read(root/"constants/map_data_constants.asm")+"\tconst OW_WEATHER_NONE\n\tconst OW_WEATHER_RAIN\n\tconst OW_WEATHER_SNOW\n");assert(p.load(root.string(),error));std::pair<std::string,std::string> w;
    assert(p.weather_for("A",w,error) && w.first=="OW_WEATHER_RAIN" && w.second==w.first);
    assert(p.set_weather("A",w.first,w.second,error) && !p.weather_modified());assert(p.save_weather(error) && read(weather)==weather_original);
    assert(!p.set_weather("A","INVALID","OW_WEATHER_NONE",error) && !p.weather_modified());
    assert(p.set_weather("A","OW_WEATHER_NONE","OW_WEATHER_SNOW",error));assert(read(weather)==weather_original);assert(p.save_weather(error));
    auto changed=read(weather);assert(changed.find("map_weather A_ID, OW_WEATHER_NONE, OW_WEATHER_SNOW ; keep comment\r\n")!=std::string::npos);
    assert(p.set_weather("B","OW_WEATHER_NONE","OW_WEATHER_NONE",error));write(weather,changed+"; external edit\n");assert(!p.save_weather(error) && read(weather)==changed+"; external edit\n");write(weather,changed);assert(p.save_weather(error));
    assert(read(weather).find("\tmap_weather B_ID, OW_WEATHER_NONE\r\n\tdb -1")!=std::string::npos);
    assert(p.set_weather("A","","",error) && p.save_weather(error));auto removed=read(weather);assert(removed.find("map_weather A_ID")==std::string::npos && removed.find("; keep comment\r\n")!=std::string::npos && removed.find("; keep trailer\r\n")!=std::string::npos);
    assert(p.load(root.string(),error) && p.weather_for("A",w,error) && w.first.empty());
    std::cout<<"PASS: real project mapping, fly/spawn coordinates, source-preserving save, removal, stale write rejection, unsupported expression safety\n";
}
