#include <FL/Fl_Group.H>
#include <string>
#include <fstream>
#include <sstream>
#include <regex>
#include <algorithm>
#include <filesystem>

#pragma warning(push, 0)
#include <FL/filename.H>
#include <FL/fl_utf8.h>
#pragma warning(pop)

#include "map-events.h"

static const std::unordered_map<std::string, Event_Meta> events_meta = {
	// pokecrystal
	{"warp_event",             {EventTexture::TX_PURPLE, 'W', 0, false, false}},
	{"coord_event",            {EventTexture::TX_GREEN,  'C', 0, false, false}},
	{"bg_event",               {EventTexture::TX_RED,    'B', 0, false, false}},
	{"object_event",           {EventTexture::TX_BLUE,   'O', 0, false, false}},
	// old pokecrystal
	{"warp_def",               {EventTexture::TX_PURPLE, 'W', 0, true,  true}},
	{"xy_trigger",             {EventTexture::TX_GREEN,  'X', 1, true,  false}},
	{"signpost",               {EventTexture::TX_RED,    'S', 0, true,  false}},
	{"person_event",           {EventTexture::TX_BLUE,   'P', 1, true,  false}},
	// Prism
	{"dummy_warp",             {EventTexture::TX_PURPLE, 'D', 0, true,  false}},
	// Polished Crystal
	{"itemball_event",         {EventTexture::TX_AZURE,  'I', 0, false, false}},
	{"keyitemball_event",      {EventTexture::TX_AZURE,  'K', 0, false, false}},
	{"tmhmball_event",         {EventTexture::TX_AZURE,  'T', 0, false, false}},
	{"cuttree_event",          {EventTexture::TX_AZURE,  'C', 0, false, false}},
	{"fruittree_event",        {EventTexture::TX_AZURE,  'F', 0, false, false}},
	{"strengthboulder_event",  {EventTexture::TX_AZURE,  'B', 0, false, false}},
	{"smashrock_event",        {EventTexture::TX_AZURE,  'R', 0, false, false}},
	{"pokemon_event",          {EventTexture::TX_AZURE,  'P', 0, false, false}},
	{"pc_nurse_event",         {EventTexture::TX_AZURE,  'N', 0, false, false}},
	{"mart_clerk_event",       {EventTexture::TX_AZURE,  'M', 0, false, false}},
	// Red++
	{"pc_chansey_event",       {EventTexture::TX_ORANGE, 'C', 0, false, false}},
	{"pc_blissey_event",       {EventTexture::TX_ORANGE, 'B', 0, false, false}},
	{"cavebase_event",         {EventTexture::TX_ORANGE, 'V', 0, false, false}},
	{"treebase_left_event_1",  {EventTexture::TX_ORANGE, '\xbf', 0, false, false}}, // U+00BF INVERTED QUESTION MARK
	{"treebase_left_event_2",  {EventTexture::TX_ORANGE, '\xa1', 0, false, false}}, // U+00A1 INVERTED EXCLAMATION MARK
	{"treebase_right_event_1", {EventTexture::TX_ORANGE, '?', 0, false, false}},
	{"treebase_right_event_2", {EventTexture::TX_ORANGE, '!', 0, false, false}},
};

Map_Events::Map_Events() : _map_name(), _events(), _warps(), _result(Result::MAP_EVENTS_NULL),
	_loaded(false), _modified(false), _mod_time(0) {}

Map_Events::~Map_Events() {
	clear();
}

void Map_Events::clear() {
	_map_name[0] = '\0';
    _source_events.clear();_source.clear();_disk_source.clear();_source_path.clear();_flags_path.clear();_pending_flags.clear();_added_events.clear();_added_background.clear();_added_warps.clear();_extra_updates.clear();_npc_replacements.clear();_item_identity.clear();_item_edits.clear();_added_scripts.clear();_added_consts.clear();_save_error.clear();
	_events.clear();
	_warps.clear();
	_result = Result::MAP_EVENTS_NULL;
	_loaded = false;
	_modified = false;
	_mod_time = 0;
}

void Map_Events::resize_events(int x, int y, int s) const {
	for (Event *e : _events) {
		int ex = x + ((int)e->event_x() + EVENT_MARGIN) * s;
		int ey = y + ((int)e->event_y() + EVENT_MARGIN) * s;
		e->resize(ex, ey, s, s);
	}
}

void Map_Events::refresh_warps() {
	for (Event *e : _events) {
		auto [name, id] = e->warp_destination();
		e->warp_to(name == _map_name && id > 0 ? _warps[id] : NULL);
	}
}

Map_Events::Result Map_Events::read_events(const char *f) {
    _source=Item_Balls::read(f);_disk_source=_source;_source_path=f;
    if(_source.empty())return (_result=Result::BAD_MAP_EVENTS_FILE);
    std::istringstream ifs(_source);size_t cursor=0;

	size_t n = 0;
	std::string prelude;
	int warp_id = 1;
	while (ifs.good()) {
		std::string line;
		std::getline(ifs, line);
        size_t line_begin=cursor;cursor=std::min(_source.size(),cursor+line.size()+1);
		n++;
		std::istringstream lss(line);
		std::string token;
		if (!leading_macro(lss, token)) {
			prelude += line + '\n';
			continue;
		}
		const auto it = events_meta.find(token);
		if (it == events_meta.end()) {
			prelude += line + '\n';
			continue;
		}

		bool is_warp = it->second.is_warp();
		Event *e = new Event(n, prelude, token, it->second, line, is_warp ? warp_id : 0);
		if (is_warp) {
			_warps[warp_id++] = e;
		}
		e->parse(lss);
		_events.push_back(e);
        _source_events.push_back({line_begin,cursor,e->tip(),e});
		prelude.clear();
	}
	if (!prelude.empty()) {
		prelude.pop_back(); // remove extra newline
	}
	_coda = prelude;

	remove_dot_ext(f, _map_name);
	refresh_warps();

	_loaded = true;
	_modified = false;
	_mod_time = file_modified(f);

	return (_result = Result::MAP_EVENTS_OK);
}

const char *Map_Events::error_message(Result result) {
	switch (result) {
	case Result::MAP_EVENTS_OK:
		return "OK.";
	case Result::BAD_MAP_EVENTS_FILE:
		return "Cannot open file.";
	case Result::MAP_EVENTS_NULL:
		return "No *.asm file chosen.";
	default:
		return "Unspecified error.";
	}
}


std::string Map_Events::serialize_base() const {
    struct Edit {size_t begin,end;std::string text;};std::vector<Edit> edits;
    std::string nl=_source.find("\r\n")!=std::string::npos?"\r\n":"\n";
    for(auto &r:_source_events)if(r.event->tip()!=r.tip) {
        auto line=_source.substr(r.begin,r.end-r.begin);auto first=line.find_first_not_of(" \t");
        edits.push_back({r.begin,r.end,line.substr(0,first)+r.event->tip()+(line.back()=='\n'?nl:"")});
    }
    if(!_added_events.empty()) {
        std::string objects;for(auto e:_added_events)objects+="\t"+e->tip()+nl;
        edits.push_back({_object_at,_object_at,(_object_at && _source[_object_at-1]!='\n'?nl:"")+objects});
        edits.push_back({_const_at,_const_at,_added_consts});
    }
    if(!_added_background.empty()) {
        std::string entries;for(auto e:_added_background)entries+="\t"+e->tip()+nl;
        edits.push_back({_background_at,_background_at,(_background_at && _source[_background_at-1]!='\n'?nl:"")+entries});
    }
    if(!_added_warps.empty()) {
        std::string entries;for(auto e:_added_warps)entries+="\t"+e->tip()+nl;
        edits.push_back({_warp_at,_warp_at,(_warp_at && _source[_warp_at-1]!='\n'?nl:"")+entries});
    }
    for(auto &edit:_item_edits)edits.push_back({edit.first,edit.second.first,edit.second.second});
    std::stable_sort(edits.begin(),edits.end(),[](const Edit&a,const Edit&b){return a.begin<b.begin;});
    std::string out;size_t pos=0;
    for(auto &edit:edits){out+=_source.substr(pos,edit.begin-pos);out+=edit.text;pos=edit.end;}
    out+=_source.substr(pos);out+=_added_scripts;return out;
}
Event *Map_Events::add_warp(const std::string &destination,int warp,int x,int y,std::string &error) {
    error.clear();
    if(!_loaded || x<0 || y<0 || x>255 || y>255 || warp<1 || warp>255 || !std::regex_match(destination,std::regex("[A-Z][A-Z0-9_]*"))) {error="Choose a valid destination map and warp (1-255).";return nullptr;}
    int count=0;for(auto e:_events)if(e->macro()=="warp_event") {
        ++count;if(e->event_x()==x && e->event_y()==y){error="A warp already occupies this tile.";return nullptr;}
    }
    if(count>=255){error="The warp table is full.";return nullptr;}
    std::regex section(R"((^|\n)[ \t]*def_warp_events[^\r\n]*(?:\r?\n|$))");std::smatch m;
    if(!std::regex_search(_source,m,section) || std::distance(std::sregex_iterator(_source.begin(),_source.end(),section),std::sregex_iterator())!=1){error="Expected exactly one def_warp_events section.";return nullptr;}
    size_t at=m.position()+m.length();
    for(auto &r:_source_events)if(r.event->macro()=="warp_event") {
        if(r.begin<at){error="Warp events appear outside the supported section.";return nullptr;}
        at=r.end;
    }
    std::string args=std::to_string(x)+", "+std::to_string(y)+", "+destination+", "+std::to_string(warp);
    auto event=new Event(0,"","warp_event",{EventTexture::TX_PURPLE,'W',0,false,false},"warp_event "+args,count+1);
    std::istringstream input(args);event->parse(input);
    if(_added_warps.empty())_warp_at=at;
    _added_warps.push_back(event);_events.push_back(event);_warps[count+1]=event;refresh_warps();_modified=true;return event;
}

Event *Map_Events::add_item_ball(const std::string &root,const std::string &map_id,const std::string &item,int x,int y,std::string &error) {
    error.clear();
    if(!_loaded || x<0 || y<0 || x>255 || y>255 || !std::regex_match(map_id,std::regex("[A-Z0-9_]+"))) {error="Load a supported map event script first.";return nullptr;}
    auto items=Item_Balls::catalogue(root);bool valid=false;for(auto &i:items)if(i.id==item)valid=true;
    if(!valid){error="This item is not in the project's item catalogue.";return nullptr;}
    int objects=0;for(auto e:_events)if(!e->object_args().empty()) {
        ++objects;if(e->event_x()==x && e->event_y()==y){error="An object already occupies this tile.";return nullptr;}
    }
    if(objects>=15){error="This map already has 15 objects.";return nullptr;}
    std::string nl=_source.find("\r\n")!=std::string::npos?"\r\n":"\n";
    std::regex section(R"((^|\n)[ \t]*def_object_events[^\r\n]*(?:\r?\n|$))");std::smatch section_match;
    if(!std::regex_search(_source,section_match,section) || std::distance(std::sregex_iterator(_source.begin(),_source.end(),section),std::sregex_iterator())!=1) {
        error="Expected exactly one def_object_events section. No changes were made.";return nullptr;
    }
    size_t object_at=section_match.position()+section_match.length();
    for(auto &r:_source_events)if(!r.event->object_args().empty()) {
        if(r.begin<object_at && r.end<=size_t(section_match.position())){error="Object events appear outside the supported section.";return nullptr;}
        object_at=std::max(object_at,r.end);
    }
    std::string const_prefix;size_t const_at=0;
    if(_added_events.empty()) {
        std::regex header(R"((^|\n)[ \t]*object_const_def[^\r\n]*(?:\r?\n|$))");std::smatch h;
        int count=0;
        if(std::regex_search(_source,h,header)) {
            const_at=h.position()+h.length();size_t pos=const_at;
            while(pos<_source.size()) {
                auto end=_source.find('\n',pos);end=end==std::string::npos?_source.size():end+1;
                auto line=_source.substr(pos,end-pos);std::smatch c;
                if(std::regex_search(line,c,std::regex(R"(^\s*const\s+\w+)"))){++count;const_at=end;}
                else if(!std::regex_match(line,std::regex(R"(\s*(;[^\r\n]*)?\s*)")))break;
                pos=end;
            }
        } else const_prefix="\tobject_const_def"+nl;
        if(count>objects){error="The object constant list has more entries than the map's objects.";return nullptr;}
        for(int i=count;i<objects;++i)const_prefix+="\tconst "+map_id+"_OBJECT_"+std::to_string(i+1)+nl;
    }
    auto flags_path=root+((root.empty() || root.back()=='/' || root.back()=='\\')?"":"/")+"constants/event_flags.asm";
    auto flags_source=Item_Balls::read(flags_path);auto existing=serialize();
    std::string base=map_id+"_"+item,stem=base,label,flag;int suffix=1;
    for(;;) {
        label=std::string(_map_name)+"Item"+stem;flag="EVENT_"+stem;
        auto present=[&](const std::string &symbol){return std::regex_search(existing,std::regex("\\b"+symbol+"\\b")) || std::regex_search(flags_source,std::regex("\\b"+symbol+"\\b"));};
        if(!present(stem) && !present(label) && !present(flag))break;
        stem=base+"_"+std::to_string(++suffix);
    }
    auto names=_pending_flags;names.push_back(flag);std::string check;
    if(!Item_Balls::flags(flags_source,names,check,error))return nullptr;
    std::string palette=item.rfind("TM_",0)==0?"PAL_NPC_YELLOW":"0";
    std::string args=std::to_string(x)+", "+std::to_string(y)+", SPRITE_POKE_BALL, SPRITEMOVEDATA_STILL, 0, 0, -1, -1, "+palette+", OBJECTTYPE_ITEMBALL, 0, "+label+", "+flag;
    auto event=new Event(0,"","object_event",{EventTexture::TX_BLUE,'O',0,false,false},"object_event "+args,0);
    std::istringstream input(args);event->parse(input);
    if(_added_events.empty()){_object_at=object_at;_const_at=const_at;_added_consts=const_prefix;}
    _added_consts+="\tconst "+stem+nl;
    _added_scripts+=nl+label+":"+nl+"\titemball "+item+nl;
    _added_events.push_back(event);_events.push_back(event);_pending_flags=names;_flags_path=flags_path;_modified=true;
    return event;
}
bool Map_Events::write_event_script(const char *f) {
    auto output=serialize();_save_error.clear();
    if(_source_path!=f) {
        if(!_pending_flags.empty() || !_extra_updates.empty()){_save_error="Save the generated item to its original map script first.";return false;}
        FILE *file=fl_fopen(f,"wb");if(!file)return false;bool ok=fwrite(output.data(),1,output.size(),file)==output.size();return fclose(file)==0 && ok;
    }
    if(!Item_Balls::save(f,_disk_source,output,_flags_path,_pending_flags,_save_error,_extra_updates))return false;
    _disk_source=output;for(auto &update:_extra_updates)update.expected=update.output;_pending_flags.clear();_mod_time=file_modified(f);return true;
}

Event *Map_Events::add_background_item(const std::string &root,const std::string &map_id,const std::string &item,int x,int y,bool dig,std::string &error,bool shell) {
    error.clear();
    if(!_loaded || x<0 || y<0 || x>255 || y>255 || !std::regex_match(map_id,std::regex("[A-Z0-9_]+"))) {error="Load a supported map event script first.";return nullptr;}
    if(shell && Item_Balls::read(root+"/macros/scripts/events.asm").find("MACRO shelldigspot")==std::string::npos){error="This project does not support shell Dig spots.";return nullptr;}
    auto items=Item_Balls::catalogue(root);bool valid=false;for(auto &i:items)if(i.id==item)valid=true;
    if(!valid){error="This item is not in the project's item catalogue.";return nullptr;}
    int count=0;for(auto e:_events)if(e->macro()=="bg_event") {
        ++count;if(e->event_x()==x && e->event_y()==y){error="A background event already occupies this tile.";return nullptr;}
    }
    if(count>=255){error="The background event table is full.";return nullptr;}
    std::regex section(R"((^|\n)[ \t]*def_bg_events[^\r\n]*(?:\r?\n|$))");std::smatch m;
    if(!std::regex_search(_source,m,section) || std::distance(std::sregex_iterator(_source.begin(),_source.end(),section),std::sregex_iterator())!=1) {
        error="Expected exactly one def_bg_events section. No changes were made.";return nullptr;
    }
    size_t at=m.position()+m.length();
    for(auto &r:_source_events)if(r.event->macro()=="bg_event") {
        if(r.begin<at && r.end<=size_t(m.position())){error="Background events appear outside the supported section.";return nullptr;}
        at=std::max(at,r.end);
    }
    std::string nl=_source.find("\r\n")!=std::string::npos?"\r\n":"\n";
    auto flags_path=root+((root.empty() || root.back()=='/' || root.back()=='\\')?"":"/")+"constants/event_flags.asm";
    auto flags_source=Item_Balls::read(flags_path),existing=serialize();
    std::string base=map_id+(shell?"_SHELL_DIG_":dig?"_DIG_SPOT_":"_HIDDEN_")+item,stem=base,label,flag;int suffix=1;
    for(;;) {
        flag="EVENT_"+stem;label=std::string(_map_name)+(shell?"ShellDigSpot":dig?"DigSpot":"HiddenItem")+item+(suffix==1?"":"_"+std::to_string(suffix));
        auto present=[&](const std::string &symbol){return std::regex_search(existing,std::regex("\\b"+symbol+"\\b")) || std::regex_search(flags_source,std::regex("\\b"+symbol+"\\b"));};
        if(!present(flag) && !present(label))break;stem=base+"_"+std::to_string(++suffix);
    }
    auto names=_pending_flags;names.push_back(flag);std::string check;
    if(!Item_Balls::flags(flags_source,names,check,error))return nullptr;
    std::string args=std::to_string(x)+", "+std::to_string(y)+", "+(shell?"BGEVENT_READ":dig?"BGEVENT_DIG_SPOT":"BGEVENT_ITEM")+", "+label;
    auto event=new Event(0,"","bg_event",{EventTexture::TX_RED,'B',0,false,false},"bg_event "+args,0);
    std::istringstream input(args);event->parse(input);
    if(_added_background.empty())_background_at=at;
    _added_scripts+=nl+label+":"+nl+"\t"+(shell?"shelldigspot "+flag:(dig?"digspot ":"hiddenitem ")+item+", "+flag)+nl;
    _added_background.push_back(event);_events.push_back(event);_pending_flags=names;_flags_path=flags_path;_modified=true;
    return event;
}

Event *Map_Events::add_signpost(const std::string &text,int x,int y,std::string &error) {
    error.clear();
    if(!_loaded || x<0 || y<0 || x>255 || y>255) {error="Load a supported map event script first.";return nullptr;}
    auto formatted=Item_Balls::text_script(text,error);if(formatted.empty())return nullptr;
    int count=0;for(auto e:_events)if(e->macro()=="bg_event") {
        ++count;if(e->event_x()==x && e->event_y()==y){error="A background event already occupies this tile.";return nullptr;}
    }
    if(count>=255){error="The background event table is full.";return nullptr;}
    std::regex section(R"((^|\n)[ \t]*def_bg_events[^\r\n]*(?:\r?\n|$))");std::smatch m;
    if(!std::regex_search(_source,m,section) || std::distance(std::sregex_iterator(_source.begin(),_source.end(),section),std::sregex_iterator())!=1) {
        error="Expected exactly one def_bg_events section. No changes were made.";return nullptr;
    }
    size_t at=m.position()+m.length();
    for(auto &r:_source_events)if(r.event->macro()=="bg_event") {
        if(r.begin<at && r.end<=size_t(m.position())){error="Background events appear outside the supported section.";return nullptr;}
        at=std::max(at,r.end);
    }
    std::string nl=_source.find("\r\n")!=std::string::npos?"\r\n":"\n";

    auto existing=serialize();std::string base=std::string(_map_name)+"Signpost",label=base;int suffix=1;
    while(std::regex_search(existing,std::regex("\\b"+label+"(?:Text)?\\b")))label=base+"_"+std::to_string(++suffix);
    std::string args=std::to_string(x)+", "+std::to_string(y)+", BGEVENT_READ, "+label;
    auto event=new Event(0,"","bg_event",{EventTexture::TX_RED,'B',0,false,false},"bg_event "+args,0);
    std::istringstream input(args);event->parse(input);
    if(_added_background.empty())_background_at=at;
    if(nl=="\r\n")formatted=std::regex_replace(formatted,std::regex("\n"),nl);
    _added_scripts+=nl+label+":"+nl+"\tjumptext "+label+"Text"+nl+nl+label+"Text:"+nl+formatted;
    _added_background.push_back(event);_events.push_back(event);_modified=true;return event;
}

namespace {
struct ItemLocation {size_t at=0,length=0;std::string item,label;bool added=false;};
bool locate_item(Event *event,const std::string &source,ItemLocation &where) {
    std::string label,macro;auto args=event->object_args();
    if(args.size()>=11 && args[7]=="OBJECTTYPE_ITEMBALL") {label=args[9];macro="itemball";}
    else if(event->macro()=="bg_event") {
        std::smatch m;auto tip=event->tip();
        if(!std::regex_search(tip,m,std::regex(R"(,\s*(BGEVENT_ITEM|BGEVENT_DIG_SPOT)\s*,\s*([A-Za-z_][A-Za-z0-9_]*)\s*(?:;.*)?$)")))return false;
        label=m[2];macro=m[1]=="BGEVENT_ITEM"?"hiddenitem":"digspot";
    } else return false;
    if(!std::regex_match(label,std::regex("[A-Za-z_][A-Za-z0-9_]*")))return false;
    std::regex pattern("(^|\\n)[ \\t]*"+label+R"(:{1,2}[ \t]*(?:;[^\r\n]*)?\r?\n(?:[ \t]*(?:;[^\r\n]*)?\r?\n)*[ \t]*)"+macro+R"([ \t]+([A-Z][A-Z0-9_]*)(?=[ \t]*(?:,|;|\r?\n|$)))");
    std::smatch m;if(!std::regex_search(source,m,pattern))return false;
    if(std::distance(std::sregex_iterator(source.begin(),source.end(),pattern),std::sregex_iterator())!=1)return false;
    where.at=m.position(2);where.length=m.length(2);where.item=m[2];where.label=label;return true;
}
}
std::string Map_Events::event_item(Event *event) const {
    ItemLocation loc;
    if(locate_item(event,_source,loc)){auto edit=_item_edits.find(loc.at);return edit==_item_edits.end()?loc.item:edit->second.second;}
    return locate_item(event,_added_scripts,loc)?loc.item:"";
}
bool Map_Events::change_item(const std::string &root,Event *event,const std::string &item,std::string &error) {
    error.clear();if(std::find(_events.begin(),_events.end(),event)==_events.end()){error="Event is not part of this map.";return false;}
    bool valid=false;for(auto &entry:Item_Balls::catalogue(root))if(entry.id==item)valid=true;
    if(!valid){error="Unknown item.";return false;}
    ItemLocation loc;if(!locate_item(event,_source,loc)){loc.added=true;if(!locate_item(event,_added_scripts,loc)){error="This event does not use a supported item script.";return false;}}
    auto current=serialize_base();std::regex reference("\\b"+loc.label+"\\b");
    if(std::distance(std::sregex_iterator(current.begin(),current.end(),reference),std::sregex_iterator())!=2){error="This item script is shared or referenced elsewhere. Edit its script explicitly to avoid changing other events.";return false;}
    if(event_item(event)==item)return true;
    if(loc.added)_added_scripts.replace(loc.at,loc.length,item);else _item_edits[loc.at]={loc.at+loc.length,item};
    if(event->macro()=="object_event") {
        auto tip=event->tip();size_t start=0;for(int i=0;i<8;++i)start=tip.find(',',start)+1;
        auto end=tip.find(',',start);auto field=tip.substr(start,end-start);auto begin=field.find_first_not_of(" \t"),last=field.find_last_not_of(" \t");
        tip.replace(start+begin,last-begin+1,item.rfind("TM_",0)==0?"PAL_NPC_YELLOW":"0");
        std::istringstream input(tip.substr(tip.find_first_of(" \t")+1));event->parse(input);event->tip(tip);
    }
    _modified=true;return true;
}

std::pair<std::string,std::string> Map_Events::item_identity(Event *event) const {
    auto override=_item_identity.find(event);if(override!=_item_identity.end())return override->second;
    ItemLocation loc;auto source=serialize_base();if(!locate_item(event,source,loc))return {};
    auto args=event->object_args();if(args.size()>=11)return {loc.label,args[10]};
    auto end=source.find('\n',loc.at);auto line=source.substr(loc.at,end-loc.at);std::smatch m;
    if(std::regex_search(line,m,std::regex(R"(^[A-Z][A-Z0-9_]*[ \t]*,[ \t]*(EVENT_[A-Z0-9_]+))")))return {loc.label,m[1]};return {};
}
std::string Map_Events::serialize() const {
    auto output=serialize_base();
    for(auto &edit:_item_identity) {
        auto event=edit.first;ItemLocation loc;if(!locate_item(event,output,loc))continue;
        auto args=event->object_args();
        if(!args.empty()) {
            auto old=event->tip(),updated=old;auto pos=updated.rfind(args[10]);
            if(pos!=std::string::npos)updated.replace(pos,args[10].size(),edit.second.second);
            pos=output.find(old);if(pos!=std::string::npos)output.replace(pos,old.size(),updated);
        } else {
            auto end=output.find('\n',loc.at);auto line=output.substr(loc.at,end-loc.at);std::smatch m;
            if(std::regex_search(line,m,std::regex(R"(^[A-Z][A-Z0-9_]*[ \t]*,[ \t]*(EVENT_[A-Z0-9_]+))")))output.replace(loc.at+m.position(1),m.length(1),edit.second.second);
        }
        output=std::regex_replace(output,std::regex("\\b"+loc.label+"\\b"),edit.second.first);
    }
    for(auto &edit:_npc_replacements){auto at=output.find(edit.first);if(at!=std::string::npos)output.replace(at,edit.first.size(),edit.second);}
    return output;
}
bool Map_Events::edit_item(const std::string &root,Event *event,const std::string &item,const std::string &name,const std::string &flag,std::string &error) {
    auto identity=item_identity(event);if(identity.first.empty()){error="This event has no supported item script and flag.";return false;}
    if(!std::regex_match(name,std::regex("[A-Za-z_][A-Za-z0-9_]*")) || !std::regex_match(flag,std::regex("EVENT_[A-Z0-9_]+"))){error="Use a valid script name and an EVENT_ flag (letters, digits and underscores).";return false;}
    auto current=serialize();
    ItemLocation original_location;auto base=serialize_base();
    if(!locate_item(event,base,original_location)){error="Cannot locate the original item script.";return false;}
    if(name!=original_location.label && std::regex_search(base,std::regex("\\b"+name+"\\b"))){error="That name belongs to another symbol in this map.";return false;}
    if(name!=identity.first && std::regex_search(current,std::regex("\\b"+name+"\\b"))){error="That name is already used in this map.";return false;}
    if(name!=identity.first) {
        std::error_code ec;
        std::filesystem::directory_iterator files(std::filesystem::u8path(root)/"maps",ec);
        if(ec){error="Cannot check other map scripts for name collisions.";return false;}
        std::regex symbol("\\b"+name+"\\b"),old_symbol("\\b"+identity.first+"\\b");
        for(auto &file:files)if(file.path().extension()==".asm" && file.path().stem().u8string()!=_map_name) {
            auto text=Item_Balls::read(file.path().u8string());
            if(std::regex_search(text,symbol)){error="That name is already referenced in another map.";return false;}
            if(std::regex_search(text,old_symbol)){error="Another map references this script name; rename its references together in the source.";return false;}
        }
    }
    auto flags_path=root+"/constants/event_flags.asm";auto flags_source=Item_Balls::read(flags_path);
    auto pending=_pending_flags;
    if(flag!=identity.second && std::regex_search(current,std::regex("\\b"+flag+"\\b"))){error="That flag is already used in this map.";return false;}
    if(flag!=identity.second) {
        // Existing flags retain their numeric IDs and references in other files.
        // New names get new constants; never rename a global constant implicitly.
        if(std::regex_search(flags_source,std::regex("\\b"+flag+"\\b"))){error="That flag already exists. Choose a unique flag to avoid sharing collection state.";return false;}
        if(std::find(pending.begin(),pending.end(),flag)==pending.end())pending.push_back(flag);
        std::regex old_flag("\\b"+identity.second+"\\b");
        if(std::distance(std::sregex_iterator(current.begin(),current.end(),old_flag),std::sregex_iterator())==1)pending.erase(std::remove(pending.begin(),pending.end(),identity.second),pending.end());
    }
    std::string checked;if(!pending.empty() && !Item_Balls::flags(flags_source,pending,checked,error))return false;
    // change_item validates shared scripts before any mutation.
    if(!change_item(root,event,item,error))return false;
    _item_identity[event]={name,flag};_pending_flags=pending;_flags_path=flags_path;_modified=true;return true;
}

Event *Map_Events::add_npc(const std::string &root,const std::string &map_id,const NPC_Placement &placement,int x,int y,std::string &error) {
    NPC_Placement npc=placement;
    error.clear();
    if(!_loaded || x<0 || y<0 || x>255 || y>255 || !std::regex_match(map_id,std::regex("[A-Z0-9_]+"))) {error="Load a supported map event script first.";return nullptr;}
    auto sprites=npc.special?std::vector<std::string>{npc.special==5?"SPRITE_SHELL":npc.special>=3?"SPRITE_SHADOW":npc.special==1?"SPRITE_MON_ICON":"SPRITE_BERRY_TREE"}:Item_Balls::npc_sprites(root),movements=(npc.special==3 || npc.special==4)?Item_Balls::shadow_movements(root):npc.special?std::vector<std::string>{npc.special==3?"SPRITEMOVEDATA_SWIM_WANDER":npc.special==4?"SPRITEMOVEDATA_WANDER":npc.special==1?"SPRITEMOVEDATA_POKEMON":"SPRITEMOVEDATA_STILL"}:Item_Balls::npc_movements(root),palettes=Item_Balls::npc_palettes(root);
    if(npc.battle && (npc.special!=1 || npc.level<1 || npc.level>100)){error="Battle level must be between 1 and 100.";return nullptr;}
    if(npc.special==5 && Item_Balls::read(root+"/macros/scripts/events.asm").find("MACRO mysteriousshell")==std::string::npos){error="This project does not support mysteriousshell pickups.";return nullptr;}
    if(npc.special){auto choices=Item_Balls::special_choices(root,npc.special);if(npc.special<1 || npc.special>5 || std::find(choices.begin(),choices.end(),npc.selection)==choices.end()){error="Select a valid species or berry constant.";return nullptr;}}
    if(std::find(palettes.begin(),palettes.end(),npc.palette)==palettes.end() || std::find(sprites.begin(),sprites.end(),npc.sprite)==sprites.end() || std::find(movements.begin(),movements.end(),npc.movement)==movements.end() || npc.radius_x<0 || npc.radius_x>15 || npc.radius_y<0 || npc.radius_y>15){error="Choose a supported NPC sprite, movement and radius (0-15).";return nullptr;}
    const bool no_dialogue=!npc.special && !npc.trainer && npc.text.find_first_not_of(" \t\r\n")==std::string::npos;
    auto dialogue=(npc.special>=2 || no_dialogue)?std::string():Item_Balls::text_script(npc.text.empty() && npc.special==1?"...":npc.text,error);if(dialogue.empty() && npc.special<2 && !no_dialogue)return nullptr;
    std::string seen,beaten;
    if(npc.trainer) {
        auto choices=Item_Balls::trainers(root);
        if(npc.special || npc.sight<0 || npc.sight>15 || (!npc.new_trainer && std::find(choices.begin(),choices.end(),std::make_pair(npc.trainer_class,npc.trainer_id))==choices.end())){error="Choose an existing trainer class/party and sight range (0-15).";return nullptr;}
        seen=Item_Balls::text_script(npc.seen_text,error);if(seen.empty())return nullptr;
        beaten=Item_Balls::text_script(npc.beaten_text,error);if(beaten.empty())return nullptr;
    }
    if((!npc.name.empty() && !std::regex_match(npc.name,std::regex("[A-Za-z_][A-Za-z0-9_]*"))) || (!npc.object_constant.empty() && !std::regex_match(npc.object_constant,std::regex("[A-Z][A-Z0-9_]*"))) || !std::regex_match(npc.flag,std::regex("-1|EVENT_[A-Z0-9_]+")) || !std::regex_match(npc.time,std::regex("-1|(MORN|DAY|EVE|NITE)( *\\| *(MORN|DAY|EVE|NITE))*"))){error="Use valid script/constant names, an EVENT_ flag or -1, and at least one visibility period.";return nullptr;}

    int objects=0;for(auto e:_events)if(!e->object_args().empty()) {
        ++objects;if(e->event_x()==x && e->event_y()==y){error="An object already occupies this tile.";return nullptr;}
    }
    if(objects>=15){error="This map already has 15 objects.";return nullptr;}
    std::string nl=_source.find("\r\n")!=std::string::npos?"\r\n":"\n";
    std::regex section(R"((^|\n)[ \t]*def_object_events[^\r\n]*(?:\r?\n|$))");std::smatch section_match;
    if(!std::regex_search(_source,section_match,section) || std::distance(std::sregex_iterator(_source.begin(),_source.end(),section),std::sregex_iterator())!=1) {
        error="Expected exactly one def_object_events section. No changes were made.";return nullptr;
    }
    size_t object_at=section_match.position()+section_match.length();
    for(auto &r:_source_events)if(!r.event->object_args().empty()) {
        if(r.begin<object_at && r.end<=size_t(section_match.position())){error="Object events appear outside the supported section.";return nullptr;}
        object_at=std::max(object_at,r.end);
    }
    std::string const_prefix;size_t const_at=0;
    if(_added_events.empty()) {
        std::regex header(R"((^|\n)[ \t]*object_const_def[^\r\n]*(?:\r?\n|$))");std::smatch h;
        int count=0;
        if(std::regex_search(_source,h,header)) {
            const_at=h.position()+h.length();size_t pos=const_at;
            while(pos<_source.size()) {
                auto end=_source.find('\n',pos);end=end==std::string::npos?_source.size():end+1;
                auto line=_source.substr(pos,end-pos);std::smatch c;
                if(std::regex_search(line,c,std::regex(R"(^\s*const\s+\w+)"))){++count;const_at=end;}
                else if(!std::regex_match(line,std::regex(R"(\s*(;[^\r\n]*)?\s*)")))break;
                pos=end;
            }
        } else const_prefix="\tobject_const_def"+nl;
        if(count>objects){error="The object constant list has more entries than the map's objects.";return nullptr;}
        for(int i=count;i<objects;++i)const_prefix+="\tconst "+map_id+"_OBJECT_"+std::to_string(i+1)+nl;
    }

    auto existing=serialize();std::string stem,label;int suffix=0;
    do {++suffix;stem=map_id+(npc.trainer?"_TRAINER_":npc.special==5?"_MYSTERIOUS_SHELL_":npc.special==3?"_DEPTHS_":npc.special==4?"_SKY_":npc.special==1?"_POKEMON_":npc.special==2?"_BERRY_TREE_":"_NPC_")+std::to_string(suffix);label=std::string(_map_name)+(npc.trainer?"Trainer":npc.special==5?"MysteriousShell":npc.special==3?"Depths":npc.special==4?"Sky":npc.special==1?"Pokemon":npc.special==2?"BerryTree":"NPC")+std::to_string(suffix);}
    while(std::regex_search(existing,std::regex("\\b(?:"+stem+"|"+label+"(?:Text)?)\\b")));

    if(!npc.name.empty())label=npc.name;if(!npc.object_constant.empty())stem=npc.object_constant;
    for(auto symbol:{stem,label,label+"Text",label+"SeenText",label+"BeatenText"})if(std::regex_search(existing,std::regex("\\b"+symbol+"\\b"))){error="The requested name or object constant already exists in this map.";return nullptr;}
    auto flags_path=root+"/constants/event_flags.asm";auto flags_source=Item_Balls::read(flags_path);auto names=_pending_flags;
    std::string event_flag=npc.flag;
    if(npc.special==5 && event_flag!="-1" && (flags_source.find(event_flag)!=std::string::npos || std::find(names.begin(),names.end(),event_flag)!=names.end())) {
        error="Each mysterious shell needs a new, unique EVENT_ flag. Leave -1 to generate one.";return nullptr;
    }
    if((npc.special==5 || (npc.battle && npc.disappear)) && event_flag=="-1") {
        std::string base="EVENT_"+stem+(npc.special==5?"_COLLECTED":"_DEFEATED");event_flag=base;int n=1;
        while(std::regex_search(flags_source+existing,std::regex("\\b"+event_flag+"\\b")) || std::find(names.begin(),names.end(),event_flag)!=names.end())event_flag=base+"_"+std::to_string(++n);
    }
    if(event_flag!="-1" && std::find(names.begin(),names.end(),event_flag)==names.end()) {
        if(!std::regex_search(flags_source,std::regex("\\bconst[ \t]+"+event_flag+"\\b")))names.push_back(event_flag);
    }
    std::string beaten_flag;
    if(npc.trainer) {
        auto base="EVENT_BEAT_"+stem;beaten_flag=base;int n=1;
        while(std::regex_search(flags_source+existing,std::regex("\\b"+beaten_flag+"\\b")) || std::find(names.begin(),names.end(),beaten_flag)!=names.end())beaten_flag=base+"_"+std::to_string(++n);
        names.push_back(beaten_flag);
    }
    std::string checked;if(!names.empty() && !Item_Balls::flags(flags_source,names,checked,error))return nullptr;

    auto extras=_extra_updates;std::string tree;
    if(npc.trainer && npc.new_trainer && !Item_Balls::stage_trainer(root,npc,extras,error))return nullptr;
    if(npc.special==2) {
        auto get=[&](const std::string &relative)->Source_Update& {auto file=root+"/"+relative;for(auto &entry:extras)if(entry.path==file)return entry;auto source=Item_Balls::read(file);extras.push_back({file,source,source});return extras.back();};
        get("constants/script_constants.asm");get("data/items/fruit_trees.asm");
        auto &constants=get("constants/script_constants.asm");auto &table=get("data/items/fruit_trees.asm");
        std::regex boundary(R"((^|\n)[ \t]*DEF NUM_FRUIT_TREES EQU const_value - 1)");std::smatch m;
        if(!std::regex_search(constants.output,m,boundary)){error="Cannot locate the fruit-tree constant boundary.";return nullptr;}
        std::regex entry(R"(\bconst\s+FRUITTREE_[A-Z0-9_]+)");int count=std::distance(std::sregex_iterator(constants.output.begin(),constants.output.end(),entry),std::sregex_iterator());
        if(count>=255){error="The fruit-tree ID table is full.";return nullptr;}
        std::string base="FRUITTREE_"+map_id+"_"+npc.selection;tree=base;int n=1;
        while(constants.output.find(tree)!=std::string::npos || existing.find(tree)!=std::string::npos)tree=base+"_"+std::to_string(++n);
        if(!npc.tree_id.empty())tree=npc.tree_id;
        if(!std::regex_match(tree,std::regex("FRUITTREE_[A-Z0-9_]+")) || std::regex_search(constants.output,std::regex("\\b"+tree+"\\b"))){error="Choose a new, unique FRUITTREE_ identifier.";return nullptr;}
        size_t at=m.position()+m[1].length();std::string cnl=constants.output.find("\r\n")!=std::string::npos?"\r\n":"\n";
        constants.output.insert(at,"\tconst "+tree+cnl);
        std::regex table_end(R"((^|\n)[ \t]*assert_table_length NUM_FRUIT_TREES)");
        if(!std::regex_search(table.output,m,table_end)){error="Cannot locate the fruit-tree item table boundary.";return nullptr;}
        std::regex row(R"((^|\n)[ \t]*dw[ \t]+[A-Z][A-Z0-9_]*)");if(std::distance(std::sregex_iterator(table.output.begin(),table.output.end(),row),std::sregex_iterator())!=count){error="Fruit-tree constants and item rows do not match.";return nullptr;}
        at=m.position()+m[1].length();std::string tnl=table.output.find("\r\n")!=std::string::npos?"\r\n":"\n";
        table.output.insert(at,"\tdw "+npc.selection+" ; "+tree+tnl);
    }

    if(npc.special==3 || npc.special==4) {
        auto file=root+"/data/wild/treemon_maps.asm";auto it=std::find_if(extras.begin(),extras.end(),[&](const Source_Update &u){return u.path==file;});
        if(it==extras.end()){auto source=Item_Balls::read(file);extras.push_back({file,source,source});it=extras.end()-1;}
        auto &source=it->output;std::string label=npc.special==3?"DepthsMonMaps:":"SkyMonMaps:";
        auto start=source.find(label);if(start==std::string::npos){error="Missing map encounter table: "+label;return nullptr;}
        std::smatch stop;auto tail=source.substr(start);if(!std::regex_search(tail,stop,std::regex(R"((^|\n)[ \t]*db[ \t]+-1)"))){error="Missing encounter table terminator.";return nullptr;}
        auto section=tail.substr(0,stop.position());std::smatch match;
        if(std::regex_search(section,match,std::regex("treemon_map[ \\t]+"+map_id+",[ \\t]*(TREEMON_SET_[A-Z0-9_]+)"))) {
            if(match[1]!=npc.selection){error="This map already uses "+match[1].str()+". Select that set to preserve its existing encounters.";return nullptr;}
        } else {auto at=start+stop.position()+stop[1].length();auto newline=source.find("\r\n")!=std::string::npos?"\r\n":"\n";source.insert(at,"\ttreemon_map "+map_id+", "+npc.selection+newline);}
    }
    // Newer bases trigger roaming encounters by walking into the shadow.
    // Older bases still use the ordinary interaction script type.
    auto script_constants=Item_Balls::read(root+"/constants/script_constants.asm");
    bool contact=(npc.special==3 || npc.special==4) && std::regex_search(script_constants,std::regex(R"((^|\n)[ \t]*const[ \t]+OBJECTTYPE_CONTACT\b)"));
    std::string args=std::to_string(x)+", "+std::to_string(y)+", "+npc.sprite+", "+npc.movement+", "+(npc.special && npc.special<3?"0":std::to_string(npc.radius_x))+", "+(npc.special && npc.special<3?npc.selection:std::to_string(npc.radius_y))+", -1, "+npc.time+", "+npc.palette+(npc.trainer?", OBJECTTYPE_TRAINER, "+std::to_string(npc.sight)+", ":contact?", OBJECTTYPE_CONTACT, 0, ":", OBJECTTYPE_SCRIPT, 0, ")+(no_dialogue?std::string("ObjectEvent"):label)+", "+event_flag;
    auto event=new Event(0,"","object_event",{EventTexture::TX_BLUE,'O',0,false,false},"object_event "+args,0);
    std::istringstream input(args);event->parse(input);
    if(_added_events.empty()){_object_at=object_at;_const_at=const_at;_added_consts=const_prefix;}
    _added_consts+="\tconst "+stem+nl;
    if(nl=="\r\n")dialogue=std::regex_replace(dialogue,std::regex("\n"),nl);
    if(npc.trainer) {
        if(nl=="\r\n"){seen=std::regex_replace(seen,std::regex("\n"),nl);beaten=std::regex_replace(beaten,std::regex("\n"),nl);}
        _added_scripts+=nl+label+":"+nl+"\ttrainer "+npc.trainer_class+", "+npc.trainer_id+", "+beaten_flag+", "+label+"SeenText, "+label+"BeatenText, 0, .After"+nl+".After:"+nl+"\tendifjustbattled"+nl+"\tjumptext "+label+"Text"+nl+nl+label+"SeenText:"+nl+seen+nl+label+"BeatenText:"+nl+beaten+nl+label+"Text:"+nl+dialogue;
    }
    else if(npc.special==5)_added_scripts+=nl+label+":"+nl+"\tmysteriousshell "+event_flag+nl;
    else if(npc.special>=3)_added_scripts+=nl+label+":"+nl+"\tjumpstd "+(npc.special==3?"MonDepthsScript":"MonSkyScript")+nl;
    else if(npc.special==2)_added_scripts+=nl+label+":"+nl+"\tfruittree "+tree+nl;
    else if(npc.special==1) {
        _added_scripts+=nl+label+":"+nl+"\topentext"+nl+"\twritetext "+label+"Text"+nl+"\tcry "+npc.selection+nl+"\twaitbutton"+nl+"\tclosetext"+nl;
        if(npc.battle) {
            _added_scripts+="\twaitsfx"+nl+"\tloadwildmon "+npc.selection+", "+std::to_string(npc.level)+nl+"\tstartbattle"+nl;
            if(npc.disappear)_added_scripts+="\tifnotequal WIN, .Return"+nl+"\tsetevent "+event_flag+nl+"\tdisappear "+stem+nl+".Return:"+nl;
            _added_scripts+="\treloadmapafterbattle"+nl;
        }
        _added_scripts+="\tend"+nl+nl+label+"Text:"+nl+dialogue;
    }
    else if(!no_dialogue) _added_scripts+=nl+label+":"+nl+"\tjumptextfaceplayer "+label+"Text"+nl+nl+label+"Text:"+nl+dialogue;
    _added_events.push_back(event);_events.push_back(event);_pending_flags=names;_flags_path=flags_path;_extra_updates=extras;_modified=true;
    return event;
}

namespace {
struct NPC_Source {std::string script,text_label,text_block,plain,comments;};
bool npc_source(Event *event,const std::string &source,NPC_Source &out) {
    auto args=event->object_args();std::string script_label;bool direct=false;
    if(event->signpost()) {
        std::smatch m;auto tip=event->tip();
        if(!std::regex_search(tip,m,std::regex(R"(^bg_event\s+[^,]+,[^,]+,\s*(BGEVENT_READ|BGEVENT_UP|BGEVENT_DOWN|BGEVENT_LEFT|BGEVENT_RIGHT|BGEVENT_JUMPTEXT),\s*([A-Za-z_][A-Za-z0-9_]*))")))return false;
        script_label=m[2];direct=m[1]=="BGEVENT_JUMPTEXT";
    } else {if(args.size()!=11 || args[7]!="OBJECTTYPE_SCRIPT")return false;script_label=args[9];}

    auto block=[&](const std::string &label,std::string &result) {
        if(!std::regex_match(label,std::regex("[A-Za-z_][A-Za-z0-9_]*")))return false;
        std::regex header("(^|\\n)"+label+R"(:{1,2}[^\r\n]*\r?\n)");std::smatch m;
        if(!std::regex_search(source,m,header))return false;
        size_t at=m.position()+m[1].length(),end=source.size();auto rest=source.substr(at+m.length()-m[1].length());std::smatch next;
        if(std::regex_search(rest,next,std::regex(R"((^|\n)[A-Za-z_.][A-Za-z0-9_.]*:{1,2})")))end=at+m.length()-m[1].length()+next.position()+next[1].length();
        result=source.substr(at,end-at);return true;
    };
    std::string line;
    if(direct)out.text_label=script_label;
    else {
    if(!block(script_label,out.script))return false;
    std::istringstream script(out.script);std::getline(script,line);int refs=0;
    while(std::getline(script,line)) {
        auto semi=line.find(';');line=line.substr(0,semi);trim(line);if(line.empty())continue;std::smatch m;
        if(std::regex_match(line,m,std::regex(R"((?:jumptextfaceplayer|jumptext|writetext)\s+([A-Za-z_][A-Za-z0-9_]*))"))){out.text_label=m[1];++refs;}
        else if(!std::regex_match(line,std::regex("faceplayer|opentext|waitbutton|closetext|end")))return false;
    }
    if(refs!=1)return false;
    }
    if(!block(out.text_label,out.text_block))return false;
    std::istringstream text(out.text_block);std::getline(text,line);bool done=false,first=true;
    while(std::getline(text,line)) {
        std::smatch m;
        if(std::regex_match(line,m,std::regex(R"TEXT(^[ \t]*(text|line|cont|para)[ \t]+"((?:\\.|[^"\\])*)"[ \t]*(;[^\r\n]*)?\r?$)TEXT"))) {
            if(done || (first && m[1]!="text") || (!first && m[1]=="text"))return false;
            if(!first)out.plain+=m[1]=="para"?"\n\n":"\n";
            auto raw=m[2].str();for(size_t i=0;i<raw.size();++i){if(raw[i]=='\\'){if(i+1>=raw.size() || (raw[i+1]!='\\' && raw[i+1]!='"'))return false;++i;}out.plain+=raw[i];}
            if(m[3].matched)out.comments+=m[3].str()+"\n";first=false;
        } else if(std::regex_match(line,m,std::regex(R"(^[ \t]*done[ \t]*(;[^\r\n]*)?\r?$)"))){if(done)return false;done=true;if(m[1].matched)out.comments+=m[1].str()+"\n";}
        else if(std::regex_match(line,m,std::regex(R"(^[ \t]*(;[^\r\n]*)?\r?$)"))){if(m[1].matched)out.comments+=m[1].str()+"\n";}
        else return false;
    }
    return done && !first;
}
}
bool Map_Events::npc_details(Event *event,NPC_Placement &npc) const {
    if(event->signpost())return false;
    NPC_Source source;auto current=serialize();if(!npc_source(event,current,source))return false;
    auto args=event->object_args();npc.sprite=args[0];npc.movement=args[1];npc.palette=args[6]=="0"?"PAL_NPC_DEFAULT":args[6];npc.flag=args[10];npc.time=args[5];npc.name=args[9];npc.text=source.plain;npc.x=event->event_x();npc.y=event->event_y();
    try {npc.radius_x=std::stoi(args[2]);npc.radius_y=std::stoi(args[3]);}catch(...){return false;}
    int index=0;for(auto e:_events)if(!e->object_args().empty()){if(e==event)break;++index;}
    std::regex constant(R"((^|\n)[ \t]*const[ \t]+([A-Z][A-Z0-9_]*))");int n=0;npc.object_constant.clear();
    for(auto it=std::sregex_iterator(current.begin(),current.end(),constant);it!=std::sregex_iterator();++it)if(n++==index){npc.object_constant=(*it)[2];break;}
    return true;
}
bool Map_Events::edit_npc(const std::string &root,Event *event,const NPC_Placement &npc,std::string &error) {
    NPC_Placement old;NPC_Source src;auto current=serialize();
    if(!npc_details(event,old) || !npc_source(event,current,src)){error="This NPC uses a complex script. Edit its source to preserve its behavior.";return false;}
    if(npc.x<0 || npc.y<0 || npc.x>255 || npc.y>255 || npc.radius_x<0 || npc.radius_x>15 || npc.radius_y<0 || npc.radius_y>15 || !std::regex_match(npc.name,std::regex("[A-Za-z_][A-Za-z0-9_]*")) || !std::regex_match(npc.flag,std::regex("-1|EVENT_[A-Z0-9_]+")) || !std::regex_match(npc.time,std::regex("-1|(MORN|DAY|EVE|NITE)( *\\| *(MORN|DAY|EVE|NITE))*"))){error="Invalid NPC fields or empty visibility selection.";return false;}
    for(auto pair:std::vector<std::pair<std::string,std::string>>{{npc.sprite,old.sprite},{npc.movement,old.movement},{npc.palette,old.palette}})if(!std::regex_match(pair.first,std::regex("[A-Z][A-Z0-9_]*"))){error="Invalid sprite, movement or palette.";return false;}
    if(npc.object_constant!=old.object_constant && (old.object_constant.empty() || !std::regex_match(npc.object_constant,std::regex("[A-Z][A-Z0-9_]*")))){error="This map has no editable object constant, or the new name is invalid.";return false;}
    for(auto pair:std::vector<std::pair<std::string,std::string>>{{npc.name,old.name},{npc.object_constant,old.object_constant}})if(pair.first!=pair.second && std::regex_search(current,std::regex("\\b"+pair.first+"\\b"))){error="That name already exists in the map.";return false;}
    for(auto e:_events)if(e!=event && !e->object_args().empty() && e->event_x()==npc.x && e->event_y()==npc.y && (npc.x!=old.x || npc.y!=old.y)){error="An object already occupies that tile.";return false;}
    auto reference_count=[&](const std::string &label){std::regex r("\\b"+label+"\\b");return std::distance(std::sregex_iterator(current.begin(),current.end(),r),std::sregex_iterator());};
    if((npc.object_constant!=old.object_constant && reference_count(old.object_constant)!=1) || (npc.name!=old.name && reference_count(old.name)!=2) || (npc.text!=old.text && reference_count(src.text_label)!=2)){error="This script or dialogue is shared. Edit its source explicitly.";return false;}
    if(npc.name!=old.name || npc.object_constant!=old.object_constant) {
        std::error_code ec;std::filesystem::directory_iterator files(std::filesystem::u8path(root)/"maps",ec);
        if(ec){error="Cannot check other maps for name references.";return false;}
        for(auto &file:files)if(file.path().extension()==".asm" && file.path().stem().u8string()!=_map_name) {
            auto source=Item_Balls::read(file.path().u8string());
            for(auto pair:std::vector<std::pair<std::string,std::string>>{{npc.name,old.name},{npc.object_constant,old.object_constant}})if(pair.first!=pair.second && std::regex_search(source,std::regex("\\b(?:"+pair.first+"|"+pair.second+")\\b"))){error="Another map uses one of these names. Edit the shared references in source.";return false;}
        }
    }
    std::string formatted;if(npc.text!=old.text){formatted=Item_Balls::text_script(npc.text,error);if(formatted.empty())return false;}
    auto names=_pending_flags;auto flags_path=root+"/constants/event_flags.asm",flags_source=Item_Balls::read(flags_path);
    if(npc.flag!="-1" && npc.flag!=old.flag && std::find(names.begin(),names.end(),npc.flag)==names.end() && !std::regex_search(flags_source,std::regex("\\bconst[ \\t]+"+npc.flag+"\\b")))names.push_back(npc.flag);
    std::string checked;if(!names.empty() && !Item_Balls::flags(flags_source,names,checked,error))return false;
    if(npc.text!=old.text){auto header=src.text_block.substr(0,src.text_block.find('\n')+1);std::string body=src.comments+formatted;if(current.find("\r\n")!=std::string::npos)body=std::regex_replace(body,std::regex("\n"),"\r\n");_npc_replacements.push_back({src.text_block,header+body});}
    if(npc.name!=old.name){auto renamed=src.script;renamed.replace(0,old.name.size(),npc.name);_npc_replacements.push_back({src.script,renamed});}
    if(npc.object_constant!=old.object_constant){std::regex r("(^|\\n)([ \\t]*const[ \\t]+)"+old.object_constant+"\\b");std::smatch m;std::regex_search(current,m,r);auto original=m.str(),updated=original;updated.replace(updated.size()-old.object_constant.size(),old.object_constant.size(),npc.object_constant);_npc_replacements.push_back({original,updated});}
    std::string args=std::to_string(npc.x)+", "+std::to_string(npc.y)+", "+npc.sprite+", "+npc.movement+", "+std::to_string(npc.radius_x)+", "+std::to_string(npc.radius_y)+", -1, "+npc.time+", "+npc.palette+", OBJECTTYPE_SCRIPT, 0, "+npc.name+", "+npc.flag;
    if(npc.sprite!=old.sprite || npc.movement!=old.movement || npc.radius_x!=old.radius_x || npc.radius_y!=old.radius_y || npc.x!=old.x || npc.y!=old.y || npc.palette!=old.palette || npc.time!=old.time || npc.name!=old.name || npc.flag!=old.flag){auto tip=event->tip();auto comment=tip.find(';');if(comment!=std::string::npos)args+=" "+tip.substr(comment);std::istringstream input(args);event->parse(input);event->tip("object_event "+args);}
    _pending_flags=names;_flags_path=flags_path;_modified=true;return true;
}

bool Map_Events::signpost_details(Event *event,std::string &text) const {
    NPC_Source source;if(!event->signpost() || !npc_source(event,serialize(),source))return false;text=source.plain;return true;
}
bool Map_Events::edit_signpost(const std::string &root,Event *event,const std::string &text,std::string &error) {
    error.clear();NPC_Source source;auto current=serialize();
    if(!event->signpost() || !npc_source(event,current,source)){error="This signpost uses a complex script; edit its source to preserve its behavior.";return false;}
    if(text==source.plain)return true;
    auto references=[&](const std::string &label){std::regex r("\\b"+label+"\\b");return std::distance(std::sregex_iterator(current.begin(),current.end(),r),std::sregex_iterator());};
    std::string script_label=source.script.substr(0,source.script.find(':'));
    if(references(source.text_label)!=2 || (!script_label.empty() && references(script_label)!=2)){error="This signpost shares its script or text. Edit the shared source explicitly.";return false;}
    std::error_code ec;std::filesystem::directory_iterator files(std::filesystem::u8path(root)/"maps",ec);
    if(ec){error="Cannot check other maps for shared signpost text.";return false;}
    for(auto &file:files)if(file.path().extension()==".asm" && file.path().stem().u8string()!=_map_name){auto other=Item_Balls::read(file.path().u8string());if(std::regex_search(other,std::regex("\\b"+source.text_label+"\\b")) || (!script_label.empty() && std::regex_search(other,std::regex("\\b"+script_label+"\\b")))){error="Another map uses this signpost text or script. Edit the shared source explicitly.";return false;}}
    auto formatted=Item_Balls::text_script(text,error);if(formatted.empty())return false;
    auto header=source.text_block.substr(0,source.text_block.find('\n')+1);auto body=source.comments+formatted;
    if(current.find("\r\n")!=std::string::npos)body=std::regex_replace(body,std::regex("\n"),"\r\n");
    _npc_replacements.push_back({source.text_block,header+body});_modified=true;return true;
}

namespace {
struct Trainer_Source {std::string script;std::array<NPC_Source,3> texts;};
bool trainer_source(Event *event,const std::string &source,NPC_Placement &npc,Trainer_Source &out) {
    auto args=event->object_args();if(args.size()!=11 || args[7]!="OBJECTTYPE_TRAINER" || !std::regex_match(args[9],std::regex("[A-Za-z_][A-Za-z0-9_]*")))return false;
    std::smatch m;if(!std::regex_search(source,m,std::regex("(^|\\n)"+args[9]+R"(:{1,2}[^\n]*\n)")))return false;
    size_t at=m.position()+m[1].length(),body=m.position()+m.length(),end=source.size();auto rest=source.substr(body);
    if(std::regex_search(rest,m,std::regex(R"((^|\n)[A-Za-z_][A-Za-z0-9_]*:{1,2})")))end=body+m.position()+m[1].length();
    out.script=source.substr(at,end-at);std::istringstream lines(source.substr(body,end-body));std::string line;std::vector<std::string> code;
    while(std::getline(lines,line)){line=line.substr(0,line.find(';'));trim(line);if(!line.empty())code.push_back(line);}
    if(code.size()!=4 || !std::regex_match(code[0],m,std::regex(R"(trainer\s+([A-Z][A-Z0-9_]*),\s*([A-Z][A-Z0-9_]*),\s*(EVENT_[A-Z0-9_]+),\s*([A-Za-z_][A-Za-z0-9_]*),\s*([A-Za-z_][A-Za-z0-9_]*),\s*0,\s*(\.[A-Za-z_][A-Za-z0-9_]*))")))return false;
    npc.trainer_class=m[1];npc.trainer_id=m[2];npc.trainer_beaten_flag=m[3];std::array<std::string,3> labels{{m[4],m[5],""}};
    if(code[1]!=m[6].str()+":" || code[2]!="endifjustbattled" || !std::regex_match(code[3],m,std::regex(R"(jumptext\s+([A-Za-z_][A-Za-z0-9_]*))")))return false;labels[2]=m[1];
    auto parent=Fl_Group::current();Fl_Group::current(nullptr);
    {Event probe(0,"","object_event",{EventTexture::TX_BLUE,'O',0,false,false},"",0);std::string probe_label="OldseamapTrainerProbe";while(source.find(probe_label)!=std::string::npos)probe_label+="_";
        std::istringstream input("0, 0, SPRITE_YOUNGSTER, SPRITEMOVEDATA_STILL, 0, 0, -1, -1, 0, OBJECTTYPE_SCRIPT, 0, "+probe_label+", -1");probe.parse(input);
        for(int i=0;i<3;++i)if(!npc_source(&probe,probe_label+":\n\tjumptext "+labels[i]+"\n"+probe_label+"End:\n"+source,out.texts[i])){Fl_Group::current(parent);return false;}
    }Fl_Group::current(parent);
    npc.trainer=true;npc.new_trainer=false;npc.seen_text=out.texts[0].plain;npc.beaten_text=out.texts[1].plain;npc.text=out.texts[2].plain;
    npc.sprite=args[0];npc.movement=args[1];npc.palette=args[6]=="0"?"PAL_NPC_DEFAULT":args[6];npc.time=args[5];npc.flag=args[10];npc.name=args[9];npc.x=event->event_x();npc.y=event->event_y();
    try{npc.radius_x=std::stoi(args[2]);npc.radius_y=std::stoi(args[3]);npc.sight=std::stoi(args[8]);}catch(...){return false;}return true;
}
bool same_party(const NPC_Placement &a,const NPC_Placement &b){if(a.trainer_name!=b.trainer_name || a.custom_moves!=b.custom_moves || a.party.size()!=b.party.size())return false;for(size_t i=0;i<a.party.size();++i){auto &x=a.party[i],&y=b.party[i];if(x.species!=y.species || x.level!=y.level || x.item!=y.item || x.ability!=y.ability || (a.custom_moves && x.moves!=y.moves))return false;}return true;}
}
bool Map_Events::trainer_details(const std::string &root,Event *event,NPC_Placement &npc) const {
    Trainer_Source source;auto current=serialize();if(!trainer_source(event,current,npc,source) || !Item_Balls::read_trainer_party(root,npc,_extra_updates))return false;
    int index=0;for(auto e:_events)if(!e->object_args().empty()){if(e==event)break;++index;}
    std::regex constant(R"((^|\n)[ \t]*const[ \t]+([A-Z][A-Z0-9_]*))");int n=0;for(auto it=std::sregex_iterator(current.begin(),current.end(),constant);it!=std::sregex_iterator();++it)if(n++==index){npc.object_constant=(*it)[2];break;}return true;
}
bool Map_Events::edit_trainer(const std::string &root,Event *event,const NPC_Placement &npc,std::string &error) {
    error.clear();NPC_Placement old;Trainer_Source src;auto current=serialize();
    if(!trainer_details(root,event,old) || !trainer_source(event,current,old,src)){error="This trainer uses an unsupported script or party. Edit its source to preserve its behavior.";return false;}
    if(npc.trainer_class!=old.trainer_class || npc.trainer_id!=old.trainer_id || npc.trainer_beaten_flag!=old.trainer_beaten_flag || npc.name!=old.name || npc.object_constant!=old.object_constant){error="Trainer class, ID, beaten flag and script identifiers must remain unchanged.";return false;}
    if(npc.x<0 || npc.y<0 || npc.x>255 || npc.y>255 || npc.radius_x<0 || npc.radius_x>15 || npc.radius_y<0 || npc.radius_y>15 || npc.sight<0 || npc.sight>15 || !std::regex_match(npc.time,std::regex("-1|(MORN|DAY|EVE|NITE)( *\\| *(MORN|DAY|EVE|NITE))*")) || !std::regex_match(npc.flag,std::regex("-1|EVENT_[A-Z0-9_]+"))){error="Invalid trainer coordinates, radius, sight range, visibility or event flag.";return false;}
    for(auto &id:{npc.sprite,npc.movement,npc.palette})if(!std::regex_match(id,std::regex("[A-Z][A-Z0-9_]*"))){error="Invalid sprite, movement or palette.";return false;}
    for(auto e:_events)if(e!=event && !e->object_args().empty() && e->event_x()==npc.x && e->event_y()==npc.y && (npc.x!=old.x || npc.y!=old.y)){error="An object already occupies that tile.";return false;}
    bool party_changed=!same_party(npc,old);std::array<std::string,3> text{{npc.seen_text,npc.beaten_text,npc.text}};std::vector<std::pair<std::string,std::string>> replacements;
    std::vector<std::string> shared;
    for(int i=0;i<3;++i)if(text[i]!=src.texts[i].plain){auto &t=src.texts[i];shared.push_back(t.text_label);auto formatted=Item_Balls::text_script(text[i],error);if(formatted.empty())return false;auto body=t.comments+formatted;if(current.find("\r\n")!=std::string::npos)body=std::regex_replace(body,std::regex("\n"),"\r\n");replacements.push_back({t.text_block,t.text_block.substr(0,t.text_block.find('\n')+1)+body});}
    if(!replacements.empty())shared.push_back(npc.name);
    for(auto &name:shared){std::regex r("\\b"+name+"\\b");if(std::distance(std::sregex_iterator(current.begin(),current.end(),r),std::sregex_iterator())!=2){error="This trainer shares its script or dialogue; edit the shared source explicitly.";return false;}}
    if(party_changed)shared.push_back(npc.trainer_id);
    if(!shared.empty()){
        std::error_code ec;std::filesystem::directory_iterator files(std::filesystem::u8path(root)/"maps",ec);if(ec){error="Cannot check shared trainer references.";return false;}
        for(auto &file:files)if(file.path().extension()==".asm" && file.path().stem().u8string()!=_map_name){auto source=Item_Balls::read(file.path().u8string());for(auto &name:shared)if(std::regex_search(source,std::regex("\\b"+name+"\\b"))){error="Another map uses this trainer party, script or dialogue; edit the shared source explicitly.";return false;}}
        if(party_changed){std::regex id("\\b"+npc.trainer_id+"\\b");if(std::distance(std::sregex_iterator(current.begin(),current.end(),id),std::sregex_iterator())!=1){error="This trainer party is used elsewhere in the map.";return false;}}
    }
    auto extras=_extra_updates;if(party_changed){auto updated=npc;if(!Item_Balls::stage_trainer(root,updated,extras,error,true))return false;}
    auto names=_pending_flags;auto flags_path=root+"/constants/event_flags.asm",flags=Item_Balls::read(flags_path);
    if(npc.flag!="-1" && npc.flag!=old.flag && std::find(names.begin(),names.end(),npc.flag)==names.end() && !std::regex_search(flags,std::regex("\\bconst[ \\t]+"+npc.flag+"\\b")))names.push_back(npc.flag);
    std::string checked;if(!names.empty() && !Item_Balls::flags(flags,names,checked,error))return false;
    bool fields=npc.x!=old.x || npc.y!=old.y || npc.sprite!=old.sprite || npc.movement!=old.movement || npc.radius_x!=old.radius_x || npc.radius_y!=old.radius_y || npc.palette!=old.palette || npc.time!=old.time || npc.flag!=old.flag || npc.sight!=old.sight;
    if(!fields && !party_changed && replacements.empty())return true;
    if(fields){auto args=std::to_string(npc.x)+", "+std::to_string(npc.y)+", "+npc.sprite+", "+npc.movement+", "+std::to_string(npc.radius_x)+", "+std::to_string(npc.radius_y)+", -1, "+npc.time+", "+npc.palette+", OBJECTTYPE_TRAINER, "+std::to_string(npc.sight)+", "+npc.name+", "+npc.flag;auto comment=event->tip().find(';');if(comment!=std::string::npos)args+=" "+event->tip().substr(comment);std::istringstream input(args);event->parse(input);event->tip("object_event "+args);}
    _npc_replacements.insert(_npc_replacements.end(),replacements.begin(),replacements.end());_extra_updates=extras;_pending_flags=names;_flags_path=flags_path;_modified=true;return true;
}
