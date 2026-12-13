#ifndef ISLAND_PROJECT_H
#define ISLAND_PROJECT_H
#include <string>
#include <vector>
#include <map>
struct Island_Connection { std::string direction, target, id; int offset = 0; };
struct Island_Map {
    std::string name, id;
    int width = 0, height = 0, border = -1;
    std::vector<Island_Connection> connections;
};
struct Island_Dive { std::string target; int dx=0, dy=0; };
struct Island_Point {
    std::string name, map_id, landmark;
    int x = 0, y = 0;
    bool fly = false;
};
class Island_Project {
    std::string root_, attributes_, spawn_source_, spawn_constants_;
    std::vector<Island_Point> saved_points_;
    std::string weather_source_;
    std::map<std::string,std::pair<std::string,std::string>> weather_changes_;
public:
    std::map<std::string, Island_Map> maps;
    std::vector<Island_Point> points;
    std::vector<std::string> weather_types() const;
    bool weather_for(const std::string &name,std::pair<std::string,std::string> &value,std::string &error) const;
    bool set_weather(const std::string &name,const std::string &day,const std::string &night,std::string &error);
    bool weather_modified() const {return !weather_changes_.empty();}
    bool save_weather(std::string &error);
    bool move_point(const std::string &name,int x,int y);
    bool points_modified() const;
    bool save_points(std::string &error);
    bool load(const std::string &root, std::string &error);
    std::vector<Island_Dive> dive_links(const std::string &name) const;
    const Island_Map *by_id(const std::string &id) const;
    bool save_connections(const std::string &name, const std::vector<Island_Connection> &connections, std::string &error, int border = -1);
};
#endif
