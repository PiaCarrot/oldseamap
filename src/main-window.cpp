#include <cstdlib>
#include <queue>
#include <utility>
#include <cmath>

#pragma warning(push, 0)
#include <FL/Fl.H>
#include <FL/Fl_Overlay_Window.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Toggle_Button.H>
#include <FL/Fl_Multi_Label.H>
#include <FL/Fl_Copy_Surface.H>
#include <FL/Fl_Image_Surface.H>
#pragma warning(pop)

#include "version.h"
#include "utils.h"
#include "themes.h"
#include "image.h"
#include "widgets.h"
#include "modal-dialog.h"
#include "option-dialogs.h"
#include "tileset.h"
#include "metatileset.h"
#include "preferences.h"
#include "config.h"
#include "main-window.h"
#include "navel-cable.h"
#include "map-tabs.h"
#include "image.h"
#include "colors.h"
#include "icons.h"

#ifdef _WIN32
#include "resource.h"
#else
#include <unistd.h>
#include <X11/xpm.h>
#include "app-icon.xpm"
#endif

namespace {
class Item_Ball_Button : public Toolbar_Toggle_Button {
public:
    Item_Ball_Button():Toolbar_Toggle_Button(0,0,24,24) {}
    void draw() override {
        Toolbar_Toggle_Button::draw();int cx=x()+4,cy=y()+4;
        fl_color(FL_WHITE);fl_pie(cx,cy,16,16,180,360);
        fl_color(fl_rgb_color(220,40,40));fl_pie(cx,cy,16,16,0,180);
        fl_color(FL_BLACK);fl_arc(cx,cy,16,16,0,360);fl_line(cx,cy+8,cx+15,cy+8);
        fl_color(FL_WHITE);fl_pie(cx+5,cy+5,6,6,0,360);fl_color(FL_BLACK);fl_arc(cx+5,cy+5,6,6,0,360);
    }
};
}

Main_Window::Main_Window(int x, int y, int w, int h, const char *) : Fl_Overlay_Window(x, y, w, h, PROGRAM_NAME),
	_directory(), _blk_file(), _asm_file(), _recent(), _metatileset(), _map(), _map_events(), _status_event_x(INT_MIN),
	_status_event_y(INT_MIN), _metatile_buttons(), _clipboard(0), _wx(x), _wy(y), _ww(w), _wh(h) {
	// Get global configs
	Mode mode_config = (Mode)Preferences::get("mode", (int)Mode::BLOCKS);
	mode(mode_config);

	Roof_Palettes roof_palettes_config = (Roof_Palettes)Preferences::get("roof-palettes", (int)Roof_Palettes::ROOF_DAY_NITE);
	_roof_palettes = roof_palettes_config;

	int grid_config = Preferences::get("grid", 1);
	int rulers_config = Preferences::get("rulers", 0);
	int zoom_config = Preferences::get("zoom", 0);
	int ids_config = Preferences::get("ids", 0);
	int hex_config = Preferences::get("hex", 0);
	int show_priority_config = Preferences::get("priority", 1);
	int gameboy_screen_config = Preferences::get("gameboy", 0);
	int show_events_config = Preferences::get("event", 1);
	int show_warp_ids_config = Preferences::get("warp-ids", 1);
	Palettes palettes_config = Palettes::DAY;

	int allow_512_tiles_config = Preferences::get("all512", 0);
	int arrange_0_before_1_config = Preferences::get("swap01", 0);
	int drag_and_drop_config = Preferences::get("drag", 1);
	Config::allow_512_tiles(!!allow_512_tiles_config);
	Config::arrange_0_before_1(!!arrange_0_before_1_config);
	Config::drag_and_drop(!!drag_and_drop_config);

	int print_grid_config = Preferences::get("print-grid", 0);
	int print_ids_config = Preferences::get("print-ids", 0);
	int print_priority_config = Preferences::get("print-priority", 0);
	int print_events_config = Preferences::get("print-events", 0);
	int print_warp_ids_config = Preferences::get("print-warp-ids", 0);
	Config::print_grid(!!print_grid_config);
	Config::print_ids(!!print_ids_config);
	Config::print_priority(!!print_priority_config);
	Config::print_events(!!print_events_config);
	Config::print_warp_ids(!!print_warp_ids_config);

	int auto_events_config = Preferences::get("events", 1);
	int special_palettes_config = Preferences::get("special", 1);
	int roof_colors_config = Preferences::get("roofs", 1);

	size_t overworld_map_size_config = Preferences::get("overworld-map", 1300);
	Config::overworld_map_size(overworld_map_size_config);

	for (int i = 0; i < NUM_RECENT; i++) {
		_recent[i] = Preferences::get_string(Fl_Preferences::Name("recent%d", i));
	}

	int transparent = Preferences::get("transparent", 0);
	int fullscreen = Preferences::get("fullscreen", 0);

	// Populate window

	int wx = 0, wy = 0, ww = w, wh = h;

	// Initialize menu bar
	_menu_bar = new Fl_Menu_Bar(wx, wy, w, 21);
	wy += _menu_bar->h();
	wh -= _menu_bar->h();

	// Toolbar
	_toolbar = new Toolbar(wx, wy, w, 26);
	wy += _toolbar->h();
	wh -= _toolbar->h();
	_new_tb = new Toolbar_Button(0, 0, 24, 24);
	_open_tb = new Toolbar_Button(0, 0, 24, 24);
	_load_event_script_tb = new Toolbar_Button(0, 0, 24, 24);
	_reload_event_script_tb = new Toolbar_Button(0, 0, 24, 24);
	_save_tb = new Toolbar_Button(0, 0, 24, 24);
	new Fl_Box(0, 0, 2, 24); new Spacer(0, 0, 2, 24); new Fl_Box(0, 0, 2, 24);
	_print_tb = new Toolbar_Button(0, 0, 24, 24);
	new Fl_Box(0, 0, 2, 24); new Spacer(0, 0, 2, 24); new Fl_Box(0, 0, 2, 24);
	_undo_tb = new Toolbar_Button(0, 0, 24, 24);
	_redo_tb = new Toolbar_Button(0, 0, 24, 24);
	new Fl_Box(0, 0, 2, 24); new Spacer(0, 0, 2, 24); new Fl_Box(0, 0, 2, 24);
	_grid_tb = new Toolbar_Toggle_Button(0, 0, 24, 24);
	_rulers_tb = new Toolbar_Toggle_Button(0, 0, 24, 24);
	_zoom_tb = new Toolbar_Toggle_Button(0, 0, 24, 24);
	_ids_tb = new Toolbar_Toggle_Button(0, 0, 24, 24);
	_hex_tb = new Toolbar_Toggle_Button(0, 0, 24, 24);
	_show_priority_tb = new Toolbar_Toggle_Button(0, 0, 24, 24);
	_gameboy_screen_tb = new Toolbar_Toggle_Button(0, 0, 24, 24);
	_show_events_tb = new Toolbar_Toggle_Button(0, 0, 24, 24);
	_show_warp_ids_tb = new Toolbar_Toggle_Button(0, 0, 24, 24);
	new Fl_Box(0, 0, 2, 24); new Spacer(0, 0, 2, 24); new Fl_Box(0, 0, 2, 24);
	_blocks_mode_tb = new Toolbar_Radio_Button(0, 0, 24, 24);
	_events_mode_tb = new Toolbar_Radio_Button(0, 0, 24, 24);
    _item_ball_tb = new Item_Ball_Button();
    _item_ball_tb->tooltip("Place selected item event: click a map tile (Esc cancels)");
    _item_ball_tb->callback((Fl_Callback *)item_ball_cb,this);
    _item_placement_kind=new Dropdown(0,0,112,22);
    _item_placement_kind->add("Item ball|Hidden item|Dig spot|Signpost|NPC|Pokemon|Berry tree|Depths|Sky|Trainer|Warp|Mysterious shell|Shell Dig spot");_item_placement_kind->value(0);_item_placement_kind->open_below(true);
    _item_placement_kind->tooltip("Choose the kind of item event to place");
    _item_placement_kind->callback([](Fl_Widget *,void *v){auto mw=static_cast<Main_Window *>(v);if(mw->_map_events.loaded()){mw->_item_ball_tb->value(1);item_ball_cb(nullptr,mw);}},this);
	new Fl_Box(0, 0, 2, 24); new Spacer(0, 0, 2, 24); new Fl_Box(0, 0, 2, 24);
	new Label(0, 0, text_width("Palettes:", 3), 24, "Palettes:");
	_palettes = new Dropdown(0, 0, text_width("Afternoon", 3) + 24, 22);
    _palettes->open_below(true);
	new Fl_Box(0, 0, 4, 24);
	_load_palettes_tb = new Toolbar_Button(0, 0, 24, 24);
	_edit_current_palettes_tb = new Toolbar_Button(0, 0, 24, 24);
	new Fl_Box(0, 0, 2, 24); new Spacer(0, 0, 2, 24); new Fl_Box(0, 0, 2, 24);
	_add_sub_tb = new Toolbar_Button(0, 0, 24, 24);
	_resize_tb = new Toolbar_Button(0, 0, 24, 24);
	new Fl_Box(0, 0, 2, 24); new Spacer(0, 0, 2, 24); new Fl_Box(0, 0, 2, 24);
	_change_tileset_tb = new Toolbar_Button(0, 0, 24, 24);
	_edit_tileset_tb = new Toolbar_Button(0, 0, 24, 24);
	new Fl_Box(0, 0, 2, 24); new Spacer(0, 0, 2, 24); new Fl_Box(0, 0, 2, 24);
	_change_roof_tb = new Toolbar_Button(0, 0, 24, 24);
	_edit_roof_tb = new Toolbar_Button(0, 0, 24, 24);
	_toolbar->end();
	begin();

	// Status bar
	_status_bar = new Toolbar(wx, h-23, w, 23);
	wh -= _status_bar->h();
	_metatile_count = new Label(0, 0, text_width("Blocks: 999", 8), 21, "");
	new Spacer(0, 0, 2, 21);
	_map_dimensions = new Label(0, 0, text_width("Map: 999 x 999", 8), 21, "");
	new Spacer(0, 0, 2, 21);
	_hover_id = new Label(0, 0, text_width("ID: $99", 8), 21, "");
	new Spacer(0, 0, 2, 21);
	_hover_xy = new Label(0, 0, text_width("X/Y ($99, $99)", 8), 21, "");
	new Spacer(0, 0, 2, 21);
	_hover_event = new Label(0, 0, text_width("Event: X/Y ($999, $999)", 8), 21, "");
	_status_bar->end();
	begin();

    _connections = new Connection_Editor(0, h-263, w, 240, this);
    _connections->hide();
    begin();
	// Sidebar
	int sw = METATILE_PX_SIZE * (zoom_config ? ZOOM_FACTOR : 1) * METATILES_PER_ROW + Fl::scrollbar_size();
	_sidebar = new Workspace(wx, wy, sw, wh);
	wx += _sidebar->w();
	ww -= _sidebar->w();
	_sidebar->type(Fl_Scroll::VERTICAL_ALWAYS);
	_sidebar->end();
	begin();

	// Rulers
	int rs = Fl::scrollbar_size();
	_hor_ruler = new Ruler(wx+rs, wy, ww-rs, rs);
	_ver_ruler = new Ruler(wx, wy+rs, rs, wh-rs);
	_corner_ruler = new Ruler(wx, wy, rs, rs);
	if (rulers_config) {
		wx += _ver_ruler->w();
		ww -= _ver_ruler->w();
		wy += _hor_ruler->h();
		wh -= _hor_ruler->h();
	}

	// Map
	_map_scroll = new Workspace(wx, wy, ww, wh);
	_map_scroll->type(Fl_Scroll::BOTH);
	_map_group = new Fl_Group(wx, wy, 0, 0);
	_map_group->end();
    _connections->attach_canvas(_map_scroll);
	begin();

	// Dialogs
	_new_dir_chooser = new Directory_Chooser(Fl_Native_File_Chooser::BROWSE_DIRECTORY);
	_blk_open_chooser = new Fl_Native_File_Chooser(Fl_Native_File_Chooser::BROWSE_FILE);
	_blk_save_chooser = new Fl_Native_File_Chooser(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
	_pal_load_chooser = new Fl_Native_File_Chooser(Fl_Native_File_Chooser::BROWSE_FILE);
	_pal_save_chooser = new Fl_Native_File_Chooser(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
	_roof_chooser = new Fl_Native_File_Chooser(Fl_Native_File_Chooser::BROWSE_FILE);
	_asm_chooser = new Fl_Native_File_Chooser(Fl_Native_File_Chooser::BROWSE_FILE);
	_png_chooser = new Fl_Native_File_Chooser(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
	_error_dialog = new Modal_Dialog(this, "Error", Modal_Dialog::Icon::ERROR_ICON);
	_warning_dialog = new Modal_Dialog(this, "Warning", Modal_Dialog::Icon::WARNING_ICON);
	_success_dialog = new Modal_Dialog(this, "Success", Modal_Dialog::Icon::SUCCESS_ICON);
	_unsaved_dialog = new Modal_Dialog(this, "Warning", Modal_Dialog::Icon::WARNING_ICON, true);
	_about_dialog = new Modal_Dialog(this, "About " PROGRAM_NAME, Modal_Dialog::Icon::APP_ICON);
	_map_options_dialog = new Map_Options_Dialog("Map Options");
	_tileset_options_dialog = new Tileset_Options_Dialog("Change Tileset", _map_options_dialog);
	_roof_options_dialog = new Roof_Options_Dialog("Change Roof", _map_options_dialog);
	_event_options_dialog = new Event_Options_Dialog("Edit Event");
	_print_options_dialog = new Print_Options_Dialog("Print Options");
	_resize_dialog = new Resize_Dialog("Resize Map");
	_add_sub_dialog = new Add_Sub_Dialog("Resize Blockset");
	_overworld_map_size_dialog = new Overworld_Map_Size_Dialog("Overworld Map Size");
	_help_window = new Help_Window(48, 48, 700, 500, PROGRAM_NAME " Help");
	_block_window = new Block_Window(48, 48);
	_tileset_window = new Tileset_Window(48, 48);
	_roof_window = new Roof_Window(48, 48);
	_palette_window = new Palette_Window(48, 48);

	// Drag-and-drop receiver
	_dnd_receiver = new DnD_Receiver(0, 0, 0, 0);
	_dnd_receiver->callback((Fl_Callback *)drag_and_drop_cb);
	_dnd_receiver->user_data(this);

	// Configure window
	box(OS_BG_BOX);
	size_range(335, 262);
	resizable(_map_scroll);
	callback((Fl_Callback *)exit_cb, this);
	xclass(PROGRAM_NAME);

	// Configure window icon
#ifdef _WIN32
	icon((const void *)LoadIcon(fl_display, MAKEINTRESOURCE(IDI_ICON1)));
#else
	fl_open_display();
	XpmCreatePixmapFromData(fl_display, DefaultRootWindow(fl_display), (char **)&APP_ICON_XPM, &_icon_pixmap, &_icon_mask, NULL);
	icon((const void *)_icon_pixmap);
#endif

	// Configure rulers
	_hor_ruler->direction(Ruler::Direction::HORIZONTAL);
	_ver_ruler->direction(Ruler::Direction::VERTICAL);
	_corner_ruler->direction(Ruler::Direction::CORNER);
	_hor_ruler->user_data(this);
	_ver_ruler->user_data(this);
	_corner_ruler->user_data(this);
	if (!rulers_config) {
		_hor_ruler->hide();
		_ver_ruler->hide();
		_corner_ruler->hide();
	}

	// Configure workspaces
	_map_scroll->dnd_receiver(_dnd_receiver);
	_map_scroll->add_correlate(_hor_ruler);
	_map_scroll->add_correlate(_ver_ruler);
	_map_scroll->add_correlate(_corner_ruler);
	_map_scroll->resizable(NULL);
	_map_group->resizable(NULL);
	_map_group->clip_children(1);

	// Configure menu bar
	_menu_bar->box(OS_PANEL_THIN_UP_BOX);
	_menu_bar->down_box(FL_FLAT_BOX);

	// Configure menu bar items
	Fl_Menu_Item menu_items[] = {
		// label, shortcut, callback, data, flags
		OS_SUBMENU("&File"),
		OS_MENU_ITEM("&New...", FL_COMMAND + 'n', (Fl_Callback *)new_cb, this, 0),
		OS_MENU_ITEM("&Open...", FL_COMMAND + 'o', (Fl_Callback *)open_cb, this, 0),
		OS_MENU_ITEM("Open Recent", 0, NULL, NULL, FL_SUBMENU | FL_MENU_DIVIDER),
		// NUM_RECENT items with callback open_recent_cb
		OS_NULL_MENU_ITEM(FL_ALT + '1', (Fl_Callback *)open_recent_cb, this, 0),
		OS_NULL_MENU_ITEM(FL_ALT + '2', (Fl_Callback *)open_recent_cb, this, 0),
		OS_NULL_MENU_ITEM(FL_ALT + '3', (Fl_Callback *)open_recent_cb, this, 0),
		OS_NULL_MENU_ITEM(FL_ALT + '4', (Fl_Callback *)open_recent_cb, this, 0),
		OS_NULL_MENU_ITEM(FL_ALT + '5', (Fl_Callback *)open_recent_cb, this, 0),
		OS_NULL_MENU_ITEM(FL_ALT + '6', (Fl_Callback *)open_recent_cb, this, 0),
		OS_NULL_MENU_ITEM(FL_ALT + '7', (Fl_Callback *)open_recent_cb, this, 0),
		OS_NULL_MENU_ITEM(FL_ALT + '8', (Fl_Callback *)open_recent_cb, this, 0),
		OS_NULL_MENU_ITEM(FL_ALT + '9', (Fl_Callback *)open_recent_cb, this, 0),
		OS_NULL_MENU_ITEM(FL_ALT + '0', (Fl_Callback *)open_recent_cb, this, 0),
		OS_MENU_ITEM("Clear &Recent", 0, (Fl_Callback *)clear_recent_cb, this, 0),
		{},
		OS_MENU_ITEM("&Close", FL_COMMAND + 'w', (Fl_Callback *)close_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("&Save", FL_COMMAND + 's', (Fl_Callback *)save_cb, this, 0),
		OS_MENU_ITEM("Save &As...", FL_COMMAND + 'S', (Fl_Callback *)save_as_cb, this, 0),
		OS_MENU_ITEM("Save &Map", 0, (Fl_Callback *)save_map_cb, this, 0),
		OS_MENU_ITEM("Save &Blockset", 0, (Fl_Callback *)save_metatiles_cb, this, 0),
		OS_MENU_ITEM("Save &Tileset", 0, (Fl_Callback *)save_tileset_cb, this, 0),
		OS_MENU_ITEM("Save &Roof", 0, (Fl_Callback *)save_roof_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("&Print...", FL_COMMAND + 'p', (Fl_Callback *)print_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("E&xit", FL_ALT + FL_F + 4, (Fl_Callback *)exit_cb, this, 0),
		{},
		OS_SUBMENU("&Data"),
        OS_MENU_ITEM("Map weather...", 0, (Fl_Callback *)edit_weather_cb, this, 0),
        OS_MENU_ITEM("Map border block...", 0, (Fl_Callback *)edit_border_cb, this, 0),
		OS_MENU_ITEM("Load &Event Script...", FL_COMMAND + 'a', (Fl_Callback *)load_event_script_cb, this, 0),
		OS_MENU_ITEM("Save E&vent Script", FL_COMMAND + 'A', (Fl_Callback *)save_event_script_cb, this, 0),
		OS_MENU_ITEM("V&iew Event Script", FL_COMMAND + 'u', (Fl_Callback *)view_event_script_cb, this, 0),
		OS_MENU_ITEM("Reloa&d Event Script", FL_COMMAND + 'r', (Fl_Callback *)reload_event_script_cb, this, 0),
		OS_MENU_ITEM("&Unload Event Script", FL_COMMAND + 'W', (Fl_Callback *)unload_event_script_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("Load &Palettes...", FL_COMMAND + 'l', (Fl_Callback *)load_palettes_cb, this, 0),
		OS_MENU_ITEM("Export Pa&lettes...", 0, (Fl_Callback *)export_palettes_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("Load Roo&f Colors", 0, (Fl_Callback *)load_roof_colors_cb, this, 0),
		{},
		OS_SUBMENU("&Edit"),
		OS_MENU_ITEM("&Undo", FL_COMMAND + 'z', (Fl_Callback *)undo_cb, this, 0),
		OS_MENU_ITEM("&Redo", FL_COMMAND + 'y', (Fl_Callback *)redo_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("&Copy Block", FL_COMMAND + 'c', (Fl_Callback *)copy_metatile_cb, this, 0),
		OS_MENU_ITEM("&Paste Block", FL_COMMAND + 'v', (Fl_Callback *)paste_metatile_cb, this, 0),
		OS_MENU_ITEM("S&wap Block", FL_COMMAND + 'x', (Fl_Callback *)swap_metatiles_cb, this, 0),
		{},
		OS_SUBMENU("&View"),
        OS_MENU_ITEM("Map border blocks", 0, (Fl_Callback *)map_border_cb, this, FL_MENU_TOGGLE | FL_MENU_VALUE),
        OS_MENU_ITEM("Guide Book", 0, (Fl_Callback *)guide_book_cb, this, FL_MENU_TOGGLE),
        OS_MENU_ITEM("Show warps", 0, (Fl_Callback *)warps_visible_cb, this, FL_MENU_TOGGLE | FL_MENU_VALUE),
        OS_MENU_ITEM("Show trigger events", 0, (Fl_Callback *)triggers_visible_cb, this, FL_MENU_TOGGLE | FL_MENU_VALUE),
        OS_MENU_ITEM("Show signposts", 0, (Fl_Callback *)signposts_visible_cb, this, FL_MENU_TOGGLE | FL_MENU_VALUE),
        OS_MENU_ITEM("Dive map overlay", 0, (Fl_Callback *)dive_cb, this, FL_MENU_TOGGLE),
        OS_MENU_ITEM("Open linked Dive map", 0, (Fl_Callback *)open_dive_cb, this, 0),
        OS_MENU_ITEM("Object sprites", 0, (Fl_Callback *)object_sprites_cb, this, FL_MENU_TOGGLE | FL_MENU_VALUE),
        OS_MENU_ITEM("Map connections", 0, (Fl_Callback *)connections_cb, this, FL_MENU_TOGGLE | FL_MENU_VALUE),
        OS_MENU_ITEM("Connections of connections", 0, (Fl_Callback *)indirect_connections_cb, this, FL_MENU_TOGGLE),
        OS_MENU_ITEM("Connection map names", 0, (Fl_Callback *)connection_names_cb, this, FL_MENU_TOGGLE | FL_MENU_VALUE),
        OS_MENU_ITEM("Connection borders", 0, (Fl_Callback *)connection_borders_cb, this, FL_MENU_TOGGLE | FL_MENU_VALUE),
		OS_MENU_ITEM("&Theme", 0, NULL, NULL, FL_SUBMENU | FL_MENU_DIVIDER),
		OS_MENU_ITEM("&Classic", 0, (Fl_Callback *)classic_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::CLASSIC ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Aero", 0, (Fl_Callback *)aero_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::AERO ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Metro", 0, (Fl_Callback *)metro_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::METRO ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("A&qua", 0, (Fl_Callback *)aqua_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::AQUA ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Greybird", 0, (Fl_Callback *)greybird_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::GREYBIRD ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Ocean", 0, (Fl_Callback *)ocean_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::OCEAN ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Blue", 0, (Fl_Callback *)blue_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::BLUE ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Oli&ve", 0, (Fl_Callback *)olive_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::OLIVE ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Rose Gold", 0, (Fl_Callback *)rose_gold_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::ROSE_GOLD ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Dark", 0, (Fl_Callback *)dark_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::DARK ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Brushed Me&tal", 0, (Fl_Callback *)brushed_metal_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::BRUSHED_METAL ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&High Contrast", 0, (Fl_Callback *)high_contrast_theme_cb, this,
			FL_MENU_RADIO | (OS::current_theme() == OS::Theme::HIGH_CONTRAST ? FL_MENU_VALUE : 0)),
		{},
		OS_MENU_ITEM("&Grid", FL_COMMAND + 'g', (Fl_Callback *)grid_cb, this,
			FL_MENU_TOGGLE | (grid_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Rulers", FL_COMMAND + 'R', (Fl_Callback *)rulers_cb, this,
			FL_MENU_TOGGLE | (rulers_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Zoom", FL_COMMAND + '=', (Fl_Callback *)zoom_cb, this,
			FL_MENU_TOGGLE | (zoom_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Block &IDs", FL_COMMAND + 'i', (Fl_Callback *)ids_cb, this,
			FL_MENU_TOGGLE | (ids_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Hexadecimal", FL_COMMAND + FL_SHIFT + '4', (Fl_Callback *)hex_cb, this,
			FL_MENU_TOGGLE | (hex_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Show &Priority", FL_COMMAND + 'P', (Fl_Callback *)show_priority_cb, this,
			FL_MENU_TOGGLE | (show_priority_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Game &Boy Screen", FL_COMMAND + 'M', (Fl_Callback *)gameboy_screen_cb, this,
			FL_MENU_TOGGLE | (gameboy_screen_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Show &Events", FL_COMMAND + 'V', (Fl_Callback *)show_events_cb, this,
			FL_MENU_TOGGLE | (show_events_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Show &Warp IDs", FL_COMMAND + FL_SHIFT + '3', (Fl_Callback *)show_warp_ids_cb, this,
			FL_MENU_TOGGLE | (show_warp_ids_config ? FL_MENU_VALUE : 0) | FL_MENU_DIVIDER),
		OS_MENU_ITEM("Weather Preview", 0, NULL, NULL, FL_SUBMENU),
		OS_MENU_ITEM("None", 0, (Fl_Callback *)weather_cb, this, FL_MENU_RADIO | FL_MENU_VALUE),
		OS_MENU_ITEM("Rain", 0, (Fl_Callback *)weather_cb, this, FL_MENU_RADIO),
		OS_MENU_ITEM("Snow", 0, (Fl_Callback *)weather_cb, this, FL_MENU_RADIO),
		OS_MENU_ITEM("Thunderstorm", 0, (Fl_Callback *)weather_cb, this, FL_MENU_RADIO),
		OS_MENU_ITEM("Sandstorm", 0, (Fl_Callback *)weather_cb, this, FL_MENU_RADIO),
		OS_MENU_ITEM("Hail", 0, (Fl_Callback *)weather_cb, this, FL_MENU_RADIO),
		OS_MENU_ITEM("Fog", 0, (Fl_Callback *)weather_cb, this, FL_MENU_RADIO),
		OS_MENU_ITEM("Sunlight", 0, (Fl_Callback *)weather_cb, this, FL_MENU_RADIO),
		OS_MENU_ITEM("Shooting stars", 0, (Fl_Callback *)weather_cb, this, FL_MENU_RADIO),
		{},
		OS_MENU_ITEM("Pa&lettes", 0, NULL, NULL, FL_SUBMENU | FL_MENU_DIVIDER),
		OS_MENU_ITEM("Dawn", 0, (Fl_Callback *)dawn_palettes_cb, this, FL_MENU_RADIO),
        OS_MENU_ITEM("Afternoon", 0, (Fl_Callback *)afternoon_palettes_cb, this, FL_MENU_RADIO),
        OS_MENU_ITEM("Sunset", 0, (Fl_Callback *)sunset_palettes_cb, this, FL_MENU_RADIO),
        OS_MENU_ITEM("Dusk", 0, (Fl_Callback *)dusk_palettes_cb, this, FL_MENU_RADIO),
        OS_MENU_ITEM("&Morn", 0, (Fl_Callback *)morn_palettes_cb, this,
			FL_MENU_RADIO | (palettes_config == Palettes::MORN ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Day", 0, (Fl_Callback *)day_palettes_cb, this,
			FL_MENU_RADIO | (palettes_config == Palettes::DAY ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Night", 0, (Fl_Callback *)night_palettes_cb, this,
			FL_MENU_RADIO | (palettes_config == Palettes::NITE ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Dar&k", 0, (Fl_Callback *)darkness_palettes_cb, this,
			FL_MENU_RADIO | (palettes_config == Palettes::DARKNESS ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Indoor", 0, (Fl_Callback *)indoor_palettes_cb, this,
			FL_MENU_RADIO | (palettes_config == Palettes::INDOOR ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Custom", 0, (Fl_Callback *)custom_palettes_cb, this,
			FL_MENU_RADIO | (palettes_config == Palettes::CUSTOM ? FL_MENU_VALUE : 0)),
		{},
		OS_MENU_ITEM("Tr&ansparent", FL_F + 10, (Fl_Callback *)transparent_cb, this,
			FL_MENU_TOGGLE | (transparent ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Full &Screen", FL_F + 11, (Fl_Callback *)full_screen_cb, this,
			FL_MENU_TOGGLE | (fullscreen ? FL_MENU_VALUE : 0)),
		{},
		OS_SUBMENU("&Mode"),
		OS_MENU_ITEM("&Blocks", FL_COMMAND + 'B', (Fl_Callback *)blocks_mode_cb, this,
			FL_MENU_RADIO | (mode() == Mode::BLOCKS ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Events", FL_COMMAND + 'E', (Fl_Callback *)events_mode_cb, this,
			FL_MENU_RADIO | (mode() == Mode::EVENTS ? FL_MENU_VALUE : 0) | FL_MENU_DIVIDER),
		OS_MENU_ITEM("&Switch Mode", FL_Tab, (Fl_Callback *)switch_mode_cb, this, 0),
		{},
		OS_SUBMENU("&Tools"),
		OS_MENU_ITEM("Resize &Blockset...", FL_COMMAND + 'b', (Fl_Callback *)add_sub_cb, this, 0),
		OS_MENU_ITEM("Resize &Map...", FL_COMMAND + 'e', (Fl_Callback *)resize_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("Chan&ge Tileset...", FL_COMMAND + 'h', (Fl_Callback *)change_tileset_cb, this, 0),
		OS_MENU_ITEM("Edit &Tileset...", FL_COMMAND + 't', (Fl_Callback *)edit_tileset_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("C&hange Roof...", FL_COMMAND + 'H', (Fl_Callback *)change_roof_cb, this, 0),
		OS_MENU_ITEM("Edit &Roof...", FL_COMMAND + 'f', (Fl_Callback *)edit_roof_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("Edit Current &Palettes...", FL_COMMAND + 'L', (Fl_Callback *)edit_current_palettes_cb, this, 0),
		{},
		OS_SUBMENU("&Options"),
		OS_MENU_ITEM("512 &Tiles", 0, (Fl_Callback *)allow_512_tiles_cb, this,
			FL_MENU_TOGGLE | (allow_512_tiles_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("$0:80-FF &Before $1:80-FF", 0, (Fl_Callback *)arrange_0_before_1_cb, this,
			FL_MENU_TOGGLE | (arrange_0_before_1_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Roo&f Palettes", 0, NULL, NULL, FL_SUBMENU | FL_MENU_DIVIDER),
		OS_MENU_ITEM("&Custom", 0, (Fl_Callback *)roof_custom_cb, this,
			FL_MENU_RADIO | (_roof_palettes == Roof_Palettes::ROOF_CUSTOM ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Morn + Day, &Night", 0, (Fl_Callback *)roof_day_nite_cb, this,
			FL_MENU_RADIO | (_roof_palettes == Roof_Palettes::ROOF_DAY_NITE ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("&Morn, Day, Night", 0, (Fl_Callback *)roof_morn_day_nite_cb, this,
			FL_MENU_RADIO | (_roof_palettes == Roof_Palettes::ROOF_MORN_DAY_NITE ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Morn + Day, Night, C&ustom", 0, (Fl_Callback *)roof_day_nite_custom_cb, this,
			FL_MENU_RADIO | (_roof_palettes == Roof_Palettes::ROOF_DAY_NITE_CUSTOM ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("M&orn, Day, Night, Custom", 0, (Fl_Callback *)roof_morn_day_nite_custom_cb, this,
			FL_MENU_RADIO | (_roof_palettes == Roof_Palettes::ROOF_MORN_DAY_NITE_CUSTOM ? FL_MENU_VALUE : 0)),
		{},
		OS_MENU_ITEM("Auto-Load &Events", 0, (Fl_Callback *)auto_load_events_cb, this,
			FL_MENU_TOGGLE | (auto_events_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Auto-Load &Special Palettes", 0, (Fl_Callback *)auto_load_special_palettes_cb, this,
			FL_MENU_TOGGLE | (special_palettes_config ? FL_MENU_VALUE : 0)),
		OS_MENU_ITEM("Auto-Load &Roof Colors", 0, (Fl_Callback *)auto_load_roof_colors_cb, this,
			FL_MENU_TOGGLE | (roof_colors_config ? FL_MENU_VALUE : 0) | FL_MENU_DIVIDER),
		OS_MENU_ITEM("&Drag and Drop", 0, (Fl_Callback *)drag_and_drop_option_cb, this,
			FL_MENU_TOGGLE | (drag_and_drop_config ? FL_MENU_VALUE : 0) | FL_MENU_DIVIDER),
		OS_MENU_ITEM("&Overworld Map Size...", 0, (Fl_Callback *)overworld_map_size_cb, this, 0),
		{},
		OS_SUBMENU("&Help"),
		OS_MENU_ITEM("&Help", FL_F + 1, (Fl_Callback *)help_cb, this, FL_MENU_DIVIDER),
		OS_MENU_ITEM("&About", FL_COMMAND + '/', (Fl_Callback *)about_cb, this, 0),
		{},
		{}
	};
	_menu_bar->copy(menu_items);

	// Initialize menu bar items
	int first_recent_i = _menu_bar->find_index((Fl_Callback *)open_recent_cb);
	for (int i = 0; i < NUM_RECENT; i++) {
		_recent_mis[i] = const_cast<Fl_Menu_Item *>(&_menu_bar->menu()[first_recent_i + i]);
	}
#define PM_FIND_MENU_ITEM_CB(c) (const_cast<Fl_Menu_Item *>(_menu_bar->find_item((Fl_Callback *)(c))))
	_classic_theme_mi = PM_FIND_MENU_ITEM_CB(classic_theme_cb);
	_aero_theme_mi = PM_FIND_MENU_ITEM_CB(aero_theme_cb);
	_metro_theme_mi = PM_FIND_MENU_ITEM_CB(metro_theme_cb);
	_aqua_theme_mi = PM_FIND_MENU_ITEM_CB(aqua_theme_cb);
	_greybird_theme_mi = PM_FIND_MENU_ITEM_CB(greybird_theme_cb);
	_ocean_theme_mi = PM_FIND_MENU_ITEM_CB(ocean_theme_cb);
	_blue_theme_mi = PM_FIND_MENU_ITEM_CB(blue_theme_cb);
	_olive_theme_mi = PM_FIND_MENU_ITEM_CB(olive_theme_cb);
	_rose_gold_theme_mi = PM_FIND_MENU_ITEM_CB(rose_gold_theme_cb);
	_dark_theme_mi = PM_FIND_MENU_ITEM_CB(dark_theme_cb);
	_brushed_metal_theme_mi = PM_FIND_MENU_ITEM_CB(brushed_metal_theme_cb);
	_high_contrast_theme_mi = PM_FIND_MENU_ITEM_CB(high_contrast_theme_cb);
	_grid_mi = PM_FIND_MENU_ITEM_CB(grid_cb);
	_rulers_mi = PM_FIND_MENU_ITEM_CB(rulers_cb);
	_zoom_mi = PM_FIND_MENU_ITEM_CB(zoom_cb);
	_ids_mi = PM_FIND_MENU_ITEM_CB(ids_cb);
	_hex_mi = PM_FIND_MENU_ITEM_CB(hex_cb);
	_show_priority_mi = PM_FIND_MENU_ITEM_CB(show_priority_cb);
	_gameboy_screen_mi = PM_FIND_MENU_ITEM_CB(gameboy_screen_cb);
	_show_events_mi = PM_FIND_MENU_ITEM_CB(show_events_cb);
	_show_warp_ids_mi = PM_FIND_MENU_ITEM_CB(show_warp_ids_cb);
	_transparent_mi = PM_FIND_MENU_ITEM_CB(transparent_cb);
	_full_screen_mi = PM_FIND_MENU_ITEM_CB(full_screen_cb);
	_sunset_mi = PM_FIND_MENU_ITEM_CB(sunset_palettes_cb);
    _dawn_mi = PM_FIND_MENU_ITEM_CB(dawn_palettes_cb);
    _afternoon_mi = PM_FIND_MENU_ITEM_CB(afternoon_palettes_cb);
    _dusk_mi = PM_FIND_MENU_ITEM_CB(dusk_palettes_cb);
    _morn_mi = PM_FIND_MENU_ITEM_CB(morn_palettes_cb);
	_day_mi = PM_FIND_MENU_ITEM_CB(day_palettes_cb);
	_night_mi = PM_FIND_MENU_ITEM_CB(night_palettes_cb);
	_darkness_mi = PM_FIND_MENU_ITEM_CB(darkness_palettes_cb);
	_indoor_mi = PM_FIND_MENU_ITEM_CB(indoor_palettes_cb);
	_custom_mi = PM_FIND_MENU_ITEM_CB(custom_palettes_cb);
	_blocks_mode_mi = PM_FIND_MENU_ITEM_CB(blocks_mode_cb);
	_events_mode_mi = PM_FIND_MENU_ITEM_CB(events_mode_cb);
	_allow_512_tiles_mi = PM_FIND_MENU_ITEM_CB(allow_512_tiles_cb);
	_arrange_0_before_1_mi = PM_FIND_MENU_ITEM_CB(arrange_0_before_1_cb);
	_roof_custom_mi = PM_FIND_MENU_ITEM_CB(roof_custom_cb);
	_roof_day_nite_mi = PM_FIND_MENU_ITEM_CB(roof_day_nite_cb);
	_roof_morn_day_nite_mi = PM_FIND_MENU_ITEM_CB(roof_morn_day_nite_cb);
	_roof_day_nite_custom_mi = PM_FIND_MENU_ITEM_CB(roof_day_nite_custom_cb);
	_roof_morn_day_nite_custom_mi = PM_FIND_MENU_ITEM_CB(roof_morn_day_nite_custom_cb);
	_auto_events_mi = PM_FIND_MENU_ITEM_CB(auto_load_events_cb);
	_special_palettes_mi = PM_FIND_MENU_ITEM_CB(auto_load_special_palettes_cb);
	_roof_colors_mi = PM_FIND_MENU_ITEM_CB(auto_load_roof_colors_cb);
	_drag_and_drop_mi = PM_FIND_MENU_ITEM_CB(drag_and_drop_option_cb);
	// Conditional menu items
	_load_event_script_mi = PM_FIND_MENU_ITEM_CB(load_event_script_cb);
	_view_event_script_mi = PM_FIND_MENU_ITEM_CB(view_event_script_cb);
	_reload_event_script_mi = PM_FIND_MENU_ITEM_CB(reload_event_script_cb);
	_unload_event_script_mi = PM_FIND_MENU_ITEM_CB(unload_event_script_cb);
	_load_roof_colors_mi = PM_FIND_MENU_ITEM_CB(load_roof_colors_cb);
	_close_mi = PM_FIND_MENU_ITEM_CB(close_cb);
	_save_mi = PM_FIND_MENU_ITEM_CB(save_cb);
	_save_as_mi = PM_FIND_MENU_ITEM_CB(save_as_cb);
	_save_map_mi = PM_FIND_MENU_ITEM_CB(save_map_cb);
	_save_blockset_mi = PM_FIND_MENU_ITEM_CB(save_metatiles_cb);
	_save_tileset_mi = PM_FIND_MENU_ITEM_CB(save_tileset_cb);
	_save_roof_mi = PM_FIND_MENU_ITEM_CB(save_roof_cb);
	_save_event_script_mi = PM_FIND_MENU_ITEM_CB(save_event_script_cb);
	_print_mi = PM_FIND_MENU_ITEM_CB(print_cb);
	_undo_mi = PM_FIND_MENU_ITEM_CB(undo_cb);
	_redo_mi = PM_FIND_MENU_ITEM_CB(redo_cb);
	_copy_block_mi = PM_FIND_MENU_ITEM_CB(copy_metatile_cb);
	_paste_block_mi = PM_FIND_MENU_ITEM_CB(paste_metatile_cb);
	_swap_block_mi = PM_FIND_MENU_ITEM_CB(swap_metatiles_cb);
	_resize_blockset_mi = PM_FIND_MENU_ITEM_CB(add_sub_cb);
	_resize_map_mi = PM_FIND_MENU_ITEM_CB(resize_cb);
	_change_tileset_mi = PM_FIND_MENU_ITEM_CB(change_tileset_cb);
	_edit_tileset_mi = PM_FIND_MENU_ITEM_CB(edit_tileset_cb);
	_change_roof_mi = PM_FIND_MENU_ITEM_CB(change_roof_cb);
	_edit_roof_mi = PM_FIND_MENU_ITEM_CB(edit_roof_cb);
#undef PM_FIND_MENU_ITEM_CB

	for (int i = 0, md = 0; i < _menu_bar->size(); i++) {
		Fl_Menu_Item *mi = (Fl_Menu_Item *)&_menu_bar->menu()[i];
		if (!mi) { continue; }
		if (md > 0 && mi->label() && !mi->checkbox() && !mi->radio()) {
			Fl_Pixmap *icon = &BLANK_ICON;
			Fl_Multi_Label *ml = new Fl_Multi_Label();
			ml->typea = _FL_IMAGE_LABEL;
			ml->labela = (const char *)icon;
			ml->typeb = FL_NORMAL_LABEL;
			ml->labelb = mi->text;
			mi->image(icon);
			ml->label(mi);
		}
		if (mi->submenu()) { md++; }
		else if (!mi->label()) { md--; }
	}

	// Configure toolbar buttons

	_new_tb->tooltip("New... (Ctrl+N)");
	_new_tb->callback((Fl_Callback *)new_cb, this);
	_new_tb->image(NEW_ICON);
	_new_tb->take_focus();

	_open_tb->tooltip("Open... (Ctrl+O)");
	_open_tb->callback((Fl_Callback *)open_cb, this);
	_open_tb->image(OPEN_ICON);

	_load_event_script_tb->tooltip("Load Event Script... (Ctrl+A)");
	_load_event_script_tb->callback((Fl_Callback *)load_event_script_cb, this);
	_load_event_script_tb->image(LOAD_ICON);

	_reload_event_script_tb->tooltip("Reload Event Script... (Ctrl+R)");
	_reload_event_script_tb->callback((Fl_Callback *)reload_event_script_cb, this);
	_reload_event_script_tb->image(RELOAD_ICON);

	_save_tb->tooltip("Save (Ctrl+S)");
	_save_tb->callback((Fl_Callback *)save_cb, this);
	_save_tb->image(SAVE_ICON);

	_print_tb->tooltip("Print (Ctrl+P)");
	_print_tb->callback((Fl_Callback *)print_cb, this);
	_print_tb->image(PRINT_ICON);

	_undo_tb->tooltip("Undo (Ctrl+Z)");
	_undo_tb->callback((Fl_Callback *)undo_cb, this);
	_undo_tb->image(UNDO_ICON);

	_redo_tb->tooltip("Redo (Ctrl+Y)");
	_redo_tb->callback((Fl_Callback *)redo_cb, this);
	_redo_tb->image(REDO_ICON);

	_grid_tb->tooltip("Grid (Ctrl+G)");
	_grid_tb->callback((Fl_Callback *)grid_tb_cb, this);
	_grid_tb->image(GRID_ICON);
	_grid_tb->value(grid());

	_rulers_tb->tooltip("Rulers (Ctrl+Shift+R)");
	_rulers_tb->callback((Fl_Callback *)rulers_tb_cb, this);
	_rulers_tb->image(RULERS_ICON);
	_rulers_tb->value(rulers());

	_zoom_tb->tooltip("Zoom (Ctrl+=)");
	_zoom_tb->callback((Fl_Callback *)zoom_tb_cb, this);
	_zoom_tb->image(ZOOM_ICON);
	_zoom_tb->shortcut(FL_COMMAND + '+');
	_zoom_tb->value(zoom());

	_ids_tb->tooltip("Block IDs (Ctrl+I)");
	_ids_tb->callback((Fl_Callback *)ids_tb_cb, this);
	_ids_tb->image(IDS_ICON);
	_ids_tb->value(ids());

	_hex_tb->tooltip("Hexadecimal (Ctrl+$)");
	_hex_tb->callback((Fl_Callback *)hex_tb_cb, this);
	_hex_tb->image(HEX_ICON);
	_hex_tb->shortcut(FL_COMMAND + '$');
	_hex_tb->value(hex());

	_show_priority_tb->tooltip("Show Priority (Ctrl+Shift+P)");
	_show_priority_tb->callback((Fl_Callback *)show_priority_tb_cb, this);
	_show_priority_tb->image(PRIORITY_ICON);
	_show_priority_tb->value(show_priority());

	_gameboy_screen_tb->tooltip("Game Boy Screen (Ctrl+Shift+M)");
	_gameboy_screen_tb->callback((Fl_Callback *)gameboy_screen_tb_cb, this);
	_gameboy_screen_tb->image(GAMEBOY_ICON);
	_gameboy_screen_tb->value(gameboy_screen());

	_show_events_tb->tooltip("Show Events (Ctrl+Shift+V)");
	_show_events_tb->callback((Fl_Callback *)show_events_tb_cb, this);
	_show_events_tb->image(SHOW_ICON);
	_show_events_tb->value(show_events());

	_show_warp_ids_tb->tooltip("Show Warp IDs (Ctrl+#)");
	_show_warp_ids_tb->callback((Fl_Callback *)show_warp_ids_tb_cb, this);
	_show_warp_ids_tb->image(WARP_ICON);
	_show_warp_ids_tb->shortcut(FL_COMMAND + '#');
	_show_warp_ids_tb->value(show_warp_ids());

	_blocks_mode_tb->tooltip("Blocks Mode (Ctrl+Shift+B)");
	_blocks_mode_tb->callback((Fl_Callback *)blocks_mode_tb_cb, this);
	_blocks_mode_tb->image(BLOCKS_ICON);
	_blocks_mode_tb->value(mode() == Mode::BLOCKS);

	_events_mode_tb->tooltip("Events Mode (Ctrl+Shift+E)");
	_events_mode_tb->callback((Fl_Callback *)events_mode_tb_cb, this);
	_events_mode_tb->image(EVENTS_ICON);
	_events_mode_tb->value(mode() == Mode::EVENTS);

	_palettes->add("Morn");   // Palettes::MORN
	_palettes->add("Day");    // Palettes::DAY
	_palettes->add("Night");  // Palettes::NITE
	_palettes->add("Dark");   // Palettes::DARKNESS
	_palettes->add("Indoor"); // Palettes::INDOOR
	_palettes->add("Custom"); // Palettes::CUSTOM
    _palettes->add("Dawn");
    _palettes->add("Afternoon");
    _palettes->add("Dusk");
    _palettes->add("Sunset");
	_palettes->value((int)palettes_config);
	_palettes->callback((Fl_Callback *)palettes_cb, this);

	_add_sub_tb->tooltip("Resize Blockset... (Ctrl+B)");
	_add_sub_tb->callback((Fl_Callback *)add_sub_cb, this);
	_add_sub_tb->image(ADD_SUB_ICON);

	_resize_tb->tooltip("Resize Map... (Ctrl+E)");
	_resize_tb->callback((Fl_Callback *)resize_cb, this);
	_resize_tb->image(RESIZE_ICON);

	_change_tileset_tb->tooltip("Change Tileset... (Ctrl+H)");
	_change_tileset_tb->callback((Fl_Callback *)change_tileset_cb, this);
	_change_tileset_tb->image(CHANGE_ICON);

	_edit_tileset_tb->tooltip("Edit Tileset... (Ctrl+T)");
	_edit_tileset_tb->callback((Fl_Callback *)edit_tileset_cb, this);
	_edit_tileset_tb->image(TILESET_ICON);

	_change_roof_tb->tooltip("Change Roof... (Ctrl+Shift+H)");
	_change_roof_tb->callback((Fl_Callback *)change_roof_cb, this);
	_change_roof_tb->image(CHANGE_ROOF_ICON);

	_edit_roof_tb->tooltip("Edit Roof... (Ctrl+F)");
	_edit_roof_tb->callback((Fl_Callback *)edit_roof_cb, this);
	_edit_roof_tb->image(ROOF_ICON);

	_load_palettes_tb->tooltip("Load Palettes... (Ctrl+L)");
	_load_palettes_tb->callback((Fl_Callback *)load_palettes_cb, this);
	_load_palettes_tb->image(LOAD_PALETTES_ICON);

	_edit_current_palettes_tb->tooltip("Edit Current Palettes... (Ctrl+Shift+L)");
	_edit_current_palettes_tb->callback((Fl_Callback *)edit_current_palettes_cb, this);
	_edit_current_palettes_tb->image(PALETTES_ICON);

	// Configure dialogs

	_new_dir_chooser->title("Choose Project Directory");

	_blk_open_chooser->title("Open Map");
	_blk_open_chooser->filter("BLK Files\t*.{ablk,blk}\n");

	_blk_save_chooser->title("Save Map");
	_blk_save_chooser->filter("BLK Files\t*.{ablk,blk}\n");
	_blk_save_chooser->options(Fl_Native_File_Chooser::Option::SAVEAS_CONFIRM);
	_blk_save_chooser->preset_file("NewMap.ablk");

	_pal_load_chooser->title("Open Palettes");
	_pal_load_chooser->filter("PAL Files\t*.pal\n");

	_pal_save_chooser->title("Save Palettes");
	_pal_save_chooser->filter("PAL Files\t*.pal\n");
	_pal_save_chooser->options(Fl_Native_File_Chooser::Option::SAVEAS_CONFIRM);
	_pal_save_chooser->preset_file("palettes.pal");

	_roof_chooser->title("Open Roof Tiles");
	_roof_chooser->filter("PNG Files\t*.png\n2BPP Files\t*.2bpp\n");

	_asm_chooser->title("Open Event Script");
	_asm_chooser->filter("ASM Files\t*.asm\nINC Files\t*.inc\n");

	_png_chooser->title("Print Screenshot");
	_png_chooser->filter("PNG Files\t*.png\n");
	_png_chooser->options(Fl_Native_File_Chooser::Option::SAVEAS_CONFIRM);
	_png_chooser->preset_file("screenshot.png");

	_error_dialog->width_range(280, 700);
	_warning_dialog->width_range(280, 700);
	_success_dialog->width_range(280, 700);
	_unsaved_dialog->width_range(280, 700);

	_print_options_dialog->grid(Config::print_grid());
	_print_options_dialog->ids(Config::print_ids());
	_print_options_dialog->priority(Config::print_priority());
	_print_options_dialog->events(Config::print_events());
    _print_options_dialog->guide_book(Preferences::get("print-guide-book",0));
	_print_options_dialog->warp_ids(Config::print_warp_ids());

	std::string subject(PROGRAM_NAME " " PROGRAM_VERSION_STRING), message(
		"Copyright \xc2\xa9 " CURRENT_YEAR " " PROGRAM_AUTHOR ".\n"
		"\n"
		"Source code is available at:\n"
		"https://github.com/Rangi42/polished-map\n"
		"\n"
		"Some icons by Yusuke Kamiyamane."
	);
	_about_dialog->subject(subject);
	_about_dialog->message(message);
	_about_dialog->width_range(280, 700);

	_help_window->content(
#include "help.html" // a C++11 raw string literal
		);

	update_icons();
	update_recent_maps();
	update_active_controls();
}

Main_Window::~Main_Window() {
	Fl::remove_timeout(weather_tick, this);
    delete _weather_preview;
	delete _menu_bar; // includes menu items
	delete _toolbar; // includes toolbar buttons
	delete _sidebar; // includes metatiles
	delete _status_bar; // includes status bar fields
	delete _map_scroll; // includes map and blocks
	delete _dnd_receiver;
	delete _new_dir_chooser;
	delete _roof_chooser;
	delete _asm_chooser;
	delete _overworld_map_size_dialog;
	delete _blk_open_chooser;
	delete _blk_save_chooser;
	delete _pal_load_chooser;
	delete _pal_save_chooser;
	delete _png_chooser;
	delete _error_dialog;
	delete _warning_dialog;
	delete _success_dialog;
	delete _unsaved_dialog;
	delete _about_dialog;
	delete _map_options_dialog;
	delete _tileset_options_dialog;
	delete _roof_options_dialog;
	delete _event_options_dialog;
	delete _print_options_dialog;
	delete _resize_dialog;
	delete _add_sub_dialog;
	delete _help_window;
	delete _block_window;
	delete _tileset_window;
	delete _roof_window;
	delete _palette_window;
}

void Main_Window::show() {
	Fl_Overlay_Window::show();
	if (parent()) return;
#ifdef _WIN32
	// Fix for 16x16 icon from <http://www.fltk.org/str.php?L925>
	HWND hwnd = fl_xid(this);
	HANDLE big_icon = LoadImage(GetModuleHandle(0), MAKEINTRESOURCE(IDI_ICON1), IMAGE_ICON,
		GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CXICON), 0);
	SendMessage(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(big_icon));
	HANDLE small_icon = LoadImage(GetModuleHandle(0), MAKEINTRESOURCE(IDI_ICON1), IMAGE_ICON,
		GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CXSMICON), 0);
	SendMessage(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(small_icon));
#else
	// Fix for X11 icon alpha mask <https://www.mail-archive.com/fltk@easysw.com/msg02863.html>
	XWMHints *hints = XGetWMHints(fl_display, fl_xid(this));
	hints->flags |= IconMaskHint;
	hints->icon_mask = _icon_mask;
	XSetWMHints(fl_display, fl_xid(this), hints);
	XFree(hints);
#endif
}

void Main_Window::apply_transparency() {
	double alpha = transparent() ? 0.75 : 1.0;
#ifdef _WIN32
	HWND hwnd = fl_xid(top_window());
	LONG_PTR exstyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
	if (!(exstyle & WS_EX_LAYERED)) {
		SetWindowLongPtr(hwnd, GWL_EXSTYLE, exstyle | WS_EX_LAYERED);
	}
	SetLayeredWindowAttributes(hwnd, 0, (BYTE)(alpha * 0xFF), LWA_ALPHA);
#else
	Atom atom = XInternAtom(fl_display, "_NET_WM_WINDOW_OPACITY", False);
	uint32_t opacity = (uint32_t)(UINT32_MAX * alpha);
	XChangeProperty(fl_display, fl_xid(top_window()), atom, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&opacity, 1);
#endif
}

bool Main_Window::unsaved() const {
	return (_connections && _connections->modified()) || _map.modified() || _map_events.modified() || _metatileset.modified() ||
		_metatileset.const_tileset().modified() || _metatileset.const_tileset().modified_roof();
}

const char *Main_Window::modified_filename() {
	if (_connections && _connections->modified()) return "Map border / connections / weather / spawn points";
	if (_map.modified()) {
		if (_blk_file.empty()) { return NEW_MAP_NAME; }
		return fl_filename_name(_blk_file.c_str());
	}
	if (_map_events.modified()) {
		if (_asm_file.empty()) { return NEW_MAP_NAME; }
		return fl_filename_name(_asm_file.c_str());
	}
	static char buffer[FL_PATH_MAX] = {};
	const Tileset &tileset = _metatileset.const_tileset();
	if (tileset.modified()) {
		Config::tileset_path(buffer, _directory.c_str(), tileset.name());
	}
	else if (tileset.modified_roof()) {
		Config::roof_path(buffer, _directory.c_str(), tileset.roof_name());
	}
	else {
		Config::metatileset_path(buffer, _directory.c_str(), _metatileset.tileset().name());
	}
	return fl_filename_name(buffer);
}

void Main_Window::draw_overlay() {
	if (_gameboy_screen) {
		int sw = _map_scroll->w() - (_map_scroll->has_y_scroll() ? Fl::scrollbar_size() : 0);
		int sh = _map_scroll->h() - (_map_scroll->has_x_scroll() ? Fl::scrollbar_size() : 0);
		fl_push_clip(_map_scroll->x(), _map_scroll->y(), sw, sh);
		Game_Boy_Screen::draw();
		fl_pop_clip();
	}
}

int Main_Window::handle(int event) {
	int key = 0;
	switch (event) {
	case FL_FOCUS:
	case FL_UNFOCUS:
		return 1;
	case FL_SHORTCUT:
        if(Fl::event_key()==FL_Escape && placing_item()){_item_ball_tb->value(0);_item_ball_tb->redraw();return 1;}
		key = Fl::event_key();
		//if (key & FL_KP == FL_KP) { key -= FL_KP; } // normalize numpad keys into digits
		if (handle_hotkey(key)) { return 1; }
		[[fallthrough]];
	default:
		return Fl_Overlay_Window::handle(event);
	}
}

int Main_Window::handle_hotkey(int key) {
	if (!_map.size()) { return 0; }
	if ((key & FL_KP) == FL_KP) { key -= FL_KP; } // normalize numpad keys into digits
	if (key < '0' || key > '9') { return 0; } // 0-9 keys only
	if (Fl::event_ctrl() && Fl::event_shift()) {
		// Ctrl+Shift+0-9 unassign the hotkey
		auto s = hotkey_metatile(key);
		if (s == no_metatile()) { return 0; }
		uint8_t id = s->second;
		_hotkey_metatiles.erase(key);
		_metatile_hotkeys.erase(id);
		redraw();
	}
	else if (Fl::event_ctrl()) {
		// Ctrl+0-9 assign the selected metatile to the hotkey
		if (!_selected) { return 0; }
		uint8_t id = _selected->id();
		auto sk = metatile_hotkey(id);
		if (sk != no_hotkey()) {
			// Unassign the metatile's previous key
			int prev_key = sk->second;
			_hotkey_metatiles.erase(prev_key);
		}
		auto sm = hotkey_metatile(key);
		if (sm != no_metatile()) {
			// Unassign the key from the previous metatile
			uint8_t prev_id = sm->second;
			_metatile_hotkeys.erase(prev_id);
		}
		_hotkey_metatiles[key] = id;
		_metatile_hotkeys[id] = key;
		redraw();
	}
	else {
		// 0-9 select the metatile assigned to the hotkey
		auto s = hotkey_metatile(key);
		if (s == no_metatile()) { return 0; }
		uint8_t id = s->second;
		if (id >= _metatileset.size()) { return 0; }
		select_metatile(_metatile_buttons[id]);
		return 1;
	}
	return 0;
}

void Main_Window::update_status(Block *b) {
	if (Map_Tabs::instance) Map_Tabs::instance->refresh(this);
	if (!_map.size()) {
		_metatile_count->label("");
		_map_dimensions->label("");
		_hover_id->label("");
		_hover_xy->label("");
		_status_event_x = _status_event_y = INT_MIN;
		_hover_event->label("");
		_status_bar->redraw();
		_hor_ruler->redraw();
		_ver_ruler->redraw();
		return;
	}
	char buffer[64] = {};
	if (!b) {
		sprintf(buffer, "Blocks: %zu", _metatileset.size());
		_metatile_count->copy_label(buffer);
		sprintf(buffer, "Map: %u x %u", _map.width(), _map.height());
		_map_dimensions->copy_label(buffer);
		_hover_id->label("");
		_hover_xy->label("");
		_status_event_x = _status_event_y = INT_MIN;
		_hover_event->label("");
		_status_bar->redraw();
		_hor_ruler->redraw();
		_ver_ruler->redraw();
		return;
	}
	uint8_t row = b->row(), col = b->col(), id = b->id();
	bool hex_ = hex();
	sprintf(buffer, (hex_ ? "ID: $%02X" : "ID: %u"), id);
	_hover_id->copy_label(buffer);
	sprintf(buffer, (hex_ ? "X/Y ($%X, $%X)" : "X/Y (%u, %u)"), col, row);
	_hover_xy->copy_label(buffer);
	update_event_cursor(b);
}

void Main_Window::update_event_cursor(Block *b) {
    int next_x=b?int(b->col())*2+b->right_half():INT_MIN;
    int next_y=b?int(b->row())*2+b->bottom_half():INT_MIN;
    if(next_x==_status_event_x && next_y==_status_event_y)return;
	if (b) {
		_status_event_x = (int)b->col() * 2 + b->right_half();
		_status_event_y = (int)b->row() * 2 + b->bottom_half();
	}
	else {
		_status_event_x = _status_event_y = INT_MIN;
	}
	if (_mode == Mode::EVENTS && b) {
		char buffer[64] = {};
		sprintf(buffer, (hex() ? "Event: X/Y ($%X, $%X)" : "Event: X/Y (%u, %u)"), _status_event_x, _status_event_y);
		_hover_event->copy_label(buffer);
	}
	else {
		_hover_event->label("");
	}
	_status_bar->redraw();
	_hor_ruler->redraw();
	_ver_ruler->redraw();
}

void Main_Window::update_gameboy_screen(Block *b) {
	if (_mode == Mode::EVENTS && b && gameboy_screen()) {
		int hx = b->x() + b->right_half() * b->w() / 2, hy = b->y() + b->bottom_half() * b->h() / 2;
		int hs = metatile_size() / 2;
        bool changed=Game_Boy_Screen::resize(hx-hs*4, hy-hs*4, hs*10, hs*9);
        bool was_visible=_gameboy_screen;
        _gameboy_screen=true;
        if(changed || !was_visible)redraw_overlay();
	}
	else if (_gameboy_screen) {
		_gameboy_screen = false;
		redraw_overlay();
	}
	else if (b) {
		b->redraw();
	}
}

void Main_Window::update_active_controls() {
    if(_map_events.loaded())_item_ball_tb->activate();else {_item_ball_tb->value(0);_item_ball_tb->deactivate();}
	if (_map.size()) {
		_load_event_script_mi->activate();
		_load_event_script_tb->activate();
		_close_mi->activate();
		_save_mi->activate();
		_save_tb->activate();
		_save_as_mi->activate();
		_save_map_mi->activate();
		_save_blockset_mi->activate();
		_save_tileset_mi->activate();
		_print_mi->activate();
		_print_tb->activate();
		if (_map_events.loaded()) {
			_view_event_script_mi->activate();
			_unload_event_script_mi->activate();
			_reload_event_script_mi->activate();
			_save_event_script_mi->activate();
			_reload_event_script_tb->activate();
		}
		else {
			_view_event_script_mi->deactivate();
			_unload_event_script_mi->deactivate();
			_reload_event_script_mi->deactivate();
			_save_event_script_mi->deactivate();
			_reload_event_script_tb->deactivate();
		}
		if (_map.group()) {
			_load_roof_colors_mi->activate();
		}
		else {
			_load_roof_colors_mi->deactivate();
		}
		if (_map.can_undo()) {
			_undo_mi->activate();
			_undo_tb->activate();
		}
		else {
			_undo_mi->deactivate();
			_undo_tb->deactivate();
		}
		if (_map.can_redo()) {
			_redo_mi->activate();
			_redo_tb->activate();
		}
		else {
			_redo_mi->deactivate();
			_redo_tb->deactivate();
		}
		_copy_block_mi->activate();
		if (_copied && _selected) {
			_paste_block_mi->activate();
			_swap_block_mi->activate();
		}
		else {
			_paste_block_mi->deactivate();
			_swap_block_mi->deactivate();
		}
		_resize_blockset_mi->activate();
		_add_sub_tb->activate();
		_resize_map_mi->activate();
		_resize_tb->activate();
		_change_tileset_mi->activate();
		_change_tileset_tb->activate();
		_edit_tileset_mi->activate();
		_edit_tileset_tb->activate();
		if (_map_options_dialog->num_roofs() > 0) {
			_change_roof_mi->activate();
			_change_roof_tb->activate();
		}
		else {
			_change_roof_mi->deactivate();
			_change_roof_tb->deactivate();
		}
		if (_metatileset.const_tileset().num_roof_tiles() > 0) {
			_save_roof_mi->activate();
			_edit_roof_mi->activate();
			_edit_roof_tb->activate();
		}
		else {
			_save_roof_mi->deactivate();
			_edit_roof_mi->deactivate();
			_edit_roof_tb->deactivate();
		}
	}
	else {
		_load_event_script_mi->deactivate();
		_load_event_script_tb->deactivate();
		_load_roof_colors_mi->deactivate();
		_reload_event_script_mi->deactivate();
		_reload_event_script_tb->deactivate();
		_close_mi->deactivate();
		_view_event_script_mi->deactivate();
		_unload_event_script_mi->deactivate();
		_save_mi->deactivate();
		_save_tb->deactivate();
		_save_as_mi->deactivate();
		_save_map_mi->deactivate();
		_save_blockset_mi->deactivate();
		_save_tileset_mi->deactivate();
		_save_roof_mi->deactivate();
		_save_event_script_mi->deactivate();
		_print_mi->deactivate();
		_print_tb->deactivate();
		_undo_mi->deactivate();
		_undo_tb->deactivate();
		_redo_mi->deactivate();
		_redo_tb->deactivate();
		_copy_block_mi->deactivate();
		_paste_block_mi->deactivate();
		_swap_block_mi->deactivate();
		_resize_blockset_mi->deactivate();
		_add_sub_tb->deactivate();
		_resize_map_mi->deactivate();
		_resize_tb->deactivate();
		_change_tileset_mi->deactivate();
		_edit_tileset_mi->deactivate();
		_change_tileset_tb->deactivate();
		_edit_tileset_tb->deactivate();
		_change_roof_mi->deactivate();
		_change_roof_tb->deactivate();
		_edit_roof_mi->deactivate();
		_edit_roof_tb->deactivate();
	}
	update_512_tile_controls();
}

void Main_Window::update_512_tile_controls() {
	if (Config::allow_512_tiles()) {
		_allow_512_tiles_mi->set();
		_arrange_0_before_1_mi->activate();
	}
	else {
		_allow_512_tiles_mi->clear();
		_arrange_0_before_1_mi->deactivate();
	}
}

void Main_Window::store_recent_map() {
	std::string last(_blk_file);
	for (int i = 0; i < NUM_RECENT; i++) {
		if (_recent[i] == _blk_file) {
			_recent[i] = last;
			break;
		}
		std::swap(last, _recent[i]);
	}
	update_recent_maps();
}

void Main_Window::update_recent_maps() {
	int last = -1;
	for (int i = 0; i < NUM_RECENT; i++) {
		Fl_Multi_Label *ml = (Fl_Multi_Label *)_recent_mis[i]->label();
		if (ml->labelb[0]) {
			delete [] ml->labelb;
			ml->labelb = "";
		}
		if (_recent[i].empty()) {
			_recent_mis[i]->hide();
		}
		else {
			const char *basename = fl_filename_name(_recent[i].c_str());
			char *label = new char[FL_PATH_MAX]();
			strcpy(label, OS_MENU_ITEM_PREFIX);
			strcat(label, basename);
			strcat(label, OS_MENU_ITEM_SUFFIX);
			ml->labelb = label;
			_recent_mis[i]->show();
			last = i;
		}
		_recent_mis[i]->flags &= ~FL_MENU_DIVIDER;
	}
	if (last > -1) {
		_recent_mis[last]->flags |= FL_MENU_DIVIDER;
	}
}

void Main_Window::flood_fill(Block *b, uint8_t f, uint8_t t) {
	if (f == t) { return; }
	std::queue<size_t> queue;
	uint8_t w = _map.width(), h = _map.height();
	uint8_t row = b->row(), col = b->col();
	size_t i = row * w + col;
	queue.push(i);
	while (!queue.empty()) {
		size_t j = queue.front();
		queue.pop();
		Block *bi = _map.block(j);
		if (bi->id() != f) { continue; }
		bi->id(t); // fill
		uint8_t r = bi->row(), c = bi->col();
		if (c > 0) { queue.push(j-1); } // left
		if (c < w - 1) { queue.push(j+1); } // right
		if (r > 0) { queue.push(j-w); } // up
		if (r < h - 1) { queue.push(j+w); } // down
	}
}

void Main_Window::substitute_block(uint8_t f, uint8_t t) {
	size_t n = _map.size();
	for (size_t i = 0; i < n; i++) {
		Block *b = _map.block(i);
		if (b->id() == f) {
			b->id(t);
		}
	}
}

void Main_Window::swap_blocks(uint8_t f, uint8_t t) {
	if (f == t) { return; }
	size_t n = _map.size();
	for (size_t i = 0; i < n; i++) {
		Block *b = _map.block(i);
		if (b->id() == f) {
			b->id(t);
		}
		else if (b->id() == t) {
			b->id(f);
		}
	}
}

void Main_Window::open_map(const char *filename) {
	const char *basename = fl_filename_name(filename);

	char directory[FL_PATH_MAX] = {};
	if (!Config::project_path_from_blk_path(filename, directory)) {
		std::string msg = "Could not find the project directory for\n";
		msg = msg + basename + "!\nMake sure it contains a main.asm or layout.link file.";
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return;
	}

	open_map(directory, filename);
}

void Main_Window::open_map(const char *directory, const char *filename) {
	if (Map_Tabs::instance) Map_Tabs::instance->open(this, directory, filename);
	else load_map(directory, filename);
}

void Main_Window::load_map(const char *directory, const char *filename) {
	// get map options
	Map_Attributes attrs;
	if (!_map_options_dialog->limit_blk_options(filename, directory, attrs)) {
		std::string msg = "This is not a valid project!\n\n"
			"Make sure the Options are correct.";
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return;
	}

	_map_options_dialog->show(this);
	bool canceled = _map_options_dialog->canceled();
	if (canceled) { return; }

	if (!_map_options_dialog->map_width() || !_map_options_dialog->map_height()) {
		std::string msg = "Dimensions must be nonzero!";
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return;
	}

	_map.modified(false);
	_map_events.modified(false);
	_metatileset.modified(false);
	close_cb(NULL, this);

	_directory = directory;
	_navel_cable.load(_directory);
	if (filename) {
		_blk_file = filename;
	}
	else {
		_blk_file = "";
		_blk_save_chooser->directory(directory);
	}
	_asm_file = "";

	// read data
	const char *tileset_name = _map_options_dialog->tileset();
	const char *roof_name = _map_options_dialog->roof();
	if (!read_metatile_data(tileset_name, roof_name)) { return; }

	uint8_t w = _map_options_dialog->map_width(), h = _map_options_dialog->map_height();
	_map.size(w, h);
	int ms = metatile_size();

	_map.attributes(attrs);

	const char *basename;

	// populate map with blocks
	if (filename) {
		basename = fl_filename_name(_blk_file.c_str());
		Map::Result r = _map.read_blocks(filename);
		if (r == Map::Result::MAP_TOO_LONG) {
			std::string msg = "Warning: ";
			msg = msg + basename + ":\n\n" + Map::error_message(r);
			_warning_dialog->message(msg);
			_warning_dialog->show(this);
		}
		else if (r != Map::Result::MAP_OK) {
			_map.clear();
			_metatileset.clear();
			std::string msg = "Error reading ";
			msg = msg + basename + "!\n\n" + Map::error_message(r);
			_error_dialog->message(msg);
			_error_dialog->show(this);
			return;
		}
	}
	else {
		basename = NEW_MAP_NAME;
		_map.modified(true);
		for (uint8_t row = 0; row < h; row++) {
			for (uint8_t col = 0; col < w; col++) {
				_map.block(col, row, new Block(row, col, 0x00));
			}
		}
	}

	_map_group->size(ms * ((int)w + EVENT_MARGIN), ms * ((int)h + EVENT_MARGIN));
	for (uint8_t y = 0; y < h; y++) {
		for (uint8_t x = 0; x < w; x++) {
			Block *block = _map.block(x, y);
			block->callback((Fl_Callback *)change_block_cb, this);
			_map_group->add(block);
		}
	}
	_map.resize_blocks(_map_group->x(), _map_group->y(), ms);
	_map_scroll->init_sizes();
	int kx = _map_group->w() - _map_scroll->w() + Fl::scrollbar_size();
	int ky = _map_group->h() - _map_scroll->h() + Fl::scrollbar_size();
	int tx = kx > MAP_MARGIN * ms ? MAP_MARGIN * ms : kx < 0 ? 0 : kx / 2;
	int ty = ky > MAP_MARGIN * ms ? MAP_MARGIN * ms : ky < 0 ? 0 : ky / 2;
	_map_scroll->scroll_to(tx, ty);
	_map_scroll->contents(_map_group->w(), _map_group->h());

	// set filenames
	char buffer[FL_PATH_MAX] = {};
	sprintf(buffer, PROGRAM_NAME " - %s", basename);
	copy_label(buffer);
	if (ends_with_ignore_case(basename, ".ablk") || ends_with_ignore_case(basename, ".blk")) {
		strcpy(buffer, basename);
		size_t n = strlen(buffer);
		buffer[n - (buffer[n-4] == 'a' ? strlen(".ablk") : strlen(".blk"))] = '\0';
		strcat(buffer, ".png");
	}
	else {
		sprintf(buffer, "%s.png", basename);
	}
	_png_chooser->preset_file(buffer);

	// populate sidebar with metatile buttons
	_sidebar->scroll_to(0, 0);
	size_t n = _metatileset.size();
	for (size_t i = 0; i < n; i++) {
		int x = ms * (i % METATILES_PER_ROW), y = ms * (i / METATILES_PER_ROW);
		Metatile_Button *mtb = new Metatile_Button(_sidebar->x() + x, _sidebar->y() + y, ms, (uint8_t)i);
		mtb->callback((Fl_Callback *)select_metatile_cb, this);
		_sidebar->add(mtb);
		_metatile_buttons[i] = mtb;
	}
	_sidebar->init_sizes();
	_sidebar->contents(ms * METATILES_PER_ROW, ms * (((int)n + METATILES_PER_ROW - 1) / METATILES_PER_ROW));

	if (n) {
		_metatile_buttons[0]->setonly();
		_selected = _metatile_buttons[0];
	}
	_copied = false;

	Tileset &tileset = _metatileset.tileset();
	_block_window->tileset(&tileset);
	_tileset_window->tileset(&tileset);
	_roof_window->tileset(&tileset);

	// Default new maps to daylight, independently of the app theme.
    _palettes->value(int(Palettes::DAY));
	// load default palettes
	Config::bg_tiles_pal_path(buffer, directory);
	load_palettes(buffer);

	// load special palettes if applicable and they exist
	if (auto_load_special_palettes()) {
		Config::special_pal_path(buffer, directory, filename, _map.landmark().c_str(), tileset_name);
		if (file_exists(buffer)) {
			load_palettes(buffer);
		}
	}

	// use palettes coresponding to palette
	Palettes new_palettes = palettes();
	if (new_palettes != Palettes::CUSTOM) {
		if (_map.palette() == "PALETTE_NITE" || _map.palette() == "PALETTE_DARK" ||
			_map.palette() == "2" || _map.palette() == "4") {
			new_palettes = Palettes::NITE;
		}
		else if (_map.environment() == "INDOOR" || _map.environment() == "GATE" ||
			_map.environment() == "3" || _map.environment() == "6") {
			new_palettes = Palettes::INDOOR;
		}
		else if (_map.palette() == "PALETTE_MORN" || _map.palette() == "3") {
			new_palettes = Palettes::MORN;
		}
		else {
			new_palettes = Palettes::DAY;
		}
	}
	if (new_palettes != palettes()) {
		_palettes->value((int)new_palettes);
		palettes_cb(NULL, this);
		update_palettes();
	}

	// load roof colors if applicable
	if (auto_load_roof_colors() && _map.group() && _map.is_outside()) {
		load_roof_colors(true);
	}

    {char map_name[FL_PATH_MAX]={};remove_dot_ext(_blk_file.c_str(),map_name);Color::read_outdoor_colors(_directory,_map.group(),map_name);}
    palettes_cb(nullptr,this);
    char project_map_name[FL_PATH_MAX] = {};
    if (filename) remove_dot_ext(filename, project_map_name);
    _connections->load(directory, project_map_name);
    load_project_points();
    update_layout();

	// load map events if applicable and they exist
	if (auto_load_events() && filename) {
		char map_name[FL_PATH_MAX] = {};
		remove_dot_ext(filename, map_name);
		Config::event_script_path(buffer, directory, map_name);
		if (!file_exists(buffer)) {
			strcpy(buffer, filename);
			fl_filename_setext(buffer, ".asm");
		}
		if (file_exists(buffer)) {
			load_events(buffer);
		}
	}

	update_active_controls();
	update_labels();
	update_status((Block *)NULL);

	if (filename) {
		store_recent_map();
	}

	redraw();
}

void Main_Window::open_recent(int n) {
	if (n < 0 || n >= NUM_RECENT || _recent[n].empty()) {
		return;
	}

	const char *filename = _recent[n].c_str();
	open_map(filename);
}

void Main_Window::warp_to_map(Event *e) {
    auto destination = e->warp_destination();
    auto map = _connections->project().by_id(e->warp_map_id());
    if (map) destination.first = map->name;
    if (destination.first.empty()) return;
    char filename[FL_PATH_MAX] = {};
    strcpy(filename, _blk_file.c_str());
    strcpy(const_cast<char *>(fl_filename_name(filename)), destination.first.c_str());
    strcat(filename, fl_filename_ext(_blk_file.c_str()));
    if (file_exists(filename)) open_map(filename);
    else {
        _error_dialog->message(std::string("Cannot resolve warp destination: ") + destination.first);
        _error_dialog->show(this);
    }
}

void Main_Window::load_events(const char *filename) {
    _object_sprites.load(_directory);
	Map_Events::Result et = _map_events.read_events(filename);
	if (et != Map_Events::Result::MAP_EVENTS_OK) {
		const char *basename = fl_filename_name(filename);
		std::string msg = "Error reading ";
		msg = msg + basename + "!\n\n" + Map_Events::error_message(et);
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return;
	}

	_map_events.resize_events(_map_group->x(), _map_group->y(), metatile_size() / 2);
	size_t n = _map_events.size();
	for (size_t i = 0; i < n; i++) {
		Event *event = _map_events.event(i);
		event->callback((Fl_Callback *)change_event_cb, this);
		_map_group->add(event);
	}

	_asm_file = filename;
	for (auto point : _project_points) { _map_group->remove(point); _map_group->add(point); }
}

void Main_Window::unload_events() {
	size_t n = _map_events.size();
	for (size_t i = 0; i < n; i++) {
		Event *event = _map_events.event(i);
		_map_group->remove(event);
		delete event;
	}
	_map_events.clear();
	_asm_file = "";
}

void Main_Window::view_event_script(Event *e) {
#ifdef _WIN32
	HWND hwnd = fl_xid(this);
	wchar_t filename[FL_PATH_MAX] = {};
	fl_utf8towc(_asm_file.c_str(), _asm_file.length(), filename, FL_PATH_MAX);

	if (e) {
		wchar_t directory[FL_PATH_MAX] = {}, program[FL_PATH_MAX] = {};
		GetCurrentDirectory(FL_PATH_MAX, directory);
		FindExecutable(filename, directory, program);

		std::wstringstream wss;
		// Notepad2 or Notepad3: /g <#> <filename>
		if (ends_with_ignore_case(program, L"notepad2.exe") || ends_with_ignore_case(program, L"notepad3.exe")) {
			wss << L"/g " << e->line() << L" \"" << filename << L"\"";
		}
		// Notepad++: -n<#> <filename>
		else if (ends_with_ignore_case(program, L"notepad++.exe")) {
			wss << L"-n" << e->line() << L" \"" << filename << L"\"";
		}
		// VS Code: -g <filename>:<#>
		else if (ends_with_ignore_case(program, L"code.exe")) {
			wss << L"-g \"" << filename << L"\":" << e->line();
		}
		// Sublime Text: <filename>:<#>
		else if (ends_with_ignore_case(program, L"subl.exe") || ends_with_ignore_case(program, L"sublime_text.exe")) {
			wss << L"\"" << filename << L"\":" << e->line();
		}

		std::wstring params = wss.str();
		if (!params.empty()) {
			ShellExecute(hwnd, L"open", program, params.c_str(), NULL, SW_SHOW);
			return;
		}
	}

	ShellExecute(hwnd, L"edit", filename, NULL, NULL, SW_SHOW);
#else
	if (fork() == 0) {
		execl("/usr/bin/xdg-open", "xdg-open", _asm_file.c_str(), NULL);
		exit(EXIT_SUCCESS);
	}
#endif
}

void Main_Window::load_palettes(const char *filename) {
	if (_edited_palettes) {
		const char *basename = fl_filename_name(filename);
		std::string msg = "The palettes have been edited!\n\n";
		msg = msg + "Load " + basename + " anyway?";
		_unsaved_dialog->message(msg);
		_unsaved_dialog->show(this);
		if (_unsaved_dialog->canceled()) { return; }
	}

	Palettes new_palettes = Color::read_palettes(filename, palettes());
	_edited_palettes = false;
	if (new_palettes != palettes()) {
		_palettes->value((int)new_palettes);
		palettes_cb(NULL, this);
	}
	update_palettes();
}

void Main_Window::load_roof_colors(bool quiet) {
	char buffer[FL_PATH_MAX] = {};
	Config::roofs_pal_path(buffer, _directory.c_str());

	if (_edited_palettes) {
		const char *basename = fl_filename_name(buffer);
		std::string msg = "The palettes have been edited!\n\n";
		msg = msg + "Load " + basename + " anyway?";
		_unsaved_dialog->message(msg);
		_unsaved_dialog->show(this);
		if (_unsaved_dialog->canceled()) { return; }
	}

	if (!Color::read_roof_colors(buffer, _map.group(), _roof_palettes)) {
		Config::roofs_pal_path(buffer, "");
		if (quiet) {
			std::string msg = "Warning: Could not read ";
			msg = msg + buffer + "!";
			_warning_dialog->message(msg);
			_warning_dialog->show(this);
		}
		else {
			std::string msg = "Could not read ";
			msg = msg + buffer + "!";
			_error_dialog->message(msg);
			_error_dialog->show(this);
		}
	}
	else {
		update_palettes();
		if (!quiet) {
			std::string msg = "Loaded roof colors for map group ";
			msg = msg + std::to_string(_map.group()) + "!";
			_success_dialog->message(msg);
			_success_dialog->show(this);
		}
	}
}

bool Main_Window::read_metatile_data(const char *tileset_name, const char *roof_name) {
	char buffer[FL_PATH_MAX] = {};

	Tileset &tileset = _metatileset.tileset();
	tileset.name(tileset_name);
	tileset.roof_name(roof_name);

	const char *directory = _directory.c_str();

	Config::tileset_path(buffer, directory, tileset_name);
	char b_buffer[FL_PATH_MAX] = {}, a_buffer[FL_PATH_MAX] = {};
	bool has_before = Config::tileset_before_path(b_buffer, directory, tileset_name);
	bool has_after = Config::tileset_after_path(a_buffer, directory, tileset_name);
	Tileset::Result rt = tileset.read_graphics(buffer, has_before ? b_buffer : NULL, has_after ? a_buffer : NULL, palettes());
	// 'allow_512_tiles' becomes true if the tileset uses more than 256 tiles
	update_512_tile_controls();
	if (rt != Tileset::Result::GFX_OK) {
		Config::tileset_path(buffer, "", tileset_name);
		std::string msg = "Error reading ";
		msg = msg + buffer + "!\n\n" + Tileset::error_message(rt);
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return false;
	}

	Config::metatileset_path(buffer, directory, tileset_name);
	Metatileset::Result rm = _metatileset.read_metatiles(buffer);
	if (rm == Metatileset::Result::META_TOO_SHORT || rm == Metatileset::Result::META_TOO_LONG) {
		Config::metatileset_path(buffer, "", tileset_name);
		std::string msg = "Warning: ";
		msg = msg + buffer + ":\n\n" + Metatileset::error_message(rm);
		_warning_dialog->message(msg);
		_warning_dialog->show(this);
	}
	else if (rm != Metatileset::Result::META_OK) {
		_metatileset.clear();
		Config::metatileset_path(buffer, "", tileset_name);
		std::string msg = "Error reading ";
		msg = msg + buffer + "!\n\n" + Metatileset::error_message(rm);
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return false;
	}

	Config::attributes_path(buffer, directory, tileset_name);
	rm = _metatileset.read_attributes(buffer);
	// 'allow_512_tiles' becomes true if a metatile uses a tile index greater than $0ff
	update_512_tile_controls();
	if (rm == Metatileset::Result::META_TOO_SHORT || rm == Metatileset::Result::META_TOO_LONG) {
		Config::attributes_path(buffer, "", tileset_name);
		std::string msg = "Warning: ";
		msg = msg + buffer + ":\n\n" + Metatileset::error_message(rm);
		_warning_dialog->message(msg);
		_warning_dialog->show(this);
	}
	else if (rm != Metatileset::Result::META_OK) {
		_metatileset.clear();
		Config::attributes_path(buffer, "", tileset_name);
		std::string msg = "Error reading ";
		msg = msg + buffer + "!\n\n" + Metatileset::error_message(rm);
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return false;
	}

	bool bin_collisions = Config::collisions_path(buffer, directory, tileset_name);
	_metatileset.bin_collisions(bin_collisions);
	rm = _metatileset.read_collisions(buffer);
	_has_collisions = (rm == Metatileset::Result::META_OK);

	if (tileset.has_roof()) {
		Config::roof_path(buffer, directory, roof_name);
		rt = tileset.read_roof_graphics(buffer);
		if (rt != Tileset::Result::GFX_OK) {
			Config::roof_path(buffer, "", roof_name);
			std::string msg = "Error reading ";
			msg = msg + buffer + "!\n\n" + Tileset::error_message(rt);
			_warning_dialog->message(msg);
			_warning_dialog->show(this);
		}
	}

	return true;
}

void Main_Window::add_sub_metatiles(size_t n) {
	size_t s = _metatileset.size();
	if (n == s) { return; }
	_metatileset.size(n);
	force_add_sub_metatiles(s, n);
}

void Main_Window::force_add_sub_metatiles(size_t s, size_t n) {
	int ms = metatile_size();

	if (n > s) {
		// add metatiles
		for (size_t i = (int)s; i < n; i++) {
			int x = ms * (i % METATILES_PER_ROW), y = ms * (i / METATILES_PER_ROW);
			Metatile_Button *mtb = new Metatile_Button(_sidebar->x() + x, _sidebar->y() - _sidebar->yposition() + y, ms, (uint8_t)i);
			mtb->callback((Fl_Callback *)select_metatile_cb, this);
			_sidebar->add(mtb);
			_metatile_buttons[i] = mtb;
		}
	}
	else if (n < s) {
		// remove metatiles
		if (_clipboard.id() >= n) {
			_copied = false;
		}
		for (auto it = _metatile_hotkeys.begin(); it != _metatile_hotkeys.end();) {
			uint8_t id = it->first;
			if (id >= n) {
				int key = it->second;
				_hotkey_metatiles.erase(key);
				_metatile_hotkeys.erase(it++);
			}
			else {
				++it;
			}
		}
		if (_selected->id() >= n) {
			_selected = _metatile_buttons[0];
			_selected->setonly();
			_sidebar->scroll_to(0, 0);
		}
		for (size_t i = n; i < s; i++) {
			_sidebar->remove((int)n);
			_metatile_buttons[i] = NULL;
		}
		int k = ms * ((int)(n - 1) / METATILES_PER_ROW + 1);
		if (_sidebar->yposition() + _sidebar->h() > k) {
			_sidebar->scroll_to(0, std::max(k - _sidebar->h(), 0));
		}
	}

	_sidebar->size(ms * METATILES_PER_ROW + Fl::scrollbar_size(), _sidebar->h());
	_sidebar->init_sizes();
	_sidebar->contents(ms * METATILES_PER_ROW, ms * (((int)_metatileset.size() + METATILES_PER_ROW - 1) / METATILES_PER_ROW));

	Tileset &tileset = _metatileset.tileset();
	_block_window->tileset(&tileset);
	_tileset_window->tileset(&tileset);
	_roof_window->tileset(&tileset);

	update_labels();
	update_status((Block *)NULL);

	redraw();
}

void Main_Window::resize_map(int w, int h) {
	int dw = w - _map.width(), dh = h - _map.height();

	int px, py;
	switch (_resize_dialog->horizontal_anchor()) {
	case Resize_Dialog::Hor_Align::LEFT:
		px = 0;
		break;
	case Resize_Dialog::Hor_Align::RIGHT:
		px = dw;
		break;
	case Resize_Dialog::Hor_Align::CENTER:
	default:
		px = dw / 2;
	}
	switch (_resize_dialog->vertical_anchor()) {
	case Resize_Dialog::Vert_Align::TOP:
		py = 0;
		break;
	case Resize_Dialog::Vert_Align::BOTTOM:
		py = dh;
		break;
	case Resize_Dialog::Vert_Align::MIDDLE:
	default:
		py = dh / 2;
	}

	while (_map_group->children()) {
		_map_group->remove(0);
	}
	int mx = std::max(px, 0), my = std::max(py, 0), mw = std::min(w, _map.width() + px), mh = std::min(h, _map.height() + py);
	for (int y = 0; y < py; y++) {
		for (int x = 0; x < w; x++) {
			_map_group->add(new Block());
		}
	}
	for (int y = my; y < mh; y++) {
		for (int x = 0; x < px; x++) {
			_map_group->add(new Block());
		}
		for (int x = mx; x < mw; x++) {
			_map_group->add(_map.block((uint8_t)(x - px), (uint8_t)(y - py)));
		}
		for (int x = mw; x < w; x++) {
			_map_group->add(new Block());
		}
	}
	for (int y = mh; y < h; y++) {
		for (int x = 0; x < w; x++) {
			_map_group->add(new Block());
		}
	}
	size_t n = _map_events.size();
	int sx = _map_group->x();
	int sy = _map_group->y();
	for (size_t i = 0; i < n; i++) {
		Event *e = _map_events.event(i);
		if (px || py) {
			int rx = (int)e->event_x() + px * 2;
			int ry = (int)e->event_y() + py * 2;
			int16_t ex = std::clamp((int16_t)rx, MIN_EVENT_COORD, MAX_EVENT_COORD);
			int16_t ey = std::clamp((int16_t)ry, MIN_EVENT_COORD, MAX_EVENT_COORD);
			e->coords(ex, ey);
			e->reposition(sx, sy);
			e->update_tooltip();
			_map_events.modified(true);
		}
		_map_group->add(e);
	}

	int ms = metatile_size();
	_map_group->size(ms * ((int)w + EVENT_MARGIN), ms * ((int)h + EVENT_MARGIN));
	_map.size((uint8_t)w, (uint8_t)h);
	int i = 0;
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			Block *block = (Block *)_map_group->child(i++);
			block->coords((uint8_t)y, (uint8_t)x);
			block->callback((Fl_Callback *)change_block_cb, this);
			_map.block((uint8_t)x, (uint8_t)y, block);
		}
	}
	_map.resize_blocks(_map_group->x(), _map_group->y(), ms);

	_map_scroll->scroll_to(0, 0);
	_map_scroll->init_sizes();
	_map_events.resize_events(_map_group->x(), _map_group->y(), ms / 2);
	position_project_overlays();
	_map_scroll->contents(_map_group->w(), _map_group->h());

	_map.modified(true);
    update_layout();
	redraw();
}

bool Main_Window::save_map(bool force) {
	const char *filename = _blk_file.c_str();
	const char *basename = fl_filename_name(filename);

	if (_map.modified() && _map.other_modified(filename)) {
		std::string msg = basename;
		msg = msg + " was modified by another program!\n\n"
			"Save the map and overwrite it anyway?";
		_unsaved_dialog->message(msg);
		_unsaved_dialog->show(this);
		if (_unsaved_dialog->canceled()) { return true; }
	}

	if (_map.modified() || force) {
		if (!_map.write_blocks(filename)) {
			std::string msg = "Could not write to ";
			msg = msg + basename + "!";
			_error_dialog->message(msg);
			_error_dialog->show(this);
			return false;
		}

		size_t w = _map.width(), h = _map.height();
		size_t b = (w + MAP_MARGIN * 2) * (h + MAP_MARGIN * 2);
		size_t s = Config::overworld_map_size();
		if (b > s) {
			std::ostringstream ss;
			ss << "A " << w << " x " << h << " map will overflow a "
				<< s << "-byte buffer!\n\n"
				<< "Make sure the overworld map block buffer in WRAM\n"
				"(wOverworldMapBlocks, wOverworldMap, or OverworldMap)\n"
				"has at least " << b << " bytes.";
			_warning_dialog->message(ss.str());
			_warning_dialog->show(this);
		}

		_map.modified(false);
	}

	if (force) {
		store_recent_map();
	}

	std::string msg = "Saved ";
	msg = msg + basename + "!";
	_success_dialog->message(msg);
	_success_dialog->show(this);

	return true;
}

bool Main_Window::save_metatileset() {
	const char *directory = _directory.c_str();
	const char *tileset_name = _metatileset.tileset().name();

	char filename[FL_PATH_MAX] = {};
	Config::metatileset_path(filename, directory, tileset_name);
	const char *basename = fl_filename_name(filename);

	char filename_attr[FL_PATH_MAX] = {};
	Config::attributes_path(filename_attr, directory, tileset_name);
	const char *basename_attr = fl_filename_name(filename_attr);

	char filename_coll[FL_PATH_MAX] = {};
	Config::collisions_path(filename_coll, directory, tileset_name);
	const char *basename_coll = fl_filename_name(filename_coll);

	if (_metatileset.modified()) {
		if (_metatileset.other_modified(filename)) {
			std::string msg = basename;
			msg = msg + " was modified by another program!\n\n"
				"Save the blockset and overwrite it anyway?";
			_unsaved_dialog->message(msg);
			_unsaved_dialog->show(this);
			if (_unsaved_dialog->canceled()) { return true; }
		}

		if (!_metatileset.write_metatiles(filename)) {
			std::string msg = "Could not write to ";
			msg = msg + basename + "!";
			_error_dialog->message(msg);
			_error_dialog->show(this);
			return false;
		}

		if (_metatileset.other_modified_attributes(filename_attr)) {
			std::string msg = basename_attr;
			msg = msg + " was modified by another program!\n\n"
				"Save the attributes and overwrite it anyway?";
			_unsaved_dialog->message(msg);
			_unsaved_dialog->show(this);
			if (_unsaved_dialog->canceled()) { return true; }
		}

		if (!_metatileset.write_attributes(filename_attr)) {
			std::string msg = "Could not write to ";
			msg = msg + basename_attr + "!";
			_error_dialog->message(msg);
			_error_dialog->show(this);
			return false;
		}

		if (_has_collisions) {
			if (_metatileset.other_modified_collisions(filename_coll)) {
				std::string msg = basename_coll;
				msg = msg + " was modified by another program!\n\n"
					"Save the collisions and overwrite it anyway?";
				_unsaved_dialog->message(msg);
				_unsaved_dialog->show(this);
				if (_unsaved_dialog->canceled()) { return true; }
			}

			if (!_metatileset.write_collisions(filename_coll)) {
				std::string msg = "Could not write to ";
				msg = msg + basename_coll + "!";
				_error_dialog->message(msg);
				_error_dialog->show(this);
			}
		}

		_metatileset.modified(false);
	}

	std::string msg = "Saved ";
	msg = msg + basename;
	if (_has_collisions) {
		msg = msg + ", " + basename_attr + ",\nand " + basename_coll;
	}
	else {
		msg = msg + "\nand " + basename_attr;
	}
	msg = msg + "!";
	_success_dialog->message(msg);
	_success_dialog->show(this);

	return true;
}

bool Main_Window::save_tileset() {
	_metatileset.trim_tileset();

	Tileset &tileset = _metatileset.tileset();

	char filename[FL_PATH_MAX] = {}, b_filename[FL_PATH_MAX] = {}, a_filename[FL_PATH_MAX] = {};
	const char *directory = _directory.c_str();
	const char *tileset_name = tileset.name();

	if (!tileset.modified()) {
		std::string msg = "Saved ";
		msg = msg + tileset_name + "!";
		_success_dialog->message(msg);
		_success_dialog->show(this);
		return true;
	}

	Config::tileset_png_paths(filename, b_filename, a_filename, directory, tileset_name);
	const char *basename = fl_filename_name(filename);

	const char *mod_basename = NULL;
	if (tileset.other_modified(filename)) {
		mod_basename = basename;
	}
	else if (tileset.other_modified_before(b_filename)) {
		mod_basename = fl_filename_name(b_filename);
	}
	else if (tileset.other_modified_before(a_filename)) {
		mod_basename = fl_filename_name(a_filename);
	}
	if (mod_basename) {
		std::string msg = mod_basename;
		msg = msg + " was modified by another program!\n\n"
			"Save the tileset and overwrite it anyway?";
		_unsaved_dialog->message(msg);
		_unsaved_dialog->show(this);
		if (_unsaved_dialog->canceled()) { return true; }
	}

	if (const char *ff = tileset.write_graphics(filename, b_filename, a_filename); ff) {
		const char *bff = fl_filename_name(ff);
		std::string msg = "Could not write to ";
		msg = msg + bff + "!";
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return false;
	}
	else {
		std::string msg = "Saved ";
		msg = msg + basename + "!";
		_success_dialog->message(msg);
		_success_dialog->show(this);
	}

	tileset.modified(false);
	return true;
}

bool Main_Window::save_roof() {
	Tileset &tileset = _metatileset.tileset();

	char filename[FL_PATH_MAX] = {};
	const char *directory = _directory.c_str();
	const char *roof_name = tileset.roof_name();

	if (!tileset.modified_roof()) {
		std::string msg = "Saved ";
		msg = msg + roof_name + "!";
		_success_dialog->message(msg);
		_success_dialog->show(this);
		return true;
	}

	Config::roof_png_path(filename, directory, roof_name);
	const char *basename = fl_filename_name(filename);

	if (tileset.other_modified_roof(filename)) {
		std::string msg = basename;
		msg = msg + " was modified by another program!\n\n"
			"Save the roof and overwrite it anyway?";
		_unsaved_dialog->message(msg);
		_unsaved_dialog->show(this);
		if (_unsaved_dialog->canceled()) { return true; }
	}

	if (!tileset.write_roof_graphics(filename)) {
		std::string msg = "Could not write to ";
		msg = msg + basename + "!";
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return false;
	}

	std::string msg = "Saved ";
	msg = msg + basename + "!";
	_success_dialog->message(msg);
	_success_dialog->show(this);

	tileset.modified_roof(false);
	return true;
}

bool Main_Window::save_event_script() {
	const char *filename = _asm_file.c_str();
	const char *basename = fl_filename_name(filename);

	if (!_map_events.modified()) {
		std::string msg = "Saved ";
		msg = msg + basename + "!";
		_success_dialog->message(msg);
		_success_dialog->show(this);
		return true;
	}


	if (!_map_events.write_event_script(filename)) {
		std::string msg = "Could not write to ";
		msg = msg + basename + "!\n" + _map_events.save_error();
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return false;
	}

	std::string msg = "Saved ";
	msg = msg + basename + "!";
	_success_dialog->message(msg);
	_success_dialog->show(this);

	_map_events.modified(false);
	return true;
}

bool Main_Window::export_palettes(const char *filename) {
	const char *basename = fl_filename_name(filename);

	if (!Color::write_palettes(filename)) {
		std::string msg = "Could not write to ";
		msg = msg + basename + "!";
		_error_dialog->message(msg);
		_error_dialog->show(this);
		return false;
	}

	std::string msg = "Exported ";
	msg = msg + basename + "!";
	_success_dialog->message(msg);
	_success_dialog->show(this);

	_edited_palettes = false;
	return true;
}

void Main_Window::print_map() {
	size_t nb = _map.size();
	for (size_t i = 0; i < nb; i++) {
		Block *b = _map.block(i);
		b->print();
	}
	if (Config::print_events()) {
		size_t ne = _map_events.size();
		for (size_t i = 0; i < ne; i++) {
			Event *e = _map_events.event(i);
			e->print(Config::print_warp_ids());
		}
	}
}

void Main_Window::edit_metatile(Metatile *mt) {
	for (int y = 0; y < METATILE_SIZE; y++) {
		for (int x = 0; x < METATILE_SIZE; x++) {
			const Chip *c = _block_window->const_chip(x, y);
			mt->copy(x, y, c);
			for (int i = 0; i < NUM_QUADRANTS; i++) {
				Quadrant q = (Quadrant)i;
				const char *k = _block_window->collision(q);
				mt->collision(q, k);
				uint8_t b = _block_window->bin_collision(q);
				mt->bin_collision(q, b);
			}
		}
	}
	_metatileset.modified(true);
    _connections->invalidate_current_preview();
    if(_weather_preview)_weather_preview->invalidate();
	redraw();
}

void Main_Window::update_icons() {
	bool dark = OS::is_dark_theme(OS::current_theme());
	_grid_tb->image(dark ? GRID_DARK_ICON : GRID_ICON);
	_ids_tb->image(dark ? IDS_DARK_ICON : IDS_ICON);
	_hex_tb->image(dark ? HEX_DARK_ICON : HEX_ICON);
	_blocks_mode_tb->image(dark ? BLOCKS_DARK_ICON : BLOCKS_ICON);
	Image::make_deimage(_new_tb);
	Image::make_deimage(_open_tb);
	Image::make_deimage(_load_event_script_tb);
	Image::make_deimage(_reload_event_script_tb);
	Image::make_deimage(_save_tb);
	Image::make_deimage(_print_tb);
	Image::make_deimage(_undo_tb);
	Image::make_deimage(_redo_tb);
	Image::make_deimage(_grid_tb);
	Image::make_deimage(_rulers_tb);
	Image::make_deimage(_zoom_tb);
	Image::make_deimage(_ids_tb);
	Image::make_deimage(_hex_tb);
	Image::make_deimage(_show_priority_tb);
	Image::make_deimage(_gameboy_screen_tb);
	Image::make_deimage(_show_events_tb);
	Image::make_deimage(_show_warp_ids_tb);
	Image::make_deimage(_blocks_mode_tb);
	Image::make_deimage(_events_mode_tb);
	Image::make_deimage(_add_sub_tb);
	Image::make_deimage(_resize_tb);
	Image::make_deimage(_change_tileset_tb);
	Image::make_deimage(_edit_tileset_tb);
	Image::make_deimage(_change_roof_tb);
	Image::make_deimage(_edit_roof_tb);
	Image::make_deimage(_load_palettes_tb);
	Image::make_deimage(_edit_current_palettes_tb);
	_block_window->update_icons();
	_tileset_window->update_icons();
	_roof_window->update_icons();
}

void Main_Window::update_rulers() {
	if (rulers()) {
		_hor_ruler->show();
		_ver_ruler->show();
		_corner_ruler->show();
	}
	else {
		_hor_ruler->hide();
		_ver_ruler->hide();
		_corner_ruler->hide();
	}
	update_layout();
}

void Main_Window::update_zoom() {
	int sx = _map_scroll->xposition(), sy = _map_scroll->yposition();
	if (zoom()) {
		_map_scroll->scroll_to(sx * 2, sy * 2);
	}
	else {
		_map_scroll->scroll_to(sx / 2, sy / 2);
	}
	update_layout();
}

void Main_Window::update_layout() {
	init_sizes();
	int ms = metatile_size();
	size_t n = _metatileset.size();
	int rs = Fl::scrollbar_size();
	_sidebar->size(ms * METATILES_PER_ROW + rs, _sidebar->h());
	int ox = _sidebar->w() + (rulers() ? rs : 0);
	int oy = rulers() ? rs : 0;
	_hor_ruler->resize(ox, _sidebar->y(), w() - ox, rs);
	_ver_ruler->resize(_sidebar->w(), _sidebar->y() + oy, rs, _sidebar->h() - oy);
	_corner_ruler->resize(_sidebar->w(), _sidebar->y(), rs, rs);
	_map_scroll->resize(ox, _sidebar->y() + oy, w() - ox, _sidebar->h() - oy);
	int gw = ((int)_map.width() + EVENT_MARGIN) * ms, gh = ((int)_map.height() + EVENT_MARGIN) * ms;
	_map_group->resize(ox - _map_scroll->xposition(), _sidebar->y() + oy - _map_scroll->yposition(), gw, gh);
	_sidebar->contents(ms * METATILES_PER_ROW, ms * (((int)n + METATILES_PER_ROW - 1) / METATILES_PER_ROW));
	_map_scroll->contents(_map_group->w(), _map_group->h());
	int sx = _sidebar->x(), sy = _sidebar->y();
	for (size_t i = 0; i < n; i++) {
		Metatile_Button *mt = _metatile_buttons[i];
		int dx = ms * (i % METATILES_PER_ROW), dy = ms * (i / METATILES_PER_ROW);
		mt->resize(sx + dx, sy + dy, ms + 1, ms + 1);
	}
    _connections->layout_canvas();
	int mx = _map_group->x(), my = _map_group->y();
	_map.resize_blocks(mx, my, ms);
	_map_events.resize_events(mx, my, ms / 2);
	position_project_overlays();
}

void Main_Window::update_labels() {
    _metatileset.invalidate_render_cache();
	size_t n = _metatileset.size();
	for (size_t i = 0; i < n; i++) {
		_metatile_buttons[i]->id(_metatile_buttons[i]->id());
	}
	n = _map.size();
	for (size_t i = 0; i < n; i++) {
		_map.block(i)->update_label();
	}
	redraw();
}

void Main_Window::update_palettes() {
    _metatileset.invalidate_render_cache();
    _connections->invalidate_previews();
    if(_weather_preview)_weather_preview->invalidate();
	Tileset &tileset = _metatileset.tileset();
	tileset.update_palettes(palettes());
	redraw();
}

void Main_Window::select_metatile(Metatile_Button *mb) {
	_selected = mb;
	_selected->setonly();
	uint8_t id = mb->id();
	int ms = metatile_size();
	if (ms * (id / METATILES_PER_ROW) >= _sidebar->yposition() + _sidebar->h() - ms / 2) {
		_sidebar->scroll_to(0, ms * (id / METATILES_PER_ROW + 1) - _sidebar->h());
		_sidebar->redraw();
	}
	else if (ms * (id / METATILES_PER_ROW + 1) <= _sidebar->yposition() + ms / 2) {
		_sidebar->scroll_to(0, ms * (id / METATILES_PER_ROW));
		_sidebar->redraw();
	}
}

void Main_Window::drag_and_drop_cb(DnD_Receiver *dndr, Main_Window *mw) {
	Fl_Window *top = Fl::modal();
	if (top && top != mw) { return; }	std::string filename = dndr->text().substr(0, dndr->text().find('\n'));
	mw->open_map(filename.c_str());
}

void Main_Window::new_cb(Fl_Widget *, Main_Window *mw) {
	char directory[FL_PATH_MAX] = {};

	if (!mw->_map.size()) {
		int status = mw->_new_dir_chooser->show();
		if (status == 1) { return; }
		if (status == -1) {
			std::string msg = "Could not get project directory!";
			mw->_error_dialog->message(msg);
			mw->_error_dialog->show(mw);
			return;
		}

		const char *project_dir = mw->_new_dir_chooser->filename();
		strcpy(directory, project_dir);
		strcat(directory, DIR_SEP);
	}
	else {
		strcpy(directory, mw->_directory.c_str());
	}

	Config::project_path_from_blk_path(directory, directory);
	mw->open_map(directory, NULL);
}

void Main_Window::open_cb(Fl_Widget *, Main_Window *mw) {
	int status = mw->_blk_open_chooser->show();
	if (status == 1) { return; }

	const char *filename = mw->_blk_open_chooser->filename();
	const char *basename = fl_filename_name(filename);
	if (status == -1) {
		std::string msg = "Could not open ";
		msg = msg + basename + "!\n\n" + mw->_blk_open_chooser->errmsg();
		mw->_error_dialog->message(msg);
		mw->_error_dialog->show(mw);
		return;
	}

	mw->open_map(filename);
}

void Main_Window::open_recent_cb(Fl_Menu_ *m, Main_Window *mw) {
	int first_recent_i = m->find_index((Fl_Callback *)open_recent_cb);
	int i = m->find_index(m->mvalue()) - first_recent_i;
	mw->open_recent(i);
}

void Main_Window::clear_recent_cb(Fl_Menu_ *, Main_Window *mw) {
	for (int i = 0; i < NUM_RECENT; i++) {
		mw->_recent[i].clear();
		mw->_recent_mis[i]->hide();
	}
}

void Main_Window::close_cb(Fl_Widget *sender, Main_Window *mw) {
	if (!mw->_map.size()) { return; }

	if (mw->unsaved()) {
		std::string msg = mw->modified_filename();
		msg = msg + " has unsaved changes!\n\n"
			"Close it anyway?";
		mw->_unsaved_dialog->message(msg);
		mw->_unsaved_dialog->show(mw);
		if (mw->_unsaved_dialog->canceled()) { return; }
	}

    mw->_item_ball_tb->value(0);
    mw->set_weather(0);
	mw->label(PROGRAM_NAME);
	mw->_sidebar->clear();
	mw->_sidebar->scroll_to(0, 0);
	mw->_sidebar->contents(0, 0);
	std::fill_n(mw->_metatile_buttons, MAX_NUM_METATILES, (Metatile_Button *)NULL);
	mw->_selected = NULL;
	mw->_copied = false;
	mw->_hotkey_metatiles.clear();
	mw->_metatile_hotkeys.clear();
	mw->_project_points.clear();
	std::fill_n(mw->_connection_edges, 4, (Fl_Box *)nullptr);
	mw->_connections->load("", "");
	mw->_map_group->clear();
	mw->_map_group->size(0, 0);
	mw->_map.clear();
	mw->_map_events.clear();
	mw->_map_scroll->scroll_to(0, 0);
	mw->_map_scroll->contents(0, 0);
    mw->_connection_pad_x=mw->_connection_pad_y=0;
	mw->init_sizes();
	mw->update_status((Block *)NULL);
	mw->_directory.clear();
	mw->_blk_file.clear();
	mw->_asm_file.clear();
	mw->_metatileset.clear();
	mw->_block_window->tileset(NULL);
	mw->_tileset_window->tileset(NULL);
	mw->_roof_window->tileset(NULL);

	mw->update_active_controls();
	mw->redraw();
	if (sender && Map_Tabs::instance) Map_Tabs::instance->close(mw);
}

void Main_Window::save_cb(Fl_Widget *w, Main_Window *mw) {
	if (!mw->_map.size()) { return; }
	if (!mw->_connections->save()) return;
	bool other_modified = false;
	if (mw->_metatileset.const_tileset().modified()) {
		save_tileset_cb(w, mw);
		other_modified = true;
	}
	if (mw->_metatileset.const_tileset().modified_roof()) {
		save_roof_cb(w, mw);
		other_modified = true;
	}
	if (mw->_metatileset.modified()) {
		save_metatiles_cb(w, mw);
		other_modified = true;
	}
	if (mw->_map_events.modified()) {
		save_event_script_cb(w, mw);
		other_modified = true;
	}
	if (other_modified && !mw->_map.modified()) { return; }
	save_map_cb(w, mw);
}

void Main_Window::save_as_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }

	int status = mw->_blk_save_chooser->show();
	if (status == 1) { return; }

	char filename[FL_PATH_MAX] = {};
	add_dot_ext(mw->_blk_save_chooser->filename(), ".ablk", filename);
	const char *basename = fl_filename_name(filename);

	if (status == -1) {
		std::string msg = "Could not open ";
		msg = msg + basename + "!\n\n" + mw->_blk_save_chooser->errmsg();
		mw->_error_dialog->message(msg);
		mw->_error_dialog->show(mw);
		return;
	}

	char directory[FL_PATH_MAX] = {};
	if (!Config::project_path_from_blk_path(filename, directory)) {
		std::string msg = "Could not get project directory for ";
		msg = msg + basename + "!";
		mw->_error_dialog->message(msg);
		mw->_error_dialog->show(mw);
		return;
	}

	mw->_directory.assign(directory);
	mw->_navel_cable.load(directory);
	mw->_blk_file.assign(filename);

	char buffer[FL_PATH_MAX] = {};
	sprintf(buffer, PROGRAM_NAME " - %s", basename);
	mw->copy_label(buffer);

	strcpy(buffer, basename);
	fl_filename_setext(buffer, FL_PATH_MAX, ".png");
	mw->_png_chooser->preset_file(buffer);

	mw->save_map(true);
}

void Main_Window::save_map_cb(Fl_Widget *w, Main_Window *mw) {
	if (mw->_blk_file.empty()) {
		save_as_cb(w, mw);
	}
	else {
		mw->save_map(false);
	}
}

void Main_Window::save_metatiles_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }
	mw->save_metatileset();
}

void Main_Window::save_tileset_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }
	mw->save_tileset();
}

void Main_Window::save_roof_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size() || !mw->_metatileset.const_tileset().num_roof_tiles()) { return; }
	mw->save_roof();
}

void Main_Window::load_event_script_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }

	int status = mw->_asm_chooser->show();
	if (status == 1) { return; }

	const char *filename = mw->_asm_chooser->filename();
	const char *basename = fl_filename_name(filename);
	if (status == -1) {
		std::string msg = "Could not open ";
		msg = msg + basename + "!\n\n" + mw->_asm_chooser->errmsg();
		mw->_error_dialog->message(msg);
		mw->_error_dialog->show(mw);
		return;
	}

	if (mw->_map_events.modified()) {
		std::string msg = "The events have been edited!\n\n";
		msg = msg + "Load " + basename + " anyway?";
		mw->_unsaved_dialog->message(msg);
		mw->_unsaved_dialog->show(mw);
		if (mw->_unsaved_dialog->canceled()) { return; }
	}

	mw->unload_events();
	mw->load_events(filename);

	mw->update_active_controls();
	mw->redraw();
}

void Main_Window::view_event_script_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map_events.loaded()) { return; }
	mw->view_event_script(NULL);
}

void Main_Window::save_event_script_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map_events.loaded()) { return; }
	mw->save_event_script();
}

void Main_Window::reload_event_script_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map_events.loaded()) { return; }

	if (mw->_map_events.modified()) {
		const char *basename = fl_filename_name(mw->_asm_file.c_str());
		std::string msg = "The events have been edited!\n\n";
		msg = msg + "Reload " + basename + " anyway?";
		mw->_unsaved_dialog->message(msg);
		mw->_unsaved_dialog->show(mw);
		if (mw->_unsaved_dialog->canceled()) { return; }
	}

	std::string filename(mw->_asm_file);
	mw->unload_events();
	mw->load_events(filename.c_str());

	mw->update_active_controls();
	mw->redraw();
}

void Main_Window::unload_event_script_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map_events.loaded()) { return; }

	if (mw->_map_events.modified()) {
		const char *basename = fl_filename_name(mw->_asm_file.c_str());
		std::string msg = "The events have been edited!\n\n";
		msg = msg + "Unload " + basename + " anyway?";
		mw->_unsaved_dialog->message(msg);
		mw->_unsaved_dialog->show(mw);
		if (mw->_unsaved_dialog->canceled()) { return; }
	}

	mw->unload_events();

	mw->update_active_controls();
	mw->redraw();
}

void Main_Window::load_roof_colors_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }

	if (!mw->_map.group()) {
		std::string msg = "The map's group is unknown!";
		mw->_error_dialog->message(msg);
		mw->_error_dialog->show(mw);
		return;
	}

	mw->load_roof_colors(false);
}

void Main_Window::load_palettes_cb(Fl_Widget *, Main_Window *mw) {
	int status = mw->_pal_load_chooser->show();
	if (status == 1) { return; }

	const char *filename = mw->_pal_load_chooser->filename();
	const char *basename = fl_filename_name(filename);
	if (status == -1) {
		std::string msg = "Could not open ";
		msg = msg + basename + "!\n\n" + mw->_pal_load_chooser->errmsg();
		mw->_error_dialog->message(msg);
		mw->_error_dialog->show(mw);
		return;
	}

	mw->load_palettes(filename);

	mw->update_active_controls();
	mw->redraw();
}

void Main_Window::export_palettes_cb(Fl_Widget *, Main_Window *mw) {
	int status = mw->_pal_save_chooser->show();
	if (status == 1) { return; }

	char filename[FL_PATH_MAX] = {};
	add_dot_ext(mw->_pal_save_chooser->filename(), ".pal", filename);
	const char *basename = fl_filename_name(filename);

	if (status == -1) {
		std::string msg = "Could not open ";
		msg = msg + basename + "!\n\n" + mw->_pal_save_chooser->errmsg();
		mw->_error_dialog->message(msg);
		mw->_error_dialog->show(mw);
		return;
	}

	mw->export_palettes(filename);
}

void Main_Window::print_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }

	mw->_print_options_dialog->show(mw);
	Config::print_grid(mw->_print_options_dialog->grid());
	Config::print_ids(mw->_print_options_dialog->ids());
	Config::print_priority(mw->_print_options_dialog->priority());
	Config::print_events(mw->_print_options_dialog->events());
	Config::print_warp_ids(mw->_print_options_dialog->warp_ids());
	if (mw->_print_options_dialog->canceled()) { return; }
    Preferences::set("print-guide-book",mw->_print_options_dialog->guide_book());Preferences::flush();

	int w = (int)mw->_map.width() * METATILE_PX_SIZE, h = (int)mw->_map.height() * METATILE_PX_SIZE;
    if(mw->_print_options_dialog->connections() || mw->_print_options_dialog->border_tiles()){int x,y;mw->_connections->print_bounds(x,y,w,h,mw->_print_options_dialog->border_tiles(),mw->_print_options_dialog->connections());}
	if (mw->_print_options_dialog->copied()) {
		float scale = fl_override_scale();
		Fl_Copy_Surface *surface = new Fl_Copy_Surface(w, h);
		surface->set_current();
		mw->print_output();
		delete surface;
		Fl_Display_Device::display_device()->set_current();
		fl_restore_scale(scale);

		std::string msg = "Copied to clipboard!";
		mw->_success_dialog->message(msg);
		mw->_success_dialog->show(mw);
	}
	else {
		int status = mw->_png_chooser->show();
		if (status == 1) { return; }

		char filename[FL_PATH_MAX] = {};
		add_dot_ext(mw->_png_chooser->filename(), ".png", filename);
		const char *basename = fl_filename_name(filename);

		if (status == -1) {
			std::string msg = "Could not print to ";
			msg = msg + basename + "!\n\n" + mw->_png_chooser->errmsg();
			mw->_error_dialog->message(msg);
			mw->_error_dialog->show(mw);
			return;
		}

		Fl_Image_Surface *surface = new Fl_Image_Surface(w, h);
		surface->set_current();
		mw->print_output();
		Fl_RGB_Image *image = surface->image();
		delete surface;
		Fl_Display_Device::display_device()->set_current();

		Image::Result result = Image::write_rgb_image(filename, image);
        delete image;
		if (result != Image::Result::IMAGE_OK) {
			std::string msg = "Could not print to ";
			msg = msg + basename + "!\n\n" + Image::error_message(result);
			mw->_error_dialog->message(msg);
			mw->_error_dialog->show(mw);
		}
		else {
			std::string msg = "Printed ";
			msg = msg + basename + "!";
			mw->_success_dialog->message(msg);
			mw->_success_dialog->show(mw);
		}
	}
}

void Main_Window::exit_cb(Fl_Widget *, Main_Window *mw) {
	// Override default behavior of Esc to close main window
	if (Fl::event() == FL_SHORTCUT && Fl::event_key() == FL_Escape) { return; }

	if (Map_Tabs::instance && !Map_Tabs::instance->confirm_exit()) return;

    // Save global window state from the tab host.
    auto host=mw->top_window();
    Preferences::set("theme", (int)OS::current_theme());
    Preferences::set("x", host->fullscreen_active() ? mw->_wx : host->x());
    Preferences::set("y", host->fullscreen_active() ? mw->_wy : host->y());
    Preferences::set("w", host->fullscreen_active() ? mw->_ww : host->w());
    Preferences::set("h", host->fullscreen_active() ? mw->_wh : host->h());
    Preferences::set("fullscreen", host->fullscreen_active());
    Preferences::set("maximized", host->maximize_active());
	Preferences::set("mode", (int)mw->mode());
	Preferences::set("grid", mw->grid());
	Preferences::set("rulers", mw->rulers());
	Preferences::set("zoom", mw->zoom());
	Preferences::set("ids", mw->ids());
	Preferences::set("hex", mw->hex());
	Preferences::set("priority", mw->show_priority());
	Preferences::set("gameboy", mw->gameboy_screen());
	Preferences::set("event", mw->show_events());
	Preferences::set("warp-ids", mw->show_warp_ids());
	Preferences::set("transparent", mw->transparent());
	Preferences::set("palettes", (int)mw->palettes());
	Preferences::set("all512", mw->allow_512_tiles());
	Preferences::set("swap01", mw->arrange_0_before_1());
	Preferences::set("roof-palettes", (int)mw->_roof_palettes);
	Preferences::set("events", mw->auto_load_events());
	Preferences::set("special", mw->auto_load_special_palettes());
	Preferences::set("roofs", mw->auto_load_roof_colors());
	Preferences::set("drag", mw->drag_and_drop());
	Preferences::set("overworld-map", (int)Config::overworld_map_size());
	Preferences::set("print-grid", Config::print_grid());
	Preferences::set("print-ids", Config::print_ids());
	Preferences::set("print-priority", Config::print_priority());
	Preferences::set("print-events", Config::print_events());
	Preferences::set("print-warp-ids", Config::print_warp_ids());
	for (int i = 0; i < NUM_RECENT; i++) {
		Preferences::set_string(Fl_Preferences::Name("recent%d", i), mw->_recent[i]);
	}
	if (mw->_resize_dialog->initialized()) {
		Preferences::set("resize-anchor", mw->_resize_dialog->anchor());
	}

	Preferences::close();

	exit(EXIT_SUCCESS);
}

void Main_Window::undo_cb(Fl_Widget *, Main_Window *mw) {
    mw->_connections->invalidate_current_preview();
    if(mw->_weather_preview)mw->_weather_preview->invalidate();
	if (!mw->_map.size()) { return; }
	mw->_map.undo();
	mw->update_active_controls();
	mw->redraw();
}

void Main_Window::redo_cb(Fl_Widget *, Main_Window *mw) {
    mw->_connections->invalidate_current_preview();
    if(mw->_weather_preview)mw->_weather_preview->invalidate();
	if (!mw->_map.size()) { return; }
	mw->_map.redo();
	mw->update_active_controls();
	mw->redraw();
}

void Main_Window::copy_metatile_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_selected) { return; }
	uint8_t id = mw->_selected->id();
	Metatile *src = mw->_metatileset.metatile(id);
	mw->_clipboard = *src;
	mw->_copied = true;
	mw->update_active_controls();
	mw->redraw();
}

void Main_Window::paste_metatile_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_copied || !mw->_selected) { return; }
	uint8_t id = mw->_selected->id();
	Metatile *dest = mw->_metatileset.metatile(id);
	dest->copy(&mw->_clipboard);
	mw->_metatileset.modified(true);
	mw->redraw();
}

void Main_Window::swap_metatiles_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_copied || !mw->_selected) { return; }
	uint8_t id1 = mw->_clipboard.id(), id2 = mw->_selected->id();
	Metatile *mt1 = mw->_metatileset.metatile(id1), *mt2 = mw->_metatileset.metatile(id2);
	mt1->swap(mt2);
	mw->_metatileset.modified(true);
	mw->redraw();
}

void Main_Window::classic_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_classic_theme();
	mw->_classic_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::aero_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_aero_theme();
	mw->_aero_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::metro_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_metro_theme();
	mw->_metro_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::aqua_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_aqua_theme();
	mw->_aqua_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::greybird_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_greybird_theme();
	mw->_greybird_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::ocean_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_ocean_theme();
	mw->_ocean_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::blue_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_blue_theme();
	mw->_blue_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::olive_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_olive_theme();
	mw->_olive_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::rose_gold_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_rose_gold_theme();
	mw->_rose_gold_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::dark_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_dark_theme();
	mw->_dark_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::brushed_metal_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_brushed_metal_theme();
	mw->_brushed_metal_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::high_contrast_theme_cb(Fl_Menu_ *, Main_Window *mw) {
	OS::use_high_contrast_theme();
	mw->_high_contrast_theme_mi->setonly();
	mw->update_icons();
	mw->redraw();
	mw->_help_window->redraw();
}

void Main_Window::transparent_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->apply_transparency();
    mw->save_view_settings();
}

void Main_Window::full_screen_cb(Fl_Menu_ *m, Main_Window *mw) {
    auto target=mw->top_window();
    if (m->mvalue()->value()) {
        if (!target->maximize_active()) {
            mw->_wx=target->x(); mw->_wy=target->y();
            mw->_ww=target->w(); mw->_wh=target->h();
        }
        target->fullscreen();
    } else target->fullscreen_off();
}

#define SYNC_TB_WITH_M(tb, m) tb->value(m->mvalue()->value())

void Main_Window::grid_cb(Fl_Menu_ *m, Main_Window *mw) {
	SYNC_TB_WITH_M(mw->_grid_tb, m);
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::rulers_cb(Fl_Menu_ *m, Main_Window *mw) {
	SYNC_TB_WITH_M(mw->_rulers_tb, m);
	mw->update_rulers();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::zoom_cb(Fl_Menu_ *m, Main_Window *mw) {
	SYNC_TB_WITH_M(mw->_zoom_tb, m);
	mw->update_zoom();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::ids_cb(Fl_Menu_ *m, Main_Window *mw) {
	SYNC_TB_WITH_M(mw->_ids_tb, m);
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::hex_cb(Fl_Menu_ *m, Main_Window *mw) {
	SYNC_TB_WITH_M(mw->_hex_tb, m);
	mw->update_labels();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::show_priority_cb(Fl_Menu_ *m, Main_Window *mw) {
	SYNC_TB_WITH_M(mw->_show_priority_tb, m);
	mw->update_labels();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::gameboy_screen_cb(Fl_Menu_ *m, Main_Window *mw) {
	SYNC_TB_WITH_M(mw->_gameboy_screen_tb, m);
	mw->update_gameboy_screen();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::show_events_cb(Fl_Menu_ *m, Main_Window *mw) {
	SYNC_TB_WITH_M(mw->_show_events_tb, m);
	mw->update_labels();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::show_warp_ids_cb(Fl_Menu_ *m, Main_Window *mw) {
	SYNC_TB_WITH_M(mw->_show_warp_ids_tb, m);
	mw->update_labels();
	mw->redraw();

    mw->save_view_settings();
}

#undef SYNC_TB_WITH_M

#define SYNC_MI_WITH_TB(tb, mi) if (tb->value()) mi->set(); else mi->clear()

void Main_Window::grid_tb_cb(Toolbar_Toggle_Button *, Main_Window *mw) {
	SYNC_MI_WITH_TB(mw->_grid_tb, mw->_grid_mi);
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::rulers_tb_cb(Toolbar_Toggle_Button *, Main_Window *mw) {
	SYNC_MI_WITH_TB(mw->_rulers_tb, mw->_rulers_mi);
	mw->update_rulers();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::zoom_tb_cb(Toolbar_Toggle_Button *, Main_Window *mw) {
	SYNC_MI_WITH_TB(mw->_zoom_tb, mw->_zoom_mi);
	mw->update_zoom();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::ids_tb_cb(Toolbar_Toggle_Button *, Main_Window *mw) {
	SYNC_MI_WITH_TB(mw->_ids_tb, mw->_ids_mi);
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::hex_tb_cb(Toolbar_Toggle_Button *, Main_Window *mw) {
	SYNC_MI_WITH_TB(mw->_hex_tb, mw->_hex_mi);
	mw->update_labels();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::show_priority_tb_cb(Toolbar_Toggle_Button *, Main_Window *mw) {
	SYNC_MI_WITH_TB(mw->_show_priority_tb, mw->_show_priority_mi);
	mw->update_labels();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::gameboy_screen_tb_cb(Toolbar_Toggle_Button *, Main_Window *mw) {
	SYNC_MI_WITH_TB(mw->_gameboy_screen_tb, mw->_gameboy_screen_mi);
	mw->update_gameboy_screen();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::show_events_tb_cb(Toolbar_Toggle_Button *, Main_Window *mw) {
	SYNC_MI_WITH_TB(mw->_show_events_tb, mw->_show_events_mi);
	mw->update_labels();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::show_warp_ids_tb_cb(Toolbar_Toggle_Button *, Main_Window *mw) {
	SYNC_MI_WITH_TB(mw->_show_warp_ids_tb, mw->_show_warp_ids_mi);
	mw->update_labels();
	mw->redraw();

    mw->save_view_settings();
}

#undef SYNC_MI_WITH_TB

void Main_Window::morn_palettes_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_palettes->value((int)Palettes::MORN);
	mw->update_palettes();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::day_palettes_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_palettes->value((int)Palettes::DAY);
	mw->update_palettes();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::night_palettes_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_palettes->value((int)Palettes::NITE);
	mw->update_palettes();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::darkness_palettes_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_palettes->value((int)Palettes::DARKNESS);
	mw->update_palettes();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::indoor_palettes_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_palettes->value((int)Palettes::INDOOR);
	mw->update_palettes();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::custom_palettes_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_palettes->value((int)Palettes::CUSTOM);
	mw->update_palettes();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::palettes_cb(Dropdown *, Main_Window *mw) {
	Palettes palettes = (Palettes)mw->_palettes->value();
	switch (palettes) {
	case Palettes::SUNSET: mw->_sunset_mi->setonly();break;
    case Palettes::DAWN: mw->_dawn_mi->setonly();break;
    case Palettes::AFTERNOON: mw->_afternoon_mi->setonly();break;
    case Palettes::DUSK: mw->_dusk_mi->setonly();break;
    case Palettes::MORN:     mw->_morn_mi->setonly(); break;
	case Palettes::DAY:      mw->_day_mi->setonly(); break;
	case Palettes::NITE:     mw->_night_mi->setonly(); break;
	case Palettes::DARKNESS: mw->_darkness_mi->setonly(); break;
	case Palettes::INDOOR:   mw->_indoor_mi->setonly(); break;
	case Palettes::CUSTOM:   mw->_custom_mi->setonly(); break;
	}
	mw->update_palettes();
	mw->redraw();

    mw->save_view_settings();
}

void Main_Window::blocks_mode_cb(Fl_Menu_ *, Main_Window *mw) {
    mw->_item_ball_tb->value(0);
	mw->_blocks_mode_tb->setonly();
	mw->mode(Mode::BLOCKS);
	mw->redraw();
}

void Main_Window::events_mode_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_events_mode_tb->setonly();
	mw->mode(Mode::EVENTS);
	mw->redraw();
}

void Main_Window::switch_mode_cb(Fl_Menu_ *, Main_Window *mw) {
	if (mw->mode() == Mode::BLOCKS) {
		mw->_events_mode_mi->setonly();
		mw->_events_mode_tb->setonly();
		mw->mode(Mode::EVENTS);
	}
	else {
		mw->_blocks_mode_mi->setonly();
		mw->_blocks_mode_tb->setonly();
		mw->mode(Mode::BLOCKS);
	}
	mw->update_gameboy_screen();
	mw->redraw();
}

void Main_Window::blocks_mode_tb_cb(Toolbar_Radio_Button *, Main_Window *mw) {
    mw->_item_ball_tb->value(0);
	mw->_blocks_mode_mi->setonly();
	mw->mode(Mode::BLOCKS);
	mw->redraw();
}

void Main_Window::events_mode_tb_cb(Toolbar_Radio_Button *, Main_Window *mw) {
	mw->_events_mode_mi->setonly();
	mw->mode(Mode::EVENTS);
	mw->redraw();
}

void Main_Window::add_sub_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }
	mw->_add_sub_dialog->num_metatiles(mw->_metatileset.size());
	mw->_add_sub_dialog->show(mw);
	if (mw->_add_sub_dialog->canceled()) { return; }
	if (mw->_add_sub_dialog->num_metatiles() != mw->_metatileset.size()) {
		mw->add_sub_metatiles((int)mw->_add_sub_dialog->num_metatiles());
	}
}

void Main_Window::resize_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }
	mw->_resize_dialog->map_size(mw->_map.width(), mw->_map.height());
	mw->_resize_dialog->show(mw);
	if (mw->_resize_dialog->canceled()) { return; }
	if (mw->_resize_dialog->map_width() != mw->_map.width() || mw->_resize_dialog->map_height() != mw->_map.height()) {
		mw->resize_map(mw->_resize_dialog->map_width(), mw->_resize_dialog->map_height());
	}
}

void Main_Window::change_tileset_cb(Fl_Widget *w, Main_Window *mw) {
	if (!mw->_map.size()) { return; }

	const Tileset &tileset = mw->_metatileset.tileset();

	if (mw->_metatileset.modified() || tileset.modified() || tileset.modified_roof()) {
		std::string msg = mw->modified_filename();
		msg = msg + " has unsaved changes!\n\n"
			"Change the tileset anyway?";
		mw->_unsaved_dialog->message(msg);
		mw->_unsaved_dialog->show(mw);
		if (mw->_unsaved_dialog->canceled()) { return; }
	}

	char tileset_name[FL_PATH_MAX] = {};
	strcpy(tileset_name, tileset.name());
	if (w) {
		if (!mw->_tileset_options_dialog->limit_tileset_options(tileset_name)) {
			const char *basename = fl_filename_name(mw->_blk_file.c_str());
			std::string msg = "This is not a valid project!\n\n";
			msg = msg + "Make sure the Options match\n" + basename + ".";
			mw->_error_dialog->message(msg);
			mw->_error_dialog->show(mw);
			return;
		}

		mw->_tileset_options_dialog->show(mw);
		bool canceled = mw->_tileset_options_dialog->canceled();
		if (canceled) { return; }

		strcpy(tileset_name, mw->_tileset_options_dialog->tileset());
	}

	size_t old_size = mw->_metatileset.size();
	mw->_metatileset.clear();

	const char *roof_name = tileset.roof_name();
	if (!mw->read_metatile_data(tileset_name, roof_name)) {
		mw->_map.modified(false);
		mw->_metatileset.modified(false);
		close_cb(NULL, mw);
		return;
	}

	mw->force_add_sub_metatiles(old_size, mw->_metatileset.size());
	mw->_metatileset.modified(false);
	mw->redraw();
}

void Main_Window::edit_tileset_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }

	mw->_tileset_window->tileset(&mw->_metatileset.tileset());
	mw->_tileset_window->show(mw);
	bool canceled = mw->_tileset_window->canceled();
	if (canceled) { return; }

	mw->_tileset_window->apply_modifications();
    mw->_metatileset.invalidate_render_cache();
    mw->_connections->invalidate_current_preview();
    if(mw->_weather_preview)mw->_weather_preview->invalidate();
	mw->redraw();
}

void Main_Window::change_roof_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }

	Tileset &tileset = mw->_metatileset.tileset();

	if (tileset.modified_roof()) {
		char basename[FL_PATH_MAX] = {};
		Config::roof_png_path(basename, "", tileset.roof_name());
		std::string msg = fl_filename_name(basename);
		msg = msg + " has unsaved changes!\n\n"
			"Change the roof anyway?";
		mw->_unsaved_dialog->message(msg);
		mw->_unsaved_dialog->show(mw);
		if (mw->_unsaved_dialog->canceled()) { return; }
	}

	char old_name[FL_PATH_MAX] = {};
	strcpy(old_name, tileset.roof_name());

	if (!mw->_roof_options_dialog->limit_roof_options(old_name)) {
		const char *basename = fl_filename_name(mw->_blk_file.c_str());
		std::string msg = "This is not a valid project!\n\n";
		msg = msg + "Make sure the Options match\n" + basename + ".";
		mw->_error_dialog->message(msg);
		mw->_error_dialog->show(mw);
		return;
	}

	mw->_roof_options_dialog->show(mw);
	bool canceled = mw->_roof_options_dialog->canceled();
	if (canceled) { return; }

	const char *roof_name = mw->_roof_options_dialog->roof();
	tileset.roof_name(roof_name);
	if (tileset.has_roof()) {
		char filename[FL_PATH_MAX] = {};
		Config::roof_path(filename, mw->_directory.c_str(), roof_name);
		Tileset::Result rt = tileset.read_roof_graphics(filename);
		if (rt != Tileset::Result::GFX_OK) {
			Config::roof_path(filename, "", roof_name);
			std::string msg = "Error reading ";
			msg = msg + filename + "!\n\n" + Tileset::error_message(rt);
			mw->_error_dialog->message(msg);
			mw->_error_dialog->show(mw);
		}
	}
	else {
		tileset.clear_roof_graphics();
	}

	mw->update_active_controls();
    mw->_metatileset.invalidate_render_cache();
    mw->_connections->invalidate_current_preview();
    if(mw->_weather_preview)mw->_weather_preview->invalidate();
	mw->redraw();
}

void Main_Window::edit_roof_cb(Fl_Widget *, Main_Window *mw) {
	if (!mw->_map.size()) { return; }

	mw->_roof_window->tileset(&mw->_metatileset.tileset());
	mw->_roof_window->show(mw);
	bool canceled = mw->_roof_window->canceled();
	if (canceled) { return; }

	mw->_roof_window->apply_modifications();
    mw->_metatileset.invalidate_render_cache();
    mw->_connections->invalidate_current_preview();
    if(mw->_weather_preview)mw->_weather_preview->invalidate();
	mw->redraw();
}

void Main_Window::edit_current_palettes_cb(Fl_Widget *, Main_Window *mw) {
	mw->_palette_window->current_palettes(mw->palettes());
	mw->_palette_window->show(mw);
	bool canceled = mw->_palette_window->canceled();
	if (canceled) { return; }

	mw->_edited_palettes = true;
	mw->_palette_window->apply_modifications();
	mw->update_palettes();
	mw->redraw();
}

void Main_Window::allow_512_tiles_cb(Fl_Menu_ *m, Main_Window *mw) {
	Config::allow_512_tiles(!!m->mvalue()->value());
	mw->update_512_tile_controls();
	change_tileset_cb(NULL, mw);
}

void Main_Window::arrange_0_before_1_cb(Fl_Menu_ *m, Main_Window *mw) {
    mw->_metatileset.invalidate_render_cache();
	Config::arrange_0_before_1(!!m->mvalue()->value());
	mw->redraw();
}

void Main_Window::roof_custom_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_roof_custom_mi->setonly();
	mw->_roof_palettes = Roof_Palettes::ROOF_CUSTOM;
}

void Main_Window::roof_day_nite_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_roof_day_nite_mi->setonly();
	mw->_roof_palettes = Roof_Palettes::ROOF_DAY_NITE;
}

void Main_Window::roof_morn_day_nite_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_roof_morn_day_nite_mi->setonly();
	mw->_roof_palettes = Roof_Palettes::ROOF_MORN_DAY_NITE;
}

void Main_Window::roof_day_nite_custom_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_roof_day_nite_custom_mi->setonly();
	mw->_roof_palettes = Roof_Palettes::ROOF_DAY_NITE_CUSTOM;
}

void Main_Window::roof_morn_day_nite_custom_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_roof_morn_day_nite_custom_mi->setonly();
	mw->_roof_palettes = Roof_Palettes::ROOF_MORN_DAY_NITE_CUSTOM;
}

void Main_Window::auto_load_events_cb(Fl_Menu_ *m, Main_Window *mw) {
	if (mw->auto_load_events() == !m->mvalue()->value()) {
		mw->redraw();
	}
}

void Main_Window::auto_load_special_palettes_cb(Fl_Menu_ *m, Main_Window *mw) {
	if (mw->auto_load_special_palettes() == !m->mvalue()->value()) {
		mw->redraw();
	}
}

void Main_Window::auto_load_roof_colors_cb(Fl_Menu_ *m, Main_Window *mw) {
	if (mw->auto_load_roof_colors() == !m->mvalue()->value()) {
		mw->redraw();
	}
}

void Main_Window::drag_and_drop_option_cb(Fl_Menu_ *m, Main_Window *) {
	Config::drag_and_drop(!!m->mvalue()->value());
}

void Main_Window::overworld_map_size_cb(Fl_Menu_ *, Main_Window *mw) {
	mw->_overworld_map_size_dialog->overworld_map_size(Config::overworld_map_size());
	mw->_overworld_map_size_dialog->show(mw);
	if (mw->_overworld_map_size_dialog->canceled()) { return; }
	Config::overworld_map_size(mw->_overworld_map_size_dialog->overworld_map_size());
}

void Main_Window::help_cb(Fl_Widget *, Main_Window *mw) {
	mw->_help_window->show(mw);
}

void Main_Window::about_cb(Fl_Widget *, Main_Window *mw) {
	mw->_about_dialog->show(mw);
}

void Main_Window::select_metatile_cb(Metatile_Button *mb, Main_Window *mw) {
	if ((Fl::event() == FL_PASTE || Fl::event() == FL_DND_RELEASE) && mb->dragging
		&& mb->dragging != mb && mb->dragging->active() && mb->active()) {
		Metatile *mt1 = mw->_metatileset.metatile(mb->id());
		Metatile *mt2 = mw->_metatileset.metatile(mb->dragging->id());
		if (Fl::event_ctrl()) {
			// Ctrl+drag to copy
			mt1->copy(mt2);
		}
		else {
			// Drag to swap
			mt1->swap(mt2);
		}
		mw->_metatileset.modified(true);
		mw->redraw();
		mw->_selected = mb;
		mw->_selected->setonly();
	}
	else if (Fl::belowmouse() == mb) {
		// Click to select
		mw->_selected = mb;
		mw->_selected->setonly();
		if (Fl::event_button() == FL_RIGHT_MOUSE) {
			// Right-click to edit the selected block.
			Metatile *mt = mw->_metatileset.metatile(mb->id());
			mw->_block_window->metatile(mt, mw->_has_collisions, mw->_metatileset.bin_collisions());
			mw->_block_window->show(mw);
			if (!mw->_block_window->canceled()) {
				mw->edit_metatile(mt);
			}
		}
	}
}

void Main_Window::change_block_cb(Block *b, Main_Window *mw) {
    if(mw->placing_item())return;
	if (!mw->_map_editable || mw->_mode != Mode::BLOCKS) { return; }
	if (Fl::event_button() == FL_LEFT_MOUSE) {
		if (!mw->_selected) { return; }
		if (Fl::event_is_click()) {
			mw->_map.remember();
			mw->update_active_controls();
		}
		if (Fl::event_shift()) {
			// Shift+left-click to flood fill
			mw->flood_fill(b, b->id(), mw->_selected->id());
			mw->_map_group->redraw();
		}
		else if (Fl::event_ctrl()) {
			// Ctrl+left-click to replace
			mw->substitute_block(b->id(), mw->_selected->id());
			mw->_map_group->redraw();
		}
		else if (Fl::event_alt()) {
			// Alt+left-click to replace
			mw->swap_blocks(b->id(), mw->_selected->id());
			mw->_map_group->redraw();
		}
		else {
			// Left-click/drag to edit
			uint8_t id = mw->_selected->id();
			b->id(id);
			b->damage(1);
		}
		mw->_map.modified(true);
        mw->_connections->invalidate_current_preview();
        if(mw->_weather_preview)mw->_weather_preview->invalidate();
		mw->update_status(b);
	}
	else if (Fl::event_button() == FL_RIGHT_MOUSE) {
		// Right-click to select
		uint8_t id = b->id();
		if (id >= mw->_metatileset.size()) { return; }
		mw->select_metatile(mw->_metatile_buttons[id]);
	}
}

void Main_Window::change_event_cb(Event *e, Main_Window *mw) {
	if(e->project_point){
        if(mw->_mode==Mode::EVENTS && Fl::event_button()==FL_LEFT_MOUSE && !Fl::event_is_click()){
            int size=mw->metatile_size()/2;int x=int(std::floor(double(Fl::event_x()-mw->_map_group->x())/size))-EVENT_MARGIN;
            int y=int(std::floor(double(Fl::event_y()-mw->_map_group->y())/size))-EVENT_MARGIN;
            x=std::clamp(x,0,std::min(255,int(mw->_map.width())*2-1));y=std::clamp(y,0,std::min(255,int(mw->_map.height())*2-1));
            if(mw->_connections->move_point(e->project_point_name,x,y)){e->coords(x,y);e->tip(e->project_point_name+" ("+std::to_string(x)+", "+std::to_string(y)+")\nSource: data/maps/spawn_points.asm");mw->position_project_overlays();mw->redraw();}
        }return;
    }
	if (mw->_mode != Mode::EVENTS) { return; }
	int sx = mw->_map_group->x();
	int sy = mw->_map_group->y();
	if (Fl::event_button() == FL_LEFT_MOUSE) {
		if (!Fl::event_is_click()) {
			// Left-drag to move
			int ox = Fl::event_x() - EVENT_MARGIN * e->w(), oy = Fl::event_y() - EVENT_MARGIN * e->h();
			int rx = (ox - sx) / e->w() - (ox < sx);
			int ry = (oy - sy) / e->h() - (oy < sy);
			int16_t ex = std::clamp((int16_t)rx, MIN_EVENT_COORD, mw->_map.max_event_x());
			int16_t ey = std::clamp((int16_t)ry, MIN_EVENT_COORD, mw->_map.max_event_y());
			e->coords(ex, ey);
			e->reposition(sx, sy);
			mw->_map_events.modified(true);
			mw->redraw_map();
		}
		else if (Fl::event_shift()) {
			// Shift+click to open a warp's map
			mw->warp_to_map(e);
		}
		else if (Fl::event_clicks()) {
			// Double-click to view .asm file
			mw->view_event_script(e);
		}
	}
	else if (Fl::event_button() == FL_RIGHT_MOUSE && Fl::event_is_click()) {
		if (!Fl::event_ctrl() && !e->warp_destination().first.empty()) {
			mw->warp_to_map(e);
			return;
		}
        auto current=mw->_map_events.event_item(e);
        if(!Fl::event_ctrl() && !current.empty()) {
            auto identity=mw->_map_events.item_identity(e);
            auto item=Item_Balls::choose(Item_Balls::catalogue(mw->_directory),e->event_x(),e->event_y(),"item event",current,&identity.first,&identity.second);
            if(!item.empty()) {
                std::string error;
                if(!mw->_map_events.edit_item(mw->_directory,e,item,identity.first,identity.second,error)){mw->_error_dialog->message(error);mw->_error_dialog->show(mw);}
                mw->redraw();
            }
            return;
        }
        std::string sign_text;
        if(!Fl::event_ctrl() && mw->_map_events.signpost_details(e,sign_text)) {
            auto text=Item_Balls::sign_text(e->event_x(),e->event_y(),mw->_directory,sign_text,true);
            if(!text.empty()){std::string error;if(!mw->_map_events.edit_signpost(mw->_directory,e,text,error)){mw->_error_dialog->message(error);mw->_error_dialog->show(mw);}mw->redraw();}
            return;
        }
        NPC_Placement trainer;
        if(!Fl::event_ctrl() && mw->_map_events.trainer_details(mw->_directory,e,trainer)) {
            if(Item_Balls::choose_npc(mw->_directory,trainer,trainer.x,trainer.y,true) && Item_Balls::choose_trainer(mw->_directory,trainer,true)) {
                std::string error;if(trainer.x>=mw->_map.width()*2 || trainer.y>=mw->_map.height()*2)error="Trainer coordinates must be inside the map.";
                else mw->_map_events.edit_trainer(mw->_directory,e,trainer,error);
                if(!error.empty()){mw->_error_dialog->message(error);mw->_error_dialog->show(mw);}e->reposition(sx,sy);mw->redraw();
            }
            return;
        }
        NPC_Placement npc;
        if(!Fl::event_ctrl() && mw->_map_events.npc_details(e,npc)) {
            if(Item_Balls::choose_npc(mw->_directory,npc,npc.x,npc.y,true)) {
                std::string error;
                if(npc.x>=mw->_map.width()*2 || npc.y>=mw->_map.height()*2)error="NPC coordinates must be inside the map.";
                else mw->_map_events.edit_npc(mw->_directory,e,npc,error);
                if(!error.empty()){mw->_error_dialog->message(error);mw->_error_dialog->show(mw);}
                e->reposition(sx,sy);mw->redraw();
            }
            return;
        }
		// Ctrl+right-click opens the raw event options.

		mw->_event_options_dialog->use_event(e);
		mw->_event_options_dialog->show(mw);
		if (!mw->_event_options_dialog->canceled()) {
			mw->_event_options_dialog->update_event(e);
			e->reposition(sx, sy);
			mw->_map_events.refresh_warps();
			mw->_map_events.modified(true);
			mw->redraw();
		}
	}
}

namespace {
class Connection_Edge : public Fl_Box {
    Main_Window *owner_;
    std::string direction_;
public:
    Connection_Edge(Main_Window *owner,const std::string &direction):Fl_Box(0,0,1,1),owner_(owner),direction_(direction) {
        box(FL_FLAT_BOX);color(fl_rgb_color(66,170,176));
        copy_tooltip(("Click to add/select "+direction+" connection").c_str());
    }
    int handle(int event) override {
        if(event==FL_ENTER) {fl_cursor(FL_CURSOR_HAND);return 1;}
        if(event==FL_LEAVE) {fl_cursor(FL_CURSOR_DEFAULT);return 1;}
        if(event==FL_PUSH) return 1;
        if(event==FL_RELEASE && Fl::event_button()==FL_LEFT_MOUSE) {owner_->add_connection(direction_);return 1;}
        return 0;
    }
};
}
void Main_Window::load_project_points() {
    for(auto e:_project_points) { _map_group->remove(e);delete e; }
    _project_points.clear();
    auto &project=_connections->project();
    auto map=project.maps.find(_connections->map_name());
    if(map==project.maps.end()) return;
    Fl_Group *previous=Fl_Group::current(); Fl_Group::current(nullptr);
    for(auto &p:project.points) if(p.map_id==map->second.id) {
        std::string tip=(p.fly?"Fly / spawn: ":"Spawn: ")+p.name+" ("+std::to_string(p.x)+", "+std::to_string(p.y)+")";
        if(p.fly) tip+="\n"+p.landmark;
        tip+="\nSource: data/maps/spawn_points.asm";
        Event_Meta meta{p.fly?EventTexture::TX_ORANGE:EventTexture::TX_AZURE,p.fly?'F':'S',0,false,false};
        auto e=new Event(0,"","",meta,tip,0);e->project_point=true;e->project_point_name=p.name;e->coords(p.x,p.y);e->tip(tip);
        e->callback((Fl_Callback *)change_event_cb,this);_map_group->add(e);_project_points.push_back(e);
    }
    const char *directions[]={"north","south","west","east"};
    for(int i=0;i<4;++i) {
        if(!_connection_edges[i]) { _connection_edges[i]=new Connection_Edge(this,directions[i]);_map_group->add(_connection_edges[i]); }
    }
    Fl_Group::current(previous);
    position_project_overlays();
}
void Main_Window::position_project_overlays() {
    int ms=metatile_size(), s=ms/2, gx=_map_group->x(),gy=_map_group->y();
    for(auto e:_project_points) e->resize(gx+(e->event_x()+EVENT_MARGIN)*s,gy+(e->event_y()+EVENT_MARGIN)*s,s,s);
    int x=gx+MAP_MARGIN*ms,y=gy+MAP_MARGIN*ms,w=_map.width()*ms,h=_map.height()*ms;
    if(_connection_edges[0]) {
        _connection_edges[0]->resize(x,y-7,w,6);
        _connection_edges[1]->resize(x,y+h+1,w,6);
        _connection_edges[2]->resize(x-7,y,6,h);
        _connection_edges[3]->resize(x+w+1,y,6,h);
    }
}
void Main_Window::open_connected_map(const std::string &name) {
    std::string filename=_blk_file.substr(0,_blk_file.find_last_of("/\\")+1)+name+fl_filename_ext(_blk_file.c_str());
    if(file_exists(filename.c_str())) open_map(filename.c_str());
    else { _error_dialog->message("Cannot find block file for "+name);_error_dialog->show(this); }
}
void Main_Window::weather_cb(Fl_Menu_ *menu,Main_Window *mw) {
    const char *names[]={"None","Rain","Snow","Thunderstorm","Sandstorm","Hail","Fog","Sunlight","Shooting stars"};
    std::string label=menu->mvalue()->label();trim(label);
    for(int i=0;i<9;++i)if(label==names[i]){mw->set_weather(i);break;}

    mw->save_view_settings();
}
void Main_Window::set_weather(int weather) {
    Fl::remove_timeout(weather_tick,this);
    _weather=std::clamp(weather,0,8);
    if(!_weather || !_map.size()) {
        _weather=0;
        if(_weather_preview)_weather_preview->hide();
        for(auto m=_menu_bar->menu();m<_menu_bar->menu()+_menu_bar->size();++m)
            if(m->callback()==(Fl_Callback *)weather_cb){const_cast<Fl_Menu_Item *>(m)->setonly();break;}
        return;
    }
    if(!_weather_preview) {
        auto current=Fl_Group::current();Fl_Group::current(nullptr);
        _weather_preview=new Weather_Preview(this);Fl_Group::current(current);
    }
    _weather_preview->configure(_weather);
    _weather_preview->show();
    Fl::add_timeout(1./30,weather_tick,this);
}
void Main_Window::sync_weather_preview() {
    if(!_weather_preview || !_weather)return;
    if(visible_r()) {_weather_preview->invalidate();_weather_preview->show();}
    else _weather_preview->hide();
}
void Main_Window::weather_tick(void *data) {
    auto mw=static_cast<Main_Window *>(data);
    if(mw->_weather_preview && mw->_weather && mw->visible_r() && mw->_weather_preview->shown() && !Fl::modal())
        mw->_weather_preview->tick();
    if(mw->_weather)Fl::repeat_timeout(1./30,weather_tick,mw);
}

Fl_RGB_Image *Main_Window::map_preview(const std::string &name,bool full_resolution,int border_block) {
    auto render=[this,border_block,&name](const Metatileset &tiles,const Map &map)->Fl_RGB_Image * {
        if(border_block>=0){
            if(border_block>=int(tiles.size()))return nullptr;
            auto parent=Fl_Group::current();Fl_Group::current(nullptr);Block block(0,0,uint8_t(border_block));Fl_Group::current(parent);
            Map one;one.size(1,1);one.block(0,0,&block);auto pixels=tiles.print_rgb(one);
            auto image=new Fl_RGB_Image(pixels,METATILE_PX_SIZE,METATILE_PX_SIZE,3);image->alloc_array=1;return image;
        }

        for(size_t i=0;i<map.size();++i) if(map.block(i)->id()>=tiles.size()) return nullptr;
        auto pixels=tiles.print_rgb(map);
        int width=map.width()*METATILE_PX_SIZE;
        if(name=="NavelIsland") _navel_cable.draw(palettes(), 0,0,width,map.height()*METATILE_PX_SIZE,
            [&](int x,int y,unsigned char r,unsigned char g,unsigned char b){ auto dest=pixels+3*(y*width+x); dest[0]=r; dest[1]=g; dest[2]=b; });
        Fl_RGB_Image image(pixels,map.width()*METATILE_PX_SIZE,map.height()*METATILE_PX_SIZE,3);
        int w=image.w(),h=image.h();
        // Connection canvases display these at map scale. Downsampling first
        // destroys pixel alignment when the canvas enlarges them again.
        auto copy=static_cast<Fl_RGB_Image *>(image.copy(w,h));delete [] pixels;return copy;
    };
    if(name==_connections->map_name()) return render(_metatileset,_map);
    auto entry=_connections->project().maps.find(name);
    if(entry==_connections->project().maps.end())return nullptr;
    struct Restore {
        Palette_State state=Color::snapshot();
        bool tiles=Config::allow_512_tiles();
        ~Restore(){Color::restore(state);Config::allow_512_tiles(tiles);}
    } restore;
    std::string filename=_blk_file.substr(0,_blk_file.find_last_of("/\\")+1)+name+fl_filename_ext(_blk_file.c_str());
    Map_Options_Dialog options("Preview");Map_Attributes attrs;
    if(!options.limit_blk_options(filename.c_str(),_directory.c_str(),attrs) || !options.tileset()) return nullptr;
    Metatileset set;auto &tiles=set.tileset();tiles.name(options.tileset());tiles.roof_name(options.roof());
    char path[FL_PATH_MAX]={},before[FL_PATH_MAX]={},after[FL_PATH_MAX]={};
    Config::bg_tiles_pal_path(path,_directory.c_str());Color::read_palettes(path,palettes());
    Config::special_pal_path(path,_directory.c_str(),filename.c_str(),attrs.landmark.c_str(),options.tileset());
    if(file_exists(path))Color::read_palettes(path,palettes());
    if(attrs.group) {Config::roofs_pal_path(path,_directory.c_str());Color::read_roof_colors(path,attrs.group,_roof_palettes);}
    Color::read_outdoor_colors(_directory,attrs.group,name);
    Config::tileset_path(path,_directory.c_str(),options.tileset());
    bool has_before=Config::tileset_before_path(before,_directory.c_str(),options.tileset());
    bool has_after=Config::tileset_after_path(after,_directory.c_str(),options.tileset());
    if(tiles.read_graphics(path,has_before?before:nullptr,has_after?after:nullptr,palettes())!=Tileset::Result::GFX_OK)return nullptr;
    Config::metatileset_path(path,_directory.c_str(),options.tileset());
    if(set.read_metatiles(path)!=Metatileset::Result::META_OK)return nullptr;
    Config::attributes_path(path,_directory.c_str(),options.tileset());
    if(set.read_attributes(path)!=Metatileset::Result::META_OK)return nullptr;
    if(tiles.has_roof()) {Config::roof_path(path,_directory.c_str(),options.roof());tiles.read_roof_graphics(path);}
    Fl_Group *previous=Fl_Group::current();Fl_Group::current(nullptr);
    Map map;map.size(entry->second.width,entry->second.height);
    auto result=map.read_blocks(filename.c_str());Fl_Group::current(previous);
    if(result!=Map::Result::MAP_OK)return nullptr;
    auto image=render(set,map);
    for(size_t i=0;i<map.size();++i)delete map.block(i);
    return image;
}

void Main_Window::connections_cb(Fl_Menu_ *menu, Main_Window *mw) {
    mw->_show_connections = menu->mvalue()->value() != 0;
    mw->update_layout();
    mw->redraw();

    mw->save_view_settings();
}

void Main_Window::object_sprites_cb(Fl_Menu_ *menu,Main_Window *mw) {
    mw->_show_object_sprites=menu->mvalue()->value()!=0;
    mw->redraw_map();

    mw->save_view_settings();
}

void Main_Window::dive_cb(Fl_Menu_ *menu,Main_Window *mw) {
    mw->_connections->toggle_dive(menu->mvalue()->value()!=0);


    mw->save_view_settings();
}
void Main_Window::open_dive_cb(Fl_Widget *,Main_Window *mw) {mw->_connections->open_dive();}

void Main_Window::item_ball_cb(Fl_Widget *,Main_Window *mw) {
    if(mw->placing_item()) {mw->_events_mode_mi->setonly();events_mode_cb(nullptr,mw);}
}
void Main_Window::place_item(int x,int y) {
    if(!_map_events.loaded() || x<0 || y<0 || x>=_map.width()*2 || y>=_map.height()*2)return;
    auto items=Item_Balls::catalogue(_directory);
    int kind=_item_placement_kind->value();
    auto map=_connections->project().maps.find(_connections->map_name());
    if(map==_connections->project().maps.end())return;
    NPC_Placement npc;std::string item,destination;int target_warp=0;
    if(kind==10) {
        std::vector<Warp_Target> targets;
        for(auto &entry:_connections->project().maps) {
            Warp_Target target{entry.second.id,entry.first,{}};
            Map_Events other;Map_Events *events=&_map_events;
            if(entry.first!=_connections->map_name()){other.read_events((_directory+"/maps/"+entry.first+".asm").c_str());events=&other;}
            for(size_t i=0;i<events->size();++i){auto e=events->event(i);if(e->macro()=="warp_event")target.warps.push_back(std::to_string(target.warps.size()+1)+"  ("+std::to_string(e->event_x())+", "+std::to_string(e->event_y())+")");}
            for(size_t i=0;i<other.size();++i)delete other.event(i);other.clear();
            if(!target.warps.empty())targets.push_back(target);
        }
        if(targets.empty()){_error_dialog->message("No destination warps were found in this project.");_error_dialog->show(this);return;}
        if(!Item_Balls::choose_warp(targets,destination,target_warp))return;
    }
    else if(kind==12){item="SHELL_BOX";}
    else if(kind>=4){npc.trainer=kind==9;if(!Item_Balls::choose_npc(_directory,npc,x,y,false,kind==11?5:kind==9?0:kind-4,map->second.id))return;
        if(kind==9 && !Item_Balls::choose_trainer(_directory,npc))return;
        x=npc.x;y=npc.y;if(x<0 || y<0 || x>=_map.width()*2 || y>=_map.height()*2){_error_dialog->message("NPC coordinates must be inside the map.");_error_dialog->show(this);return;}}
    else {item=kind==3?Item_Balls::sign_text(x,y,_directory):Item_Balls::choose(items,x,y,_item_placement_kind->text());if(item.empty())return;}

    std::string error;auto event=kind==12?_map_events.add_background_item(_directory,map->second.id,"SHELL_BOX",x,y,true,error,true):kind==10?_map_events.add_warp(destination,target_warp,x,y,error):kind>=4?_map_events.add_npc(_directory,map->second.id,npc,x,y,error):kind==3?_map_events.add_signpost(item,x,y,error):kind==0?_map_events.add_item_ball(_directory,map->second.id,item,x,y,error):_map_events.add_background_item(_directory,map->second.id,item,x,y,kind==2,error);
    if(!event){_error_dialog->message(error);_error_dialog->show(this);return;}
    event->callback((Fl_Callback *)change_event_cb,this);_map_group->add(event);
    event->resize(0,0,metatile_size()/2,metatile_size()/2);event->reposition(_map_group->x(),_map_group->y());
    _item_ball_tb->value(0);update_active_controls();update_status((Block *)nullptr);redraw();
}

void Main_Window::dawn_palettes_cb(Fl_Menu_ *,Main_Window *mw) {mw->_palettes->value(int(Palettes::DAWN));palettes_cb(nullptr,mw);}
void Main_Window::afternoon_palettes_cb(Fl_Menu_ *,Main_Window *mw) {mw->_palettes->value(int(Palettes::AFTERNOON));palettes_cb(nullptr,mw);}
void Main_Window::dusk_palettes_cb(Fl_Menu_ *,Main_Window *mw) {mw->_palettes->value(int(Palettes::DUSK));palettes_cb(nullptr,mw);}

void Main_Window::sunset_palettes_cb(Fl_Menu_ *,Main_Window *mw) {mw->_palettes->value(int(Palettes::SUNSET));palettes_cb(nullptr,mw);}

void Main_Window::connection_names_cb(Fl_Menu_ *menu,Main_Window *mw){mw->_show_connection_names=menu->mvalue()->value()!=0;mw->redraw();
    mw->save_view_settings();
}
void Main_Window::connection_borders_cb(Fl_Menu_ *menu,Main_Window *mw){mw->_show_connection_borders=menu->mvalue()->value()!=0;mw->redraw();
    mw->save_view_settings();
}
void Main_Window::print_output() {
    fl_font(FL_HELVETICA,12);
    if(!_print_options_dialog->connections() && !_print_options_dialog->border_tiles()){print_map();return;}
    int ox,oy,w,h;_connections->print_bounds(ox,oy,w,h,_print_options_dialog->border_tiles(),_print_options_dialog->connections());
    fl_color(FL_WHITE);fl_rectf(0,0,w,h);
    if(_print_options_dialog->border_tiles())_connections->print_borders(ox,oy,_print_options_dialog->connections());
    if(_print_options_dialog->connections()){_connections->print_connections(ox,oy);}
    Fl_Image_Surface current(_map.width()*METATILE_PX_SIZE,_map.height()*METATILE_PX_SIZE);
    Fl_Surface_Device::push_current(&current);fl_font(FL_HELVETICA,12);print_map();auto image=current.image();Fl_Surface_Device::pop_current();
    image->draw(-ox,-oy);delete image;

}

void Main_Window::save_view_settings() {
    for(auto entry:std::vector<std::pair<const char*,int>>{
        {"grid",grid()},{"rulers",rulers()},{"zoom",zoom()},{"ids",ids()},{"hex",hex()},
        {"priority",show_priority()},{"gameboy",gameboy_screen()},{"event",show_events()},{"warp-ids",show_warp_ids()},
        {"view-map-border",_show_map_border},{"view-guide-book",_guide_book},{"view-warps",_show_warps},{"view-triggers",_show_triggers},{"view-signposts",_show_signposts},{"view-indirect-connections",_show_indirect_connections},{"view-connections",_show_connections},{"view-connection-names",_show_connection_names},
        {"view-connection-borders",_show_connection_borders},{"view-object-sprites",_show_object_sprites},
        {"transparent",transparent()},{"view-palette",int(palettes())},{"view-weather",_weather}})Preferences::set(entry.first,entry.second);
    // Keep the preference even on maps that have no Dive link.
    for(auto m=_menu_bar->menu();m<_menu_bar->menu()+_menu_bar->size();++m)
        if(m->callback()==(Fl_Callback*)dive_cb)Preferences::set("view-dive",m->value()!=0);
    Preferences::flush();
}
void Main_Window::apply_view_settings() {
    bool old_zoom=zoom();
    bool old_transparent=transparent();
    if(Preferences::get("transparent",0))_transparent_mi->set();else _transparent_mi->clear();
    if(old_transparent!=transparent())apply_transparency();
    struct Toggle {const char *key;Fl_Menu_Item *menu;Toolbar_Toggle_Button *button;int fallback;};
    for(auto e:std::vector<Toggle>{{"grid",_grid_mi,_grid_tb,1},{"rulers",_rulers_mi,_rulers_tb,0},
        {"zoom",_zoom_mi,_zoom_tb,0},{"ids",_ids_mi,_ids_tb,0},{"hex",_hex_mi,_hex_tb,0},
        {"priority",_show_priority_mi,_show_priority_tb,1},{"gameboy",_gameboy_screen_mi,_gameboy_screen_tb,0},
        {"event",_show_events_mi,_show_events_tb,1},{"warp-ids",_show_warp_ids_mi,_show_warp_ids_tb,1}}) {
        int value=Preferences::get(e.key,e.fallback)!=0;if(value)e.menu->set();else e.menu->clear();e.button->value(value);
    }
    _guide_book=Preferences::get("view-guide-book",0);_show_warps=Preferences::get("view-warps",1);_show_signposts=Preferences::get("view-signposts",1);_show_triggers=Preferences::get("view-triggers",1);
    _show_map_border=Preferences::get("view-map-border",1);
    _show_indirect_connections=Preferences::get("view-indirect-connections",0);
    _show_connections=Preferences::get("view-connections",1);_show_connection_names=Preferences::get("view-connection-names",1);
    _show_connection_borders=Preferences::get("view-connection-borders",1);_show_object_sprites=Preferences::get("view-object-sprites",1);
    bool dive=Preferences::get("view-dive",0);
    for(auto m=_menu_bar->menu();m<_menu_bar->menu()+_menu_bar->size();++m) {
        int value=-1;auto cb=m->callback();
        if(cb==(Fl_Callback*)guide_book_cb)value=_guide_book;
        if(cb==(Fl_Callback*)warps_visible_cb)value=_show_warps;
        if(cb==(Fl_Callback*)triggers_visible_cb)value=_show_triggers;
        if(cb==(Fl_Callback*)signposts_visible_cb)value=_show_signposts;
        if(cb==(Fl_Callback*)map_border_cb)value=_show_map_border;
        if(cb==(Fl_Callback*)indirect_connections_cb)value=_show_indirect_connections;
        if(cb==(Fl_Callback*)connections_cb)value=_show_connections;
        if(cb==(Fl_Callback*)connection_names_cb)value=_show_connection_names;
        if(cb==(Fl_Callback*)connection_borders_cb)value=_show_connection_borders;
        if(cb==(Fl_Callback*)object_sprites_cb)value=_show_object_sprites;
        if(cb==(Fl_Callback*)dive_cb)value=dive;
        if(value>=0){if(value)const_cast<Fl_Menu_Item*>(m)->set();else const_cast<Fl_Menu_Item*>(m)->clear();}
    }
    if(old_zoom!=zoom())update_zoom();
    update_rulers();update_labels();update_gameboy_screen();
    int palette=Preferences::get("view-palette",-1);
    if(palette>=0 && palette<NUM_PALETTE_SETS && palette!=int(palettes())) {
        _palettes->value(palette);update_palettes();
    }
    const std::vector<Fl_Menu_Item*> palette_menus={_morn_mi,_day_mi,_night_mi,_darkness_mi,_indoor_mi,_custom_mi,_dawn_mi,_afternoon_mi,_dusk_mi,_sunset_mi};
    if(int(palettes())>=0 && int(palettes())<int(palette_menus.size()))palette_menus[int(palettes())]->setonly();
    _connections->restore_dive(dive);update_layout();
    _print_options_dialog->guide_book(Preferences::get("print-guide-book",0));
    int weather=std::clamp(Preferences::get("view-weather",0),0,8);
    if(_weather!=weather)set_weather(weather);
    int index=0;for(auto m=_menu_bar->menu();m<_menu_bar->menu()+_menu_bar->size();++m)
        if(m->callback()==(Fl_Callback*)weather_cb && index++==_weather)const_cast<Fl_Menu_Item*>(m)->setonly();
    redraw();
}

void Main_Window::indirect_connections_cb(Fl_Menu_ *menu,Main_Window *mw){mw->_show_indirect_connections=menu->mvalue()->value()!=0;mw->_connections->invalidate_previews();mw->update_layout();mw->save_view_settings();mw->redraw();}

void Main_Window::guide_book_cb(Fl_Menu_ *menu,Main_Window *mw){mw->_guide_book=menu->mvalue()->value()!=0;mw->save_view_settings();mw->redraw();}

void Main_Window::warps_visible_cb(Fl_Menu_ *menu,Main_Window *mw){mw->_show_warps=menu->mvalue()->value()!=0;mw->save_view_settings();mw->redraw();}

void Main_Window::signposts_visible_cb(Fl_Menu_ *menu,Main_Window *mw){mw->_show_signposts=menu->mvalue()->value()!=0;mw->save_view_settings();mw->redraw();}

void Main_Window::map_border_cb(Fl_Menu_ *menu,Main_Window *mw){mw->_show_map_border=menu->mvalue()->value()!=0;mw->update_layout();mw->save_view_settings();mw->redraw();}
void Main_Window::edit_border_cb(Fl_Widget *,Main_Window *mw){mw->_connections->edit_border();}

void Main_Window::triggers_visible_cb(Fl_Menu_ *menu,Main_Window *mw){mw->_show_triggers=menu->mvalue()->value()!=0;mw->save_view_settings();mw->redraw();}

void Main_Window::edit_weather_cb(Fl_Widget *,Main_Window *mw){mw->_connections->edit_weather();}
