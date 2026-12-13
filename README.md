# oldseamap

An IslandWalker-focused fork of Polished Map++. Opens IslandWalker projects and projects that retain its map data layout.

- **Map tabs:** Open maps without discarding work. Each tab retains blocks, events, palettes, tileset edits, scrolling and undo history. An asterisk marks unsaved work. Close the current tab with the top-right **x** or **File > Close**.
- **Warp navigation:** In Events mode, right-click a warp to open its destination in a tab. Ctrl+right-click edits the warp. Shift+click also follows it. Already-open destinations are selected.
- **Visual connections:** **View → Map connections** shows neighboring maps directly around the active map in the main editing canvas, at the same zoom level. Toggle it off for an isolated map view. Drag a neighbor to align it; drag the endpoint squares to grow or shrink the traversable overlap. North/south spans are limited by map widths; east/west spans use map heights. The game derives overlap from the saved offset, so these controls do not independently resize either map.
- **Add a connection:** Click the turquoise border just outside a map edge, confirm, and choose a destination. Its dimensions determine the initial centered overlap. Double-click a neighboring map to open it in a tab; right-click it to open or remove the connection. Use **File → Save** to save connection edits. Saving updates the current map's data/maps/attributes.asm entry; reverse connections can be edited from the destination tab. A .bak preserves the previous source, and conflicting disk changes require a reload.
- **Fly and spawn markers:** Events mode and Show Events display **S** for spawn points and **F** with an **S** badge for shared fly/spawn destinations. Hover for coordinates and identifiers. These are read-only markers from spawn_points.asm, flypoints.asm, and map_data_constants.asm; saving a map script never inserts them into that script.
- **Weather preview:** **View > Weather Preview** offers None, Rain, Snow, Thunderstorm, Sandstorm, Hail, Fog, Sunlight and Shooting stars. The preview opens a separate 160×144 camera window at 3× integer scale. Move over the map to position the camera. It loads weather sprites and colors from the project and follows IslandWalker's 24-particle budget, 30 Hz particle motion, rain splashes, fog wisps, vertical star trails, and sunlight/lightning palette pulses. Animation only redraws this small window; closing it stops weather. It does not modify game weather data. Character sprites, object OAM contention, scripted weather transitions, and extra dawn/afternoon/dusk lighting phases are not emulated.
- **Windows build:** The current standalone executable is bin/Release/oldseamap.exe. Rebuild with make -f Makefile.windows when the local Windows toolchain and FLTK dependencies are present.
- **Icon:** The supplied pixel-art map is used for the Windows executable, Linux window icon, installed desktop icon and About dialog.

Connections currently support the four-argument IslandWalker macro with integer offsets. Unsupported expressions are reported and left untouched. Preview images use the neighboring map's on-disk tileset and block data.

Build using [INSTALL.md](INSTALL.md). The executable remains bin/oldseamap (bin/oldseamapd for debug). Run **make test PROJECT=/path/to/IslandWalker** for parser/save tests, or **make test-ui PROJECT=/path/to/IslandWalker** with a graphical display for the editor integration test. Tests do not save into the game checkout.

---

# Polished Map++

A map and tileset editor for [pokecrystal](https://github.com/pret/pokecrystal) hacks that allow [256–512 tiles](https://github.com/pret/pokecrystal/wiki/Expand-tilesets-from-192-to-255-tiles) and [per-block attributes](https://github.com/pret/pokecrystal/wiki/Allow-tiles-to-have-different-attributes-in-different-blocks-\(including-X-and-Y-flip\)), including [Polished Crystal v3](https://github.com/Rangi42/polishedcrystal), [Red++ v4](https://github.com/TheFakeMateo/RedPlusPlus), [Coral](https://github.com/pkmncoraldev/polishedcoral), [Black and White 3: Genesis](https://github.com/AzureKeys/BW3G), and [Ancient Ruby](https://github.com/BloodlessNS/ancientruby).

Inspired by [crowdmap](https://github.com/yenatch/crowdmap) (now defunct), but implemented with C++ and [FLTK](http://www.fltk.org/), and with more functions for graphics editing.

Latest release: [**2.7.1**](https://github.com/Rangi42/polished-map/releases/tag/v2.7.1++)

Follow the steps in [INSTALL.md](INSTALL.md) to install the release copy of Polished Map++, or the longer instructions to build it yourself from source.

The [example/](example/) directory contains a minimal pokecrystal project with two test maps. **Kanto.180x135.kanto.ablk** is a stitch of every Kanto overworld map (they all use the `kanto` tileset). **Johto.235x135.johto.ablk** is a stitch of every Johto overworld map; Goldenrod and Azalea use the `johto_modern` tileset, so try switching tilesets with **Edit→Change Tileset…** or by pressing Ctrl+H.

Browse the menu items, toolbar buttons, and Help dialog to learn how to use Polished Map++. And don't miss the mouse controls:

|                          | Blocks Mode   | Events Mode      | Edit Block          | Edit Tileset |
|--------------------------|---------------|------------------|---------------------|--------------|
| **Click/drag**           | Place block   | Move event       | Place tile          | Place pixel  |
| **Middle drag**          | Scroll        | Scroll           |                     |              |
| **Right-click**          | Select block  | Edit event       | Select tile         | Select hue   |
| **Double-click**         |               | Open .asm file   |                     |              |
| **Ctrl+click**           | Replace block |                  | Place 2x2 tiles     | Replace hue  |
| **Shift+click**          | Flood fill    | Folow warp event | Place 2/2 tiles     | Flood fill   |
| **Ctrl+Shift+click**     |               |                  | Place 4x4 tiles     |              |
| **Alt+click**            | Swap blocks   |                  | Place 2+2 tiles     | Swap hues    |
| **Alt+Shift+click**      |               |                  | Place 4+4+4+4 tiles |              |
| **Ctrl+Alt+click**       |               |                  | Place 2-2 tiles     |              |
| **Ctrl+Alt+Shift+click** |               |                  | Place 4-4-4-4 tiles |              |


More information is at the [Skeetendo Forums](https://hax.iimarckus.org/topic/7222/) or [PokéCommunity](https://www.pokecommunity.com/showthread.php?t=425994). If you have questions or comments, please go there.

![Screenshot](screenshot.png)

**Object sprites:** View → Object sprites (on by default) renders object_event NPCs, static objects, per-object Pokémon icons, and berry trees from the project graphics and palettes. Fixed facing directions use their standing frame; wandering/spinning objects use a down-facing preview. Unknown or unavailable graphics retain their event marker. Event coordinates, tooltips, and editing work as before. This is a static editor preview, so scripts and visibility flags are not executed.

**Dive links:** View → Dive map overlay draws the linked map translucently over the main canvas, aligned using the divemap X/Y deltas (event-tile coordinates). View → Open linked Dive map opens it in a tab. If a script contains several supported links, choose one from the popup. Links are read from map scripts; this preview does not execute conditional scripts or modify Dive links.

**Place item balls:** Click the Poké Ball toolbar button, then a 16×16 event tile. Choose an item from the pocket tabs and press OK. The object, item script, object constant, and EVENT_MAP_NAME_ITEM flag are staged until File → Save (or Save Event Script). TM balls use PAL_NPC_YELLOW. Duplicate names get _2, _3, etc. Existing object/flag IDs are retained. Scripts and constants/event_flags.asm are backed up to .bak; disk conflicts and staging failures stop the save. Placement uses one item per ball and does not replace an existing object. Esc turns off placement; Cancel leaves the map unchanged.

**Lighting presets:** The palette selector includes Dawn, Afternoon, and Dusk using the project outdoor_lighting palette files for terrain, sprites, and roofs. Sunset uses the separate eve terrain, water, sprite, and roof palettes. Ordinary outdoor maps open in Day independently of the desktop theme; forced indoor/night and custom map palettes retain their map-specific defaults.

### Background event insertion

Use the placement selector beside the Poké Ball toolbar button to choose Hidden item,
Dig spot, or Signpost, then click a map tile. Item choices use the pocket tabs.
Hidden items and dig spots generate their scripts and unique global event flags;
signposts generate a read event, jumptext script, and text label. Changes remain
pending until Save, with the same source-conflict checks and backups as item balls.

Signpost text wraps at 18 displayed characters. Newlines are preserved and blank
lines start paragraphs; text/line/cont/para/done macros are generated automatically.
Charmap shortcuts remain intact: # counts as four tiles (POKé), <PKMN> as two,
and <PK> as one. Player-name tokens reserve seven tiles. Unsupported/control tokens
are rejected instead of silently miscounted.

Right-click an item ball, hidden item, or dig spot to change its item. The picker
selects the current item and pocket. Event flags, quantities, and other script text
are preserved; TM ball palettes update automatically. Ctrl+right-click opens raw
event options. Shared or custom scripts that cannot be safely identified are not
rewritten by the item picker.

The item editor also exposes Name (script label) and Event flag. New flag names
are added on Save; existing flag constants retain their IDs and remain available
to other scripts. Unsaved generated flags are replaced when unused. Duplicate
names and flags are rejected. Script labels referenced by another map cannot be
renamed through this dialog. Object constant names are unchanged.

### NPC placement

Select NPC beside the placement button and click a tile in Events mode. Choose
a standard sprite constant, movement type, X/Y roaming radii, and dialogue.
The editor generates an object constant, OBJECTTYPE_SCRIPT event, and
jumptextfaceplayer dialogue with charmap-aware 18-tile wrapping. NPCs default to always visible (flag -1); Pokemon and berry trees use different formats and
are excluded from this picker. Cancel leaves the map untouched; Save uses
the existing source-preservation and backup workflow.

NPC placement also exposes X/Y, palette (with live preview), script name, object
constant, event flag, and Morning/Day/Evening/Night visibility checkboxes. Blank
names generate unique names. Existing EVENT_ flags can be reused; new flags are
added on Save. A set flag hides the NPC. Selected periods generate a bitmask such
as MORN | DAY; all periods use -1. IslandWalker ignores the legacy first hour
argument, so it stays -1. Object type remains OBJECTTYPE_SCRIPT and trainer
sight range stays 0 for dialogue NPCs.

Right-click a standard dialogue NPC to reopen the same dialog with its fields and
text filled in. Simple jumptext/jumptextfaceplayer and single-writetext scripts
are supported; branching scripts retain the raw editor. Shared dialogue changes
are rejected. Unchanged text is preserved exactly; edited dialogue retains comments
and uses the existing wrapping rules. The Preview dialogue button displays the
project font and default frame with Previous/Next controls. Runtime name tokens
use sample values; this preview does not execute scripts or animate text.

### Pokemon and berry trees

The placement selector has separate Pokemon and Berry tree modes. Pokemon use
SPRITE_MON_ICON with a species constant (including species-indexed forms), a live
preview, palette, visibility settings, and dialogue followed by the species cry.
These are interactable overworld Pokemon, not wild encounters or gift scripts.
Berry trees select from the project's berry appearance definitions and generate
a fruittree interaction. A unique FRUITTREE_ ID and its item row are appended to
constants/script_constants.asm and data/items/fruit_trees.asm on Save. Existing
IDs and rows are preserved. The script, flags, and tree tables are staged and
backed up together; changed source files cause Save to refuse before replacing
any originals.

Pokemon placement has a Battle checkbox and a level selector (1-100). When
enabled, its dialogue/cry is followed by loadwildmon, startbattle, and
reloadmapafterbattle. By default encounters are repeatable. Enable Disappear on catch/defeat to set
the associated event flag and remove the object on WIN (capture or defeat).
Losing or fleeing leaves the Pokemon available. If its event flag is -1, a
unique EVENT_ flag is generated and added on Save; a supplied flag is reused.

### Depths and Sky encounter placement

Depths and Sky use Route 49's patterns: SPRITE_SHADOW with SWIM_WANDER
(radius 2) or WANDER (radius 5), and jumpstd MonDepthsScript or MonSkyScript.
Choose a project encounter set, roaming radii, palette, coordinates, names,
visibility periods, and optional event flag. The map's existing set is preselected.
Missing map assignments are appended to data/wild/treemon_maps.asm on Save;
conflicting assignments are rejected so other encounter objects retain their set.
These use the game's shared encounter scripts rather than a fixed species battle.

### Connection display and image export

View → Connection map names and View → Connection borders toggle labels and
connection outlines/handles independently. Print → Include connected maps expands
the PNG or clipboard image to contain all directly connected maps, including
negative offsets. Export works even when View → Map connections is off, and uses
the name/border display settings. Neighbors render at native map resolution; the
active map retains the Print dialog's grid, event, and other overlay settings.
