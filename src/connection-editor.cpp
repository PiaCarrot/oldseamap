#include <FL/Fl_Check_Button.H>
#include "connection-editor.h"
#include "main-window.h"
#include "map-tabs.h"
#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/fl_draw.H>
#include <FL/fl_ask.H>
#include <algorithm>
#include <cmath>
#include <set>

static const char *directions[]={"north","south","west","east"};
class Connection_Canvas : public Fl_Widget {
    Connection_Editor *editor_;
    struct Box { double x,y,w,h; int index; std::string name; };
    std::vector<Box> boxes_;
    double scale_=1, origin_x_=0, origin_y_=0;
    int selected_=-1, drag_=0, start_mouse_=0, start_offset_=0;
    bool horizontal(const Island_Connection &c) const { return c.direction=="north" || c.direction=="south"; }
    void geometry() {
        boxes_.clear();
        auto it=editor_->project_.maps.find(editor_->name_);
        if(it==editor_->project_.maps.end()) return;
        for(auto &p:editor_->placements())boxes_.push_back({double(p.x),double(p.y),double(p.w),double(p.h),p.index,p.name});
        scale_=editor_->owner_->metatile_size();
        origin_x_=editor_->owner_->_map_group->x()+MAP_MARGIN*scale_;
        origin_y_=editor_->owner_->_map_group->y()+MAP_MARGIN*scale_;
    }
    void span(const Island_Connection &c,double &a,double &b,double &edge) {
        const auto &m=editor_->project_.maps.at(editor_->name_);
        const auto &t=editor_->project_.maps.at(c.target);
        bool hor=horizontal(c); int source=hor?m.width:m.height, target=hor?t.width:t.height;
        a=std::max(0,c.offset); b=std::min(source,c.offset+target);
        edge=c.direction=="north"||c.direction=="west"?0:(hor?m.height:m.width);
    }
public:
    Connection_Canvas(int x,int y,int w,int h,Connection_Editor *editor):Fl_Widget(x,y,w,h),editor_(editor) {}
    void selection(int index) { selected_=index; }
    void draw() override {
        fl_push_clip(x(),y(),w(),h());
        geometry(); fl_font(FL_HELVETICA,11);
        editor_->draw_border(int(origin_x_),int(origin_y_));
        for(auto &b:boxes_) {
            if(b.index==-1 || !editor_->owner_->_show_connections) continue;
            int X=int(origin_x_+b.x*scale_),Y=int(origin_y_+b.y*scale_),W=std::max(1,int(b.w*scale_)),H=std::max(1,int(b.h*scale_));
            fl_color(b.index<0?fl_rgb_color(49,91,118):fl_rgb_color(58,65,76)); fl_rectf(X,Y,W,H);
            std::string map_name=b.name;
            if(auto image=editor_->scaled_preview(map_name,W,H)) image->draw(X,Y);
            if(editor_->owner_->show_events())editor_->draw_events(map_name,X,Y,int(scale_)/2,editor_->owner_->show_warp_ids());
            if(editor_->owner_->_show_connection_borders){fl_color(b.index==selected_?FL_YELLOW:FL_WHITE);fl_rect(X,Y,W,H);}
            if(!editor_->owner_->_show_connection_names)continue;
            std::string label=b.name;
            label+="\n"+std::to_string(int(b.w))+" x "+std::to_string(int(b.h));
            fl_push_clip(X,Y,W,H);
            int label_height=30;
            fl_color(fl_rgb_color(25,30,38));fl_rectf(X+1,Y+H-label_height-1,W-2,label_height);
            fl_color(FL_WHITE);fl_draw(label.c_str(),X+2,Y+H-label_height,W-4,label_height,FL_ALIGN_CENTER|FL_ALIGN_WRAP);fl_pop_clip();
        }
        editor_->draw_dive();
        for(size_t i=0;i<editor_->connections_.size();++i) {
            auto &c=editor_->connections_[i]; if(!editor_->owner_->_show_connections || !editor_->owner_->_show_connection_borders || !editor_->project_.maps.count(c.target)) continue;
            double a,b,e; span(c,a,b,e); bool hor=horizontal(c);
            int x1=int(origin_x_+(hor?a:e)*scale_), y1=int(origin_y_+(hor?e:a)*scale_);
            int x2=int(origin_x_+(hor?b:e)*scale_), y2=int(origin_y_+(hor?e:b)*scale_);
            fl_color(int(i)==selected_?FL_YELLOW:FL_GREEN); fl_line_style(FL_SOLID,4);fl_line(x1,y1,x2,y2);fl_line_style(0);
            fl_rectf(x1-6,y1-6,12,12);fl_rectf(x2-6,y2-6,12,12);
        }
        if(boxes_.empty()) {fl_color(FL_WHITE);fl_draw("Open a project map to edit connections",x(),y(),w(),h(),FL_ALIGN_CENTER);}
        fl_pop_clip();
    }
    int handle(int event) override {
        if(!editor_->ready_ || !editor_->owner_->_show_connections) return 0;
        if(event==FL_ENTER || event==FL_MOVE) {
            geometry();
            for(auto &c:editor_->connections_) {
                double a,b,e;span(c,a,b,e);bool hor=horizontal(c);
                for(double v:{a,b}) {
                    double X=origin_x_+(hor?v:e)*scale_,Y=origin_y_+(hor?e:v)*scale_;
                    if(std::abs(Fl::event_x()-X)<=10 && std::abs(Fl::event_y()-Y)<=10) {
                        fl_cursor(hor?FL_CURSOR_WE:FL_CURSOR_NS);return 1;
                    }
                }
            }
            fl_cursor(FL_CURSOR_DEFAULT);
            return 0;
        }
        if(event==FL_LEAVE) {fl_cursor(FL_CURSOR_DEFAULT);return 1;}
        if(event==FL_PUSH && Fl::event_button()==FL_RIGHT_MOUSE) {
            geometry();
            for(auto &b:boxes_) if(b.index>=0 && Fl::event_x()>=origin_x_+b.x*scale_ && Fl::event_x()<origin_x_+(b.x+b.w)*scale_ &&
                Fl::event_y()>=origin_y_+b.y*scale_ && Fl::event_y()<origin_y_+(b.y+b.h)*scale_) {
                auto target=editor_->connections_[b.index].target;
                Fl_Menu_Button menu(Fl::event_x(),Fl::event_y(),0,0);
                menu.add("Open in tab|Remove connection");
                auto choice=menu.popup();
                if(choice==menu.menu()) editor_->owner_->open_connected_map(target);
                else if(choice==menu.menu()+1) {
                    editor_->connections_.erase(editor_->connections_.begin()+b.index);
                    selected_=-1;editor_->modified_=true;editor_->report("Connection removed. Save to apply.");
                    editor_->owner_->update_layout();editor_->owner_->redraw();
                }
                return 1;
            }
            return 0;
        }
        if(event==FL_PUSH && Fl::event_button()==FL_LEFT_MOUSE) {
            geometry(); drag_=0;
            for(size_t i=0;i<editor_->connections_.size();++i) {
                auto &c=editor_->connections_[i]; double a,b,e; span(c,a,b,e); bool hor=horizontal(c);
                for(int end=0;end<2;++end) {
                    double v=end?b:a;
                    double X=origin_x_+(hor?v:e)*scale_,Y=origin_y_+(hor?e:v)*scale_;
                    if(std::abs(Fl::event_x()-X)<=10 && std::abs(Fl::event_y()-Y)<=10) {
                        selected_=int(i); editor_->select(selected_); drag_=end?3:2; return 1;
                    }
                }
            }
            for(auto &b:boxes_) if(b.index>=0 && Fl::event_x()>=origin_x_+b.x*scale_ && Fl::event_x()<=origin_x_+(b.x+b.w)*scale_ &&
                Fl::event_y()>=origin_y_+b.y*scale_ && Fl::event_y()<=origin_y_+(b.y+b.h)*scale_) {
                selected_=b.index; editor_->select(selected_);
                auto &c=editor_->connections_[selected_];
                if(Fl::event_clicks()) { editor_->owner_->open_connected_map(c.target); return 1; }
                drag_=1; start_mouse_=horizontal(c)?Fl::event_x():Fl::event_y();start_offset_=c.offset;return 1;
            }
            return 0;
        }
        if(event==FL_DRAG && drag_ && selected_>=0 && selected_<int(editor_->connections_.size())) {
            auto &c=editor_->connections_[selected_]; auto &m=editor_->project_.maps.at(editor_->name_); auto &t=editor_->project_.maps.at(c.target);
            bool hor=horizontal(c); int source=hor?m.width:m.height,target=hor?t.width:t.height;
            int mouse=hor?Fl::event_x():Fl::event_y();
            int v=int(std::round((mouse-(hor?origin_x_:origin_y_))/scale_));
            if(drag_==1) c.offset=std::clamp(start_offset_+int(std::round((mouse-start_mouse_)/scale_)),1-target,source-1);
            else if(drag_==2) c.offset=std::clamp(v,0,source-1);
            else c.offset=std::clamp(v,1,source)-target;
            editor_->modified_=true; editor_->select(selected_); redraw(); return 1;
        }
        if(event==FL_RELEASE && drag_) {drag_=0;editor_->owner_->update_layout();editor_->owner_->redraw();return 1;}
        return 0;
    }
};
Connection_Editor::Connection_Editor(int x,int y,int w,int h,Main_Window *owner):Fl_Group(x,y,w,h),owner_(owner) {
    box(FL_DOWN_BOX);
    canvas_=new Connection_Canvas(x+6,y+24,w-276,h-30,this);
    auto title=new Fl_Box(x+6,y+2,w-12,20,"Connections: drag maps to align; drag endpoint squares to grow/shrink; double-click to open");
    title->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE); title->labelsize(11);
    int cx=x+w-260;
    direction_=new Fl_Choice(cx+65,y+28,185,24,"Edge");
    direction_->add("north|south|west|east"); direction_->value(0);
    direction_->callback([](Fl_Widget *,void *v) {
        auto e=static_cast<Connection_Editor *>(v);
        for(size_t i=0;i<e->connections_.size();++i) if(e->connections_[i].direction==directions[e->direction_->value()]) {e->select(int(i));return;}
        e->target_->value(-1); e->offset_->value(0);
    },this);
    target_=new Fl_Choice(cx+65,y+58,185,24,"Map");
    offset_=new Fl_Value_Input(cx+65,y+88,185,24,"Offset"); offset_->step(1);
    auto apply=new Fl_Button(cx,y+120,80,25,"Set");
    auto remove=new Fl_Button(cx+85,y+120,80,25,"Remove");
    auto save=new Fl_Button(cx+170,y+120,80,25,"Save");
    apply->callback([](Fl_Widget *,void *v){static_cast<Connection_Editor *>(v)->change();},this);
    remove->callback([](Fl_Widget *,void *v){
        auto e=static_cast<Connection_Editor *>(v); std::string d=directions[e->direction_->value()];
        auto &cs=e->connections_; cs.erase(std::remove_if(cs.begin(),cs.end(),[&](const Island_Connection &c){return c.direction==d;}),cs.end());
        e->modified_=true; e->report("Connection removed. Save to apply."); e->canvas_->redraw();
    },this);
    save->callback([](Fl_Widget *,void *v){static_cast<Connection_Editor *>(v)->save();},this);
    auto reload=new Fl_Button(cx,y+151,250,22,"Reload connections from disk");
    reload->callback([](Fl_Widget *,void *v){
        auto e=static_cast<Connection_Editor *>(v);
        if(e->modified() && fl_choice("Discard unsaved map border / connection changes?","Cancel","Discard",nullptr)!=1)return;
        e->load(e->root_,e->name_);
    },this);
    status_=new Fl_Box(cx,y+178,250,h-180); status_->labelsize(11);status_->align(FL_ALIGN_TOP|FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
    resizable(canvas_); end();
}
void Connection_Editor::report(const std::string &message) {status_->copy_label(message.c_str());if(show_dive_)owner_->redraw();else canvas_->redraw();if(Map_Tabs::instance)Map_Tabs::instance->refresh(owner_);}
void Connection_Editor::load(const std::string &root,const std::string &name) {
    border_=-1;border_modified_=false;
    dive_overlay_.reset();dive_links_.clear();dive_index_=0;
    root_=root; name_=name; modified_=false; event_previews_.clear();previews_.clear(); scaled_previews_.clear(); connections_.clear(); target_->clear();
    std::string error; ready_=project_.load(root_,error) && project_.maps.count(name_);
    if(ready_) {
        connections_=project_.maps.at(name_).connections;
        dive_links_=project_.dive_links(name_);
        ready_=project_.maps.at(name_).width>0 && project_.maps.at(name_).height>0;
        for(auto &entry:project_.maps) if(entry.first!=name_ && entry.second.width>0 && entry.second.height>0)
            target_->add(entry.first.c_str());
    }
    for (auto &c:connections_) if(!project_.maps.count(c.target) || project_.maps.at(c.target).width<=0 || project_.maps.at(c.target).height<=0) {
        error="Connection target dimensions could not be resolved: "+c.target;
        ready_=false;
    }
    if(!error.empty()) ready_=false;
    if(project_.maps.count(name_))border_=project_.maps.at(name_).border;
    if(ready_) {activate();report("Click a map border to add a connection.");}
    else {report(error.empty()?"No supported map attributes/dimensions found.":error);deactivate();}
    if(ready_ && !connections_.empty()) select(0);
    if(!ready_) canvas_->hide();
    canvas_->redraw();
}
void Connection_Editor::select(int i) {
    if(i<0 || i>=int(connections_.size())) return;
    canvas_->selection(i);
    auto &c=connections_[i];
    for(int d=0;d<4;++d) if(c.direction==directions[d]) direction_->value(d);
    for(int t=0;t<target_->size()-1;++t) if(c.target==target_->text(t)) target_->value(t);
    offset_->value(c.offset);
    auto &m=project_.maps.at(name_); auto &t=project_.maps.at(c.target);
    bool hor=c.direction=="north"||c.direction=="south";
    int source=hor?m.width:m.height,target=hor?t.width:t.height;
    int length=std::max(0,std::min(source,c.offset+target)-std::max(0,c.offset));
    report("Span: "+std::to_string(length)+" blocks / max "+std::to_string(std::min(source,target))+
        (modified_?" (unsaved)":"")+"\nLimits use "+(hor?"map widths.":"map heights."));
}
void Connection_Editor::change() {
    if(!ready_ || target_->value()<0) {report("Choose a destination map.");return;}
    auto &t=project_.maps.at(target_->text());auto &m=project_.maps.at(name_);
    std::string d=directions[direction_->value()];bool hor=d=="north"||d=="south";
    int source=hor?m.width:m.height,target=hor?t.width:t.height;
    int offset=std::clamp(int(offset_->value()),1-target,source-1);
    for(size_t i=0;i<connections_.size();++i) if(connections_[i].direction==d) {
        connections_[i]={d,t.name,t.id,offset};modified_=true;select(int(i));canvas_->redraw();owner_->update_layout();owner_->redraw();return;
    }
    connections_.push_back({d,t.name,t.id,offset});modified_=true;select(int(connections_.size()-1));canvas_->redraw();owner_->update_layout();owner_->redraw();
}
bool Connection_Editor::save() {
    if(!modified()) return true;
    std::string error;
    if((modified_ || border_modified_) && !project_.save_connections(name_,connections_,error,border_modified_?border_:-1)) {report(error);fl_alert("%s",error.c_str());return false;}
    if(!project_.save_points(error)){report(error);fl_alert("%s",error.c_str());return false;}
    if(!project_.save_weather(error)){report(error);fl_alert("%s",error.c_str());return false;}
    owner_->load_project_points();
    modified_=false;border_modified_=false;report("Map settings, weather and spawn / flight points saved.");
    return true;
}
void Connection_Editor::add_direction(const std::string &direction) {
    if(!ready_) return;
    for(size_t i=0;i<connections_.size();++i) if(connections_[i].direction==direction) {select(int(i));return;}
    if(fl_choice("Add a %s connection to another map?","Cancel","Choose map",nullptr,direction.c_str())!=1)return;
    Fl_Window dialog(410,120,"Connect map");
    Fl_Choice choice(100,20,290,25,"Destination");
    for(auto &entry:project_.maps) if(entry.first!=name_ && entry.second.width>0 && entry.second.height>0) choice.add(entry.first.c_str());
    choice.value(0);
    Fl_Button cancel(200,75,85,25,"Cancel"), add(295,75,95,25,"Connect");
    bool accepted=false;
    cancel.callback([](Fl_Widget *w,void *){w->window()->hide();});
    add.callback([](Fl_Widget *w,void *v){*static_cast<bool *>(v)=true;w->window()->hide();},&accepted);
    dialog.end();dialog.set_modal();dialog.show();while(dialog.shown()) Fl::wait();
    if(!accepted || !choice.text())return;
    for(int d=0;d<4;++d)if(direction==directions[d])direction_->value(d);
    for(int t=0;t<target_->size()-1;++t)if(std::string(choice.text())==target_->text(t))target_->value(t);
    auto &m=project_.maps.at(name_);auto &n=project_.maps.at(choice.text());
    bool hor=direction=="north"||direction=="south";
    offset_->value(((hor?m.width:m.height)-(hor?n.width:n.height))/2);
    change();
}

Fl_RGB_Image *Connection_Editor::preview(const std::string &name) {
    auto it=previews_.find(name);
    if(it==previews_.end()) it=previews_.emplace(name,std::unique_ptr<Fl_RGB_Image>(owner_->map_preview(name))).first;
    return it->second.get();
}

Fl_Image *Connection_Editor::scaled_preview(const std::string &name,int w,int h) {
    auto image=preview(name);if(!image)return nullptr;
    auto &scaled=scaled_previews_[name];
    if(!scaled || scaled->w()!=w || scaled->h()!=h)scaled.reset(image->copy(w,h));
    return scaled.get();
}

void Connection_Editor::attach_canvas(Fl_Group *parent) {
    parent->add(canvas_);
    canvas_->tooltip("Connections: drag a neighboring map to align; drag seam handles to resize; double-click to open; right-click for options.");
}
void Connection_Editor::invalidate_previews() {
    previews_.clear();scaled_previews_.clear();event_previews_.clear();dive_overlay_.reset();if(show_dive_)owner_->redraw();else canvas_->redraw();
}
void Connection_Editor::invalidate_current_preview() {
    previews_.erase(name_);scaled_previews_.erase(name_);if(show_dive_)owner_->redraw();else canvas_->redraw();
}
void Connection_Editor::layout_canvas() {
    auto mw=owner_; int ms=mw->metatile_size();
    if(ready_ && mw->_map.size()) {
        project_.maps.at(name_).width=mw->_map.width();
        project_.maps.at(name_).height=mw->_map.height();
    }
    int left=0,top=0,right=mw->_map.width(),bottom=mw->_map.height();
    bool border_visible=ready_ && mw->_map.size() && mw->_show_map_border && border_>=0;
    if(border_visible){left=top=-2;right+=2;bottom+=2;}
    bool visible=mw->_show_connections && ready_ && mw->_map.size();
    if(visible)for(auto &p:placements()) {
        left=std::min(left,p.x);top=std::min(top,p.y);right=std::max(right,p.x+p.w);bottom=std::max(bottom,p.y+p.h);
    }
    if(show_dive_ && ready_ && !dive_links_.empty()) {
        auto &link=dive_links_[dive_index_];auto &n=project_.maps.at(link.target);
        left=std::min(left,int(std::floor(-link.dx/2.0)));top=std::min(top,int(std::floor(-link.dy/2.0)));
        right=std::max(right,int(std::ceil(n.width-link.dx/2.0)));bottom=std::max(bottom,int(std::ceil(n.height-link.dy/2.0)));
    }
    int padx=-left*ms,pady=-top*ms;
    auto scroll=mw->_map_scroll;
    scroll->scroll_to(std::max(0,scroll->xposition()+padx-mw->_connection_pad_x),
                      std::max(0,scroll->yposition()+pady-mw->_connection_pad_y));
    mw->_connection_pad_x=padx;mw->_connection_pad_y=pady;
    int x=scroll->x()-scroll->xposition(),y=scroll->y()-scroll->yposition();
    mw->_map_group->position(x+padx,y+pady);
    int w=(right-left+EVENT_MARGIN)*ms,h=(bottom-top+EVENT_MARGIN)*ms;
    canvas_->resize(x,y,w,h);scroll->contents(w,h);
    if(visible || border_visible || (show_dive_ && ready_))canvas_->show();else canvas_->hide();
    scroll->init_sizes();
}

Fl_Widget *Connection_Editor::canvas_widget() { return canvas_; }

bool Connection_Editor::choose_dive() {
    if(dive_links_.empty()) {fl_alert("No supported divemap link was found in this map script.");return false;}
    if(dive_links_.size()>1) {
        Fl_Menu_Button menu(Fl::event_x(),Fl::event_y(),0,0);
        for(auto &link:dive_links_)menu.add((link.target+" ("+std::to_string(link.dx)+", "+std::to_string(link.dy)+")").c_str());
        auto choice=menu.popup();if(!choice)return false;dive_index_=int(choice-menu.menu());
    }
    return true;
}
void Connection_Editor::toggle_dive(bool visible) {
    show_dive_=visible && choose_dive();dive_overlay_.reset();
    layout_canvas();owner_->redraw();
}
void Connection_Editor::open_dive() {
    if(choose_dive())owner_->open_connected_map(dive_links_[dive_index_].target);
}
void Connection_Editor::draw_dive() {
    if(!show_dive_ || dive_links_.empty())return;
    const auto &link=dive_links_[dive_index_];auto source=preview(link.target);if(!source)return;
    int scale=owner_->metatile_size()/METATILE_PX_SIZE;
    int width=source->w()*scale,height=source->h()*scale;
    if(!dive_overlay_ || dive_overlay_->w()!=width || dive_overlay_->h()!=height) {
        auto pixels=new unsigned char[width*height*4];
        auto rgb=reinterpret_cast<const unsigned char *>(source->data()[0]);
        int stride=source->ld()?source->ld():source->w()*source->d();
        for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
            auto p=rgb+(y/scale)*stride+(x/scale)*source->d();int o=(y*width+x)*4;
            for(int c=0;c<3;++c)pixels[o+c]=p[c];pixels[o+3]=128;
        }
        dive_overlay_.reset(new Fl_RGB_Image(pixels,width,height,4));dive_overlay_->alloc_array=1;
    }
    int ms=owner_->metatile_size();
    int x=owner_->_map_group->x()+MAP_MARGIN*ms-link.dx*ms/2;
    int y=owner_->_map_group->y()+MAP_MARGIN*ms-link.dy*ms/2;
    dive_overlay_->draw(x,y);fl_color(FL_CYAN);fl_rect(x,y,width,height);
    std::string label="Dive link: "+link.target+"  (X "+std::to_string(link.dx)+", Y "+std::to_string(link.dy)+")";
    int lx=std::max(x,owner_->_map_scroll->x()+4),ly=std::max(y,owner_->_map_scroll->y()+4);
    fl_font(FL_HELVETICA,12);int lw=int(fl_width(label.c_str()))+12;
    fl_color(fl_rgb_color(20,40,50));fl_rectf(lx,ly,lw,22);fl_color(FL_WHITE);fl_draw(label.c_str(),lx+6,ly+16);
}

void Connection_Editor::print_bounds(int &x,int &y,int &w,int &h,bool borders,bool connected) const {
    int mw=owner_->_map.width(),mh=owner_->_map.height();int left=0,top=0,right=mw,bottom=mh;
    auto maps=placements();if(!connected)maps.erase(std::remove_if(maps.begin(),maps.end(),[](const Placement&p){return p.index!=-1;}),maps.end());
    for(auto &p:maps) {left=std::min(left,p.x);top=std::min(top,p.y);right=std::max(right,p.x+p.w);bottom=std::max(bottom,p.y+p.h);}
    if(borders)for(auto &c:unobstructed_borders(maps)){left=std::min(left,c.x);top=std::min(top,c.y);right=std::max(right,c.x+1);bottom=std::max(bottom,c.y+1);}
    x=left*METATILE_PX_SIZE;y=top*METATILE_PX_SIZE;w=(right-left)*METATILE_PX_SIZE;h=(bottom-top)*METATILE_PX_SIZE;
}
void Connection_Editor::print_connections(int ox,int oy) {
    fl_font(FL_HELVETICA,11);
    for(auto &p:placements()){if(p.index==-1)continue;
        int x=p.x*METATILE_PX_SIZE-ox,y=p.y*METATILE_PX_SIZE-oy,w=p.w*METATILE_PX_SIZE,h=p.h*METATILE_PX_SIZE;
        std::unique_ptr<Fl_RGB_Image> img(owner_->map_preview(p.name,true));if(img)img->draw(x,y);
        if(Config::print_events())draw_events(p.name,x,y,EVENT_PX_SIZE,Config::print_warp_ids(),true);
        if(owner_->_show_connection_borders){fl_color(FL_BLACK);fl_rect(x,y,w,h);}
        if(owner_->_show_connection_names){fl_push_clip(x,y,w,h);fl_color(fl_rgb_color(25,30,38));fl_rectf(x,y+h-30,w,30);fl_color(FL_WHITE);fl_draw(p.name.c_str(),x+2,y+h-30,w-4,30,FL_ALIGN_CENTER);fl_pop_clip();}
    }
}

void Connection_Editor::restore_dive(bool visible) {show_dive_=visible && !dive_links_.empty();dive_overlay_.reset();layout_canvas();}

std::vector<Connection_Editor::Placement> Connection_Editor::placements() const {
    std::vector<Placement> result{{name_,0,0,owner_->_map.width(),owner_->_map.height(),-1}};
    std::set<std::string> seen{name_};
    auto append=[&](const Placement &from,const Island_Connection &c,int index){
        auto it=project_.maps.find(c.target);if(it==project_.maps.end() || !seen.insert(c.target).second)return;
        auto &m=it->second;int x=from.x,y=from.y;
        if(c.direction=="north"){x+=c.offset;y-=m.height;}
        else if(c.direction=="south"){x+=c.offset;y+=from.h;}
        else if(c.direction=="west"){x-=m.width;y+=c.offset;}
        else if(c.direction=="east"){x+=from.w;y+=c.offset;}
        else return;
        result.push_back({c.target,x,y,m.width,m.height,index});
    };
    auto origin=result.front();for(size_t i=0;i<connections_.size();++i)append(origin,connections_[i],int(i));
    if(owner_->_show_indirect_connections){size_t direct=result.size();for(size_t i=1;i<direct;++i){auto from=result[i];for(auto &c:project_.maps.at(from.name).connections)append(from,c,-2);}}
    return result;
}

void Connection_Editor::draw_events(const std::string &name,int x,int y,int cell,bool warp_ids,bool printing) {
    auto draw=[&](const Event *event){event->print_at(x+event->event_x()*cell,y+event->event_y()*cell,cell,warp_ids,owner_,printing?owner_->print_guide_book():owner_->guide_book());};
    auto live=Map_Tabs::instance?Map_Tabs::instance->find_editor(root_,name):nullptr;
    if(live && live->map_events().loaded()) {
        for(size_t i=0;i<live->map_events().size();++i)draw(live->map_events().event(i));
    } else {
        auto it=event_previews_.find(name);
        if(it==event_previews_.end()) {
            auto current=Fl_Group::current();Fl_Group::current(nullptr);
            Map_Events events;events.read_events((root_+"/maps/"+name+".asm").c_str());
            std::vector<std::unique_ptr<Event>> cached;
            for(size_t i=0;i<events.size();++i)cached.emplace_back(events.event(i));
            events.clear();Fl_Group::current(current);
            it=event_previews_.emplace(name,std::move(cached)).first;
        }
        for(auto &event:it->second)draw(event.get());
    }
    auto map=project_.maps.find(name);if(map==project_.maps.end())return;
    fl_font(FL_HELVETICA_BOLD,cell>16?24:14);
    for(auto &point:(live?live->_connections->project().points:project_.points))if(point.map_id==map->second.id){
        int px=x+point.x*cell,py=y+point.y*cell;fl_color(point.fly?FL_CYAN:FL_YELLOW);fl_rect(px,py,cell,cell);
        fl_draw(point.fly?"F":"S",px,py,cell,cell,FL_ALIGN_CENTER);
    }
}

void Connection_Editor::draw_border(int x,int y) {
    if(!ready_ || !owner_->_show_map_border || border_<0 || border_>=int(owner_->_metatileset.size()))return;
    int ms=owner_->metatile_size(),w=owner_->_map.width(),h=owner_->_map.height();
    for(int by=-2;by<h+2;++by)for(int bx=-2;bx<w+2;++bx)if(bx<0 || by<0 || bx>=w || by>=h)
        if(fl_not_clipped(x+bx*ms,y+by*ms,ms,ms))owner_->_metatileset.draw_metatile(x+bx*ms,y+by*ms,uint8_t(border_),ms>METATILE_PX_SIZE,false);
}
void Connection_Editor::edit_border() {
    if(!ready_ || !owner_->_metatileset.size()){fl_alert("Open a project map first.");return;}
    if(border_<0){fl_alert("This map's border uses an unsupported expression. Edit its source directly.");return;}
    Fl_Window dialog(390,240,"Map border block");
    Fl_Value_Input value(120,25,100,28,"Block ID:");value.range(0,owner_->_metatileset.size()-1);value.step(1);value.value(border_);
    struct Preview:Fl_Widget {const Metatileset *tiles;Fl_Value_Input *value;Preview(const Metatileset *t,Fl_Value_Input *v):Fl_Widget(30,75,128,96),tiles(t),value(v){}void draw() override {int id=int(value->value());if(id<0 || id>=int(tiles->size()))return;for(int yy=0;yy<3;++yy)for(int xx=0;xx<4;++xx)tiles->draw_metatile(x()+xx*32,y()+yy*32,id,false,false);}} preview(&owner_->_metatileset,&value);
    value.callback([](Fl_Widget*,void*p){static_cast<Fl_Widget*>(p)->redraw();},&preview);value.when(FL_WHEN_CHANGED);
    Fl_Button selected(180,95,185,28,"Use selected block");
    struct State{Main_Window *owner;Fl_Value_Input *value;Fl_Widget *preview;}state{owner_,&value,&preview};
    selected.callback([](Fl_Widget*,void*p){auto &s=*static_cast<State*>(p);if(s.owner->_selected){s.value->value(s.owner->_selected->id());s.preview->redraw();}},&state);
    Fl_Box note(20,175,350,22,"Preview extends two blocks beyond the map.");note.labelsize(12);
    Fl_Button cancel(180,205,90,28,"Cancel"),ok(280,205,90,28,"OK");bool accepted=false;
    cancel.callback([](Fl_Widget*w,void*){w->window()->hide();});ok.callback([](Fl_Widget*w,void*p){*static_cast<bool*>(p)=true;w->window()->hide();},&accepted);
    dialog.end();dialog.set_modal();dialog.show();while(dialog.shown())Fl::wait();
    if(accepted && value.value()>=0 && value.value()<owner_->_metatileset.size()){
        border_=int(value.value());border_modified_=border_!=project_.maps.at(name_).border;
        owner_->update_layout();owner_->redraw();report("Border block updated. Save to apply.");
    }
}

std::vector<Connection_Editor::Border_Cell> Connection_Editor::unobstructed_borders(const std::vector<Placement>&maps) {
    std::map<std::pair<int,int>,std::pair<int,std::string>> cells;
    for(auto &p:maps)for(int y=p.y-2;y<p.y+p.h+2;++y)for(int x=p.x-2;x<p.x+p.w+2;++x){
        if(x>=p.x && x<p.x+p.w && y>=p.y && y<p.y+p.h)continue;
        bool occupied=false;for(auto &m:maps)if(x>=m.x && x<m.x+m.w && y>=m.y && y<m.y+m.h){occupied=true;break;}
        if(!occupied){auto &cell=cells[{x,y}];++cell.first;cell.second=p.name;}
    }
    std::vector<Border_Cell> result;for(auto &c:cells)if(c.second.first==1)result.push_back({c.first.first,c.first.second,c.second.second});return result;
}
void Connection_Editor::print_borders(int ox,int oy,bool connected) {
    fl_font(FL_HELVETICA,12);
    auto maps=placements();if(!connected)maps.erase(std::remove_if(maps.begin(),maps.end(),[](const Placement&p){return p.index!=-1;}),maps.end());
    std::map<std::string,std::unique_ptr<Fl_RGB_Image>> images;
    for(auto &p:maps){int block=p.name==name_?border_:project_.maps.at(p.name).border;if(auto live=Map_Tabs::instance?Map_Tabs::instance->find_editor(root_,p.name):nullptr)block=live->_connections->border_block();if(block>=0)images[p.name].reset(owner_->map_preview(p.name,true,block));}
    for(auto &c:unobstructed_borders(maps)){auto &image=images[c.name];if(image)image->draw(c.x*METATILE_PX_SIZE-ox,c.y*METATILE_PX_SIZE-oy);}
}

void Connection_Editor::edit_weather() {
    std::string error;std::pair<std::string,std::string> value;if(!project_.weather_for(name_,value,error)){fl_alert("%s",error.c_str());return;}
    auto types=project_.weather_types();if(types.empty()){fl_alert("No overworld weather constants found.");return;}
    Fl_Window dialog(560,250,"Map weather");
    Fl_Check_Button automatic(20,15,520,28,"Automatic (use the game's default weather)");automatic.value(value.first.empty());
    Dropdown day(210,60,325,28,"Daytime (Morn/Day/Eve):"),night(210,100,325,28,"Nighttime:");
    for(auto &type:types){auto label=type.substr(11);for(char &c:label)if(c=='_')c=' ';day.add(label.c_str());night.add(label.c_str());}
    day.value(0);night.value(0);for(size_t i=0;i<types.size();++i){if(types[i]==value.first)day.value(int(i));if(types[i]==value.second)night.value(int(i));}
    struct State{Fl_Choice *day,*night;}state{&day,&night};automatic.callback([](Fl_Widget*w,void*p){auto s=static_cast<State*>(p);if(static_cast<Fl_Check_Button*>(w)->value()){s->day->deactivate();s->night->deactivate();}else{s->day->activate();s->night->activate();}},&state);automatic.do_callback();
    Fl_Box note(20,140,520,55,"NONE forces clear weather. Game rules still apply:\nunderwater stays clear; fog needs IN_FOG; stars need a route at night.");note.labelsize(12);
    Fl_Button cancel(340,210,90,28,"Cancel"),ok(440,210,90,28,"OK");bool accepted=false;cancel.callback([](Fl_Widget*w,void*){w->window()->hide();});ok.callback([](Fl_Widget*w,void*p){*static_cast<bool*>(p)=true;w->window()->hide();},&accepted);
    dialog.end();dialog.set_modal();dialog.show();while(dialog.shown())Fl::wait();if(!accepted)return;
    if(!project_.set_weather(name_,automatic.value()?"":types[day.value()],automatic.value()?"":types[night.value()],error)){fl_alert("%s",error.c_str());return;}report("Map weather updated. Save to apply in game.");owner_->redraw();
}
