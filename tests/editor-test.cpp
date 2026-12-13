#include <FL/Fl_Spinner.H>
#include "main-window.h"
#include "map-tabs.h"
#include "preferences.h"
#include "themes.h"
#include <FL/Fl_Shared_Image.H>
#include <FL/Fl_Image_Surface.H>
#include <FL/fl_draw.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/Fl_Hold_Browser.H>
#include <cassert>
#include <FL/Fl_Multiline_Input.H>
#include <FL/Fl_Check_Button.H>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <set>
static bool cancel_next_options=false;
static bool create_next_trainer=false;
static std::string selected_item;
static bool rename_item=false;
static void verify_npc_dropdown(void *data) {
    auto choice=static_cast<Fl_Choice *>(data);auto popup=Fl::grab();assert(popup && popup->h()<=300);
    int sx,sy,sw,sh;Fl::screen_work_area(sx,sy,sw,sh,popup->x(),popup->y());
    assert(popup->y()>=sy && popup->y()+popup->h()<=sy+sh);
    auto list=dynamic_cast<Fl_Hold_Browser *>(popup->child(0));assert(list && list->size()==choice->size()-1);
    assert(list->value()==choice->value()+1);list->value(list->size());list->bottomline(list->size());
    if(list->size()>20)assert(list->position()>0);
    Fl::e_keysym=FL_Enter;list->handle(FL_KEYBOARD);
}
static void check_dialogue_preview(void *) {
    auto dialog=Fl::modal();assert(dialog && std::string(dialog->label())=="Dialogue preview");
    auto render=[&](){Fl_Image_Surface surface(dialog->w(),dialog->h());Fl_Surface_Device::push_current(&surface);surface.draw(dialog);auto image=surface.image();Fl_Surface_Device::pop_current();return image;};
    auto first=render();fl_write_png("tmp/npc-dialogue-preview.png",first);
    for(int i=0;i<dialog->children();++i)if(dialog->child(i)->label() && std::string(dialog->child(i)->label())=="Next")dialog->child(i)->do_callback();
    auto second=render();assert(memcmp(first->data()[0],second->data()[0],first->w()*first->h()*first->d()));delete first;delete second;
    for(int i=0;i<dialog->children();++i)if(dialog->child(i)->label() && std::string(dialog->child(i)->label())=="Close")dialog->child(i)->do_callback();
}
static void accept(Fl_Group *group) {
    for(int i=0;i<group->children();++i) {
        auto w=group->child(i);
        if(std::getenv("OLDSEAMAP_WEATHER_ASSIGN_TEST") && w->window() && w->window()->label() && std::string(w->window()->label())=="Map weather"){
            if(auto check=dynamic_cast<Fl_Check_Button*>(w)){check->value(0);check->do_callback();}
            if(auto choice=dynamic_cast<Fl_Choice*>(w))for(int j=0;j<choice->size()-1;++j)if(std::string(choice->text(j))==(choice->y()==60?"RAIN":"SNOW"))choice->value(j);
        }

        if(std::getenv("OLDSEAMAP_SHADOW_TEST") && w->label() && std::string(w->label())=="Movement:")if(auto movement=dynamic_cast<Fl_Choice*>(w)){assert(movement->active());bool found=false;for(int j=0;j<movement->size()-1;++j)if(std::string(movement->text(j))=="SPRITEMOVEDATA_WALK_LEFT_RIGHT"){movement->value(j);movement->do_callback();found=true;}assert(found);}

        if(w->window() && w->window()->label() && std::string(w->window()->label())=="Map border block" && w->label() && std::string(w->label())=="Block ID:")static_cast<Fl_Value_Input*>(w)->value(0);

        if(w->window() && w->window()->label() && std::string(w->window()->label())=="Error" && w->label())std::cerr<<"Error detail: "<<w->label()<<"\n";
        if(auto check=dynamic_cast<Fl_Check_Button *>(w))if(check->label() && (std::string(check->label())=="Battle" || std::string(check->label())=="Disappear on catch/defeat") && check->visible()){check->value(1);check->do_callback();}

        if(rename_item && w->label())if(auto input=dynamic_cast<Fl_Input *>(w)) {
            if(std::string(w->label())=="Name (script label):")input->value("EditorTestItem");
            if(std::string(w->label())=="Event flag:")input->value("EVENT_EDITOR_TEST_ITEM");
        }
        if(create_next_trainer && w->label() && std::string(w->label())=="Create new trainer name and party")static_cast<Fl_Check_Button*>(w)->value(1);
        if(w->window() && w->window()->label() && std::string(w->window()->label())=="New trainer party" && w->label())if(auto input=dynamic_cast<Fl_Input*>(w))if(std::string(w->label())=="Trainer name:")input->value("ALICE");
        if(auto input=dynamic_cast<Fl_Multiline_Input *>(w))input->value("Welcome to #MON island!\n\nHello <PLAYER>!");
        if(auto list=dynamic_cast<Fl_Hold_Browser *>(w)) {
            if(!selected_item.empty())for(int n=1;n<=list->size();++n)if(selected_item==list->text(n)) {
                auto tabs=dynamic_cast<Fl_Tabs *>(list->parent()->parent());assert(tabs);tabs->value(list->parent());
                list->position(0);Fl::e_dy=3;Fl::e_dx=0;list->handle(FL_MOUSEWHEEL);
                assert(list->position()>0);Fl::e_dy=0;
                list->value(n);list->middleline(n);assert(list->value()==n);
            }
        }
        if(auto choice=dynamic_cast<Fl_Choice *>(w)) {
            if(!selected_item.empty())for(int n=0;n<choice->size()-1;++n)if(selected_item==choice->text(n)){
                choice->value(n);if(auto tabs=dynamic_cast<Fl_Tabs *>(choice->parent()->parent()))tabs->value(choice->parent());
            }
            for(int n=0;n<choice->size()-1;++n) if(std::string(choice->text(n))=="Route49")choice->value(n);
        }
        if(cancel_next_options && w->label() && !strcmp(w->label(),"Cancel")) {cancel_next_options=false;w->do_callback();return;}
        if(!cancel_next_options && w->label() && (!strcmp(w->label(),"OK") || !strcmp(w->label(),"&OK") ||
            !strcmp(w->label(),"Choose map") || !strcmp(w->label(),"Connect"))) {
            auto dialog=w->window();
            if(dialog && dialog->label() && std::string(dialog->label())=="Place item ball") {
                Fl_Image_Surface surface(dialog->w(),dialog->h());Fl_Surface_Device::push_current(&surface);
                surface.draw(dialog);auto image=surface.image();Fl_Surface_Device::pop_current();fl_write_png("tmp/item-picker-preview.png",image);delete image;
            }
            if(dialog && dialog->label() && std::string(dialog->label())=="Place NPC") {
                for(int j=0;j<dialog->children();++j)if(dialog->child(j)->label() && std::string(dialog->child(j)->label())=="Preview dialogue") {Fl::add_timeout(.05,check_dialogue_preview);dialog->child(j)->do_callback();}
                Fl_Choice *sprite=nullptr,*movement=nullptr,*palette=nullptr;Fl_Box *preview=nullptr;
                for(int j=0;j<dialog->children();++j){auto child=dialog->child(j);
                    if(auto choice=dynamic_cast<Fl_Choice *>(child)){if(std::string(choice->label())=="Sprite constant:")sprite=choice;else if(std::string(choice->label())=="Movement:")movement=choice;else if(std::string(choice->label())=="Palette:")palette=choice;}
                    if(auto box=dynamic_cast<Fl_Box *>(child))if(box->image())preview=box;
                }
                assert(sprite && movement && preview && preview->image()->w()==80);
                for(auto choice:{sprite,movement,palette}) {
                    int selected=choice->value();Fl::add_timeout(.05,verify_npc_dropdown,choice);
                    Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;choice->handle(FL_PUSH);
                    assert(choice->value()==choice->size()-2);choice->value(selected);choice->do_callback();
                }

                auto before_palette=preview->image();assert(palette);
                for(int j=0;j<palette->size()-1;++j)if(std::string(palette->text(j))=="PAL_NPC_PURPLE"){palette->value(j);palette->do_callback();break;}
                assert(preview->image() && preview->image()!=before_palette);
                auto original=preview->image();
                for(int j=0;j<sprite->size()-1;++j)if(std::string(sprite->text(j))=="SPRITE_LASS"){sprite->value(j);sprite->do_callback();break;}
                assert(preview->image() && preview->image()!=original);
                auto facing=preview->image();
                for(int j=0;j<movement->size()-1;++j)if(std::string(movement->text(j))=="SPRITEMOVEDATA_STANDING_LEFT"){movement->value(j);movement->do_callback();break;}
                assert(preview->image() && preview->image()!=facing);

                Fl_Image_Surface surface(dialog->w(),dialog->h());Fl_Surface_Device::push_current(&surface);
                surface.draw(dialog);auto image=surface.image();Fl_Surface_Device::pop_current();fl_write_png("tmp/npc-dialog-preview.png",image);delete image;
            }
            if(dialog && dialog->label() && (std::string(dialog->label())=="Place Pokemon" || std::string(dialog->label())=="Place berry tree")) {
                Fl_Image_Surface surface(dialog->w(),dialog->h());Fl_Surface_Device::push_current(&surface);surface.draw(dialog);auto image=surface.image();Fl_Surface_Device::pop_current();
                fl_write_png(std::string(dialog->label())=="Place Pokemon"?"tmp/pokemon-placement.png":"tmp/berry-placement.png",image);delete image;
            }
            if(dialog && dialog->label() && (std::string(dialog->label())=="Place warp" || std::string(dialog->label())=="Place trainer - battle and dialogue")) {
                for(int j=0;j<dialog->children();++j)if(auto choice=dynamic_cast<Fl_Choice*>(dialog->child(j))) {
                    Fl::add_timeout(.05,verify_npc_dropdown,choice);Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;choice->handle(FL_PUSH);
                    assert(choice->value()==choice->size()-2);
                }
                Fl_Image_Surface surface(dialog->w(),dialog->h());Fl_Surface_Device::push_current(&surface);surface.draw(dialog);auto image=surface.image();Fl_Surface_Device::pop_current();
                fl_write_png(std::string(dialog->label())=="Place warp"?"tmp/warp-placement.png":"tmp/trainer-placement.png",image);delete image;
            }
            if(dialog && dialog->label() && (std::string(dialog->label())=="Place signpost" || std::string(dialog->label())=="Edit signpost")) {
                for(int j=0;j<dialog->children();++j)if(dialog->child(j)->label() && std::string(dialog->child(j)->label())=="Preview dialogue"){Fl::add_timeout(.05,check_dialogue_preview);dialog->child(j)->do_callback();}
            }
            if(dialog && dialog->label() && (std::string(dialog->label())=="New trainer party" || std::string(dialog->label())=="Edit trainer party")) {
                for(int k=0;k<dialog->children();++k)if(auto tabs=dynamic_cast<Fl_Tabs*>(dialog->child(k))){auto page=static_cast<Fl_Group*>(tabs->child(0));Fl_Choice *species=nullptr;Fl_Spinner *ability=nullptr;Fl_Box *label=nullptr;
                    for(int j=0;j<page->children();++j){auto w=page->child(j);if(w->label() && std::string(w->label())=="Species:")species=dynamic_cast<Fl_Choice*>(w);if(w->label() && std::string(w->label())=="Ability slot:")ability=dynamic_cast<Fl_Spinner*>(w);if(w->x()==510 && w->y()==220)label=dynamic_cast<Fl_Box*>(w);}
                    assert(species && ability && label);auto old_species=species->value();auto old_slot=ability->value();
                    for(int j=0;j<species->size()-1;++j)if(std::string(species->text(j))=="PIKACHU")species->value(j);
                    ability->value(1);species->do_callback();assert(std::string(label->label())=="STATIC");ability->value(3);ability->do_callback();assert(std::string(label->label())=="LIGHTNINGROD");
                    species->value(old_species);ability->value(old_slot);species->do_callback();
                }
                Fl_Image_Surface surface(dialog->w(),dialog->h());Fl_Surface_Device::push_current(&surface);surface.draw(dialog);auto image=surface.image();Fl_Surface_Device::pop_current();fl_write_png("tmp/new-trainer-party.png",image);delete image;
            }
            if(dialog && dialog->label() && std::string(dialog->label())=="Map border block"){Fl_Image_Surface surface(dialog->w(),dialog->h());Fl_Surface_Device::push_current(&surface);surface.draw(dialog);auto image=surface.image();Fl_Surface_Device::pop_current();fl_write_png("tmp/map-border-dialog.png",image);delete image;}
            w->do_callback();return;
        }
        if(auto g=dynamic_cast<Fl_Group *>(w)) accept(g);
    }
}
static void dialogs(void *) {
    if(auto m=Fl::modal()) {
        std::cerr<<"Dialog: "<<(m->label()?m->label():"")<<"\n";
        accept(m);
    }
    Fl::repeat_timeout(.05,dialogs);
}
static void check_palette_popup(void *value) {
    auto selector=static_cast<Dropdown *>(value);auto popup=Fl::grab();assert(popup);
    int bottom=selector->y()+selector->h();for(auto window=selector->window();window;window=window->window())bottom+=window->y();
    assert(popup->y()>=bottom-2);
    Fl::e_keysym=FL_Escape;Fl::handle(FL_KEYBOARD,popup);
}
class Editor_Test {
public:
    static void run(const std::string &root) {
        Map_Tabs shell(20,20,1100,850);shell.show();
        auto a=shell.add_editor();Fl::add_timeout(.05,dialogs);
        std::string initial=root+"/maps/ValenciaIsland.ablk";
#ifdef _WIN32
        std::replace(initial.begin(),initial.end(),'/','\\');
#endif
        a->open_map(initial.c_str());
        assert(a->_map.width()==24 && a->_map.height()==24);
        assert(a->_connections->ready_ || std::getenv("OLDSEAMAP_WEATHER_ASSIGN_TEST") || std::getenv("OLDSEAMAP_NAVEL_TEST"));
        assert(a->palettes()==Palettes::DAY);
        assert(Map_Options_Dialog::project_roof(root,1,"valencia_mandarin_north")=="shingled");
        assert(Map_Options_Dialog::project_roof(root,3,"mikan_island")=="azalea");
        assert(Map_Options_Dialog::project_roof(root,4,"valencia_mandarin_north")=="goldenrod");
        assert(Map_Options_Dialog::project_roof(root,0,"mikan_island").empty());
        assert(Map_Options_Dialog::project_roof(root,1,"players_house").empty());
        assert(std::string(a->_metatileset.tileset().roof_name())=="shingled");
        assert(a->_metatileset.tileset().num_roof_tiles()==9);
        if(std::getenv("OLDSEAMAP_NAVEL_TEST")){
            auto original=Color::snapshot();
            const Palettes phases[] = {Palettes::DAWN,Palettes::MORN,Palettes::DAY,Palettes::AFTERNOON,Palettes::SUNSET,Palettes::DUSK,Palettes::NITE};
            const int roofRed[] = {23,26,26,26,27,20,17};
            Color::read_palettes((root+"/gfx/tilesets/navel_island.pal").c_str(),Palettes::DAY);
            auto expected=Color::snapshot();
            for (auto map : {"Route58East", "NavelIsland"}) {
                Color::restore(original);
                bool island=std::string(map)=="NavelIsland";
                Color::read_outdoor_colors(root,island?10:8,map);
                auto result=Color::snapshot();
                for(int i=0;i<7;++i){
                    auto phase=phases[i];
                    for(int pal=0;pal<NUM_PALETTES;++pal)
                        if(pal!=int(Palette::ROOF))assert(result[int(phase)][pal]==expected[int(phase)][pal]);
                    if(island)assert(Color::color(phase,Palette::ROOF,Hue::LIGHT)[0]==RGB5C(roofRed[i]));
                }
            }
            Color::restore(original);
            auto preview=a->map_preview("NavelIsland",true);assert(preview);fl_write_png("tmp/navel-custom-palette.png",preview);delete preview;assert(Color::snapshot()==original);
            a->open_connected_map("NavelIsland");auto opened=shell.active_;assert(opened!=a && opened->_map.group()==10);
            assert(Color::color(Palettes::DAY,Palette::ROOF,Hue::LIGHT)[0]==RGB5C(26));
            Fl::remove_timeout(dialogs);shell.hide();std::cout<<"PASS: automatic Navel/Route58East seven-phase palettes, connection preview and opened map\n";return;
        }
        if(std::getenv("OLDSEAMAP_WEATHER_ASSIGN_TEST")){
            auto before=Item_Balls::read(root+"/data/maps/weather.asm");std::string error;std::pair<std::string,std::string> old,w;assert(a->_connections->project().weather_for("ValenciaIsland",old,error));
            cancel_next_options=true;a->_connections->edit_weather();assert(!a->_connections->modified());
            a->_connections->edit_weather();assert(a->_connections->project().weather_for("ValenciaIsland",w,error) && w.first=="OW_WEATHER_RAIN" && w.second=="OW_WEATHER_SNOW");assert(a->_connections->modified());assert(Item_Balls::read(root+"/data/maps/weather.asm")==before);
            Fl::remove_timeout(dialogs);shell.hide();std::cout<<"PASS: map weather dialog, day/night assignment, Cancel, staged save\n";return;
        }
        if(std::getenv("OLDSEAMAP_SHADOW_TEST")){
            for(int kind:{3,4}){NPC_Placement shadow;assert(Item_Balls::choose_npc(root,shadow,0,0,false,kind,"ROUTE_49"));assert(shadow.movement=="SPRITEMOVEDATA_WALK_LEFT_RIGHT" && shadow.sprite=="SPRITE_SHADOW");}
            Fl::remove_timeout(dialogs);shell.hide();std::cout<<"PASS: Sky and Depths movement choices enabled and selected movement retained\n";return;
        }
        if(std::getenv("OLDSEAMAP_POINT_TEST")){
            assert(!a->_project_points.empty());auto point=a->_project_points.front();int oldx=point->event_x(),oldy=point->event_y();auto source=Item_Balls::read(root+"/data/maps/spawn_points.asm");
            a->_mode=Mode::EVENTS;int cell=a->metatile_size()/2;Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;Fl::e_is_click=0;Fl::e_x=a->_map_group->x()+(4+EVENT_MARGIN)*cell+cell/2;Fl::e_y=a->_map_group->y()+(5+EVENT_MARGIN)*cell+cell/2;
            Main_Window::change_event_cb(point,a);assert(point->event_x()==4 && point->event_y()==5 && a->_connections->modified());assert(Item_Balls::read(root+"/data/maps/spawn_points.asm")==source);
            a->_connections->move_point(point->project_point_name,oldx,oldy);assert(!a->_connections->modified());
            Fl::remove_timeout(dialogs);shell.hide();std::cout<<"PASS: spawn/fly dragging stages coordinates without writing game files\n";return;
        }
        if(std::getenv("OLDSEAMAP_ROOF_TEST")){
            auto with_roof=a->map_preview("ValenciaIsland",true);
            a->_metatileset.tileset().clear_roof_graphics();a->_metatileset.invalidate_render_cache();auto without_roof=a->map_preview("ValenciaIsland",true);
            assert(memcmp(with_roof->data()[0],without_roof->data()[0],with_roof->w()*with_roof->h()*3));
            fl_write_png("tmp/correct-roof-types.png",with_roof);delete with_roof;delete without_roof;
            auto parent=Fl_Group::current();Fl_Group::current(nullptr);
            {Event trigger(0,"","coord_event",{EventTexture::TX_GREEN,'C',0,false,false},"",0);std::istringstream args("1, 1, 0, TestScript");trigger.parse(args);
                assert(a->event_visible(&trigger));const Fl_Menu_Item *toggle=nullptr;for(auto m=a->_menu_bar->menu();m<a->_menu_bar->menu()+a->_menu_bar->size();++m)if(m->callback()==(Fl_Callback*)Main_Window::triggers_visible_cb)toggle=m;assert(toggle);a->_menu_bar->picked(toggle);assert(!a->event_visible(&trigger));
                {Fl_Image_Surface surface(16,16);Fl_Surface_Device::push_current(&surface);fl_color(FL_WHITE);fl_rectf(0,0,16,16);trigger.print_at(0,0,16,false,a,false);auto image=surface.image();Fl_Surface_Device::pop_current();for(int i=0;i<16*16*3;++i)assert(static_cast<unsigned char>(image->data()[0][i])==255);delete image;}
                assert(Preferences::get("view-triggers")==0);auto fresh=shell.add_editor();assert(!fresh->_show_triggers);shell.activate_editor(a);assert(!a->event_visible(&trigger));a->_menu_bar->picked(toggle);assert(a->event_visible(&trigger));
            }Fl_Group::current(parent);
            Fl::remove_timeout(dialogs);shell.hide();std::cout<<"PASS: project roof groups and supported tilesets, rendered roof replacement, trigger visibility/export and tab preferences\n";return;
        }
        if(std::getenv("OLDSEAMAP_BORDER_TEST")){auto panel=a->_connections;
        // Border conflicts are omitted, independently of map ordering.
        std::vector<Connection_Editor::Placement> border_maps={{"A",0,0,4,4,-1},{"B",4,0,4,4,0}};
        auto cells=Connection_Editor::unobstructed_borders(border_maps);
        bool outer=false;for(auto &c:cells){assert(!(c.x>=0 && c.x<8 && c.y>=0 && c.y<4));assert(!(c.x>=2 && c.x<6));if(c.x==-2 && c.y==0)outer=true;}assert(outer);
        auto alone=Connection_Editor::unobstructed_borders({border_maps[0]});assert(alone.size()==48);
        int bx,by,bw,bh;panel->print_bounds(bx,by,bw,bh,true,false);assert(bx==-64 && by==-64 && bw==(a->_map.width()+4)*32 && bh==(a->_map.height()+4)*32);
        auto before_border_palette=Color::snapshot();std::unique_ptr<Fl_RGB_Image> border_tile(a->map_preview(panel->map_name(),true,panel->border_block()));assert(border_tile && border_tile->w()==32 && border_tile->h()==32);assert(Color::snapshot()==before_border_palette);
        a->_print_options_dialog->connections(false);a->_print_options_dialog->border_tiles(true);
        {Fl_Image_Surface printed_border(bw,bh);Fl_Surface_Device::push_current(&printed_border);a->print_output();auto border_export=printed_border.image();Fl_Surface_Device::pop_current();
        assert(!memcmp(border_export->data()[0],border_tile->data()[0],32*3));fl_write_png("tmp/printed-map-border.png",border_export);delete border_export;}Fl_Display_Device::display_device()->set_current();
        a->_print_options_dialog->border_tiles(false);
        if(std::getenv("OLDSEAMAP_BORDER_TEST")){
            a->_print_options_dialog->connections(true);a->_print_options_dialog->border_tiles(true);
            panel->print_bounds(bx,by,bw,bh,true,true);
            {Fl_Image_Surface surface(bw,bh);Fl_Surface_Device::push_current(&surface);a->print_output();auto image=surface.image();Fl_Surface_Device::pop_current();assert(image);fl_write_png("tmp/printed-connected-borders.png",image);delete image;}
            Fl::remove_timeout(dialogs);shell.hide();std::cout<<"PASS: single-map and connected-map border exports, overlap omission, two-block bounds, palette preservation\n";return;
        }


        }
        auto roof_day=Color::color(Palettes::DAY,Palette::ROOF,Hue::LIGHT);assert(roof_day[0]==RGB5C(18) && roof_day[1]==RGB5C(5) && roof_day[2]==RGB5C(12));
        auto roof_night=Color::color(Palettes::NITE,Palette::ROOF,Hue::LIGHT);assert(roof_night[0]==RGB5C(9) && roof_night[1]==RGB5C(2) && roof_night[2]==RGB5C(6));
        auto roof_eve=Color::color(Palettes::SUNSET,Palette::ROOF,Hue::LIGHT);assert(roof_eve[0]==RGB5C(15) && roof_eve[1]==RGB5C(4) && roof_eve[2]==RGB5C(11));
        auto roof_state=Color::snapshot();
        assert(Color::read_roof_colors((root+"/gfx/tilesets/roofs.pal").c_str(),2,Roof_Palettes::ROOF_DAY_NITE));
        auto tangelo=Color::color(Palettes::DAY,Palette::ROOF,Hue::LIGHT);assert(tangelo[0]==RGB5C(31) && tangelo[1]==RGB5C(7) && tangelo[2]==RGB5C(6));
        {std::ofstream legacy("tmp/legacy-roofs.pal");legacy<<"\tRGB 1,1,1, 2,2,2\n\tRGB 3,3,3, 4,4,4\n\tRGB 5,6,7, 8,9,10\n\tRGB 11,12,13, 14,15,16\n";}
        assert(Color::read_roof_colors("tmp/legacy-roofs.pal",1,Roof_Palettes::ROOF_DAY_NITE));auto legacy_roof=Color::color(Palettes::DAY,Palette::ROOF,Hue::LIGHT);assert(legacy_roof[0]==RGB5C(5) && legacy_roof[1]==RGB5C(6) && legacy_roof[2]==RGB5C(7));Color::restore(roof_state);

        auto dawn=Color::color(Palettes::DAWN,Palette::GRAY,Hue::WHITE);
        assert(dawn[0]==RGB5C(23) && dawn[1]==RGB5C(18) && dawn[2]==RGB5C(19));
        Main_Window::sunset_palettes_cb(nullptr,a);assert(a->palettes()==Palettes::SUNSET);
        Fl::add_timeout(.1,check_palette_popup,a->_palettes);
        Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;a->_palettes->handle(FL_PUSH);
        assert(a->palettes()==Palettes::SUNSET);
        auto sunset=Color::color(Palettes::SUNSET,Palette::GRAY,Hue::WHITE);assert(sunset[0]==RGB5C(31) && sunset[1]==RGB5C(21) && sunset[2]==RGB5C(14));
        Main_Window::dusk_palettes_cb(nullptr,a);assert(a->palettes()==Palettes::DUSK);
        Main_Window::afternoon_palettes_cb(nullptr,a);assert(a->palettes()==Palettes::AFTERNOON);
        Main_Window::day_palettes_cb(nullptr,a);
        int rendered_objects=0;
        for(size_t i=0;i<a->_map_events.size();++i) {
            auto event=a->_map_events.event(i);auto args=event->object_args();if(args.empty())continue;
            auto sprite=a->object_sprite(event,16);assert(sprite && sprite->w()==16 && sprite->d()==4);
            assert(a->object_sprite(event,16)==sprite); // Cache reuse while hovering.
            auto rgba=reinterpret_cast<const unsigned char *>(sprite->data()[0]);
            bool transparent=false,opaque=false;for(int j=0;j<256;++j){transparent|=rgba[j*4+3]==0;opaque|=rgba[j*4+3]==255;}
            assert(transparent && opaque);++rendered_objects;
            if(args[0]=="SPRITE_RIVAL") {
                args[1]="SPRITEMOVEDATA_STANDING_LEFT";
                auto left=a->_object_sprites.image(args,1,16);
                args[1]="SPRITEMOVEDATA_STANDING_RIGHT";
                auto right=a->_object_sprites.image(args,1,16);assert(left && right);
                auto l=reinterpret_cast<const unsigned char *>(left->data()[0]);auto r=reinterpret_cast<const unsigned char *>(right->data()[0]);
                for(int y=0;y<16;++y)for(int x=0;x<16;++x)for(int c=0;c<4;++c)assert(l[(y*16+x)*4+c]==r[(y*16+15-x)*4+c]);
                args[0]="SPRITE_NOT_DEFINED";assert(!a->_object_sprites.image(args,1,16));
            }
        }
        assert(rendered_objects>0); // Every current object is checked above; the map may gain or lose NPCs.

        assert(a->_project_points.size()==1 && a->_project_points[0]->event_x()==15);
        a->_map.remember();auto original=a->_map.block(0)->id();a->_map.block(0)->id(original^1);a->_map.modified(true);
        auto history=a->_map.can_undo();assert(history);
        Color::color(Palettes::DAY,Palette::RED,Hue::WHITE,fl_rgb_color(24,48,72));
        auto palette=Color::snapshot();
        a->open_connected_map("Route49");
        assert(shell.editors_.size()==2);
        auto b=shell.editors_.back();assert(b!=a && b->_map.size()>0);
        assert(shell.tabs_->value()==b->parent() && b->visible_r() && !a->visible_r());
        assert(a->_map.modified() && a->_map.block(0)->id()==(original^1) && a->_map.can_undo());
        b->open_connected_map("ValenciaIsland");assert(shell.editors_.size()==2);
        assert(shell.tabs_->value()==a->parent());
        assert(Color::snapshot()==palette);
        auto panel=a->_connections;
        assert(panel->canvas_widget()->parent()==a->_map_scroll);
        assert(panel->border_block()>=0 && a->_show_map_border);
        auto old_border=panel->border_block();auto attributes_before=Item_Balls::read(root+"/data/maps/attributes.asm");
        cancel_next_options=true;panel->edit_border();assert(panel->border_block()==old_border && !panel->border_modified_);
        panel->edit_border();assert(panel->border_block()==0 && panel->border_modified_==(old_border!=0));
        assert(Item_Balls::read(root+"/data/maps/attributes.asm")==attributes_before);
        panel->border_=old_border;panel->border_modified_=false;
        int bs=a->metatile_size();Fl_Image_Surface border_surface(bs*5,bs*5);Fl_Surface_Device::push_current(&border_surface);fl_color(FL_MAGENTA);fl_rectf(0,0,bs*5,bs*5);panel->draw_border(bs*3,bs*3);auto border_image=border_surface.image();Fl_Surface_Device::pop_current();
        auto pixels=reinterpret_cast<const unsigned char*>(border_image->data()[0]);
        for(int yy=0;yy<bs*5;++yy)for(int xx=0;xx<bs*5;++xx)if(xx<bs || yy<bs || (xx>=bs*3 && yy>=bs*3)){auto p=pixels+(yy*bs*5+xx)*3;assert(p[0]==255 && p[1]==0 && p[2]==255);}
        for(int yy=bs;yy<bs*3;++yy)for(int xx=bs;xx<bs*2;++xx)assert(!memcmp(pixels+(yy*bs*5+xx)*3,pixels+(yy*bs*5+xx+bs)*3,3));
        fl_write_png("tmp/map-border-preview.png",border_image);delete border_image;


        assert(panel->canvas_widget()->visible());
        assert(panel->canvas_widget()->w()>a->_map_group->w());
        const Fl_Menu_Item *connections_menu=nullptr;
        for(auto m=a->_menu_bar->menu();m<a->_menu_bar->menu()+a->_menu_bar->size();++m)
            if(m->callback()==(Fl_Callback *)Main_Window::connections_cb) connections_menu=m;
        assert(connections_menu);
        a->_menu_bar->picked(connections_menu);
        assert(!a->_show_connections && panel->canvas_widget()->visible()); // Border preview remains visible independently.
        a->_menu_bar->picked(connections_menu);
        assert(a->_show_connections && panel->canvas_widget()->visible());
        Fl::e_x=a->_map.block(0)->x()+16;Fl::e_y=a->_map.block(0)->y()+16;
        Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;
        assert(panel->canvas_widget()->handle(FL_PUSH)==0); // Normal map painting passes through.

        assert(panel->preview("Route49") && panel->preview("ValenciaIsland"));
        assert(Color::snapshot()==palette);
        for(int direction=0;direction<4;++direction) {
            panel->direction_->value(direction);
            for(int i=0;i<panel->target_->size()-1;++i) if(std::string(panel->target_->text(i))=="Route49")panel->target_->value(i);
            panel->offset_->value(999);panel->change();
            auto d=std::string(direction==0?"north":direction==1?"south":direction==2?"west":"east");
            for(auto &c:panel->connections_) if(c.direction==d)assert(c.offset==23);
            panel->offset_->value(-999);panel->change();
            for(auto &c:panel->connections_) if(c.direction==d)assert(c.offset==(direction<2?-19:-23));
        }
        int export_x,export_y,export_w,export_h;panel->print_bounds(export_x,export_y,export_w,export_h,true);
        assert(export_x<0 && export_y<0 && export_w>a->_map.width()*32 && export_h>a->_map.height()*32);
        auto render_export=[&](){Fl_Image_Surface surface(export_w,export_h);Fl_Surface_Device::push_current(&surface);a->print_output();auto image=surface.image();Fl_Surface_Device::pop_current();return image;};
        a->_print_options_dialog->connections(true);a->_show_connections=false;
        auto annotated=render_export();assert(annotated->w()==export_w && annotated->h()==export_h);
        for(auto callback:{(Fl_Callback *)Main_Window::connection_names_cb,(Fl_Callback *)Main_Window::connection_borders_cb}) {
            const Fl_Menu_Item *item=nullptr;for(auto m=a->_menu_bar->menu();m<a->_menu_bar->menu()+a->_menu_bar->size();++m)if(m->callback()==callback)item=m;
            assert(item);a->_menu_bar->picked(item);
        }
        assert(!a->_show_connection_names && !a->_show_connection_borders);
        auto clean=render_export();assert(memcmp(clean->data()[0],annotated->data()[0],clean->w()*clean->h()*clean->d()));
        Fl_Image_Surface central(a->_map.width()*32,a->_map.height()*32);Fl_Surface_Device::push_current(&central);a->print_map();auto central_image=central.image();Fl_Surface_Device::pop_current();
        assert(central_image->d()==clean->d());for(int row=0;row<central_image->h();++row)assert(!memcmp(central_image->data()[0]+row*central_image->w()*central_image->d(),clean->data()[0]+((row-export_y)*export_w-export_x)*clean->d(),central_image->w()*central_image->d()));
        fl_write_png("tmp/connections-export.png",clean);delete annotated;delete clean;delete central_image;
        a->_print_options_dialog->connections(false);a->_show_connections=true;
        for(auto callback:{(Fl_Callback *)Main_Window::connection_names_cb,(Fl_Callback *)Main_Window::connection_borders_cb})for(auto m=a->_menu_bar->menu();m<a->_menu_bar->menu()+a->_menu_bar->size();++m)if(m->callback()==callback){a->_menu_bar->picked(m);break;}
        panel->load(root,"ValenciaIsland");
        a->update_layout();
        assert(!panel->connections_.empty());
        auto original_connection=panel->connections_.front();
        auto &neighbor=panel->project_.maps.at(original_connection.target);
        bool horizontal=original_connection.direction=="north" || original_connection.direction=="south";
        int source=horizontal?a->_map.width():a->_map.height();
        int target=horizontal?neighbor.width:neighbor.height;
        int edge=original_connection.direction=="north" || original_connection.direction=="west"?0:(horizontal?a->_map.height():a->_map.width());
        int endpoint=std::min(source,original_connection.offset+target);
        int ms=a->metatile_size(),gx=a->_map_group->x()+MAP_MARGIN*ms,gy=a->_map_group->y()+MAP_MARGIN*ms;
        Fl::e_x=gx+(horizontal?endpoint:edge)*ms;Fl::e_y=gy+(horizontal?edge:endpoint)*ms;
        Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;Fl::e_clicks=0;
        assert(a->_map_scroll->handle(FL_PUSH));
        Fl::pushed(panel->canvas_widget());
        if(horizontal)Fl::e_x=gx+(source+10)*ms;else Fl::e_y=gy+(source+10)*ms;
        int before_x=a->_map_scroll->xposition(),before_y=a->_map_scroll->yposition();
        a->_map_scroll->handle(FL_DRAG);
        assert(a->_map_scroll->xposition()==before_x && a->_map_scroll->yposition()==before_y);
        assert(panel->connections_.front().offset==source-target);
        a->_map_scroll->handle(FL_RELEASE);
        Fl::pushed(nullptr);
        panel->load(root,"ValenciaIsland");a->update_layout();
        Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;
        a->_connection_edges[0]->handle(FL_RELEASE);
        bool added=false;
        for(auto &c:panel->connections_)if(c.direction=="north") {assert(c.target=="Route49" && c.offset==2);added=true;}
        assert(added && panel->modified());
        panel->load(root,"ValenciaIsland");
        shell.resize(20,20,900,700);Fl::check();
        assert(a->_map_scroll->h()>400 && !a->_connections->visible());
        shell.resize(20,20,1100,850);Fl::check();
        a->_map.undo();assert(a->_map.block(0)->id()==original);
        a->_mode=Mode::EVENTS;
        const char *weather[]={"None","Rain","Snow","Thunderstorm","Sandstorm","Hail","Fog","Sunlight","Shooting stars"};
        for(int type=0;type<9;++type) {
            const Fl_Menu_Item *item=nullptr;
            for(auto m=a->_menu_bar->menu();m<a->_menu_bar->menu()+a->_menu_bar->size();++m)
                if(m->callback()==(Fl_Callback *)Main_Window::weather_cb) {std::string label=m->label();trim(label);if(label==weather[type]) {item=m;break;}}
            assert(item);a->_menu_bar->picked(item);assert(a->_weather==type);
            if(a->_weather_preview)a->_weather_preview->tick();Fl::check();
        }
        a->set_weather(1);
        shell.redraw();Fl::check();a->redraw_overlay();Fl::check();
        Fl_Image_Surface surface(shell.w(),shell.h());
        Fl_Surface_Device::push_current(&surface);surface.draw(&shell);auto image=surface.image();Fl_Surface_Device::pop_current();
        fl_write_png("tmp/editor-preview.png",image);delete image;
        assert(a->_weather_preview && a->_weather_preview->shown());
        Fl::check();
        auto preview=a->_weather_preview;
        for(int i=0;i<120;++i)preview->tick();
        Fl_Image_Surface weather_surface(preview->w(),preview->h());
        Fl_Surface_Device::push_current(&weather_surface);weather_surface.draw(preview);auto weather_image=weather_surface.image();Fl_Surface_Device::pop_current();
        fl_write_png("tmp/weather-preview.png",weather_image);delete weather_image;
        a->set_weather(0);assert(!preview->shown());
        // Source event serialization must never contain project markers.
        assert(a->_map_events.write_event_script("tmp/events-test.asm"));
        std::ifstream f("tmp/events-test.asm");std::string text((std::istreambuf_iterator<char>(f)),{});
        assert(text.find("Fly / spawn:")==std::string::npos);
        Fl::e_keysym=FL_Button+FL_RIGHT_MOUSE;Fl::e_is_click=1;
        Event *warp=nullptr;
        for(size_t i=0;i<a->_map_events.size();++i)if(!a->_map_events.event(i)->warp_map_id().empty()) {warp=a->_map_events.event(i);break;}
        assert(warp);
        warp->handle(FL_PUSH);warp->handle(FL_RELEASE);assert(shell.editors_.size()==3);
        auto destination=shell.editors_.back();
        auto expected=panel->project().by_id(warp->warp_map_id());assert(expected);
        assert(destination->_blk_file.find(expected->name+".ablk")!=std::string::npos);
        assert(destination->shown() && destination->visible_r());
        shell.close_button_->do_callback();
        assert(!destination->shown());
        Fl::do_widget_deletion();Fl::check();
        assert(shell.shown() && shell.editors_.size()==2);
        shell.activate_editor(b);shell.close_button_->do_callback();Fl::do_widget_deletion();Fl::check();
        assert(shell.shown());
        assert(shell.editors_.size()==1 && shell.editors_[0]==a);
        cancel_next_options=true;
        a->open_connected_map("Route49");
        Fl::do_widget_deletion();Fl::check();
        assert(!cancel_next_options && shell.editors_.size()==1 && shell.active_==a && shell.shown());
        auto zero=a->_connections->project().dive_links("Route55");
        assert(zero.size()==1 && zero[0].target=="Route55Underwater" && zero[0].dx==0 && zero[0].dy==0);
        auto offset=a->_connections->project().dive_links("CrystalCaveB2F");
        assert(offset.size()==1 && offset[0].target=="CrystalCaveUnderwater" && offset[0].dx==-8 && offset[0].dy==-18);
        a->open_connected_map("CrystalCaveB2F");auto cave=shell.active_;
        assert(cave!=a && cave->_connections->dive_links_.size()==1);
        cave->_connections->toggle_dive(true);assert(cave->_connections->dive_visible());
        cave->_show_connections=false;cave->update_layout();assert(cave->_connections->canvas_widget()->visible());
        shell.redraw();Fl::check();
        Fl_Image_Surface dive_surface(shell.w(),shell.h());
        Fl_Surface_Device::push_current(&dive_surface);dive_surface.draw(&shell);auto dive_image=dive_surface.image();Fl_Surface_Device::pop_current();
        fl_write_png("tmp/dive-preview.png",dive_image);delete dive_image;
        assert(cave->_connections->dive_overlay_);
        cave->_connections->open_dive();auto underwater=shell.active_;
        assert(underwater->_blk_file.find("CrystalCaveUnderwater.ablk")!=std::string::npos);
        auto back=underwater->_connections->dive_links_;assert(back.size()==1 && back[0].dx==8 && back[0].dy==18);
        shell.close_button_->do_callback();Fl::do_widget_deletion();Fl::check();
        cave->_connections->toggle_dive(false);assert(!cave->_connections->dive_visible());
        shell.close_button_->do_callback();Fl::do_widget_deletion();Fl::check();
        assert(shell.active_==a && shell.editors_.size()==1);
        a->open_connected_map("Route56West");auto hover=shell.active_;
        hover->_mode=Mode::EVENTS;hover->_map_scroll->scroll_to(hover->_connection_pad_x,hover->_connection_pad_y+320);Fl::check();
        Fl::e_state=0;Fl::e_keysym=0;Fl::belowmouse(nullptr);
        for(int ey=28;ey<=32;++ey)for(int ex=11;ex<=15;++ex) {
            int cell=hover->metatile_size()/2;
            Fl::e_x=hover->_map_group->x()+(ex+EVENT_MARGIN)*cell+cell/2;
            Fl::e_y=hover->_map_group->y()+(ey+EVENT_MARGIN)*cell+cell/2;
            hover->_map_scroll->handle(FL_MOVE);
            if(hover->status_event_x()!=ex || hover->status_event_y()!=ey)std::cerr<<"Hover mismatch "<<ex<<","<<ey<<" -> "<<hover->status_event_x()<<","<<hover->status_event_y()<<"\n";
            assert(hover->status_event_x()==ex && hover->status_event_y()==ey);
        }
        auto cursor_block=hover->_map.block(6,14);
        Fl::e_x=cursor_block->x()+20;Fl::e_y=cursor_block->y()+4;
        Fl::belowmouse(cursor_block);cursor_block->handle(FL_ENTER);
        auto render_cursor=[&]() {
            Fl_Image_Surface surface(cursor_block->w(),cursor_block->h());Fl_Surface_Device::push_current(&surface);
            surface.draw(cursor_block);auto img=surface.image();Fl_Surface_Device::pop_current();return img;
        };
        auto local_cursor=render_cursor();
        // FLTK restores parent-window coordinates after dispatching through an embedded tab.
        Fl::e_y+=28;
        auto parent_cursor=render_cursor();
        assert(local_cursor->w()==parent_cursor->w() && local_cursor->h()==parent_cursor->h());
        assert(!memcmp(local_cursor->data()[0],parent_cursor->data()[0],local_cursor->w()*local_cursor->h()*local_cursor->d()));
        delete local_cursor;delete parent_cursor;
        shell.close_button_->do_callback();Fl::do_widget_deletion();Fl::check();
        auto original_script=a->_map_events.serialize();auto original_flags=Item_Balls::read(root+"/constants/event_flags.asm");
        size_t old_events=a->_map_events.size();
        a->_item_ball_tb->value(1);a->_item_ball_tb->do_callback();assert(a->placing_item() && a->mode()==Mode::EVENTS);
        cancel_next_options=true;auto tile=a->_map.block(0);
        Fl::e_x=tile->x()+5;Fl::e_y=tile->y()+5;Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;Fl::e_is_click=1;
        tile->handle(FL_PUSH);tile->handle(FL_RELEASE);
        assert(a->_map_events.size()==old_events && a->_map_events.serialize()==original_script);
        selected_item="TM_FALSE_SWIPE";
        Fl::e_x=tile->x()+5;Fl::e_y=tile->y()+5;Fl::e_keysym=FL_Button+FL_LEFT_MOUSE;Fl::e_is_click=1;
        tile->handle(FL_PUSH);tile->handle(FL_RELEASE);selected_item.clear();
        assert(a->_map_events.size()==old_events+1 && !a->placing_item());
        auto added_ball=a->_map_events.event(old_events);assert(added_ball->event_x()==0 && added_ball->event_y()==0);
        assert(added_ball->object_args()[6]=="PAL_NPC_YELLOW");assert(a->object_sprite(added_ball,16));
        assert(Item_Balls::read(root+"/constants/event_flags.asm")==original_flags);
        assert(Item_Balls::read(a->_asm_file)==original_script);
        for(int kind=1;kind<=3;++kind) {
            a->_item_placement_kind->value(kind);a->_item_placement_kind->do_callback();selected_item="POTION";
            a->place_item(kind,0);assert(a->_map_events.size()==old_events+1+kind);
            assert(a->_map_events.event(old_events+kind)->macro()=="bg_event");
        }
        assert(Item_Balls::read(root+"/constants/event_flags.asm")==original_flags);
        assert(Item_Balls::read(a->_asm_file)==original_script);
        auto edit_ball=a->_map_events.event(old_events);
        Fl::e_keysym=FL_Button+FL_RIGHT_MOUSE;Fl::e_is_click=1;Fl::e_state=0;
        selected_item="X_EVADE";rename_item=true;Main_Window::change_event_cb(edit_ball,a);rename_item=false;
        assert(a->_map_events.item_identity(edit_ball).first=="EditorTestItem");
        assert(a->_map_events.event_item(edit_ball)=="X_EVADE");assert(edit_ball->object_args()[6]=="0");
        auto edit_snapshot=a->_map_events.serialize();cancel_next_options=true;
        Main_Window::change_event_cb(edit_ball,a);assert(a->_map_events.serialize()==edit_snapshot);
        auto before_npc=a->_map_events.size();a->_item_placement_kind->value(4);a->_item_placement_kind->do_callback();
        cancel_next_options=true;a->place_item(6,0);assert(a->_map_events.size()==before_npc);
        a->place_item(6,0);assert(a->_map_events.size()==before_npc+1);
        assert(a->_map_events.event(before_npc)->object_args()[7]=="OBJECTTYPE_SCRIPT");
        assert(a->object_sprite(a->_map_events.event(before_npc),16));
        auto npc_event=a->_map_events.event(before_npc);NPC_Placement details;assert(a->_map_events.npc_details(npc_event,details));
        auto before_edit=a->_map_events.serialize();cancel_next_options=true;Fl::e_keysym=FL_Button+FL_RIGHT_MOUSE;Fl::e_is_click=1;Fl::e_state=0;
        Main_Window::change_event_cb(npc_event,a);assert(a->_map_events.serialize()==before_edit);
        Fl::e_keysym=FL_Button+FL_RIGHT_MOUSE;Fl::e_is_click=1;Main_Window::change_event_cb(npc_event,a);assert(a->_map_events.npc_details(npc_event,details));
        for(int kind:{5,6}){auto count=a->_map_events.size();a->_item_placement_kind->value(kind);a->_item_placement_kind->do_callback();a->place_item(kind+3,0);assert(a->_map_events.size()==count+1);auto event=a->_map_events.event(count);assert(event->object_args()[0]==(kind==5?"SPRITE_MON_ICON":"SPRITE_BERRY_TREE"));assert(a->object_sprite(event,16));}
        for(int kind:{7,8}){auto count=a->_map_events.size();a->_item_placement_kind->value(kind);a->_item_placement_kind->do_callback();a->place_item(kind+3,0);assert(a->_map_events.size()==count+1);auto event=a->_map_events.event(count);assert(event->object_args()[0]=="SPRITE_SHADOW");assert(event->object_args()[1]==(kind==7?"SPRITEMOVEDATA_SWIM_WANDER":"SPRITEMOVEDATA_WANDER"));}
        a->_item_placement_kind->value(9);auto trainer_count=a->_map_events.size();a->place_item(12,0);assert(a->_map_events.size()==trainer_count+1);
        assert(a->_map_events.event(trainer_count)->object_args()[7]=="OBJECTTYPE_TRAINER");
        a->_item_placement_kind->value(10);auto warp_before=a->_map_events.serialize();cancel_next_options=true;a->place_item(13,0);assert(a->_map_events.serialize()==warp_before);
        auto warp_count=a->_map_events.size();a->place_item(13,0);assert(a->_map_events.size()==warp_count+1);assert(a->_map_events.event(warp_count)->macro()=="warp_event");
        assert(Item_Balls::read(root+"/constants/event_flags.asm")==original_flags && Item_Balls::read(a->_asm_file)==original_script);
        Object_Sprites large_graphics;large_graphics.load(root);
        auto onix_image=large_graphics.image({"SPRITE_BIG_ONIX","SPRITEMOVEDATA_BIGDOLL","0","0","-1","-1","PAL_NPC_COPY_BG_GREEN"},1,16);
        auto snorlax_image=large_graphics.image({"SPRITE_BIG_SNORLAX","SPRITEMOVEDATA_BIGDOLLSYM","0","0","-1","-1","PAL_NPC_BLUE"},1,16);
        assert(onix_image && snorlax_image && onix_image->w()==32 && snorlax_image->h()==32);
        fl_write_png("tmp/large-onix-preview.png",onix_image);fl_write_png("tmp/large-snorlax-preview.png",snorlax_image);
        Event *hidden_marker=nullptr,*dig_marker=nullptr,*sign_marker=nullptr,*warp_marker=nullptr;
        for(size_t i=0;i<a->_map_events.size();++i){auto e=a->_map_events.event(i);if(e->hidden_item()){if(e->tip().find("BGEVENT_DIG_SPOT")!=std::string::npos)dig_marker=e;else hidden_marker=e;}if(e->signpost())sign_marker=e;if(e->is_warp())warp_marker=e;}
        assert(hidden_marker && dig_marker && sign_marker && warp_marker);
        std::string old_sign;assert(a->_map_events.signpost_details(sign_marker,old_sign));
        Fl::e_keysym=FL_Button+FL_RIGHT_MOUSE;Fl::e_is_click=1;Fl::e_state=0;Main_Window::change_event_cb(sign_marker,a);
        std::string edited_sign;assert(a->_map_events.signpost_details(sign_marker,edited_sign));
        NPC_Placement trainer_ui;trainer_ui.text="After battle";create_next_trainer=true;assert(Item_Balls::choose_trainer(root,trainer_ui));create_next_trainer=false;
        assert(trainer_ui.new_trainer && trainer_ui.trainer_name=="ALICE" && trainer_ui.party.size()==1 && trainer_ui.party[0].level==5);

        selected_item.clear();auto trainer_event=a->_map_events.event(trainer_count);NPC_Placement trainer_existing;
        assert(a->_map_events.trainer_details(root,trainer_event,trainer_existing));
        Fl::e_keysym=FL_Button+FL_RIGHT_MOUSE;Fl::e_is_click=1;Fl::e_state=0;Main_Window::change_event_cb(trainer_event,a);
        NPC_Placement trainer_after;assert(a->_map_events.trainer_details(root,trainer_event,trainer_after));
        assert(trainer_after.trainer_id==trainer_existing.trainer_id && trainer_after.trainer_beaten_flag==trainer_existing.trainer_beaten_flag);assert(trainer_after.seen_text.find("Welcome")!=std::string::npos);

        auto marker_image=[&](Event *e,bool guide){Fl_Image_Surface surface(16,16);Fl_Surface_Device::push_current(&surface);fl_color(FL_WHITE);fl_rectf(0,0,16,16);e->print_at(0,0,16,true,a,guide);auto image=surface.image();Fl_Surface_Device::pop_current();return image;};
        for(auto e:{hidden_marker,dig_marker}){auto image=marker_image(e,true);auto bytes=reinterpret_cast<const unsigned char*>(image->data()[0]);assert(bytes[0]==255 && bytes[1]==0 && bytes[2]==0);for(int y=1;y<15;++y)for(int x=1;x<15;++x)for(int c=0;c<3;++c)assert(bytes[(y*16+x)*3+c]==255);delete image;}
        a->_show_warps=false;a->_show_signposts=false;
        assert(a->event_visible(hidden_marker) && a->event_visible(dig_marker));
        for(auto e:{warp_marker,sign_marker}){assert(!a->event_visible(e));auto image=marker_image(e,false);for(int i=0;i<16*16*3;++i)assert(static_cast<unsigned char>(image->data()[0][i])==255);delete image;}
        a->_show_warps=true;a->_show_signposts=true;
        a->_print_options_dialog->guide_book(true);assert(a->print_guide_book());a->_print_options_dialog->guide_book(false);
        // Wide connection maps must retain their native pixels before canvas scaling.
        a->open_connected_map("Route58");auto route58=shell.active_;
        auto native=route58->map_preview("SevenGrapefruits",true);
        auto connection=route58->map_preview("SevenGrapefruits");assert(native && connection);
        assert(native->w()>1024 && connection->w()==native->w() && connection->h()==native->h());
        assert(!memcmp(native->data()[0],connection->data()[0],native->w()*native->h()*3));
        fl_write_png("tmp/seven-grapefruits-connection.png",connection);
        delete native;delete connection;
        auto direct=route58->_connections->placements();assert(direct.size()==4);
        const Fl_Menu_Item *indirect_menu=nullptr;
        for(auto m=route58->_menu_bar->menu();m<route58->_menu_bar->menu()+route58->_menu_bar->size();++m)if(m->callback()==(Fl_Callback*)Main_Window::indirect_connections_cb)indirect_menu=m;
        assert(indirect_menu);route58->_menu_bar->picked(indirect_menu);
        auto expanded=route58->_connections->placements();assert(expanded.size()>direct.size());
        std::set<std::string> unique;bool route59=false;
        for(auto &p:expanded){assert(unique.insert(p.name).second);if(p.name=="Route59"){route59=true;assert(p.index==-2 && p.x==4 && p.y==route58->_map.height()+route58->_connections->project().maps.at("SevenGrapefruits").height);}}
        assert(route59 && unique.count("Route58")==1);
        route58->_print_options_dialog->connections(true);
        int ix,iy,iw,ih;route58->_connections->print_bounds(ix,iy,iw,ih,true);
        auto render_connections=[&](){Fl_Image_Surface surface(iw,ih);Fl_Surface_Device::push_current(&surface);route58->print_output();auto image=surface.image();Fl_Surface_Device::pop_current();return image;};
        bool old_print_events=Config::print_events();Config::print_events(false);auto no_events=render_connections();
        Config::print_events(true);auto with_events=render_connections();
        assert(memcmp(no_events->data()[0],with_events->data()[0],iw*ih*3)!=0);
        fl_write_png("tmp/extended-connections.png",with_events);delete no_events;delete with_events;Config::print_events(old_print_events);
        auto live_script=a->_map_events.serialize();
        {Fl_Image_Surface surface(128,128);Fl_Surface_Device::push_current(&surface);fl_color(FL_WHITE);fl_rectf(0,0,128,128);route58->_connections->draw_events("ValenciaIsland",0,0,16,true);auto image=surface.image();Fl_Surface_Device::pop_current();
            bool painted=false;for(int i=0;i<128*128*3;++i)if(static_cast<unsigned char>(image->data()[0][i])!=255)painted=true;assert(painted);delete image;}
        assert(a->_map_events.serialize()==live_script && !route58->_connections->event_previews_.count("ValenciaIsland"));
        shell.activate_editor(a);assert(a->_show_indirect_connections);
        shell.activate_editor(route58);route58->_menu_bar->picked(indirect_menu);assert(route58->_connections->placements().size()==direct.size());shell.activate_editor(a);

        // Shared view preferences survive a new tab, an existing tab, and disk reload.
        auto saved_map=a->_map_events.serialize();
        a->_grid_tb->value(0);Main_Window::grid_tb_cb(nullptr,a);
        a->_zoom_tb->value(1);Main_Window::zoom_tb_cb(nullptr,a);
        a->_show_connection_names=false;a->_show_connection_borders=false;a->_show_object_sprites=false;
        Main_Window::sunset_palettes_cb(nullptr,a);
        auto fresh=shell.add_editor();shell.activate_editor(fresh);
        assert(!fresh->grid() && fresh->zoom() && !fresh->_show_connection_names && !fresh->_show_connection_borders && !fresh->_show_object_sprites && fresh->palettes()==Palettes::SUNSET);
        fresh->_grid_tb->value(1);Main_Window::grid_tb_cb(nullptr,fresh);
        shell.activate_editor(a);assert(a->grid() && a->zoom() && a->palettes()==Palettes::SUNSET);
        Preferences::close();Preferences::initialize_local("tmp/view-preferences","editor-test");
        assert(Preferences::get("view-palette")==int(Palettes::SUNSET) && Preferences::get("zoom")==1 && Preferences::get("view-connection-borders")==0);
        a->apply_view_settings();assert(a->_map_events.serialize()==saved_map);
        Fl::remove_timeout(dialogs);
        std::cout<<"PASS: independent tabs, palette/undo preservation, warp navigation, edge picker, four-direction bounds, inline connection toggle and dragging, object sprite graphics/palettes/facing/cache, Dive overlay/offsets/navigation, weather menu, markers, serialization, resizing, closing and rendering\n";
        shell.hide();
    }
};
int main(int argc,char **argv) {
#ifdef _WIN32
    _set_error_mode(_OUT_TO_STDERR);
#endif

    assert(argc==2);std::filesystem::create_directories("tmp/view-preferences");std::filesystem::remove("tmp/view-preferences/editor-test.prefs");Preferences::initialize_local("tmp/view-preferences","editor-test");
    OS::use_native_fonts();OS::use_greybird_theme();fl_register_images();
    Editor_Test::run(argv[1]);
}
