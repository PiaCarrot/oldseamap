#ifndef MAP_EVENTS_H
#define MAP_EVENTS_H

#include <vector>
#include <map>
#include <FL/filename.H>
#include <unordered_map>
#include <utility>
#include "item-balls.h"

#include "utils.h"
#include "event.h"
#include "deep-tile.h"

#define EVENT_PX_SIZE (TILE_SIZE * 2)

class Map_Events {
public:
	enum class Result { MAP_EVENTS_OK, BAD_MAP_EVENTS_FILE, MAP_EVENTS_NULL };
private:
	char _map_name[FL_PATH_MAX];
	std::vector<Event *> _events;
	std::unordered_map<int, Event *> _warps;
	Result _result;
	bool _loaded, _modified;
	std::string _coda;
    struct Source_Event {size_t begin,end;std::string tip;Event *event;};
    std::vector<Source_Event> _source_events;
    std::string _source, _disk_source, _source_path, _flags_path, _save_error;
    std::vector<std::string> _pending_flags;
    std::vector<Event *> _added_events, _added_background, _added_warps;
    size_t _background_at=0, _warp_at=0;
    std::string _added_scripts, _added_consts;
    std::map<size_t,std::pair<size_t,std::string>> _item_edits;
    std::vector<std::pair<std::string,std::string>> _npc_replacements;
    std::vector<Source_Update> _extra_updates;
    std::map<Event *,std::pair<std::string,std::string>> _item_identity;
    std::string serialize_base() const;
    size_t _object_at=0, _const_at=0;
	int64_t _mod_time;
public:
	Map_Events();
	~Map_Events();
	inline size_t size(void) const { return _events.size(); }
	inline Event *event(size_t i) const { return _events[i]; }
	inline void event(size_t i, Event *e) { _events[i] = e; }
	inline Result result(void) const { return _result; }
	inline bool loaded(void) const { return _loaded; }
	inline void loaded(bool l) { _loaded = l; }
	inline bool modified(void) const { return _modified; }
	inline void modified(bool m) { _modified = m; }
	inline bool other_modified(const char *f) const { return file_modified(f) > _mod_time; }
	inline std::string coda(void) const { return _coda; }
	inline void coda(const std::string &c) { _coda = c; }
	void clear();
    std::string serialize() const;
    const std::string &save_error() const {return _save_error;}
    std::string event_item(Event *event) const;
    std::pair<std::string,std::string> item_identity(Event *event) const;
    bool edit_item(const std::string &root,Event *event,const std::string &item,const std::string &name,const std::string &flag,std::string &error);
    bool change_item(const std::string &root,Event *event,const std::string &item,std::string &error);
    bool trainer_details(const std::string &root,Event *event,NPC_Placement &npc) const;
    bool edit_trainer(const std::string &root,Event *event,const NPC_Placement &npc,std::string &error);
    bool signpost_details(Event *event,std::string &text) const;
    bool edit_signpost(const std::string &root,Event *event,const std::string &text,std::string &error);
    bool npc_details(Event *event,NPC_Placement &npc) const;
    bool edit_npc(const std::string &root,Event *event,const NPC_Placement &npc,std::string &error);
    Event *add_npc(const std::string &root,const std::string &map_id,const NPC_Placement &npc,int x,int y,std::string &error);
    Event *add_warp(const std::string &destination,int warp,int x,int y,std::string &error);
    Event *add_signpost(const std::string &text,int x,int y,std::string &error);
    Event *add_background_item(const std::string &root,const std::string &map_id,const std::string &item,int x,int y,bool dig,std::string &error,bool shell=false);
    Event *add_item_ball(const std::string &root,const std::string &map_id,const std::string &item,int x,int y,std::string &error);
	void resize_events(int x, int y, int s) const;
	void refresh_warps(void);
	Result read_events(const char *f);
public:
	static const char *error_message(Result result);
	bool write_event_script(const char *f);
};

#endif
