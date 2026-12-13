#include "item-balls.h"
#include "object-sprites.h"
#include "widgets.h"
#include <FL/fl_utf8.h>
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Multiline_Input.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Check_Button.H>
#include <FL/fl_draw.H>
#include <regex>
#include <sstream>
#include <set>
#include <map>
#include <algorithm>
#ifdef _WIN32
#include <windows.h>
#endif
namespace Item_Balls {
std::string read(const std::string &path) {
    std::string text;if(auto f=fl_fopen(path.c_str(),"rb")){char buffer[8192];size_t n;while((n=fread(buffer,1,sizeof buffer,f)))text.append(buffer,n);fclose(f);}return text;
}
static std::string path(const std::string &root,const char *file){return root+((root.empty() || root.back()=='/' || root.back()=='\\')?"":"/")+file;}
std::vector<Map_Item> catalogue(const std::string &root) {
    std::set<std::string> ids;std::vector<std::string> ordered_ids;std::map<std::string,std::string> aliases;
    std::istringstream constants(read(path(root,"constants/item_constants.asm")));std::string line;std::smatch m;int tm=0,hm=0;
    std::regex def(R"(^\s*const\s+([A-Z][A-Z0-9_]+)\s*(?:;.*)?$)"),machine(R"(^\s*add_(tm|hm)\s+([A-Z][A-Z0-9_]+))");
    while(std::getline(constants,line)) {
        if(std::regex_search(line,m,def) && m[1]!="NO_ITEM"){ids.insert(m[1]);ordered_ids.push_back(m[1]);}
        if(std::regex_search(line,m,machine)){bool is_tm=m[1]=="tm";int n=is_tm?++tm:++hm;std::string prefix=is_tm?"TM":"HM",id=prefix+"_"+m[2].str();ids.insert(id);ordered_ids.push_back(id);aliases[prefix+(n<10?"0":"")+std::to_string(n)]=id;}
    }
    std::istringstream attributes(read(path(root,"data/items/attributes.asm")));std::string id;
    std::regex comment(R"(^\s*;\s*([A-Z][A-Z0-9_]+)\s*$)"),attr(R"(^\s*item_attribute\s+)");
    std::vector<Map_Item> result,rows;std::set<std::string> seen;
    while(std::getline(attributes,line)) {
        if(line.find("ItemMiscAttributes:")!=std::string::npos)break;
        if(std::regex_match(line,m,comment)){id=m[1];if(aliases.count(id))id=aliases[id];}
        else if(std::regex_search(line,attr)) {
            std::istringstream fields(line.substr(line.find("item_attribute")+14));std::string field;int n=0;std::string pocket;
            while(std::getline(fields,field,','))if(n++==4){field=std::regex_replace(field,std::regex(R"(^\s+|\s+$)"),"");pocket=field;break;}
            rows.push_back({id,pocket});
            if(ids.count(id) && !pocket.empty() && seen.insert(id).second)result.push_back({id,pocket});id.clear();
        }
    }
    // IslandWalker's attribute rows correspond to the ordered constants, including
    // aligned pocket groups. Comments can retain old names after item renames.
    // Only use positional mapping when the complete table matches in size.
    if(rows.size()==ordered_ids.size()) {
        result.clear();
        for(size_t i=0;i<rows.size();++i)if(!rows[i].pocket.empty())result.push_back({ordered_ids[i],rows[i].pocket});
    }
    std::sort(result.begin(),result.end(),[](const Map_Item&a,const Map_Item&b){return a.id<b.id;});return result;
}
bool flags(const std::string &source,const std::vector<std::string> &names,std::string &output,std::string &error) {
    std::regex marker(R"((^|\n)[ \t]*DEF[ \t]+NUM_EVENTS[ \t]+EQU[ \t]+const_value[^\r\n]*)");std::smatch m;
    if(!std::regex_search(source,m,marker)){error="Cannot find the NUM_EVENTS boundary in constants/event_flags.asm.";return false;}
    std::string nl=source.find("\r\n")!=std::string::npos?"\r\n":"\n",insert;
    std::set<std::string> unique;
    for(auto &name:names) {
        if(!std::regex_match(name,std::regex("EVENT_[A-Z0-9_]+")) || !unique.insert(name).second || std::regex_search(source,std::regex("\\b"+name+"\\b"))) {
            error="Event flag already exists or is invalid: "+name;return false;
        }
        insert+="\tconst "+name+nl;
    }
    // IslandWalker allocates a fixed extended event array. Keep its bound intact.
    std::smatch base,extra;
    if(std::regex_search(source,base,std::regex(R"(DEF\s+NUM_BASE_EVENTS\s+EQU\s+(\d+))")) &&
       std::regex_search(source,extra,std::regex(R"(DEF\s+NUM_EXTENDED_EVENT_BYTES\s+EQU\s+(\d+))")) &&
       source.find("FIRST_ADDITIONAL_EVENT EQU NUM_BASE_EVENTS + 7")!=std::string::npos && source.find("FIRST_EXTENDED_EVENT EQU FIRST_ADDITIONAL_EVENT + 8")!=std::string::npos) {
        std::regex flag(R"(\bconst\s+EVENT_\w+)");int count=std::distance(std::sregex_iterator(source.begin(),source.end(),flag),std::sregex_iterator());
        if(count+int(names.size())>std::stoi(base[1])+15+std::stoi(extra[1])*8){error="No free event-flag capacity remains in this project.";return false;}
    }
    size_t at=m.position()+m[1].length();output=source.substr(0,at)+insert+source.substr(at);return true;
}
std::string choose(const std::vector<Map_Item> &items,int x,int y,const std::string &kind,const std::string &selected,std::string *name,std::string *flag) {
    int extra=name && flag?90:0;
    Fl_Window dialog(690,490+extra);dialog.copy_label((!selected.empty()?"Edit "+kind:kind=="Item ball"?"Place item ball":"Place "+kind).c_str());
    Fl_Box location(15,10,660,25);location.copy_label((kind+" at X "+std::to_string(x)+", Y "+std::to_string(y)).c_str());
    Fl_Tabs tabs(15,45,660,375);
    std::vector<Fl_Group *> pages;std::vector<Fl_Hold_Browser *> choices;
    const char *pockets[]={"ITEM","HELD_ITEM","KEY_ITEM","BALL","BERRIES","MEDICINE","VALUABLE","TM_HM"};
    const char *labels[]={"Items","Held items","Key items","Balls","Berries","Medicine","Valuables","TMs/HMs"};
    for(int n=0;n<8;++n) {
        auto page=new Fl_Group(15,70,660,350,labels[n]);auto choice=new Fl_Hold_Browser(30,85,630,320);
        choice->textsize(14);choice->has_scrollbar(Fl_Browser_::VERTICAL_ALWAYS);
        for(auto &item:items)if(item.pocket==pockets[n])choice->add(item.id.c_str());
        if(choice->size()>0)choice->value(1);else choice->deactivate();
        page->end();pages.push_back(page);choices.push_back(choice);
    }
    tabs.end();
    for(size_t n=0;n<choices.size();++n)for(int row=1;row<=choices[n]->size();++row)if(selected==choices[n]->text(row)){choices[n]->value(row);choices[n]->middleline(row);tabs.value(pages[n]);}
    dialog.begin();
    Fl_Input name_input(150,430,520,28,"Name (script label):"),flag_input(150,467,520,28,"Event flag:");
    if(extra){name_input.value(name->c_str());flag_input.value(flag->c_str());}else {name_input.hide();flag_input.hide();}
    Fl_Button cancel(480,445+extra,90,28,"Cancel"),ok(580,445+extra,90,28,"OK");bool accepted=false;
    cancel.callback([](Fl_Widget *w,void *){w->window()->hide();});
    ok.callback([](Fl_Widget *w,void *v){*static_cast<bool *>(v)=true;w->window()->hide();},&accepted);
    dialog.end();dialog.set_modal();dialog.show();while(dialog.shown())Fl::wait();
    if(accepted && extra){*name=name_input.value();*flag=flag_input.value();}
    if(accepted)for(size_t n=0;n<pages.size();++n)if(tabs.value()==pages[n] && choices[n]->value()>0)return choices[n]->text(choices[n]->value());
    return "";
}
static bool write(const std::string &p,const std::string &s) {auto f=fl_fopen(p.c_str(),"wb");if(!f)return false;bool ok=fwrite(s.data(),1,s.size(),f)==s.size();return fclose(f)==0 && ok;}
static bool replace(const std::string &from,const std::string &to) {
#ifdef _WIN32
    int a=MultiByteToWideChar(CP_UTF8,0,from.c_str(),-1,nullptr,0),b=MultiByteToWideChar(CP_UTF8,0,to.c_str(),-1,nullptr,0);
    std::wstring x(a,0),y(b,0);MultiByteToWideChar(CP_UTF8,0,from.c_str(),-1,x.data(),a);MultiByteToWideChar(CP_UTF8,0,to.c_str(),-1,y.data(),b);
    return MoveFileExW(x.c_str(),y.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
    return rename(from.c_str(),to.c_str())==0;
#endif
}

bool save(const std::string &map_path,const std::string &expected,const std::string &output,const std::string &flags_path,const std::vector<std::string> &names,std::string &error,const std::vector<Source_Update> &extra) {
    std::vector<Source_Update> files{{map_path,expected,output}};
    if(!names.empty()){auto original=read(flags_path);std::string updated;if(!flags(original,names,updated,error))return false;files.push_back({flags_path,original,updated});}
    files.insert(files.end(),extra.begin(),extra.end());
    for(auto &file:files)if(read(file.path)!=file.expected){error="A source file changed on disk. Reload before saving: "+file.path;return false;}
    for(auto &file:files)if(!write(file.path+".bak",file.expected) || !write(file.path+".oldseamap.tmp",file.output)){error="Cannot stage all source files; originals were left unchanged.";return false;}
    for(auto &file:files)if(read(file.path)!=file.expected){error="A source file changed while saving; originals were left unchanged.";return false;}
    for(size_t i=0;i<files.size();++i)if(!replace(files[i].path+".oldseamap.tmp",files[i].path)) {
        bool restored=true;for(size_t j=0;j<i;++j)if(!write(files[j].path+".oldseamap.tmp",files[j].expected) || !replace(files[j].path+".oldseamap.tmp",files[j].path))restored=false;
        error=restored?"Save failed; replaced source files were restored.":"Save and rollback failed. Restore source files from their .bak backups.";return false;
    }
    return true;
}
}

namespace Item_Balls {
static void preview_dialogue(const std::string &root,const std::string &plain);
std::string sign_text(int x,int y,const std::string &root,const std::string &initial,bool editing) {
    Fl_Window dialog(560,360,editing?"Edit signpost":"Place signpost");
    Fl_Box caption(20,10,520,50,"Enter sign text (18 displayed characters per line).\nBlank lines start a paragraph. Charmap tokens are supported.");
    Fl_Multiline_Input input(20,70,520,230);input.value(initial.c_str());
    Fl_Button preview(20,320,160,25,"Preview dialogue");
    struct Preview {const std::string *root;Fl_Multiline_Input *input;} state{&root,&input};
    preview.callback([](Fl_Widget*,void*p){auto &s=*static_cast<Preview*>(p);preview_dialogue(*s.root,s.input->value());},&state);
    Fl_Button cancel(350,320,90,25,"Cancel"),ok(450,320,90,25,"OK");
    bool accepted=false;ok.callback([](Fl_Widget*w,void*v){*static_cast<bool*>(v)=true;w->window()->hide();},&accepted);
    cancel.callback([](Fl_Widget*w,void*){w->window()->hide();});dialog.end();dialog.set_modal();dialog.show();input.take_focus();
    while(dialog.shown())Fl::wait();return accepted?input.value():"";
}
std::string text_script(const std::string &text,std::string &error) {
    error.clear();
    // Width is screen tiles, not encoded bytes or source characters. Dynamic
    // overworld names reserve the engine's maximum seven display characters.
    const std::map<std::string,int> tokens={{"#",4},{"<POKE>",2},{"<PKMN>",2},{"<PC>",2},{"<TM>",2},{"<TRAINER>",7},{"<ROCKET>",6},{"<……>",2},{"<PLAYER>",7},{"<PLAY_G>",7},{"<RED>",7},{"<GREEN>",7},{"<MOM>",7},{"<CODE>",7},{"<PK>",1},{"<MN>",1},{"<PO>",1},{"<KE>",1},{"<LV>",1},{"<DOT>",1},{"<№>",1},{"<BOLD_R>",1},{"<ID>",1},{"<BSP>",1},{"<WBR>",0}};
    struct Glyph {std::string text;int width;};
    std::vector<Glyph> line;int width=0,row=0;bool first=true,paragraph=false;std::string output;
    auto emit=[&]() {
        while(!line.empty() && line.back().text==" "){width-=line.back().width;line.pop_back();}
        if(line.empty())return;
        output+="\t"+std::string(first?"text":paragraph?"para":row==1?"line":"cont")+" \"";
        for(auto &g:line)for(char c:g.text){if(c=='"' || c=='\\')output+='\\';output+=c;}
        output+="\"\n";if(paragraph)row=0;first=false;paragraph=false;++row;line.clear();width=0;
    };
    bool newline=false;
    for(size_t i=0;i<text.size();) {
        unsigned char c=text[i];if(c=='\r'){++i;continue;}
        if(c=='\n'){emit();if(newline){paragraph=true;row=0;}newline=true;++i;continue;}
        std::string glyph;int w=1;
        if(c=='<') {auto end=text.find('>',i);if(end==std::string::npos){error="Unclosed charmap token.";return "";}glyph=text.substr(i,end-i+1);auto t=tokens.find(glyph);if(t==tokens.end()){error="Unsupported or unsafe text token: "+glyph;return "";}w=t->second;i=end+1;}
        else {size_t n=c<128?1:c<224?2:c<240?3:4;if(i+n>text.size()){error="Invalid text encoding.";return "";}glyph=text.substr(i,n);i+=n;if(c=='#')w=4;if(c=='\t')glyph=" ";else if(c<32 || c=='@'){error="Text contains a control character or terminator.";return "";}}
        if(glyph==" " && line.empty())continue;newline=false;
        if(width+w>18) {
            size_t split=line.size();while(split && line[split-1].text!=" ")--split;
            if(split && glyph!=" ") {std::vector<Glyph> tail(line.begin()+split,line.end());line.resize(split-1);emit();line=tail;for(auto &g:line)width+=g.width;}
            else emit();
            if(width+w>18)emit();
        }
        if(glyph==" " && line.empty())continue;line.push_back({glyph,w});width+=w;
    }
    emit();if(first){error="Enter some sign text.";return "";}return output+"\tdone\n";
}
}

namespace Item_Balls {
std::vector<std::string> npc_sprites(const std::string &root) {
    std::istringstream input(read(path(root,"constants/sprite_constants.asm")));std::string line;std::smatch m;std::vector<std::string> result;
    // Only ordinary global sprites, never encoded Pokemon/berry sprite ranges.
    std::regex constant(R"(^\s*const\s+(SPRITE_[A-Z0-9_]+))");
    std::regex special(R"((NONE|PIKACHU|SLOWPOKE|MONSTER|FAIRY|BIRD|DRAGON|N64|SUDOWOODO|SURF$|POKE_BALL|POKEDEX|PAPER|VIRTUAL_BOY|ROCK$|BOULDER|SNES|FAMICOM|TREE|TROPHY|SUICUNE|ENTEI|RAIKOU|GS_BALL|ROCKET_BALL|SHADOW|MARILL|SHELL|JUNGLE_SCENE|ROTOM|MAGIKARP|TWINKLE))");
    while(std::getline(input,line)) {
        if(line.find("DEF NUM_OVERWORLD_SPRITES")!=std::string::npos)break;
        if(std::regex_search(line,m,constant)){auto id=m[1].str();if(!std::regex_search(id,special))result.push_back(id);}
    }
    std::sort(result.begin(),result.end());return result;
}
std::vector<std::string> shadow_movements(const std::string &root) {
    std::istringstream input(read(path(root,"constants/map_object_constants.asm")));std::string line;std::smatch m;std::vector<std::string> result;
    while(std::getline(input,line))if(std::regex_match(line,m,std::regex(R"(^\s*const\s+(SPRITEMOVEDATA_[A-Z0-9_]+)\s*(?:;.*)?$)")))result.push_back(m[1]);return result;
}
std::vector<std::string> npc_movements(const std::string &root) {
    std::istringstream input(read(path(root,"constants/map_object_constants.asm")));std::string line;std::smatch m;std::vector<std::string> result;
    std::regex allowed(R"(^\s*const\s+(SPRITEMOVEDATA_(?:BIGDOLL|BIGDOLLSYM|BIGDOLLASYM|STILL|WANDER|SPINRANDOM_SLOW|SPINRANDOM_FAST|WALK_UP_DOWN|WALK_LEFT_RIGHT|STANDING_DOWN|STANDING_UP|STANDING_LEFT|STANDING_RIGHT|SPINCOUNTERCLOCKWISE|SPINCLOCKWISE|RUN_LEFT_RIGHT|RUN_UP_DOWN))\s*(?:;.*)?$)");
    while(std::getline(input,line))if(std::regex_match(line,m,allowed))result.push_back(m[1]);return result;
}

// A bounded list avoids native menus positioning a long sprite catalogue
// above the control to keep its selected row under the mouse.
class NPC_Choice : public Dropdown {
public:
    using Dropdown::Dropdown;
    int handle(int event) override {
        if(event!=FL_PUSH && !(event==FL_KEYBOARD && (Fl::event_key()==' ' || Fl::event_key()==FL_Down)))return Dropdown::handle(event);
        if(!menu() || size()<2)return 1;
        int px=x(),py=y()+h();for(auto win=window();win;win=win->window()){px+=win->x();py+=win->y();}
        int sx,sy,sw,sh;Fl::screen_work_area(sx,sy,sw,sh,px,py);
        int height=std::min(300,(size()-1)*22+6),width=std::min(w(),sw);
        if(sy+sh-py<height && y()>height)py-=h()+height;
        height=std::min(height,sh);px=std::clamp(px,sx,sx+sw-width);py=std::clamp(py,sy,sy+sh-height);
        struct Popup : Fl_Window {
            using Fl_Window::Fl_Window;
            int handle(int e) override {
                if(e==FL_PUSH && (Fl::event_x()<0 || Fl::event_y()<0 || Fl::event_x()>=w() || Fl::event_y()>=h())){hide();return 1;}
                if(e==FL_KEYBOARD && Fl::event_key()==FL_Escape){hide();return 1;}
                return Fl_Window::handle(e);
            }
        } popup(px,py,width,height);popup.border(0);popup.set_modal();
        struct List : Fl_Hold_Browser {
            bool accepted=false;
            using Fl_Hold_Browser::Fl_Hold_Browser;
            int handle(int e) override {
                if(e==FL_KEYBOARD && Fl::event_key()==FL_Escape){window()->hide();return 1;}
                if(e==FL_KEYBOARD && (Fl::event_key()==FL_Enter || Fl::event_key()==FL_KP_Enter)){accepted=value()>0;window()->hide();return 1;}
                int result=Fl_Hold_Browser::handle(e);
                if(e==FL_RELEASE && Fl::event_button()==FL_LEFT_MOUSE && Fl::event_is_click() && Fl::event_x()<x()+w()-20){accepted=value()>0;window()->hide();}
                return result;
            }
        } list(0,0,width,height);
        list.textsize(textsize());list.has_scrollbar(Fl_Browser_::VERTICAL_ALWAYS);
        for(int n=0;n<size()-1;++n)list.add(text(n));list.value(value()+1);list.middleline(value()+1);
        popup.end();popup.show();list.take_focus();Fl::grab(&popup);while(popup.shown())Fl::wait();Fl::grab(nullptr);
        if(list.accepted && list.value()>0){value(list.value()-1);do_callback();redraw();}
        return 1;
    }
};
std::vector<std::string> npc_palettes(const std::string &root) {
    std::vector<std::string> result{"PAL_NPC_DEFAULT"};std::string line;std::smatch m;
    std::istringstream input(read(path(root,"constants/sprite_data_constants.asm")));
    std::regex entry(R"(^\s*(?:ow_npc_pal_const|const PAL_NPC_)\s*([A-Z][A-Z0-9_]*)\s*(?:;.*)?$)");
    const std::set<std::string> colors={"RED","BLUE","GREEN","BROWN","PURPLE","ORANGE","PINK","TEAL","YELLOW","GRAY","AZURE","WHITE","BLACK","COPY_BG_GRAY","COPY_BG_RED","COPY_BG_GREEN","COPY_BG_WATER","COPY_BG_YELLOW","COPY_BG_BROWN","COPY_BG_ROOF","COPY_BG_TEXT"};
    while(std::getline(input,line))if(std::regex_match(line,m,entry) && colors.count(m[1]))result.push_back("PAL_NPC_"+m[1].str());return result;
}

static void preview_dialogue(const std::string &root,const std::string &plain) {
    std::string error,script=text_script(plain,error);
    struct Textbox : Fl_Box {
        std::vector<std::pair<std::string,std::string>> pages;int page=0;
        std::map<std::string,int> chars;std::string font,frame,error;
        Textbox(int x,int y):Fl_Box(x,y,480,144){}
        void glyph(int code,int px,int py) {
            if(code<128 || code>255)return;
            auto &bytes=(code>=0xba && code<=0xbf)?frame:font;int at=(code>=0xba && code<=0xbf)?(code-0xba)*8:(code-128)*8;
            if(at+8>int(bytes.size()))return;
            fl_color(FL_BLACK);for(int y=0;y<8;++y)for(int x=0;x<8;++x)if((static_cast<unsigned char>(bytes[at+y])>>(7-x))&1)fl_rectf(px+x*3,py+y*3,3,3);
        }
        void line(std::string value,int py) {
            const std::map<std::string,std::string> expanded={{"#","POKé"},{"<PLAYER>","PLAYER1"},{"<PLAY_G>","PLAYER1"},{"<CODE>","RIVAL"},{"<MOM>","MOM"},{"<RED>","RED"},{"<GREEN>","GREEN"},{"<TRAINER>","TRAINER"},{"<ROCKET>","ROCKET"},{"<PC>","PC"},{"<TM>","TM"},{"<PKMN>","<PK><MN>"},{"<POKE>","<PO><KE>"},{"<……>","……"},{"<BSP>"," "},{"<WBR>",""}};
            for(auto &entry:expanded){size_t at=0;while((at=value.find(entry.first,at))!=std::string::npos){value.replace(at,entry.first.size(),entry.second);at+=entry.second.size();}}
            int col=0;for(size_t i=0;i<value.size() && col<18;) {
                size_t n=1;unsigned char c=value[i];if(c=='<'){auto end=value.find('>',i);if(end!=std::string::npos)n=end-i+1;}else if(c>=240)n=4;else if(c>=224)n=3;else if(c>=192)n=2;
                auto token=value.substr(i,n);auto found=chars.find(token);if(token!=" ")glyph(found==chars.end()?0xe6:found->second,x()+24+col*24,py);i+=n;++col;
            }
        }
        void draw() override {
            fl_color(FL_WHITE);fl_rectf(x(),y(),w(),h());
            if(!error.empty()){fl_color(FL_BLACK);fl_draw(error.c_str(),x()+10,y()+10,w()-20,h()-20,FL_ALIGN_WRAP);return;}
            for(int i=0;i<20;++i){glyph(i==0?0xba:i==19?0xbc:0xbb,x()+i*24,y());glyph(i==0?0xbe:i==19?0xbf:0xbb,x()+i*24,y()+120);}
            for(int i=1;i<5;++i){glyph(0xbd,x(),y()+i*24);glyph(0xbd,x()+456,y()+i*24);}
            if(!pages.empty()){line(pages[page].first,y()+24);line(pages[page].second,y()+72);}
        }
    };
    Fl_Window window(520,250,"Dialogue preview");Textbox box(20,15);box.error=error;box.font=read(path(root,"gfx/font/font.1bpp"));box.frame=read(path(root,"gfx/frames/1.1bpp"));
    if(box.font.size()<1024 || box.frame.size()<48)box.error="Project font/frame data unavailable.";
    std::istringstream charmap(read(path(root,"constants/charmap.asm")));std::string line;std::smatch m;
    while(std::getline(charmap,line)){if(line.find("; Japanese control")!=std::string::npos)break;if(std::regex_search(line,m,std::regex(R"CHAR(charmap\s+"([^"]+)"\s*,\s*\$([0-9a-fA-F]+))CHAR")))box.chars[m[1]]=std::stoi(m[2],nullptr,16);}
    std::istringstream lines(script);std::pair<std::string,std::string> page;bool active=false;
    while(std::getline(lines,line))if(std::regex_search(line,m,std::regex(R"TEXT(^\s*(text|line|cont|para)\s+"(.*)")TEXT"))) {
        std::string value=m[2];value=std::regex_replace(value,std::regex(R"(\\([\\"]))"),"$1");auto command=m[1].str();
        if(command=="text" || command=="para"){if(active)box.pages.push_back(page);page={value,""};active=true;}
        else if(command=="line")page.second=value;
        else {box.pages.push_back(page);page={page.second,value};}
    }
    if(active)box.pages.push_back(page);
    Fl_Box note(20,165,480,25,"Default frame/day font; PLAYER1 is a sample player name.");note.labelsize(12);
    Fl_Button previous(20,205,100,28,"Previous"),next(130,205,100,28,"Next"),close(400,205,100,28,"Close");
    previous.callback([](Fl_Widget*,void*p){auto b=static_cast<Textbox*>(p);if(b->page>0)--b->page;b->redraw();},&box);
    next.callback([](Fl_Widget*,void*p){auto b=static_cast<Textbox*>(p);if(b->page+1<int(b->pages.size()))++b->page;b->redraw();},&box);
    close.callback([](Fl_Widget*w,void*){w->window()->hide();});window.end();window.set_modal();window.show();while(window.shown())Fl::wait();
}

std::vector<std::string> special_choices(const std::string &root,int kind) {
    if(kind==5)return {"SPRITE_SHELL"};
    std::vector<std::string> result;std::string line;std::smatch m;
    std::istringstream input(read(path(root,kind>=3?"constants/pokemon_data_constants.asm":kind==1?"constants/pokemon_constants.asm":"constants/berry_tree_constants.asm")));
    std::regex entry(kind>=3?std::string("^\\s*const\\s+(TREEMON_SET_")+(kind==3?"DEPTHS":"SKY")+"_[A-Z0-9_]+)":kind==1?R"(^\s*const\s+([A-Z][A-Z0-9_]*))":R"(^\s*berry_tree_appearance\s+([A-Z][A-Z0-9_]*),)");
    while(std::getline(input,line)){if(kind==1 && line.find("DEF NUM_POKEMON EQU")!=std::string::npos)break;if(std::regex_search(line,m,entry))result.push_back(m[1]);}
    std::sort(result.begin(),result.end());return result;
}
std::vector<std::pair<std::string,std::string>> trainers(const std::string &root) {
    std::vector<std::pair<std::string,std::string>> result;
    std::istringstream source(read(path(root,"constants/trainer_constants.asm")));std::string line,group;std::smatch m;
    while(std::getline(source,line)) {
        if(std::regex_search(line,m,std::regex(R"(^\s*trainerclass\s+([A-Z][A-Z0-9_]*))")))group=m[1];
        else if(!group.empty() && group!="TRAINER_NONE" && std::regex_search(line,m,std::regex(R"(^\s*const\s+([A-Z][A-Z0-9_]*))")))result.emplace_back(group,m[1]);
    }
    return result;
}
static bool choose_trainer_party(const std::string &root,NPC_Placement &npc,bool editing=false) {
    auto species=special_choices(root,1),moves=trainer_moves(root);auto items=catalogue(root);
    if(species.empty() || moves.empty())return false;
    Fl_Window dialog(760,600,editing?"Edit trainer party":"New trainer party");
    Fl_Input name(120,20,200,28,"Trainer name:"),id(440,20,300,28,"ID constant:");name.maximum_size(10);id.tooltip("Blank generates a unique trainer ID. Existing IDs are never renumbered.");
    if(editing){name.value(npc.trainer_name.c_str());id.value(npc.trainer_id.c_str());id.deactivate();}
    Fl_Check_Button custom(20,60,220,28,"Custom moves");custom.value(npc.custom_moves);
    Fl_Box note(250,60,490,28,"Unchecked: use each Pokemon's level-up moves.");note.labelsize(12);
    Fl_Tabs tabs(20,100,720,440);
    struct Slot {Fl_Check_Button *enabled;NPC_Choice *species,*item;Fl_Spinner *level,*ability;Fl_Box *ability_name;const std::string *root;std::array<NPC_Choice*,4> moves;};std::array<Slot,6> slots;
    for(int i=0;i<6;++i){auto page=new Fl_Group(20,130,720,410);page->copy_label(("Pokemon "+std::to_string(i+1)).c_str());auto &slot=slots[i];
        slot.enabled=new Fl_Check_Button(40,140,200,28,"Use this party slot");slot.enabled->value(i==0);
        slot.species=new NPC_Choice(170,180,530,28,"Species:");for(auto &s:species)slot.species->add(s.c_str());slot.species->value(0);
        slot.level=new Fl_Spinner(170,220,80,28,"Level:");slot.level->range(1,100);slot.level->value(5);
        slot.ability=new Fl_Spinner(440,220,60,28,"Ability slot:");slot.ability->range(1,3);slot.ability->value(1);
        slot.ability_name=new Fl_Box(510,220,190,28);slot.ability_name->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);slot.ability_name->labelsize(12);slot.root=&root;
        auto refresh_ability=[](Fl_Widget*,void *data){auto &s=*static_cast<Slot*>(data);s.ability_name->copy_label(Item_Balls::ability_name(*s.root,s.species->text(),int(s.ability->value())).c_str());s.ability_name->redraw();};
        slot.species->callback(refresh_ability,&slot);slot.ability->callback(refresh_ability,&slot);
        slot.item=new NPC_Choice(170,260,530,28,"Held item:");slot.item->add("NO_ITEM");for(auto &item:items)slot.item->add(item.id.c_str());slot.item->value(0);
        for(int j=0;j<4;++j){slot.moves[j]=new NPC_Choice(170,310+j*40,530,28);slot.moves[j]->copy_label(("Move "+std::to_string(j+1)+":").c_str());for(auto &move:moves)slot.moves[j]->add(move.c_str());slot.moves[j]->value(0);slot.moves[j]->deactivate();}
        if(editing){slot.enabled->value(i<int(npc.party.size()));if(i<int(npc.party.size())){auto &mon=npc.party[i];auto select=[](Fl_Choice *c,const std::string &value){for(int j=0;j<c->size()-1;++j)if(value==c->text(j)){c->value(j);return;}};select(slot.species,mon.species);select(slot.item,mon.item);slot.level->value(mon.level);slot.ability->value(mon.ability);for(int j=0;j<4;++j)select(slot.moves[j],mon.moves[j]);}}
        for(auto move:slot.moves)if(custom.value())move->activate();refresh_ability(nullptr,&slot);
        page->end();
    }
    tabs.value(tabs.child(0));tabs.end();dialog.begin();
    custom.callback([](Fl_Widget*w,void*p){auto slots=static_cast<std::array<Slot,6>*>(p);for(auto &slot:*slots)for(auto move:slot.moves){if(static_cast<Fl_Check_Button*>(w)->value())move->activate();else move->deactivate();}},&slots);
    Fl_Button cancel(540,560,90,28,"Cancel"),ok(650,560,90,28,"OK");bool accepted=false;
    cancel.callback([](Fl_Widget*w,void*){w->window()->hide();});ok.callback([](Fl_Widget*w,void*p){*static_cast<bool*>(p)=true;w->window()->hide();},&accepted);
    dialog.end();dialog.set_modal();dialog.show();name.take_focus();while(dialog.shown())Fl::wait();if(!accepted)return false;
    auto previous_party=npc.party;npc.new_trainer=!editing;npc.trainer_name=name.value();npc.trainer_id=id.value();npc.custom_moves=custom.value();npc.party.clear();
    for(auto &slot:slots)if(slot.enabled->value()){size_t slot_index=&slot-&slots[0];Trainer_Mon mon=editing && slot_index<previous_party.size()?previous_party[slot_index]:Trainer_Mon{};mon.species=slot.species->text();mon.level=int(slot.level->value());mon.ability=int(slot.ability->value());mon.item=slot.item->text();for(int j=0;j<4;++j)mon.moves[j]=slot.moves[j]->text();npc.party.push_back(mon);}
    return true;
}
bool choose_trainer(const std::string &root,NPC_Placement &npc,bool editing) {
    auto entries=trainers(root);if(editing && std::find(entries.begin(),entries.end(),std::make_pair(npc.trainer_class,npc.trainer_id))==entries.end())entries.emplace_back(npc.trainer_class,npc.trainer_id);if(entries.empty())return false;
    Fl_Window dialog(700,570,editing?"Edit trainer - battle and dialogue":"Place trainer - battle and dialogue");
    NPC_Choice group(140,20,540,28,"Trainer class:"),party(140,60,540,28,"Trainer party:");
    std::set<std::string> groups;for(auto &e:entries)groups.insert(e.first);for(auto &g:groups)group.add(g.c_str());group.value(0);
    Fl_Spinner sight(140,100,80,28,"Sight range:");sight.range(0,15);sight.value(3);
    Fl_Check_Button create(240,100,440,28,"Create new trainer name and party");
    struct State {std::vector<std::pair<std::string,std::string>> *entries;Fl_Choice *group,*party;} state{&entries,&group,&party};
    group.callback([](Fl_Widget*,void*p){auto &s=*static_cast<State*>(p);s.party->clear();for(auto &e:*s.entries)if(e.first==s.group->text())s.party->add(e.second.c_str());s.party->value(0);},&state);group.do_callback();
    Fl_Box seen_label(20,140,660,24,"Before battle (18 characters per line):");seen_label.align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    Fl_Multiline_Input seen(20,165,660,90);seen.value("Let's battle!");
    Fl_Box beaten_label(20,265,660,24,"Defeat dialogue:");beaten_label.align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    Fl_Multiline_Input beaten(20,290,660,90);beaten.value("You win!");
    Fl_Box after_label(20,390,660,24,"After battle:");after_label.align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    Fl_Multiline_Input after(20,415,660,90);after.value(npc.text.c_str());
    if(editing){for(int i=0;i<group.size()-1;++i)if(npc.trainer_class==group.text(i))group.value(i);group.do_callback();for(int i=0;i<party.size()-1;++i)if(npc.trainer_id==party.text(i))party.value(i);group.deactivate();party.deactivate();sight.value(npc.sight);seen.value(npc.seen_text.c_str());beaten.value(npc.beaten_text.c_str());create.label("Edit trainer name and party");create.value(1);}
    Fl_Button cancel(480,530,90,28,"Cancel"),ok(590,530,90,28,"OK");bool accepted=false;
    cancel.callback([](Fl_Widget*w,void*){w->window()->hide();});ok.callback([](Fl_Widget*w,void*p){*static_cast<bool*>(p)=true;w->window()->hide();},&accepted);
    dialog.end();dialog.set_modal();dialog.show();while(dialog.shown())Fl::wait();
    if(!accepted || !party.text())return false;
    npc.trainer=true;npc.trainer_class=group.text();npc.trainer_id=party.text();npc.sight=int(sight.value());npc.seen_text=seen.value();npc.beaten_text=beaten.value();npc.text=after.value();return !create.value() || choose_trainer_party(root,npc,editing);
}
bool choose_warp(const std::vector<Warp_Target> &targets,std::string &map,int &warp) {
    if(targets.empty())return false;
    Fl_Window dialog(660,210,"Place warp");
    NPC_Choice destination(140,20,500,28,"Destination map:"),arrival(140,60,500,28,"Destination warp:");
    for(auto &t:targets)destination.add(t.name.c_str());destination.value(0);
    struct State {const std::vector<Warp_Target> *targets;Fl_Choice *map,*warp;} state{&targets,&destination,&arrival};
    destination.callback([](Fl_Widget*,void*p){auto &s=*static_cast<State*>(p);s.warp->clear();for(auto &w:s.targets->at(s.map->value()).warps)s.warp->add(w.c_str());s.warp->value(0);},&state);destination.do_callback();
    Fl_Box note(20,100,620,44,"Adds a one-way warp. Place a return warp on the destination map if needed.");note.labelsize(12);
    Fl_Button cancel(440,165,90,28,"Cancel"),ok(550,165,90,28,"OK");bool accepted=false;
    cancel.callback([](Fl_Widget*w,void*){w->window()->hide();});ok.callback([](Fl_Widget*w,void*p){*static_cast<bool*>(p)=true;w->window()->hide();},&accepted);
    dialog.end();dialog.set_modal();dialog.show();while(dialog.shown())Fl::wait();
    if(!accepted || !arrival.text())return false;
    map=targets[destination.value()].id;warp=arrival.value()+1;return true;
}

bool choose_npc(const std::string &root,NPC_Placement &npc,int x,int y,bool editing,int special,const std::string &map_id) {
    auto sprites=special?special_choices(root,special):npc_sprites(root),movements=(special==3 || special==4)?shadow_movements(root):special?std::vector<std::string>{special==3?"SPRITEMOVEDATA_SWIM_WANDER":special==4?"SPRITEMOVEDATA_WANDER":special==1?"SPRITEMOVEDATA_POKEMON":"SPRITEMOVEDATA_STILL"}:npc_movements(root);if(sprites.empty() || movements.empty())return false;
    Object_Sprites graphics;graphics.load(root);
    Fl_Window dialog(700,680,npc.trainer?(editing?"Edit trainer - appearance":"Place trainer - appearance"):special==5?"Place mysterious shell":special==3?"Place Depths encounter":special==4?"Place Sky encounter":special==1?"Place Pokemon":special==2?"Place berry tree":editing?"Edit NPC":"Place NPC");
    NPC_Choice sprite(140,20,420,28,"Sprite constant:"),movement(140,60,420,28,"Movement:");
    if(special)sprite.label(special==5?"Shell sprite:":special>=3?"Encounter set:":special==1?"Species constant:":"Berry constant:");
    NPC_Choice palette(140,100,420,28,"Palette:");
    for(auto &p:npc_palettes(root))palette.add(p.c_str());palette.value(0);
    Fl_Box preview(580,20,100,108);preview.box(FL_FLAT_BOX);preview.color(FL_WHITE);
    preview.tooltip("Sprite preview (day palette; facing follows movement)");
    struct Preview {Object_Sprites *graphics;Fl_Choice *sprite,*movement,*palette;Fl_Box *box;int special;};
    Preview state{&graphics,&sprite,&movement,&palette,&preview,special};
    auto refresh=[](Fl_Widget *,void *data) {
        auto &p=*static_cast<Preview *>(data);
        auto image=p.graphics->image({p.special?(p.special==5?"SPRITE_SHELL":p.special>=3?"SPRITE_SHADOW":p.special==1?"SPRITE_MON_ICON":"SPRITE_BERRY_TREE"):p.sprite->text(),p.movement->text(),"0",p.special && p.special<3?p.sprite->text():"0","-1","-1",p.palette->text()},1,(!p.special && std::string(p.sprite->text()).find("SPRITE_BIG_")==0)?40:80);
        p.box->image(image);p.box->label(image?"":"No preview");p.box->redraw();
    };
    sprite.callback([](Fl_Widget*,void *data){
        auto &p=*static_cast<Preview*>(data);
        if(!p.special && std::string(p.sprite->text()).find("SPRITE_BIG_")==0){
            std::string wanted=std::string(p.sprite->text())=="SPRITE_BIG_ONIX"?"SPRITEMOVEDATA_BIGDOLLASYM":"SPRITEMOVEDATA_BIGDOLLSYM";
            for(int i=0;i<p.movement->size()-1;++i)if(wanted==p.movement->text(i))p.movement->value(i);
        }
        p.movement->do_callback();
    },&state);movement.callback(refresh,&state);palette.callback(refresh,&state);
    for(auto &s:sprites)sprite.add(s.c_str());sprite.value(0);for(int n=0;n<int(sprites.size());++n)if(sprites[n]=="SPRITE_YOUNGSTER")sprite.value(n);
    if((special==3 || special==4) && !map_id.empty()) {
        auto source=read(path(root,"data/wild/treemon_maps.asm"));auto start=source.find(special==3?"DepthsMonMaps:":"SkyMonMaps:");
        if(start!=std::string::npos){auto end=source.find("db -1",start);auto section=source.substr(start,end-start);std::smatch m;
            if(std::regex_search(section,m,std::regex("treemon_map[ \t]+"+map_id+",[ \t]*(TREEMON_SET_[A-Z0-9_]+)")))for(int n=0;n<sprite.size()-1;++n)if(m[1]==sprite.text(n))sprite.value(n);
        }
    }
    for(auto &s:movements)movement.add(s.c_str());movement.value(0);
    if(special==3 || special==4)for(int i=0;i<movement.size()-1;++i)if(std::string(movement.text(i))==(special==3?"SPRITEMOVEDATA_SWIM_WANDER":"SPRITEMOVEDATA_WANDER"))movement.value(i);
    refresh(nullptr,&state);
    Fl_Spinner rx(140,140,80,28,"Roam radius X:"),ry(390,140,80,28,"Roam radius Y:");
    rx.range(0,15);ry.range(0,15);rx.value(special?0:1);ry.value(special?0:1);if(special){if(special!=3 && special!=4)movement.deactivate();if(special<3 || special==5){rx.deactivate();ry.deactivate();}else {rx.value(special==3?2:5);ry.value(0);}}
    Fl_Spinner xpos(140,180,80,28,"X:"),ypos(390,180,80,28,"Y:");
    xpos.range(0,255);ypos.range(0,255);xpos.value(x);ypos.value(y);
    Fl_Check_Button morn(140,220,100,25,"Morning"),day(250,220,80,25,"Day"),eve(340,220,100,25,"Evening"),nite(450,220,90,25,"Night");
    morn.value(1);day.value(1);eve.value(1);nite.value(1);
    Fl_Box time_label(20,220,110,25,"Visible during:");
    Fl_Input name(140,260,540,28,"Script name:"),constant(140,300,540,28,"Object constant:"),flag(140,340,540,28,"Event flag:");
    name.tooltip("Leave blank to generate a unique script name");constant.tooltip("Leave blank to generate an object constant");
    flag.value("-1");flag.tooltip("-1: always visible; EVENT_*: hidden when set. New flags are added on Save.");
    Fl_Check_Button battle(140,380,110,28,"Battle");Fl_Spinner level(320,380,70,28,"Level:");
    Fl_Check_Button disappear(410,380,275,28,"Disappear on catch/defeat");disappear.deactivate();
    disappear.tooltip("Set the associated event flag and remove this Pokemon only after catching or defeating it. With flag -1, generate a unique flag automatically.");
    level.range(1,100);level.value(5);level.deactivate();
    struct BattleControls {Fl_Spinner *level;Fl_Check_Button *disappear;} battle_controls{&level,&disappear};
    battle.callback([](Fl_Widget*w,void*p){auto c=static_cast<BattleControls*>(p);if(static_cast<Fl_Check_Button*>(w)->value()){c->level->activate();c->disappear->activate();}else {c->level->deactivate();c->disappear->deactivate();}},&battle_controls);
    battle.tooltip("Start a wild battle after dialogue. Choose whether it disappears after capture or defeat.");
    if(special!=1){battle.hide();level.hide();disappear.hide();}
    Fl_Box caption(20,380,660,35,"Dialogue: wraps at 18 characters; blank lines start paragraphs.");
    if(special==1)caption.hide();
    Fl_Multiline_Input dialogue(20,420,660,200);
    if(!special && !npc.trainer && !editing)dialogue.tooltip("Leave blank to use ObjectEvent without generating a dialogue script.");
    if(npc.trainer){caption.label("After-battle dialogue (battle settings follow on the next screen).");dialogue.value("That was fun!");}
    Fl_Input tree_id(140,420,540,28,"Tree ID:");
    if(special==5){dialogue.hide();tree_id.hide();sprite.deactivate();caption.label("Shared Shell Box pickup; a unique collected flag is generated on Save.");flag.tooltip("Leave -1 to generate a unique EVENT_* flag for this shell.");}
    else if(special>=3){dialogue.hide();tree_id.hide();caption.label(std::regex_search(read(path(root,"constants/script_constants.asm")),std::regex(R"((^|
)[ 	]*const[ 	]+OBJECTTYPE_CONTACT)"))?"Walk into the shadow to trigger its map encounter set.":"Interact with the shadow to trigger its map encounter set.");}
    if(special==3 || special==4){
        auto engine=read(path(root,"engine/overworld/player_object.asm"));
        if(engine.find("SPRITE_SHADOW")!=std::string::npos && engine.find("NOCLIP_TILES_F")!=std::string::npos){caption.label("Choose movement and X/Y range. Shadows ignore tile collision in this project.");movement.tooltip("Tile collision is ignored automatically by the game's shadow behavior.");}
    }
    if(special==2){dialogue.hide();caption.label("Harvest script and fruit-tree tables are generated automatically.");tree_id.tooltip("Blank generates a unique FRUITTREE_ identifier.");}else tree_id.hide();
    Fl_Button preview_text(20,640,160,28,"Preview dialogue");
    struct DialoguePreview {const std::string *root;Fl_Multiline_Input *input;} preview_state{&root,&dialogue};
    if(special>=2)preview_text.hide();
    preview_text.callback([](Fl_Widget*,void*p){auto state=static_cast<DialoguePreview*>(p);preview_dialogue(*state->root,state->input->value());},&preview_state);
    Fl_Button cancel(480,640,90,28,"Cancel"),ok(590,640,90,28,"OK");bool accepted=false;
    cancel.callback([](Fl_Widget*w,void*){w->window()->hide();});ok.callback([](Fl_Widget*w,void*v){*static_cast<bool*>(v)=true;w->window()->hide();},&accepted);
    if(editing) {
        for(auto setting:std::vector<std::pair<Fl_Choice *,std::string>>{{&sprite,npc.sprite},{&movement,npc.movement},{&palette,npc.palette}}){
            auto choice=setting.first;int found=-1;for(int i=0;i<choice->size()-1;++i)if(setting.second==choice->text(i))found=i;
            if(found<0)found=choice->add(setting.second.c_str());choice->value(found);
        }
        rx.value(npc.radius_x);ry.value(npc.radius_y);xpos.value(npc.x);ypos.value(npc.y);
        name.value(npc.name.c_str());constant.value(npc.object_constant.c_str());flag.value(npc.flag.c_str());dialogue.value(npc.text.c_str());
        morn.value(npc.time=="-1" || npc.time.find("MORN")!=std::string::npos);day.value(npc.time=="-1" || npc.time.find("DAY")!=std::string::npos);
        eve.value(npc.time=="-1" || npc.time.find("EVE")!=std::string::npos);nite.value(npc.time=="-1" || npc.time.find("NITE")!=std::string::npos);refresh(nullptr,&state);
    }
    if(editing && npc.trainer){name.deactivate();constant.deactivate();}
    dialog.end();dialog.set_modal();dialog.show();dialogue.take_focus();while(dialog.shown())Fl::wait();
    if(!accepted)return false;npc.sprite=sprite.text();npc.movement=movement.text();npc.text=dialogue.value();npc.radius_x=int(rx.value());npc.radius_y=int(ry.value());npc.palette=palette.text();
    npc.battle=special==1 && battle.value();npc.disappear=npc.battle && disappear.value();npc.level=int(level.value());
    npc.special=special;npc.selection=special?sprite.text():"";npc.tree_id=tree_id.value();
    if(special)npc.sprite=special==5?"SPRITE_SHELL":special>=3?"SPRITE_SHADOW":special==1?"SPRITE_MON_ICON":"SPRITE_BERRY_TREE";
    npc.name=name.value();npc.object_constant=constant.value();npc.flag=flag.value();npc.x=int(xpos.value());npc.y=int(ypos.value());
    npc.time="";for(auto part:std::vector<std::pair<bool,std::string>>{{bool(morn.value()),"MORN"},{bool(day.value()),"DAY"},{bool(eve.value()),"EVE"},{bool(nite.value()),"NITE"}})if(part.first){if(!npc.time.empty())npc.time+=" | ";npc.time+=part.second;}
    if(morn.value() && day.value() && eve.value() && nite.value())npc.time="-1";
    return true;
}
}
