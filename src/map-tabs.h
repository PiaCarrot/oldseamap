#ifndef MAP_TABS_H
#define MAP_TABS_H
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Button.H>
#include <vector>
#include <string>
class Main_Window;
// Each tab owns a complete editor, including its undo history and unsaved assets.
class Map_Tabs : public Fl_Double_Window {
    friend class Editor_Test;
    Fl_Tabs *tabs_;
    Fl_Button *close_button_;
    Main_Window *active_ = nullptr;
    void activate_editor(Main_Window *editor);
    std::vector<Main_Window *> editors_;
public:
    Map_Tabs(int x, int y, int w, int h);
    Main_Window *add_editor();
    Main_Window *find_editor(const std::string &root,const std::string &name) const;
    void resize(int x,int y,int w,int h) override;
    void open(Main_Window *source, const char *directory, const char *filename);
    void refresh(Main_Window *editor);
    void close(Main_Window *editor);
    bool confirm_exit();
    static Map_Tabs *instance;
};
#endif
