#include "map-events.h"
#include "item-balls.h"
#include <filesystem>
#include <fstream>
#include <cassert>
#include <iostream>
#include <set>
#include <algorithm>
#include <regex>
namespace fs=std::filesystem;
static void write(const fs::path &p,const std::string &s){std::ofstream f(p,std::ios::binary);f<<s;assert(f.good());}
static std::string read(const fs::path &p){return Item_Balls::read(p.string());}
static void dispose(Map_Events &m){for(size_t i=0;i<m.size();++i)delete m.event(i);m.clear();}
static void erase_once(std::string &text,const std::string &fragment){auto pos=text.find(fragment);assert(pos!=std::string::npos);text.erase(pos,fragment.size());}
int main(int argc,char **argv) {
    assert(argc==2);std::string real=argv[1];auto items=Item_Balls::catalogue(real);assert(items.size()>300);
    std::set<std::string> pockets;bool potion=false,tm=false;
    for(auto &item:items){pockets.insert(item.pocket);if(item.id=="POTION"){assert(item.pocket=="MEDICINE");potion=true;}if(item.id=="TM_FALSE_SWIPE"){assert(item.pocket=="TM_HM");tm=true;}assert(item.id!="NO_ITEM");}
    assert(potion && tm && pockets.size()==8);
    for(auto id:{"X_EVADE","X_SP_ATK","DESTINY_KNOT","GS_BALL_KEY","SEVENTH_HEAVEN"}) {
        bool found=false;for(auto &item:items)if(item.id==id){found=true;if(item.id=="X_EVADE")assert(item.pocket=="ITEM");}assert(found);
    }
    fs::path root="tmp/item-ball-tests";fs::create_directories(root/"constants");fs::create_directories(root/"data/items");fs::create_directories(root/"maps");
    write(root/"constants/item_constants.asm",read(fs::path(real)/"constants/item_constants.asm"));
    write(root/"data/items/attributes.asm",read(fs::path(real)/"data/items/attributes.asm"));
    const std::string flags="; flags must retain their IDs\r\n\tconst_def\r\n\tconst EVENT_EXISTING\r\nDEF NUM_EVENTS EQU const_value\r\n; keep trailing text\r\n";
    auto flagpath=root/"constants/event_flags.asm";write(flagpath,flags);
    std::string original="; original comment\r\n\tobject_const_def\r\n\tconst TEST_MAP_NPC ; original index\r\n\r\nTestMap_MapScripts:\r\n\tdef_scene_scripts\r\n\tdef_callbacks\r\nExistingScript:\r\n\tend ; do not replace\r\nTestMap_MapEvents:\r\n\tdef_warp_events\r\n  warp_event 1, 2, TEST_MAP, 1 ; preserve spacing\r\n\tdef_coord_events\r\n\tdef_bg_events\r\n\tdef_object_events\r\n  object_event  3, 4, SPRITE_YOUNGSTER, SPRITEMOVEDATA_STILL, 0, 0, -1, -1, 0, OBJECTTYPE_SCRIPT, 0, ExistingScript, -1 ; NPC\r\n; trailing comment, no final newline";
    auto script=root/"maps/TestMap.asm";write(script,original);
    Map_Events map;assert(map.read_events(script.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);assert(map.serialize()==original);
    std::string error;auto first=map.add_item_ball(root.string(),"TEST_MAP","POTION",5,6,error);assert(first && error.empty());
    auto second=map.add_item_ball(root.string(),"TEST_MAP","TM_FALSE_SWIPE",7,8,error);assert(second);
    auto third=map.add_item_ball(root.string(),"TEST_MAP","POTION",9,10,error);assert(third);
    assert(first->object_args()[10]=="EVENT_TEST_MAP_POTION");assert(third->object_args()[10]=="EVENT_TEST_MAP_POTION_2");
    assert(first->object_args()[6]=="0" && second->object_args()[6]=="PAL_NPC_YELLOW");
    auto generated=map.serialize(),stripped=generated;
    for(auto e:{first,second,third}) {
        auto args=e->object_args();auto stem=args[10].substr(6);
        erase_once(stripped,"\tconst "+stem+"\r\n");erase_once(stripped,"\t"+e->tip()+"\r\n");
        auto item=e==second?"TM_FALSE_SWIPE":"POTION";
        erase_once(stripped,"\r\n"+args[9]+":\r\n\titemball "+item+"\r\n");
    }
    assert(stripped==original); // Every pre-existing byte is preserved, not just equivalent text.
    assert(read(script)==original && read(flagpath)==flags); // Placement remains staged.
    assert(!map.add_item_ball(root.string(),"TEST_MAP","POTION",5,6,error));assert(map.serialize()==generated);
    assert(!map.add_item_ball(root.string(),"TEST_MAP","NOT_AN_ITEM",11,12,error));assert(map.serialize()==generated);
    assert(map.write_event_script(script.string().c_str()));assert(read(script)==generated);assert(read(script.string()+".bak")==original);
    std::string expected_flags;assert(Item_Balls::flags(flags,{"EVENT_TEST_MAP_POTION","EVENT_TEST_MAP_TM_FALSE_SWIPE","EVENT_TEST_MAP_POTION_2"},expected_flags,error));
    assert(read(flagpath)==expected_flags && read(flagpath.string()+".bak")==flags);
    assert(map.write_event_script(script.string().c_str()));assert(read(script)==generated && read(flagpath)==expected_flags);
    dispose(map);
    assert(map.read_events(script.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);assert(map.size()==5 && map.serialize()==generated);
    auto fourth=map.add_item_ball(root.string(),"TEST_MAP","POTION",11,12,error);assert(fourth && fourth->object_args()[10]=="EVENT_TEST_MAP_POTION_3");
    write(script,generated+"\r\n; external edit\r\n");auto edited=read(script);
    assert(!map.write_event_script(script.string().c_str()));assert(read(script)==edited && read(flagpath)==expected_flags);dispose(map);
    // An event flag added concurrently blocks the whole save.
    write(script,original);write(flagpath,flags);assert(map.read_events(script.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    assert(map.add_item_ball(root.string(),"TEST_MAP","POTION",5,6,error));
    std::string conflicting;assert(Item_Balls::flags(flags,{"EVENT_TEST_MAP_POTION"},conflicting,error));write(flagpath,conflicting);
    assert(!map.write_event_script(script.string().c_str()));assert(read(script)==original && read(flagpath)==conflicting);dispose(map);
    // Missing object_const_def and empty object section are generated without changing other bytes.
    std::string empty="EmptyMap_MapScripts:\n\tdef_scene_scripts\n\tdef_callbacks\nEmptyMap_MapEvents:\n\tdef_warp_events\n\tdef_coord_events\n\tdef_bg_events\n\tdef_object_events\n; tail\n";
    auto empty_path=root/"maps/EmptyMap.asm";write(empty_path,empty);write(flagpath,flags);
    assert(map.read_events(empty_path.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);assert(map.add_item_ball(root.string(),"EMPTY_MAP","POTION",0,0,error));
    assert(map.serialize().find("\tobject_const_def\n\tconst EMPTY_MAP_POTION\n")==0);assert(map.write_event_script(empty_path.string().c_str()));dispose(map);
    // Simulate a staging failure. Neither source file may change.
    auto blocked=root/"maps/BlockedMap.asm";write(blocked,empty);write(flagpath,flags);fs::create_directory(blocked.string()+".oldseamap.tmp");
    assert(map.read_events(blocked.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);assert(map.add_item_ball(root.string(),"BLOCKED_MAP","POTION",0,0,error));
    assert(!map.write_event_script(blocked.string().c_str()));assert(read(blocked)==empty && read(flagpath)==flags);dispose(map);fs::remove(blocked.string()+".oldseamap.tmp");
    // Round-trip every real map without writing to the project.
    int checked=0;
    for(auto &entry:fs::directory_iterator(fs::path(real)/"maps"))if(entry.path().extension()==".asm") {
        auto before=read(entry.path());if(before.empty())continue;
        assert(map.read_events(entry.path().string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
        assert(map.serialize()==before);dispose(map);++checked;
    }
    assert(checked>100);
    auto compile=fs::path("tmp/item-ball-compile");fs::create_directories(compile/"constants");fs::create_directories(compile/"data/items");fs::create_directories(compile/"maps");
    for(auto file:{"constants/item_constants.asm","constants/event_flags.asm","data/items/attributes.asm"})write(compile/file,read(fs::path(real)/file));
    auto route=compile/"maps/Route49.asm";write(route,read(fs::path(real)/"maps/Route49.asm"));
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    // Background-only insertion must preserve every existing source byte.
    auto untouched=map.serialize();auto untouched_flags=read(compile/"constants/event_flags.asm");
    auto hidden=map.add_background_item(compile.string(),"ROUTE_49","POTION",2,0,false,error);assert(hidden);
    auto dig=map.add_background_item(compile.string(),"ROUTE_49","TINYMUSHROOM",3,0,true,error);assert(dig);
    auto sign=map.add_signpost("Test #MON sign",4,0,error);assert(sign);
    stripped=map.serialize();
    for(auto e:{hidden,dig,sign}) {auto line="\t"+e->tip()+"\n";auto at=stripped.find(line);assert(at!=std::string::npos);stripped.erase(at,line.size());}
    assert(stripped.substr(0,untouched.size())==untouched);
    assert(stripped.substr(untouched.size()).find("object_const_def")==std::string::npos);
    assert(read(compile/"constants/event_flags.asm")==untouched_flags);
    dispose(map);assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    assert(map.add_item_ball(compile.string(),"ROUTE_49","POTION",0,0,error));
    assert(map.add_item_ball(compile.string(),"ROUTE_49","TM_FALSE_SWIPE",1,0,error));
    auto original_route=read(route);
    assert(map.add_background_item(compile.string(),"ROUTE_49","POTION",2,0,false,error));
    assert(map.add_background_item(compile.string(),"ROUTE_49","TINYMUSHROOM",3,0,true,error));
    assert(map.add_signpost("Welcome to the #MON island!\n\nEnjoy your stay, <PLAYER>!",4,0,error));
    assert(map.event_item(map.event(map.size()-1)).empty()); // Sign is not an item.
    auto ball=map.event(map.size()-5),hidden_edit=map.event(map.size()-3),dig_edit=map.event(map.size()-2);
    assert(map.event_item(ball)=="POTION");
    auto before_edit=map.serialize();
    assert(map.change_item(compile.string(),ball,"TM_FALSE_SWIPE",error));assert(ball->object_args()[6]=="PAL_NPC_YELLOW");
    assert(map.change_item(compile.string(),ball,"POTION",error));assert(map.serialize()==before_edit);
    assert(map.change_item(compile.string(),hidden_edit,"X_EVADE",error));assert(map.event_item(hidden_edit)=="X_EVADE");
    assert(map.change_item(compile.string(),hidden_edit,"POTION",error));
    assert(map.change_item(compile.string(),dig_edit,"POTION",error));
    assert(map.change_item(compile.string(),dig_edit,"TINYMUSHROOM",error));assert(map.serialize()==before_edit);
    auto ball_identity=map.item_identity(ball),dig_identity=map.item_identity(dig_edit);
    assert(map.edit_item(compile.string(),ball,"POTION","Route49CustomBall","EVENT_ROUTE_49_CUSTOM_BALL",error));
    assert(map.item_identity(ball).first=="Route49CustomBall");
    assert(map.serialize().find("Route49CustomBall:")!=std::string::npos);
    assert(map.edit_item(compile.string(),ball,"POTION",ball_identity.first,ball_identity.second,error));
    assert(map.edit_item(compile.string(),dig_edit,"TINYMUSHROOM","Route49CustomDig","EVENT_ROUTE_49_CUSTOM_DIG",error));
    assert(map.edit_item(compile.string(),dig_edit,"TINYMUSHROOM",dig_identity.first,dig_identity.second,error));
    assert(map.serialize()==before_edit);
    auto rejected=map.serialize();
    assert(!map.edit_item(compile.string(),ball,"X_EVADE",dig_identity.first,"EVENT_ROUTE_49_CUSTOM_BALL",error));assert(map.serialize()==rejected);
    assert(!map.edit_item(compile.string(),ball,"X_EVADE","Bad name","EVENT_ROUTE_49_CUSTOM_BALL",error));assert(map.serialize()==rejected);
    auto staged=map.serialize();
    assert(!map.add_signpost("Occupied",4,0,error));assert(map.serialize()==staged);
    assert(read(route)==original_route);
    assert(staged.find("hiddenitem POTION, EVENT_ROUTE_49_HIDDEN_POTION_")!=std::string::npos);
    assert(staged.find("digspot TINYMUSHROOM, EVENT_ROUTE_49_DIG_SPOT_TINYMUSHROOM_")!=std::string::npos);
    assert(staged.find("jumptext Route49SignpostText")!=std::string::npos);
    assert(Item_Balls::text_script("12345678901234#X",error)=="\ttext \"12345678901234#\"\n\tline \"X\"\n\tdone\n");
    assert(Item_Balls::text_script("1234567890123456<PKMN>X",error)=="\ttext \"1234567890123456<PKMN>\"\n\tline \"X\"\n\tdone\n");
    assert(Item_Balls::text_script("One\nTwo\nThree\n\nFour\nFive",error)=="\ttext \"One\"\n\tline \"Two\"\n\tcont \"Three\"\n\tpara \"Four\"\n\tline \"Five\"\n\tdone\n");
    assert(Item_Balls::text_script("Bad<DONE>text",error).empty());
    assert(Item_Balls::text_script("Bad@text",error).empty());
    assert(map.write_event_script(route.string().c_str()));dispose(map);

    // Edit a saved script: only its item argument may change, including repeated edits.
    auto saved_route=read(route);auto saved_flags=read(compile/"constants/event_flags.asm");
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    Event *saved_dig=nullptr;for(size_t n=0;n<map.size();++n)if(map.event(n)->event_x()==3 && map.event(n)->event_y()==0 && map.event(n)->macro()=="bg_event")saved_dig=map.event(n);
    assert(saved_dig);assert(map.change_item(compile.string(),saved_dig,"X_EVADE",error));
    auto expected_route=saved_route;auto argument=expected_route.find("digspot TINYMUSHROOM, EVENT_ROUTE_49_DIG_SPOT_TINYMUSHROOM_2");assert(argument!=std::string::npos);
    expected_route.replace(argument+8,12,"X_EVADE");assert(map.serialize()==expected_route);
    assert(map.write_event_script(route.string().c_str()));assert(read(compile/"constants/event_flags.asm")==saved_flags);
    assert(map.change_item(compile.string(),saved_dig,"TINYMUSHROOM",error));assert(map.serialize()==saved_route);
    assert(map.write_event_script(route.string().c_str()));dispose(map);
    // A quantity/comment on the macro is preserved verbatim; shared scripts refuse edits.
    auto quantity_route=saved_route;auto ball_arg=quantity_route.find("itemball POTION");assert(ball_arg!=std::string::npos);
    quantity_route.insert(ball_arg+15,", 3 ; keep quantity and comment");write(route,quantity_route);
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    Event *quantity_ball=nullptr;for(size_t n=0;n<map.size();++n)if(map.event_item(map.event(n))=="POTION" && map.event(n)->macro()=="object_event") {quantity_ball=map.event(n);break;}
    assert(quantity_ball);assert(map.change_item(compile.string(),quantity_ball,"X_EVADE",error));
    auto quantity_expected=quantity_route;quantity_expected.replace(ball_arg+9,6,"X_EVADE");
    assert(map.serialize()==quantity_expected);
    auto shared_label=quantity_ball->object_args()[9];dispose(map);
    auto shared_route=quantity_route+"\nSharedReference:\n\tsjump "+shared_label+"\n";write(route,shared_route);
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    quantity_ball=nullptr;for(size_t n=0;n<map.size();++n)if(map.event_item(map.event(n))=="POTION" && map.event(n)->macro()=="object_event"){quantity_ball=map.event(n);break;}
    assert(quantity_ball);assert(!map.change_item(compile.string(),quantity_ball,"X_EVADE",error));assert(map.serialize()==shared_route);dispose(map);
    write(route,saved_route);
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    Event *rename_ball=nullptr;for(size_t n=0;n<map.size();++n)if(map.event(n)->event_x()==0 && map.event(n)->event_y()==0 && map.event(n)->macro()=="object_event")rename_ball=map.event(n);
    assert(rename_ball);auto old_identity=map.item_identity(rename_ball);auto prior_flags=read(compile/"constants/event_flags.asm");
    assert(map.edit_item(compile.string(),rename_ball,"X_EVADE","Route49RenamedBall","EVENT_ROUTE_49_RENAMED_BALL",error));
    assert(map.write_event_script(route.string().c_str()));auto after_flags=read(compile/"constants/event_flags.asm");
    erase_once(after_flags,"\tconst EVENT_ROUTE_49_RENAMED_BALL\n");assert(after_flags==prior_flags);
    assert(map.edit_item(compile.string(),rename_ball,"POTION","Route49RenamedAgain","EVENT_ROUTE_49_RENAMED_BALL",error));
    assert(map.write_event_script(route.string().c_str()));dispose(map);
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    bool renamed=false;for(size_t n=0;n<map.size();++n)if(map.item_identity(map.event(n)).first=="Route49RenamedAgain"){renamed=true;assert(map.event_item(map.event(n))=="POTION");assert(map.item_identity(map.event(n)).second=="EVENT_ROUTE_49_RENAMED_BALL");}assert(renamed);dispose(map);
    for(auto file:{"constants/sprite_constants.asm","constants/map_object_constants.asm","constants/sprite_data_constants.asm"})write(compile/file,read(fs::path(real)/file));
    auto npc_sprites=Item_Balls::npc_sprites(compile.string());assert(!npc_sprites.empty());
    for(auto &sprite:npc_sprites)assert(sprite!="SPRITE_POKEMON" && sprite!="SPRITE_BERRY_TREE" && sprite!="SPRITE_FRUIT_TREE");
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    auto before_npc=map.serialize(),before_npc_flags=read(compile/"constants/event_flags.asm");
    NPC_Placement npc={"SPRITE_YOUNGSTER","SPRITEMOVEDATA_WANDER","Hello, <PLAYER>!\n\nWelcome to #MON island.",2,1};
    npc.palette="PAL_NPC_PURPLE";
    for(auto blank:{std::string(),std::string(" \t\n")}) {
        auto silent=npc;silent.text=blank;
        auto event=map.add_npc(compile.string(),"ROUTE_49",silent,6,0,error);assert(event && error.empty());
        assert(event->object_args()[9]=="ObjectEvent");
        auto output=map.serialize();erase_once(output,"\t"+event->tip()+"\n");erase_once(output,"\tconst ROUTE_49_NPC_1\n");
        assert(output==before_npc);assert(read(route)==before_npc);assert(read(compile/"constants/event_flags.asm")==before_npc_flags);
        dispose(map);assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    }
    auto added_npc=map.add_npc(compile.string(),"ROUTE_49",npc,6,0,error);assert(added_npc);
    assert(added_npc->object_args()[6]=="PAL_NPC_PURPLE");
    assert(added_npc->object_args()[7]=="OBJECTTYPE_SCRIPT" && added_npc->object_args()[10]=="-1");
    auto npc_source=map.serialize();auto label=added_npc->object_args()[9];
    erase_once(npc_source,"\t"+added_npc->tip()+"\n");erase_once(npc_source,"\tconst ROUTE_49_NPC_1\n");
    erase_once(npc_source,"\n"+label+":\n\tjumptextfaceplayer "+label+"Text\n\n"+label+"Text:\n"+Item_Balls::text_script(npc.text,error));assert(npc_source==before_npc);
    auto after_npc=map.serialize();assert(!map.add_npc(compile.string(),"ROUTE_49",npc,6,0,error));assert(map.serialize()==after_npc);
    npc.sprite="SPRITE_BERRY_TREE";assert(!map.add_npc(compile.string(),"ROUTE_49",npc,7,0,error));assert(map.serialize()==after_npc);
    npc.sprite="SPRITE_YOUNGSTER";npc.movement="SPRITEMOVEDATA_POKEMON";assert(!map.add_npc(compile.string(),"ROUTE_49",npc,7,0,error));
    assert(map.write_event_script(route.string().c_str()));assert(read(compile/"constants/event_flags.asm")==before_npc_flags);dispose(map);
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    npc.movement="SPRITEMOVEDATA_STANDING_LEFT";npc.name="Route49CustomNPC";npc.object_constant="ROUTE_49_CUSTOM_NPC";npc.flag="EVENT_ROUTE_49_CUSTOM_NPC";npc.time="MORN | EVE";
    auto custom_npc=map.add_npc(compile.string(),"ROUTE_49",npc,7,0,error);assert(custom_npc);
    assert(custom_npc->object_args()[5]=="MORN | EVE" && custom_npc->object_args()[10]==npc.flag && custom_npc->object_args()[9]==npc.name);
    assert(map.serialize().find("const ROUTE_49_CUSTOM_NPC")!=std::string::npos);
    auto valid_npc=map.serialize();npc.time="";assert(!map.add_npc(compile.string(),"ROUTE_49",npc,8,0,error));assert(map.serialize()==valid_npc);
    assert(map.write_event_script(route.string().c_str()));assert(read(compile/"constants/event_flags.asm").find("const EVENT_ROUTE_49_CUSTOM_NPC")!=std::string::npos);dispose(map);
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    Event *editable=nullptr;NPC_Placement loaded_npc;
    for(size_t i=0;i<map.size();++i)if(map.npc_details(map.event(i),loaded_npc) && loaded_npc.name=="Route49CustomNPC"){editable=map.event(i);break;}
    assert(editable);assert(loaded_npc.time=="MORN | EVE" && loaded_npc.palette=="PAL_NPC_PURPLE");
    auto unchanged_npc=map.serialize();assert(map.edit_npc(compile.string(),editable,loaded_npc,error));assert(map.serialize()==unchanged_npc);
    loaded_npc.text="Changed #MON text!\n\nHello <PLAYER>!";loaded_npc.name="Route49EditedNPC";loaded_npc.palette="PAL_NPC_GREEN";
    assert(map.edit_npc(compile.string(),editable,loaded_npc,error));NPC_Placement reread;assert(map.npc_details(editable,reread));assert(reread.name==loaded_npc.name && reread.text.find("Changed")!=std::string::npos);
    loaded_npc.text="Second edit.";assert(map.edit_npc(compile.string(),editable,loaded_npc,error));assert(map.npc_details(editable,reread));assert(reread.text=="Second edit.");
    assert(map.write_event_script(route.string().c_str()));dispose(map);
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);bool npc_edited=false;for(size_t i=0;i<map.size();++i)if(map.npc_details(map.event(i),reread) && reread.name=="Route49EditedNPC"){assert(reread.text=="Second edit.");npc_edited=true;}assert(npc_edited);dispose(map);
    for(auto file:{"constants/pokemon_constants.asm","constants/berry_tree_constants.asm","constants/script_constants.asm","data/items/fruit_trees.asm"})write(compile/file,read(fs::path(real)/file));
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    auto tree_constants=read(compile/"constants/script_constants.asm"),tree_table=read(compile/"data/items/fruit_trees.asm"),special_flags=read(compile/"constants/event_flags.asm");
    NPC_Placement special;special.special=1;special.sprite="SPRITE_MON_ICON";special.movement="SPRITEMOVEDATA_POKEMON";special.selection="PIKACHU";special.text="Pika!";
    auto pokemon=map.add_npc(compile.string(),"ROUTE_49",special,9,0,error);assert(pokemon);
    assert(pokemon->object_args()[2]=="0" && pokemon->object_args()[3]=="PIKACHU");assert(map.serialize().find("cry PIKACHU")!=std::string::npos);
    auto before_battle=map.serialize();special.battle=true;special.level=0;assert(!map.add_npc(compile.string(),"ROUTE_49",special,11,0,error));assert(map.serialize()==before_battle);
    dispose(map);assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    special.level=25;special.disappear=true;auto battle_mon=map.add_npc(compile.string(),"ROUTE_49",special,9,0,error);assert(battle_mon);
    assert(map.serialize().find("loadwildmon PIKACHU, 25\n\tstartbattle\n\tifnotequal WIN, .Return")!=std::string::npos);
    auto battle_flag=battle_mon->object_args()[10];assert(battle_flag!="-1");
    assert(map.serialize().find("setevent "+battle_flag+"\n\tdisappear ROUTE_49_POKEMON_1\n.Return:\n\treloadmapafterbattle")!=std::string::npos);
    special.battle=false;
    special.special=2;special.sprite="SPRITE_BERRY_TREE";special.movement="SPRITEMOVEDATA_STILL";special.selection="ORAN_BERRY";
    auto berry=map.add_npc(compile.string(),"ROUTE_49",special,10,0,error);assert(berry);assert(berry->object_args()[3]=="ORAN_BERRY");
    assert(map.serialize().find("fruittree FRUITTREE_ROUTE_49_ORAN_BERRY")!=std::string::npos);
    assert(read(compile/"constants/script_constants.asm")==tree_constants && read(compile/"data/items/fruit_trees.asm")==tree_table);
    auto staged_special=map.serialize();special.tree_id="FRUITTREE_ROUTE_49_ORAN_BERRY";assert(!map.add_npc(compile.string(),"ROUTE_49",special,11,0,error));assert(map.serialize()==staged_special);
    auto disk_map=read(route);write(compile/"data/items/fruit_trees.asm",tree_table+"; external edit\n");assert(!map.write_event_script(route.string().c_str()));assert(read(route)==disk_map && read(compile/"constants/script_constants.asm")==tree_constants);
    write(compile/"data/items/fruit_trees.asm",tree_table);assert(map.write_event_script(route.string().c_str()));
    auto saved_constants=read(compile/"constants/script_constants.asm"),saved_table=read(compile/"data/items/fruit_trees.asm");
    erase_once(saved_constants,"\tconst FRUITTREE_ROUTE_49_ORAN_BERRY\n");erase_once(saved_table,"\tdw ORAN_BERRY ; FRUITTREE_ROUTE_49_ORAN_BERRY\n");
    assert(saved_constants==tree_constants && saved_table==tree_table);auto battle_flags=read(compile/"constants/event_flags.asm");erase_once(battle_flags,"\tconst "+battle_flag+"\n");assert(battle_flags==special_flags);dispose(map);
    fs::create_directories(compile/"data/wild");
    for(auto file:{"constants/pokemon_data_constants.asm","data/wild/treemon_maps.asm"})write(compile/file,read(fs::path(real)/file));
    write(route,read(fs::path(real)/"maps/Route49.asm"));assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    auto encounters=read(compile/"data/wild/treemon_maps.asm");NPC_Placement shadow;shadow.special=3;shadow.sprite="SPRITE_SHADOW";shadow.movement="SPRITEMOVEDATA_SWIM_WANDER";shadow.selection="TREEMON_SET_DEPTHS_2";shadow.radius_x=2;shadow.radius_y=0;
    auto depths=map.add_npc(compile.string(),"ROUTE_49",shadow,0,0,error);assert(depths);assert(depths->object_args()[7]=="OBJECTTYPE_CONTACT");assert(depths->object_args()[2]=="2" && depths->object_args()[3]=="0");assert(map.serialize().find("jumpstd MonDepthsScript")!=std::string::npos);
    shadow.movement="SPRITEMOVEDATA_WALK_LEFT_RIGHT";shadow.radius_x=4;shadow.radius_y=3;
    auto moving_shadow=map.add_npc(compile.string(),"ROUTE_49",shadow,4,0,error);assert(moving_shadow && moving_shadow->object_args()[1]==shadow.movement && moving_shadow->object_args()[2]=="4" && moving_shadow->object_args()[3]=="3" && moving_shadow->object_args()[7]=="OBJECTTYPE_CONTACT");
    auto before_bad_movement=map.serialize();shadow.movement="SPRITEMOVEDATA_NOT_DEFINED";assert(!map.add_npc(compile.string(),"ROUTE_49",shadow,5,0,error));assert(map.serialize()==before_bad_movement);shadow.movement="SPRITEMOVEDATA_SWIM_WANDER";
    auto before_wrong_set=map.serialize();shadow.selection="TREEMON_SET_DEPTHS_1";assert(!map.add_npc(compile.string(),"ROUTE_49",shadow,1,0,error));assert(map.serialize()==before_wrong_set);
    shadow.special=4;shadow.movement="SPRITEMOVEDATA_WANDER";shadow.selection="TREEMON_SET_SKY_1";shadow.radius_x=5;
    assert(map.add_npc(compile.string(),"ROUTE_49",shadow,1,0,error));assert(map.serialize().find("jumpstd MonSkyScript")!=std::string::npos);
    assert(map.write_event_script(route.string().c_str()));assert(read(compile/"data/wild/treemon_maps.asm")==encounters);
    write(compile/"maps/EncounterTest.asm",map.serialize());
    assert(map.event(map.size()-1)->object_args()[7]=="OBJECTTYPE_CONTACT");
    // A legacy base without the new constant must still assemble with script objects.
    auto current_constants=read(compile/"constants/script_constants.asm");
    write(compile/"constants/script_constants.asm",std::regex_replace(current_constants,std::regex(R"((^|\n)[ \t]*const[ \t]+OBJECTTYPE_CONTACT[^\n]*)"),""));
    auto legacy_shadow=map.add_npc(compile.string(),"ROUTE_49",shadow,3,0,error);assert(legacy_shadow && legacy_shadow->object_args()[7]=="OBJECTTYPE_SCRIPT");
    write(compile/"constants/script_constants.asm",current_constants);

    assert(map.add_npc(compile.string(),"ROUTE_50",shadow,2,0,error));assert(read(compile/"data/wild/treemon_maps.asm")==encounters);
    assert(map.write_event_script(route.string().c_str()));auto encounters_updated=read(compile/"data/wild/treemon_maps.asm");erase_once(encounters_updated,"\ttreemon_map ROUTE_50, TREEMON_SET_SKY_1\n");assert(encounters_updated==encounters);dispose(map);
    write(compile/"assemble.asm","SECTION \"Item ball insertion test\", ROMX\nINCLUDE \"maps/Route49.asm\"\n");

    write(compile/"assemble-trees.asm","SECTION \"Tree table insertion test\", ROMX\nINCLUDE \"data/items/fruit_trees.asm\"\n");
    // Warp insertion preserves original warp numbers, comments, and CRLF bytes.
    write(script,original);assert(map.read_events(script.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    auto warp=map.add_warp("ROUTE_49",1,8,9,error);assert(warp && warp->warp_map_id()=="ROUTE_49");
    auto warp2=map.add_warp("TEST_MAP",2,9,9,error);assert(warp2 && warp2->warp_to()==warp);
    auto warped=map.serialize();stripped=warped;
    erase_once(stripped,"\t"+warp->tip()+"\r\n");erase_once(stripped,"\t"+warp2->tip()+"\r\n");assert(stripped==original);
    assert(!map.add_warp("TEST_MAP",1,1,2,error));assert(!map.add_warp("BAD MAP",1,0,0,error));assert(!map.add_warp("TEST_MAP",0,0,0,error));assert(map.serialize()==warped);
    assert(read(script)==original);assert(map.write_event_script(script.string().c_str()));dispose(map);
    assert(map.read_events(script.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);assert(map.serialize()==warped);dispose(map);
    // Trainer uses the same generic macro as Route56West, with separate beaten and visibility flags.
    write(compile/"constants/trainer_constants.asm",read(fs::path(real)/"constants/trainer_constants.asm"));
    auto trainer_list=Item_Balls::trainers(compile.string());assert(std::find(trainer_list.begin(),trainer_list.end(),std::make_pair(std::string("SWIMMERM"),std::string("BARRY")))!=trainer_list.end());
    write(route,read(fs::path(real)/"maps/Route49.asm"));assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    auto trainer_original=map.serialize(),trainer_flags=read(compile/"constants/event_flags.asm");
    NPC_Placement trainer;trainer.sprite="SPRITE_YOUNGSTER";trainer.movement="SPRITEMOVEDATA_STILL";trainer.trainer=true;trainer.trainer_class="SWIMMERM";trainer.trainer_id="BARRY";trainer.seen_text="Let's battle!";trainer.beaten_text="You win!";trainer.text="That was fun!";trainer.sight=3;
    auto trainer_event=map.add_npc(compile.string(),"ROUTE_49",trainer,0,0,error);assert(trainer_event);
    assert(trainer_event->object_args()[7]=="OBJECTTYPE_TRAINER" && trainer_event->object_args()[8]=="3" && trainer_event->object_args()[10]=="-1");
    auto trainer_output=map.serialize();assert(trainer_output.find("trainer SWIMMERM, BARRY, EVENT_BEAT_ROUTE_49_TRAINER_1, Route49Trainer1SeenText, Route49Trainer1BeatenText, 0, .After\n.After:\n\tendifjustbattled\n\tjumptext Route49Trainer1Text")!=std::string::npos);
    stripped=trainer_output;erase_once(stripped,"\tconst ROUTE_49_TRAINER_1\n");erase_once(stripped,"\t"+trainer_event->tip()+"\n");assert(stripped.substr(0,trainer_original.size())==trainer_original);
    trainer.trainer_id="INVALID_PARTY";assert(!map.add_npc(compile.string(),"ROUTE_49",trainer,1,0,error));assert(map.serialize()==trainer_output);
    assert(read(route)==trainer_original && read(compile/"constants/event_flags.asm")==trainer_flags);
    assert(map.add_warp("VALENCIA_ISLAND",1,1,0,error));assert(map.write_event_script(route.string().c_str()));
    auto trainer_saved_flags=read(compile/"constants/event_flags.asm");erase_once(trainer_saved_flags,"\tconst EVENT_BEAT_ROUTE_49_TRAINER_1\n");assert(trainer_saved_flags==trainer_flags);dispose(map);
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    auto before_large=map.serialize();NPC_Placement large;large.sprite="SPRITE_BIG_ONIX";large.movement="SPRITEMOVEDATA_BIGDOLL";large.palette="PAL_NPC_COPY_BG_GREEN";large.text="Hello!";large.radius_x=large.radius_y=0;
    auto onix=map.add_npc(compile.string(),"ROUTE_49",large,4,0,error);assert(onix && onix->object_args()[0]=="SPRITE_BIG_ONIX" && onix->object_args()[6]=="PAL_NPC_COPY_BG_GREEN");
    large.sprite="SPRITE_BIG_SNORLAX";large.movement="SPRITEMOVEDATA_BIGDOLLSYM";large.palette="PAL_NPC_BLUE";
    assert(map.add_npc(compile.string(),"ROUTE_49",large,6,0,error));assert(read(route)==before_large);assert(map.write_event_script(route.string().c_str()));dispose(map);
    std::cerr<<"Testing new trainer parties\n";
    // New trainer parties append within the chosen class without shifting any existing IDs.
    fs::create_directories(compile/"data/trainers");
    for(auto file:{"constants/trainer_constants.asm","data/trainers/parties.asm","data/trainers/party_pointers.asm","constants/move_constants.asm","constants/event_flags.asm"})write(compile/file,read(fs::path(real)/file));
    write(route,read(fs::path(real)/"maps/Route49.asm"));assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    auto party_original=read(compile/"data/trainers/parties.asm"),constant_original=read(compile/"constants/trainer_constants.asm"),flags_original=read(compile/"constants/event_flags.asm"),route_original=read(route);
    NPC_Placement custom_trainer;custom_trainer.sprite="SPRITE_YOUNGSTER";custom_trainer.movement="SPRITEMOVEDATA_STILL";custom_trainer.trainer=true;custom_trainer.new_trainer=true;custom_trainer.trainer_class="YOUNGSTER";custom_trainer.trainer_name="ALICE";custom_trainer.text="Good battle!";custom_trainer.seen_text="Let's battle!";custom_trainer.beaten_text="You win!";
    Trainer_Mon member;member.species="PIKACHU";member.level=23;member.item="ORAN_BERRY";member.ability=2;custom_trainer.party={member};
    auto created=map.add_npc(compile.string(),"ROUTE_49",custom_trainer,0,0,error);if(!created)std::cerr<<error<<std::endl;assert(created);
    auto first_trainer_output=map.serialize();assert(first_trainer_output.find("trainer YOUNGSTER, TRAINER_YOUNGSTER_ALICE,")!=std::string::npos);
    custom_trainer.custom_moves=true;custom_trainer.party[0].moves[0]="THUNDERBOLT";
    auto created2=map.add_npc(compile.string(),"ROUTE_49",custom_trainer,1,0,error);if(!created2)std::cerr<<error<<std::endl;assert(created2);assert(map.serialize().find("TRAINER_YOUNGSTER_ALICE_2,")!=std::string::npos);
    auto before_invalid=map.serialize();custom_trainer.party[0].level=101;assert(!map.add_npc(compile.string(),"ROUTE_49",custom_trainer,2,0,error));assert(map.serialize()==before_invalid);
    assert(read(compile/"data/trainers/parties.asm")==party_original && read(compile/"constants/trainer_constants.asm")==constant_original && read(route)==route_original);
    write(compile/"data/trainers/parties.asm",party_original+"; external edit\n");assert(!map.write_event_script(route.string().c_str()));assert(read(route)==route_original && read(compile/"constants/trainer_constants.asm")==constant_original && read(compile/"constants/event_flags.asm")==flags_original);
    write(compile/"data/trainers/parties.asm",party_original);assert(map.write_event_script(route.string().c_str()));
    auto new_parties=read(compile/"data/trainers/parties.asm"),new_constants=read(compile/"constants/trainer_constants.asm");
    auto original_parties=new_parties;
    for(auto id:{"TRAINER_YOUNGSTER_ALICE","TRAINER_YOUNGSTER_ALICE_2"}){erase_once(new_constants,"\tconst "+std::string(id)+"\n");auto start=original_parties.find("\tnext_list_item ; "+std::string(id)+"\n");assert(start!=std::string::npos);auto end=original_parties.find("\tdb -1 ; end\n\n",start);assert(end!=std::string::npos);original_parties.erase(start,end+std::string("\tdb -1 ; end\n\n").size()-start);}
    assert(new_constants==constant_original && original_parties==party_original);
    assert(new_parties.find("\tdb 23\n\tdw PIKACHU\n\tdw ORAN_BERRY\n\tdb 2")!=std::string::npos);
    assert(new_parties.find("\tdw THUNDERBOLT, NO_MOVE, NO_MOVE, NO_MOVE\n\tdb 2")!=std::string::npos);
    assert(map.write_event_script(route.string().c_str()));assert(read(compile/"data/trainers/parties.asm")==new_parties);dispose(map);
    std::cerr<<"Testing trainer editing\n";
    assert(Item_Balls::ability_name(real,"PIKACHU",1)=="STATIC");
    assert(Item_Balls::ability_name(real,"PIKACHU",3)=="LIGHTNINGROD");
    assert(map.read_events(route.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    Event *trainer_editable=nullptr;NPC_Placement edit;
    for(size_t i=0;i<map.size();++i)if(map.trainer_details(compile.string(),map.event(i),edit) && edit.trainer_id=="TRAINER_YOUNGSTER_ALICE"){trainer_editable=map.event(i);break;}
    if(!trainer_editable){NPC_Placement probe;probe.trainer_class="YOUNGSTER";probe.trainer_id="TRAINER_YOUNGSTER_ALICE";std::cerr<<"party parse "<<Item_Balls::read_trainer_party(compile.string(),probe,{})<<"\n";}
    assert(trainer_editable && edit.party.size()==1 && edit.party[0].level==23);
    auto unchanged=map.serialize();assert(map.edit_trainer(compile.string(),trainer_editable,edit,error));assert(map.serialize()==unchanged);
    edit.trainer_name="ALICIA";edit.party[0].level=30;edit.party[0].ability=3;edit.seen_text="Ready?";edit.sight=4;
    if(!map.edit_trainer(compile.string(),trainer_editable,edit,error)){std::cerr<<error<<std::endl;assert(false);}
    NPC_Placement again;assert(map.trainer_details(compile.string(),trainer_editable,again));assert(again.party[0].level==30 && again.party[0].ability==3 && again.seen_text=="Ready?" && again.sight==4);
    assert(again.trainer_beaten_flag==edit.trainer_beaten_flag);
    assert(read(compile/"data/trainers/parties.asm")==new_parties);
    write(compile/"data/trainers/parties.asm",new_parties+"; conflict\n");auto before_save=read(route);assert(!map.write_event_script(route.string().c_str()));assert(read(route)==before_save);
    write(compile/"data/trainers/parties.asm",new_parties);assert(map.write_event_script(route.string().c_str()));

    dispose(map);
    auto existing=compile/"maps/Route56West.asm";write(existing,read(fs::path(real)/"maps/Route56West.asm"));assert(map.read_events(existing.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);
    int trainer_editable_count=0;for(size_t i=0;i<map.size();++i){NPC_Placement n;if(map.trainer_details(compile.string(),map.event(i),n)){++trainer_editable_count;auto before=map.serialize();assert(map.edit_trainer(compile.string(),map.event(i),n,error));assert(before==map.serialize());}}
    assert(trainer_editable_count>=7);dispose(map);
    // Adjacent empty trainer classes must not shift the selected party group.
    auto model_constants=read(compile/"constants/trainer_constants.asm");auto model_parties=read(compile/"data/trainers/parties.asm");
    auto misplaced=model_parties.find("\tnext_list_item ; TRAINER_MODEL_MARLENE");
    if(misplaced!=std::string::npos){auto end=model_parties.find("\tend_list_items",misplaced);model_parties.erase(misplaced,end-misplaced);model_constants=std::regex_replace(model_constants,std::regex("[ \t]*const TRAINER_MODEL_MARLENE[^\n]*\n"),"");}
    write(compile/"constants/trainer_constants.asm",model_constants);write(compile/"data/trainers/parties.asm",model_parties);
    NPC_Placement model=custom_trainer;model.trainer_class="MODEL";model.trainer_id="";model.trainer_name="REGRESSION";model.party[0].level=25;
    std::vector<Source_Update> model_updates;assert(Item_Balls::stage_trainer(compile.string(),model,model_updates,error));
    for(auto &update:model_updates)if(update.path.find("parties.asm")!=std::string::npos){auto at=update.output.find("next_list_item ; TRAINER_MODEL_REGRESSION");assert(at>update.output.find("ModelGroup:") && at<update.output.find("end_list_items",update.output.find("ModelGroup:")));}
    write(compile/"constants/trainer_constants.asm",model_constants);write(compile/"data/trainers/parties.asm",model_parties);
    write(compile/"assemble-parties.asm","INCLUDE \"data/trainers/parties.asm\"\n");
    std::cerr<<"Testing signpost editing\n";
    // Signpost edits preserve unrelated scripts, comments, and CRLF, including repeated edits.
    auto sign_path=root/"maps/SignTest.asm";auto sign_source=empty+"\nSignScript:\n\tjumptext SignText\n\nSignText:\n\ttext \"Old sign\" ; keep this comment\n\tdone\n\nUnrelated:\n\tend ; keep this too\n";
    auto at=sign_source.find("\tdef_bg_events\n")+std::string("\tdef_bg_events\n").size();sign_source.insert(at,"\tbg_event 1, 2, BGEVENT_READ, SignScript\n");sign_source=std::regex_replace(sign_source,std::regex("\n"),"\r\n");write(sign_path,sign_source);
    assert(map.read_events(sign_path.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);auto sign_event=map.event(0);std::string text;assert(map.signpost_details(sign_event,text) && text=="Old sign");assert(map.edit_signpost(root.string(),sign_event,text,error) && map.serialize()==sign_source);
    assert(map.edit_signpost(root.string(),sign_event,"Welcome to #MON island!",error));assert(map.signpost_details(sign_event,text));assert(text.find("#MON")!=std::string::npos);assert(map.serialize().find("; keep this comment\r\n")!=std::string::npos && map.serialize().find("Unrelated:\r\n\tend ; keep this too\r\n")!=std::string::npos);
    assert(read(sign_path)==sign_source);assert(map.edit_signpost(root.string(),sign_event,"Updated sign",error));assert(map.write_event_script(sign_path.string().c_str()));auto sign_saved=map.serialize();dispose(map);assert(map.read_events(sign_path.string().c_str())==Map_Events::Result::MAP_EVENTS_OK);assert(map.signpost_details(map.event(0),text) && text=="Updated sign" && map.serialize()==sign_saved);dispose(map);
    std::cout<<"PASS: "<<items.size()<<" items / 8 pockets; "<<checked<<" map scripts byte-exact; CRLF, object constants, TM yellow, duplicates, staged/canceled changes, paired saves, reload, conflict and failure preservation\n";
}
