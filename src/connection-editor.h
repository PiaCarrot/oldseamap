#ifndef CONNECTION_EDITOR_H
#define CONNECTION_EDITOR_H
#include "island-project.h"
#include "event.h"
#include <FL/Fl_Group.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Value_Input.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_RGB_Image.H>
#include <memory>
class Main_Window;
class Connection_Canvas;
class Connection_Editor : public Fl_Group {
    friend class Editor_Test;
    friend class Connection_Canvas;
    Main_Window *owner_;
    std::map<std::string,std::unique_ptr<Fl_RGB_Image>> previews_;
    std::map<std::string,std::unique_ptr<Fl_Image>> scaled_previews_;
    std::map<std::string,std::vector<std::unique_ptr<Event>>> event_previews_;
    Island_Project project_;
    std::string root_, name_;
    std::vector<Island_Connection> connections_;
    Fl_Choice *direction_, *target_;
    Fl_Value_Input *offset_;
    Fl_Box *status_;
    Connection_Canvas *canvas_;
    std::vector<Island_Dive> dive_links_;
    int dive_index_=0;
    bool show_dive_=false;
    std::unique_ptr<Fl_RGB_Image> dive_overlay_;
    bool modified_=false, ready_=false;
    int border_=-1;
    bool border_modified_=false;
    void draw_dive();
    bool choose_dive();
    void select(int index);
    void change();
    void report(const std::string &message);
public:
    Connection_Editor(int x,int y,int w,int h,Main_Window *owner);
    struct Placement {std::string name;int x,y,w,h,index;};
    std::vector<Placement> placements() const;
    struct Border_Cell {int x,y;std::string name;};
    static std::vector<Border_Cell> unobstructed_borders(const std::vector<Placement> &maps);
    void print_borders(int x,int y,bool connected);
    void print_bounds(int &x,int &y,int &w,int &h,bool borders=false,bool connected=true) const;
    void print_connections(int x,int y);
    void draw_events(const std::string &name,int x,int y,int cell,bool warp_ids,bool printing=false);
    void load(const std::string &root,const std::string &name);
    void add_direction(const std::string &direction);
    void invalidate_previews();
    void invalidate_current_preview();
    void attach_canvas(Fl_Group *parent);
    void layout_canvas();
    Fl_Widget *canvas_widget();
    bool dive_visible() const {return show_dive_;}
    void toggle_dive(bool visible);
    void restore_dive(bool visible);
    void open_dive();
    Fl_Image *scaled_preview(const std::string &name,int w,int h);
    Fl_RGB_Image *preview(const std::string &name);
    bool modified() const { return modified_ || border_modified_ || project_.points_modified() || project_.weather_modified(); }
    int border_block() const {return border_;}
    void edit_border();
    void edit_weather();
    void draw_border(int x,int y);
    bool move_point(const std::string &name,int x,int y){bool ok=project_.move_point(name,x,y);if(ok)report("Point moved. Save to apply.");return ok;}
    bool save();
    const Island_Project &project() const { return project_; }
    const std::string &map_name() const { return name_; }
};
#endif
