#include "map-tabs.h"
#include "main-window.h"
#include "version.h"
#include <FL/filename.H>
#include <algorithm>
#include <filesystem>
#include <cctype>

static std::string map_path_key(const char *filename) {
    char absolute[FL_PATH_MAX] = {};
    fl_filename_absolute(absolute, filename);
    std::error_code ec;
    auto canonical = std::filesystem::weakly_canonical(absolute, ec);
    std::string key = !ec && !canonical.empty() ? canonical.string() : absolute;
#ifdef _WIN32
    // MinGW cannot canonicalize some UNC shares. Never compare failed results.
    std::replace(key.begin(), key.end(), '\\', '/');
    std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return std::tolower(c); });
#endif
    return key;
}

#include <FL/Fl_Pixmap.H>
#include <FL/Fl_RGB_Image.H>
#include "app.xpm"

Map_Tabs *Map_Tabs::instance = nullptr;
Map_Tabs::Map_Tabs(int x, int y, int w, int h) : Fl_Double_Window(x,y,w,h,PROGRAM_NAME) {
    instance = this;
    Fl_Pixmap pixmap(APP_XPM);
    Fl_RGB_Image image(&pixmap);
    icon(&image);
    tabs_ = new Fl_Tabs(0,0,w,h);
    tabs_->end();
    tabs_->callback([](Fl_Widget *w, void *) {
        auto group = static_cast<Fl_Tabs *>(w)->value();
        if (group) for(auto editor:instance->editors_) if(editor->parent()==group) instance->activate_editor(editor);
    });
    begin();
    close_button_=new Fl_Button(w-28,0,28,26,"x");
    close_button_->tooltip("Close current map (Ctrl+W)");
    close_button_->callback([](Fl_Widget *w,void *) {
        if(instance->active_) Main_Window::close_cb(w,instance->active_);
    });
    end();
    resizable(tabs_);
    size_range(800,650);
    callback([](Fl_Widget *, void *) {
        if (!instance->editors_.empty())
            Main_Window::exit_cb(nullptr, instance->active_);
    });
}
Main_Window *Map_Tabs::add_editor() {
    tabs_->begin();
    auto page = new Fl_Group(0,28,w(),h()-28,"New map");
    auto editor = new Main_Window(0,28,w(),h()-28);
    editor->end();
    page->end();
    page->resizable(editor);
    tabs_->end();
    end();
    editors_.push_back(editor);
    editor->apply_view_settings();
    if(!active_) active_=editor;
    tabs_->value(page);
    editor->show();
    return editor;
}
void Map_Tabs::open(Main_Window *source, const char *directory, const char *filename) {
    if(active_) active_->_palette_state=Color::snapshot();
    if (filename) {
        auto path = map_path_key(filename);
        for (auto editor : editors_) {
            if (!editor->_blk_file.empty() &&
                map_path_key(editor->_blk_file.c_str()) == path) {
                activate_editor(editor);
                redraw();
                return;
            }
        }
    }
    auto editor = source->_map.size() ? add_editor() : source;
    editor->load_map(directory,filename);
    editor->_palette_state=Color::snapshot();
    active_=nullptr;
    activate_editor(editor);
    if (!editor->_map.size() && editor != source) {
        auto page = editor->parent();
        editors_.erase(std::remove(editors_.begin(),editors_.end(),editor),editors_.end());
        // Hide native child windows while their top-level parent is still attached.
        editor->hide();
        page->hide();
        tabs_->remove(page);
        Fl::delete_widget(page);
        activate_editor(source);
    }
    refresh(source);
}
void Map_Tabs::refresh(Main_Window *) {
    bool changed=false;
    for (auto editor : editors_) {
        std::string title = editor->_blk_file.empty() ? "New map" : fl_filename_name(editor->_blk_file.c_str());
        if (editor->unsaved()) title += " *";
        if (title != editor->parent()->label()) { editor->parent()->copy_label(title.c_str()); changed=true; }
    }
    if(changed) redraw();
}
void Map_Tabs::close(Main_Window *editor) {
    if (editors_.size() < 2) { refresh(editor); return; }
    auto page = editor->parent();
    editors_.erase(std::remove(editors_.begin(),editors_.end(),editor),editors_.end());
    // Windows needs the top-level parent while releasing the child window.
    editor->hide();
    page->hide();
    tabs_->remove(page);
    activate_editor(editors_.back());
    Fl::delete_widget(page);
    redraw();
}
bool Map_Tabs::confirm_exit() {
    for (auto editor : editors_) {
        if (!editor->unsaved()) continue;
        activate_editor(editor);
        editor->_unsaved_dialog->message(std::string(editor->modified_filename()) + " has unsaved changes!\n\nExit and discard these changes?");
        editor->_unsaved_dialog->show(editor);
        if (editor->_unsaved_dialog->canceled()) return false;
    }
    return true;
}

void Map_Tabs::activate_editor(Main_Window *editor) {
    if(active_ && active_!=editor) active_->_palette_state=Color::snapshot();
    active_=editor;
    Color::restore(editor->_palette_state);
    editor->apply_view_settings();
    Config::allow_512_tiles(editor->allow_512_tiles());
    Config::arrange_0_before_1(editor->arrange_0_before_1());
    if(fullscreen_active()) editor->_full_screen_mi->set(); else editor->_full_screen_mi->clear();
    editor->_connections->invalidate_previews();
    tabs_->value(editor->parent());
    for(auto tab:editors_)tab->sync_weather_preview();
    redraw();
}

void Map_Tabs::resize(int x,int y,int w,int h) {
    Fl_Double_Window::resize(x,y,w,h);
    close_button_->resize(w-28,0,28,26);
}

Main_Window *Map_Tabs::find_editor(const std::string &root,const std::string &name) const {for(auto e:editors_)if(e->_directory==root && e->_connections->map_name()==name)return e;return nullptr;}
