#include "item-balls.h"
#include <regex>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <map>
namespace Item_Balls {
std::vector<std::string> trainer_moves(const std::string &root) {
    std::vector<std::string> result;std::istringstream in(read(root+"/constants/move_constants.asm"));std::string line;std::smatch m;
    while(std::getline(in,line)){if(line.find("DEF NUM_ATTACKS")!=std::string::npos)break;if(std::regex_search(line,m,std::regex(R"(^\s*const\s+([A-Z][A-Z0-9_]*))")))result.push_back(m[1]);}return result;
}
namespace {
std::string trim_trainer(std::string s){auto a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");return a==std::string::npos?"":s.substr(a,b-a+1);}
std::string staged_source(const std::string &path,const std::vector<Source_Update>&updates){for(auto &u:updates)if(u.path==path)return u.output;return read(path);}
bool party_region(const std::string &root,const NPC_Placement &npc,const std::vector<Source_Update> &updates,std::string &source,size_t &begin,size_t &end) {
    auto constants=staged_source(root+"/constants/trainer_constants.asm",updates);std::istringstream in(constants);std::string line;std::smatch m;int class_index=-1,selected_class=-1,party_index=-1,n=0;bool selected=false;
    while(std::getline(in,line)){
        if(std::regex_search(line,m,std::regex(R"(^\s*trainerclass\s+([A-Z][A-Z0-9_]*))"))){if(m[1]=="TRAINER_NONE")continue;++class_index;selected=m[1]==npc.trainer_class;if(selected)selected_class=class_index;n=0;}
        else if(selected && std::regex_search(line,m,std::regex(R"(^\s*const\s+([A-Z][A-Z0-9_]*))"))){if(m[1]==npc.trainer_id)party_index=n;++n;}
    }
    if(selected_class<0 || party_index<0)return false;
    std::istringstream pointers(read(root+"/data/trainers/party_pointers.asm"));int i=-1;std::string group;
    while(std::getline(pointers,line)){if(std::regex_search(line,m,std::regex(R"(^\s*dba\s+(\w+))"))){if(++i==selected_class){group=m[1];break;}}else if(std::regex_search(line,std::regex(R"(^\s*db\s+0\s*,\s*0\s*,\s*0)")))++i;}
    if(group.empty())return false;source=staged_source(root+"/data/trainers/parties.asm",updates);
    if(!std::regex_search(source,m,std::regex("(^|\\n)"+group+R"(:[^\n]*\n)")))return false;
    size_t at=m.position()+m.length();auto tail=source.substr(at);std::regex boundary(R"((^|\n)[ \t]*(next_list_item|end_list_items)\b)");i=0;bool found=false;
    for(auto it=std::sregex_iterator(tail.begin(),tail.end(),boundary);it!=std::sregex_iterator();++it){auto offset=at+it->position()+(*it)[1].length();if(found){end=offset;return true;}if((*it)[2]=="end_list_items")return false;if(i++==party_index){begin=offset;found=true;}}
    return false;
}
}
std::string ability_name(const std::string &root,const std::string &species,int slot) {
    static std::string cached_root;static std::map<std::string,std::array<std::string,3>> cache;
    if(cached_root!=root){cached_root=root;cache.clear();std::error_code ec;
        for(auto it=std::filesystem::recursive_directory_iterator(std::filesystem::u8path(root)/"data/pokemon/base_stats",ec);!ec && it!=std::filesystem::recursive_directory_iterator();it.increment(ec))if(it->path().extension()==".asm"){
            auto id=it->path().stem().u8string();for(auto &c:id)c=char(std::toupper(static_cast<unsigned char>(c)));
            auto source=read(it->path().u8string());std::smatch m;
            if(std::regex_search(source,m,std::regex(R"(db\s+([A-Z][A-Z0-9_]*),\s*([A-Z][A-Z0-9_]*)\s*;[^\n]*[Aa]bility)"))){cache[id][0]=m[1];cache[id][1]=m[2];}
        }
        std::istringstream hidden(read(root+"/data/pokemon/hidden_abilities.asm"));std::string line;std::smatch m;
        while(std::getline(hidden,line))if(std::regex_search(line,m,std::regex(R"(^\s*db\s+([A-Z][A-Z0-9_]*)\s*;\s*([A-Z][A-Z0-9_]*))")))cache[m[2]][2]=m[1];
    }
    auto it=cache.find(species);if(it==cache.end() || slot<1 || slot>3 || it->second[slot-1].empty())return "Unknown";
    auto result=it->second[slot-1];if(result=="NO_ABILITY")return "Unavailable";std::replace(result.begin(),result.end(),'_',' ');return result;
}
bool read_trainer_party(const std::string &root,NPC_Placement &npc,const std::vector<Source_Update> &updates) try {
    std::string source;size_t begin,end;if(!party_region(root,npc,updates,source,begin,end))return false;
    std::istringstream in(source.substr(begin,end-begin));std::string line,type;std::smatch m;bool header=false;std::vector<std::pair<std::string,std::string>> fields;npc.trainer_comments.clear();
    while(std::getline(in,line)){
        auto semi=line.find(';');if(semi!=std::string::npos){npc.trainer_comments+=line.substr(semi)+"\n";line.resize(semi);}line=trim_trainer(line);if(line.empty() || line=="next_list_item")continue;
        if(!header){if(!std::regex_match(line,m,std::regex(R"T(db\s+"([^"@]+)@"\s*,\s*(.+))T")))return false;npc.trainer_name=m[1];type=m[2];header=true;continue;}
        if(!std::regex_match(line,m,std::regex(R"((db|dw)\s+(.+))")))return false;std::istringstream values(m[2]);std::string value;while(std::getline(values,value,','))fields.emplace_back(m[1],trim_trainer(value));
    }
    bool item=false,ability=false,evs=false,form=false,happiness=false,use_items=false;npc.custom_moves=false;
    std::istringstream types(type);std::string token;
    while(std::getline(types,token,'|')){token=trim_trainer(token);if(!std::regex_match(token,std::regex("TRAINERTYPE_(NORMAL|MOVES|ITEM|ABILITY|ITEM_MOVES|ITEM_MOVES_ABILITY|ITEM_MOVES_ABILITY_EVS|EVS|FORM|HAPPINESS|USE_ITEMS)")))return false;
        if(token=="TRAINERTYPE_USE_ITEMS"){use_items=true;continue;}item|=token.find("ITEM")!=std::string::npos;ability|=token.find("ABILITY")!=std::string::npos;npc.custom_moves|=token.find("MOVES")!=std::string::npos;evs|=token.find("EVS")!=std::string::npos;form|=token.find("FORM")!=std::string::npos;happiness|=token.find("HAPPINESS")!=std::string::npos;
    }
    npc.trainer_extra_flags=(evs?" | TRAINERTYPE_EVS":"")+std::string(form?" | TRAINERTYPE_FORM":"")+(happiness?" | TRAINERTYPE_HAPPINESS":"")+(use_items?" | TRAINERTYPE_USE_ITEMS":"");
    size_t i=0;auto take=[&](const std::string &macro,std::string &value){if(i>=fields.size() || fields[i].first!=macro)return false;value=fields[i++].second;return true;};std::string value;
    if(use_items)for(auto &battle_item:npc.trainer_items)if(!take("dw",battle_item))return false;
    npc.party.clear();bool done=false;
    while(i<fields.size()){
        if(!take("db",value))return false;if(value=="-1"){done=true;break;}Trainer_Mon mon;{size_t used=0;mon.level=std::stoi(value,&used);if(used!=value.size())return false;}if(!take("dw",mon.species))return false;
        if(item && !take("dw",mon.item))return false;if(npc.custom_moves)for(auto &move:mon.moves)if(!take("dw",move))return false;
        if(ability){if(!take("db",value))return false;size_t used=0;mon.ability=std::stoi(value,&used);if(used!=value.size())return false;}
        int extra=(evs?6:0)+(form?1:0)+(happiness?1:0);for(int j=0;j<extra;++j){if(!take("db",value))return false;size_t used=0;int n=std::stoi(value,&used);if(used!=value.size() || n<0 || n>255)return false;mon.extra_data.push_back(n);}
        npc.party.push_back(mon);if(npc.party.size()>6)return false;
    }
    return header && done && i==fields.size() && !npc.party.empty();
} catch(const std::exception &){return false;}
bool stage_trainer(const std::string &root,NPC_Placement &npc,std::vector<Source_Update> &updates,std::string &error,bool editing) try {
    // Work on a private copy so a rejected party cannot partially stage a file.
    auto staged=updates;
    auto get=[&](const std::string &relative)->Source_Update&{auto path=root+"/"+relative;for(auto &u:staged)if(u.path==path)return u;auto data=read(path);staged.push_back({path,data,data});return staged.back();};
    get("constants/trainer_constants.asm");get("data/trainers/parties.asm");
    auto &constants=get("constants/trainer_constants.asm"),&parties=get("data/trainers/parties.asm");
    if(npc.trainer_name.empty() || npc.trainer_name.size()>10 || !std::regex_match(npc.trainer_name,std::regex("[A-Za-z0-9 .!?'-]+"))){error="Trainer name must be 1-10 letters, digits, spaces or basic punctuation.";return false;}
    if(npc.party.empty() || npc.party.size()>6){error="Choose 1-6 Pokemon.";return false;}
    auto species=special_choices(root,1),moves=trainer_moves(root);auto items=catalogue(root);
    for(auto &mon:npc.party){
        if(mon.level<1 || mon.level>100 || mon.ability<1 || mon.ability>3 || std::find(species.begin(),species.end(),mon.species)==species.end()){error="Choose a valid species, level (1-100), and ability slot (1-3).";return false;}
        if(mon.item!="NO_ITEM" && std::none_of(items.begin(),items.end(),[&](const Map_Item&i){return i.id==mon.item;})){error="Unknown held item.";return false;}
        if(npc.custom_moves){bool any=false;for(auto &move:mon.moves){if(std::find(moves.begin(),moves.end(),move)==moves.end()){error="Unknown move.";return false;}any|=move!="NO_MOVE";}if(!any){error="Each Pokemon needs at least one custom move, or turn off Custom moves.";return false;}}
    }
    if(!std::regex_match(npc.trainer_class,std::regex("[A-Z][A-Z0-9_]*"))){error="Invalid trainer class.";return false;}
    std::regex class_re(R"((^|\n)[ \t]*trainerclass[ \t]+([A-Z][A-Z0-9_]*)[^\n]*)");
    size_t start=std::string::npos,end=constants.output.size();int class_index=-1,index=-1;
    for(auto it=std::sregex_iterator(constants.output.begin(),constants.output.end(),class_re);it!=std::sregex_iterator();++it){auto name=(*it)[2].str();if(name=="TRAINER_NONE")continue;++index;if(start!=std::string::npos){end=it->position();break;}if(name==npc.trainer_class){start=it->position()+it->length();if(start<constants.output.size() && constants.output[start]=='\n')++start;class_index=index;}}
    if(start==std::string::npos){error="Trainer class not found.";return false;}
    auto class_text=constants.output.substr(start,end-start);std::regex constant(R"((^|\n)[ \t]*const[ \t]+([A-Z][A-Z0-9_]*)[^\n]*)");
    int count=0;size_t insert=start;
    for(auto it=std::sregex_iterator(class_text.begin(),class_text.end(),constant);it!=std::sregex_iterator();++it){++count;insert=start+it->position()+it->length();if(insert<constants.output.size() && constants.output[insert]=='\n')++insert;}
    if(!editing && count>=255){error="This trainer class already has 255 parties.";return false;}
    std::istringstream pointers(read(root+"/data/trainers/party_pointers.asm"));std::string line,group;std::smatch m;index=-1;
    while(std::getline(pointers,line)){
        if(std::regex_search(line,m,std::regex(R"(^\s*dba\s+([A-Za-z_][A-Za-z0-9_]*))"))){if(++index==class_index){group=m[1];break;}}
        else if(std::regex_search(line,std::regex(R"(^\s*db\s+0\s*,\s*0\s*,\s*0)")))++index;
    }
    if(group.empty()){error="This trainer class has no party table. Choose a class with existing parties.";return false;}
    if(!std::regex_search(parties.output,m,std::regex("(^|\\n)"+group+R"(:[^\n]*\n)"))){error="Cannot locate the trainer party group.";return false;}
    size_t group_at=m.position()+m.length();auto tail=parties.output.substr(group_at);
    if(!std::regex_search(tail,m,std::regex(R"((^|\n)[ \t]*end_list_items\b)"))){error="Cannot locate the trainer party group terminator.";return false;}
    size_t party_at=group_at+m.position()+m[1].length();auto body=parties.output.substr(group_at,party_at-group_at);
    std::regex row(R"((^|\n)[ \t]*next_list_item\b)");
    if(std::distance(std::sregex_iterator(body.begin(),body.end(),row),std::sregex_iterator())!=count){error="Trainer constants and party entries do not match; no files were changed.";return false;}
    std::string id=npc.trainer_id;
    if(id.empty()) {std::string base="TRAINER_"+npc.trainer_class+"_";for(unsigned char c:npc.trainer_name)base+=std::isalnum(c)?char(std::toupper(c)):'_';id=base;int suffix=1;while(std::regex_search(constants.output,std::regex("\\b"+id+"\\b")))id=base+"_"+std::to_string(++suffix);}
    if(!std::regex_match(id,std::regex("[A-Z][A-Z0-9_]*")) || (!editing && std::regex_search(constants.output,std::regex("\\b"+id+"\\b")))){error="Choose an unused trainer ID constant, or leave it blank.";return false;}
    auto cnl=constants.output.find("\r\n")!=std::string::npos?"\r\n":"\n";
    if(!editing)constants.output.insert(insert,"\tconst "+id+cnl);
    std::string nl=parties.output.find("\r\n")!=std::string::npos?"\r\n":"\n";
    std::string entry="\tnext_list_item ; "+id+nl+"\tdb \""+npc.trainer_name+"@\", TRAINERTYPE_ITEM | TRAINERTYPE_ABILITY"+(npc.custom_moves?" | TRAINERTYPE_MOVES":"")+npc.trainer_extra_flags+nl;
    if(npc.trainer_extra_flags.find("USE_ITEMS")!=std::string::npos)entry+="\tdw "+npc.trainer_items[0]+", "+npc.trainer_items[1]+nl;
    for(auto &mon:npc.party){entry+="\tdb "+std::to_string(mon.level)+nl+"\tdw "+mon.species+nl+"\tdw "+mon.item+nl;if(npc.custom_moves)entry+="\tdw "+mon.moves[0]+", "+mon.moves[1]+", "+mon.moves[2]+", "+mon.moves[3]+nl;entry+="\tdb "+std::to_string(mon.ability)+nl;int extra=(npc.trainer_extra_flags.find("EVS")!=std::string::npos?6:0)+(npc.trainer_extra_flags.find("FORM")!=std::string::npos?1:0)+(npc.trainer_extra_flags.find("HAPPINESS")!=std::string::npos?1:0);for(int j=0;j<extra;++j)entry+="\tdb "+std::to_string(j<int(mon.extra_data.size())?mon.extra_data[j]:0)+nl;}
    entry+="\tdb -1 ; end"+nl+nl;
    if(editing){std::string old;size_t begin,end;if(!party_region(root,npc,updates,old,begin,end)){error="Cannot locate the existing trainer party.";return false;}auto comments=npc.trainer_comments;if(nl=="\r\n")comments=std::regex_replace(comments,std::regex("\n"),nl);parties.output.replace(begin,end-begin,comments+entry);}else parties.output.insert(party_at,entry);
    npc.trainer_id=id;updates=std::move(staged);return true;
} catch(const std::regex_error &e) {error="Cannot parse trainer data (regex "+std::to_string(int(e.code()))+"). No changes were staged.";return false;}
}
