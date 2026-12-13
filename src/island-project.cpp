#include <algorithm>
#include <cstdio>
#include "island-project.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <set>
#include <filesystem>
#ifdef _WIN32
#include <windows.h>
#endif

namespace {
std::string read(const std::string &path) {
    std::ifstream f(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}
std::string trim(std::string s) {
    auto a=s.find_first_not_of(" \t\r\n"), b=s.find_last_not_of(" \t\r\n");
    return a==std::string::npos ? "" : s.substr(a,b-a+1);
}
bool number(std::string s, int &v) {
    s=trim(s); if(s.empty()) return false;
    int base=10;
    if(s[0]=='$') { s=s.substr(1); base=16; }
    else if(s[0]=='%') { s=s.substr(1); base=2; }
    try { size_t n; v=std::stoi(s,&n,base); return n==s.size(); } catch(...) { return false; }
}
struct Row { size_t begin,end; std::string macro; std::vector<std::string> args; };
std::vector<Row> rows(const std::string &text) {
    std::vector<Row> result; bool in_macro=false;
    for(size_t p=0;p<text.size();) {
        auto e=text.find('\n',p); if(e==std::string::npos) e=text.size(); else ++e;
        auto line=text.substr(p,e-p); line=line.substr(0,line.find(';')); line=trim(line);
        std::istringstream stream(line); std::string macro; stream>>macro;
        if(macro=="MACRO") in_macro=true;
        else if(macro=="ENDM") in_macro=false;
        else if(!in_macro) {
            Row row{p,e,macro,{}}; std::string arg;
            while(std::getline(stream,arg,',')) row.args.push_back(trim(arg));
            result.push_back(row);
        }
        p=e;
    }
    return result;
}
}
const Island_Map *Island_Project::by_id(const std::string &id) const {
    for(auto &entry:maps) if(entry.second.id==id) return &entry.second;
    return nullptr;
}
bool Island_Project::load(const std::string &root,std::string &error) {
    error.clear(); maps.clear(); points.clear();saved_points_.clear();
    root_=root; if(!root_.empty() && root_.back()!='/' && root_.back()!='\\') root_+='/';
    weather_source_=read(root_+"data/maps/weather.asm");weather_changes_.clear();
    attributes_=read(root_+"data/maps/attributes.asm");
    if(attributes_.empty()) { error="No data/maps/attributes.asm found."; return false; }
    Island_Map *current=nullptr;
    for(auto &r:rows(attributes_)) {
        if(r.macro=="map_attributes" && r.args.size()==4) {
            current=&maps[r.args[0]]; current->name=r.args[0]; current->id=r.args[1];
            int border;if(number(r.args[2],border) && border>=0 && border<=255)current->border=border;
        } else if(r.macro=="connection" && current) {
            int offset;
            if(r.args.size()!=4 || !number(r.args[3],offset)) {
                error="Unsupported connection expression in "+current->name+". Connections are read-only.";
                continue;
            }
            current->connections.push_back({r.args[0],r.args[1],r.args[2],offset});
        }
    }
    for(auto &r:rows(read(root_+"constants/map_constants.asm"))) {
        if(r.macro!="map_const" || r.args.size()<3) continue;
        for(auto &entry:maps) if(entry.second.id==r.args[0]) {
            number(r.args[1],entry.second.width); number(r.args[2],entry.second.height);
        }
    }
    spawn_source_=read(root_+"data/maps/spawn_points.asm");spawn_constants_=read(root_+"constants/map_data_constants.asm");
    std::vector<std::string> spawn_names;
    for(auto &r:rows(spawn_constants_))
        if(r.macro=="const" && r.args.size()==1 && r.args[0].rfind("SPAWN_",0)==0) spawn_names.push_back(r.args[0]);
    std::map<std::string,std::string> fly;
    for(auto &r:rows(read(root_+"data/maps/flypoints.asm")))
        if(r.macro=="db" && r.args.size()==2) fly[r.args[1]]=r.args[0];
    size_t i=0;
    for(auto &r:rows(spawn_source_)) {
        if(r.macro!="spawn" || r.args.size()!=3) continue;
        Island_Point p; p.map_id=r.args[0];
        p.name=i<spawn_names.size()?spawn_names[i]:"Spawn "+std::to_string(i); ++i;
        if(!number(r.args[1],p.x) || !number(r.args[2],p.y) || p.x<0 || p.y<0) continue;
        auto f=fly.find(p.name); if(f!=fly.end()) { p.fly=true; p.landmark=f->second; }
        points.push_back(p);
    }
    saved_points_=points;return !maps.empty();
}
bool Island_Project::save_connections(const std::string &name,const std::vector<Island_Connection> &connections,std::string &error,int border) {
    if(border < -1 || border > 255){error="Border block must be between 0 and 255.";return false;}
    error.clear();
    const std::string path=root_+"data/maps/attributes.asm";
    if(read(path)!=attributes_) { error="Map attributes changed on disk. Reload connections before saving."; return false; }
    if(!maps.count(name)) {error="Source map not found.";return false;}
    const auto &source=maps.at(name);
    std::set<std::string> directions;
    for(auto &c:connections) {
        if(c.direction!="north" && c.direction!="south" && c.direction!="west" && c.direction!="east") {
            error="Invalid connection direction."; return false;
        }
        auto it=maps.find(c.target);
        if(it==maps.end() || it->second.id!=c.id || c.target==name || !directions.insert(c.direction).second || c.offset < -255 || c.offset > 255) {
            error="Choose a different existing map, one connection per direction, and an offset between -255 and 255."; return false;
        }
        bool horizontal=c.direction=="north" || c.direction=="south";
        int source_length=horizontal?source.width:source.height,target_length=horizontal?it->second.width:it->second.height;
        if(source_length<=0 || target_length<=0 || c.offset>=source_length || c.offset+target_length<=0) {
            error="The maps must overlap by at least one block on the connected edge.";return false;
        }
    }
    auto all=rows(attributes_); size_t header=all.size(), end=all.size();
    for(size_t i=0;i<all.size();++i) {
        if(all[i].macro=="map_attributes" && all[i].args.size()==4) {
            if(header!=all.size()) { end=i; break; }
            if(all[i].args[0]==name) header=i;
        }
    }
    if(header==all.size()) { error="Map attributes not found."; return false; }
    // Preserve all unrelated source and comments; reject legacy expressions rather than dropping them.
    for(size_t i=header+1;i<end;++i) if(all[i].macro=="connection") {
        int offset;
        if(all[i].args.size()!=4 || !number(all[i].args[3],offset)) {
            error="This map has an unsupported connection expression. Edit its source directly."; return false;
        }
    }
    std::string newline=attributes_.find("\r\n")!=std::string::npos?"\r\n":"\n";
    auto &h=all[header];
    auto original=attributes_.substr(h.begin,h.end-h.begin);
    auto comment=original.find(';'); std::string suffix=comment==std::string::npos?"":" "+trim(original.substr(comment));
    std::string flags, block;
    for(auto d:{"north","south","west","east"}) for(auto &c:connections) if(c.direction==d) {
        std::string upper=d; for(char &ch:upper) ch=static_cast<char>(std::toupper(ch));
        if(!flags.empty()) flags+=" | ";
        flags+=upper;
        block+="\tconnection "+c.direction+", "+c.target+", "+c.id+", "+std::to_string(c.offset)+newline;
    }
    if(flags.empty()) flags="0";
    std::string output=attributes_.substr(0,h.begin)+"\tmap_attributes "+h.args[0]+", "+h.args[1]+", "+h.args[2]+", "+flags+suffix+newline+block;
    size_t p=h.end;
    for(size_t i=header+1;i<end;++i) if(all[i].macro=="connection") {
        output+=attributes_.substr(p,all[i].begin-p);
        auto line=attributes_.substr(all[i].begin,all[i].end-all[i].begin);
        auto c=line.find(';'); if(c!=std::string::npos) output+="\t"+trim(line.substr(c))+newline;
        p=all[i].end;
    }
    output+=attributes_.substr(p);
    if(border>=0) {
        // Border-only edits replace just the third argument, preserving every other byte.
        bool same=connections.size()==source.connections.size();
        for(size_t i=0;same && i<connections.size();++i){auto &a=connections[i],&b=source.connections[i];same=a.direction==b.direction && a.target==b.target && a.id==b.id && a.offset==b.offset;}
        if(same)output=attributes_;
        auto parsed=rows(output);
        for(auto &r:parsed)if(r.macro=="map_attributes" && r.args.size()==4 && r.args[0]==name){
            auto a=output.find(',',r.begin);a=output.find(',',a+1)+1;auto b=output.find(',',a);
            while(a<b && (output[a]==' ' || output[a]=='\t'))++a;
            while(b>a && (output[b-1]==' ' || output[b-1]=='\t'))--b;
            if(border!=source.border){char value[8];snprintf(value,sizeof(value),"$%02X",border);output.replace(a,b-a,value);}break;
        }
    }
    if(output==attributes_) {maps[name].connections=connections;return true;}
    // Copying over an existing file can fail with ERROR_FILE_EXISTS on WSL
    // shares under MinGW. Write the previous contents directly instead.
    std::ofstream backup(path+".bak",std::ios::binary|std::ios::trunc);
    backup.write(attributes_.data(),attributes_.size());backup.close();
    if(!backup) {error="Cannot update attributes.asm.bak. Map attributes were left unchanged.";return false;}
    std::error_code ec;
    std::ofstream out(path+".tmp",std::ios::binary|std::ios::trunc); out<<output; out.close();
    if(!out) { error="Cannot write map attributes."; return false; }
#ifdef _WIN32
    if(!MoveFileExA((path+".tmp").c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        error="Cannot replace map attributes."; return false;
    }
#else
    std::filesystem::rename(path+".tmp",path,ec);
    if(ec) { error="Cannot replace map attributes: "+ec.message(); return false; }
#endif
    attributes_=output; maps[name].connections=connections;if(border>=0)maps[name].border=border;
    return true;
}

std::vector<Island_Dive> Island_Project::dive_links(const std::string &name) const {
    std::vector<Island_Dive> links;
    if(!maps.count(name))return links;
    for(auto &r:rows(read(root_+"maps/"+name+".asm"))) {
        if(r.macro!="divemap" || (r.args.size()!=1 && r.args.size()!=3))continue;
        auto target=by_id(r.args[0]);if(!target)continue;
        Island_Dive link{target->name,0,0};
        if(r.args.size()==3 && (!number(r.args[1],link.dx) || !number(r.args[2],link.dy)))continue;
        if(link.dx < -128 || link.dx > 127 || link.dy < -128 || link.dy > 127)continue;
        bool duplicate=false;for(auto &old:links)if(old.target==link.target && old.dx==link.dx && old.dy==link.dy)duplicate=true;
        if(!duplicate)links.push_back(link);
    }
    return links;
}

bool Island_Project::move_point(const std::string &name,int x,int y) {
    for(auto &p:points)if(p.name==name){auto map=by_id(p.map_id);if(!map || x<0 || y<0 || x>=map->width*2 || y>=map->height*2 || x>255 || y>255)return false;p.x=x;p.y=y;return true;}return false;
}
bool Island_Project::points_modified() const {
    if(points.size()!=saved_points_.size())return true;
    for(size_t i=0;i<points.size();++i)if(points[i].x!=saved_points_[i].x || points[i].y!=saved_points_[i].y)return true;return false;
}
bool Island_Project::save_points(std::string &error) {
    error.clear();if(!points_modified())return true;
    auto path=root_+"data/maps/spawn_points.asm",disk=read(path);
    if(read(root_+"constants/map_data_constants.asm")!=spawn_constants_){error="Spawn constants changed on disk. Reopen the map before saving points.";return false;}
    std::vector<Row> before,now;for(auto &r:rows(spawn_source_))if(r.macro=="spawn")before.push_back(r);for(auto &r:rows(disk))if(r.macro=="spawn")now.push_back(r);
    std::vector<size_t> point_rows;
    for(size_t i=0;i<before.size();++i){int x,y;auto &r=before[i];if(r.args.size()==3 && number(r.args[1],x) && number(r.args[2],y) && x>=0 && y>=0)point_rows.push_back(i);}
    if(before.size()!=now.size() || point_rows.size()!=points.size()){error="Spawn table structure is unsupported or changed. No points were saved.";return false;}
    for(size_t i=0;i<before.size();++i)if(before[i].args.size()!=3 || now[i].args.size()!=3 || before[i].args[0]!=now[i].args[0]){error="Spawn table order changed. Reopen the map before saving points.";return false;}
    auto output=disk;
    for(size_t i=points.size();i-->0;){auto &p=points[i];if(p.x==saved_points_[i].x && p.y==saved_points_[i].y)continue;
        auto row=point_rows[i];
        if(before[row].args!=now[row].args){error="This spawn point changed on disk. Reopen the map before saving.";return false;}
        auto line=output.substr(now[row].begin,now[row].end-now[row].begin);auto comma1=line.find(','),comma2=line.find(',',comma1+1),end=line.find(';',comma2+1);if(end==std::string::npos)end=line.size();
        auto replace=[&](size_t a,size_t b,int value){while(a<b && (line[a]==' ' || line[a]=='\t'))++a;while(b>a && (line[b-1]==' ' || line[b-1]=='\t' || line[b-1]=='\r' || line[b-1]=='\n'))--b;line.replace(a,b-a,std::to_string(value));};
        replace(comma2+1,end,p.y);replace(comma1+1,comma2,p.x);output.replace(now[row].begin,now[row].end-now[row].begin,line);
    }
    std::ofstream backup(path+".bak",std::ios::binary|std::ios::trunc);backup<<disk;backup.close();if(!backup){error="Cannot back up spawn points.";return false;}
    std::ofstream out(path+".tmp",std::ios::binary|std::ios::trunc);out<<output;out.close();if(!out || read(path)!=disk){error="Spawn points changed or could not be staged. No points were saved.";return false;}
#ifdef _WIN32
    if(!MoveFileExA((path+".tmp").c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){error="Cannot replace spawn points.";return false;}
#else
    std::error_code ec;std::filesystem::rename(path+".tmp",path,ec);if(ec){error="Cannot replace spawn points.";return false;}
#endif
    spawn_source_=output;
    // Refresh coordinates of untouched rows merged from other tabs.
    std::vector<Row> updated;for(auto &r:rows(output))if(r.macro=="spawn")updated.push_back(r);
    for(size_t i=0;i<points.size();++i){auto &r=updated[point_rows[i]];number(r.args[1],points[i].x);number(r.args[2],points[i].y);}
    saved_points_=points;return true;
}

std::vector<std::string> Island_Project::weather_types() const {
    std::vector<std::string> types;for(auto &r:rows(read(root_+"constants/map_data_constants.asm")))if(r.macro=="const" && r.args.size()==1 && r.args[0].rfind("OW_WEATHER_",0)==0)types.push_back(r.args[0]);return types;
}
bool Island_Project::weather_for(const std::string &name,std::pair<std::string,std::string> &value,std::string &error) const {
    error.clear();value={};if(!maps.count(name)){error="Open a project map first.";return false;}
    if(weather_source_.find("MapWeather:")==std::string::npos){error="No supported data/maps/weather.asm table found.";return false;}
    auto staged=weather_changes_.find(name);if(staged!=weather_changes_.end()){value=staged->second;return true;}
    int count=0;for(auto &r:rows(weather_source_))if(r.macro=="map_weather" && !r.args.empty() && r.args[0]==maps.at(name).id){
        if(++count>1 || (r.args.size()!=2 && r.args.size()!=3)){error="Unsupported or duplicate weather entry. Edit its source directly.";return false;}
        value={r.args[1],r.args.size()==3?r.args[2]:r.args[1]};
    }
    auto types=weather_types();for(auto &v:{value.first,value.second})if(!v.empty() && std::find(types.begin(),types.end(),v)==types.end()){error="This weather entry uses an unsupported expression. Edit its source directly.";return false;}return true;
}
bool Island_Project::set_weather(const std::string &name,const std::string &day,const std::string &night,std::string &error) {
    std::pair<std::string,std::string> old;if(!weather_for(name,old,error))return false;
    auto types=weather_types();if(day.empty()!=night.empty() || (!day.empty() && (std::find(types.begin(),types.end(),day)==types.end() || std::find(types.begin(),types.end(),night)==types.end()))){error="Choose valid daytime and nighttime weather.";return false;}
    auto previous=weather_changes_;weather_changes_.erase(name);std::pair<std::string,std::string> original;if(!weather_for(name,original,error)){weather_changes_=previous;return false;}
    if(original!=std::make_pair(day,night))weather_changes_[name]={day,night};return true;
}
bool Island_Project::save_weather(std::string &error) {
    error.clear();if(!weather_modified())return true;auto path=root_+"data/maps/weather.asm";
    if(read(path)!=weather_source_){error="Map weather changed on disk. Reopen the map before saving weather.";return false;}
    auto output=weather_source_;std::string nl=output.find("\r\n")!=std::string::npos?"\r\n":"\n";
    for(auto &change:weather_changes_){bool found=false;auto id=maps.at(change.first).id;auto value=change.second;
        auto all=rows(output);for(auto &r:all)if(r.macro=="map_weather" && !r.args.empty() && r.args[0]==id){
            auto line=output.substr(r.begin,r.end-r.begin);auto comment=line.find(';');std::string suffix=comment==std::string::npos?"":" "+trim(line.substr(comment));
            auto prefix=line.substr(0,line.find_first_not_of(" \t"));std::string replacement=value.first.empty()?(suffix.empty()?"":prefix+trim(suffix)+nl):prefix+"map_weather "+id+", "+value.first+(value.second==value.first?"":", "+value.second)+suffix+nl;
            output.replace(r.begin,r.end-r.begin,replacement);found=true;break;
        }
        if(!found && !value.first.empty()){size_t end=std::string::npos;bool table=false;for(auto &r:all){if(r.macro=="MapWeather:" || r.macro=="MapWeather::")table=true;if(table && r.macro=="db" && r.args.size()==1 && r.args[0]=="-1"){end=r.begin;break;}}
            if(end==std::string::npos){error="Cannot locate the map-weather terminator. No weather was saved.";return false;}
            output.insert(end,"\tmap_weather "+id+", "+value.first+(value.second==value.first?"":", "+value.second)+nl);
        }
    }
    std::ofstream backup(path+".bak",std::ios::binary|std::ios::trunc);backup<<weather_source_;backup.close();if(!backup){error="Cannot back up map weather.";return false;}
    std::ofstream file(path+".tmp",std::ios::binary|std::ios::trunc);file<<output;file.close();if(!file || read(path)!=weather_source_){error="Map weather changed or could not be staged. No weather was saved.";return false;}
#ifdef _WIN32
    if(!MoveFileExA((path+".tmp").c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){error="Cannot replace map weather.";return false;}
#else
    std::error_code ec;std::filesystem::rename(path+".tmp",path,ec);if(ec){error="Cannot replace map weather.";return false;}
#endif
    weather_source_=output;weather_changes_.clear();return true;
}
