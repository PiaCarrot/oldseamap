#ifndef ITEM_BALLS_H
#define ITEM_BALLS_H
#include <string>
#include <vector>
#include <array>
struct Map_Item {std::string id,pocket;};
struct Trainer_Mon {std::string species,item="NO_ITEM";int level=5,ability=1;std::vector<int> extra_data;std::array<std::string,4> moves{{"NO_MOVE","NO_MOVE","NO_MOVE","NO_MOVE"}};};
struct NPC_Placement {std::string sprite,movement,text;int radius_x=1,radius_y=1;std::string palette="PAL_NPC_DEFAULT",name,object_constant,flag="-1",time="-1";int x=-1,y=-1;int special=0;std::string selection,tree_id;bool battle=false,disappear=false;int level=5;bool trainer=false;std::string trainer_class,trainer_id,seen_text,beaten_text;int sight=3;bool new_trainer=false,custom_moves=false;std::string trainer_name;std::vector<Trainer_Mon> party;std::string trainer_beaten_flag,trainer_extra_flags,trainer_comments;std::array<std::string,2> trainer_items{{"NO_ITEM","NO_ITEM"}};};
struct Source_Update {std::string path,expected,output;};
struct Warp_Target {std::string id,name;std::vector<std::string> warps;};
namespace Item_Balls {
bool stage_trainer(const std::string &root,NPC_Placement &npc,std::vector<Source_Update> &updates,std::string &error,bool editing=false);
bool read_trainer_party(const std::string &root,NPC_Placement &npc,const std::vector<Source_Update> &updates);
std::string ability_name(const std::string &root,const std::string &species,int slot);
std::vector<std::string> trainer_moves(const std::string &root);
std::vector<std::pair<std::string,std::string>> trainers(const std::string &root);
bool choose_trainer(const std::string &root,NPC_Placement &npc,bool editing=false);
bool choose_warp(const std::vector<Warp_Target> &targets,std::string &map,int &warp);
std::vector<std::string> special_choices(const std::string &root,int kind);
std::vector<std::string> npc_palettes(const std::string &root);
std::vector<std::string> npc_sprites(const std::string &root);
std::vector<std::string> shadow_movements(const std::string &root);
std::vector<std::string> npc_movements(const std::string &root);
bool choose_npc(const std::string &root,NPC_Placement &npc,int x=0,int y=0,bool editing=false,int special=0,const std::string &map_id="");
std::string choose(const std::vector<Map_Item> &items,int x,int y,const std::string &kind="Item ball",const std::string &selected="",std::string *name=nullptr,std::string *flag=nullptr);
std::string sign_text(int x,int y,const std::string &root="",const std::string &initial="",bool editing=false);
std::string text_script(const std::string &text,std::string &error);
std::vector<Map_Item> catalogue(const std::string &root);
std::string read(const std::string &path);
bool flags(const std::string &source,const std::vector<std::string> &names,std::string &output,std::string &error);
bool save(const std::string &map_path,const std::string &expected,const std::string &output,
          const std::string &flags_path,const std::vector<std::string> &names,std::string &error,const std::vector<Source_Update> &extra={});
}
#endif
