# <picture><source media="(prefers-color-scheme: dark)" srcset="../logo/doc/v-gears-alt.png"/><img src="../logo/doc/v-gears.png" alt="V-Gears" width="50"/></picture> V-Gears Debug Keys

The engine has a set of debug keys to inspect what is going on while playing: overlays that draw the walkmesh, the triggers or the scripts, a console, game speed controls and some cheats for testing. They are meant for developers and testers.

The debug keys are **hard coded**: they can't be changed in the configuration files. The **function keys (F1 to F12), Shift and Control are reserved** for them, so they can't be used as game controls either. The key capture of the config menu refuses them, and `bind_game_event` ignores them (with an error in the log). Alt combinations are not debug keys (Alt + F4 quits).

The keys work in every module (field, battle and world map), and also while the console is open, although in that case only F1 does something: it closes the console. The tilde key (`` ` ``) also opens and closes the console.

Press **F2** in the game to see this list, built from the same table the keys use.

## General keys

|Key|Action|
|--|--|
|F1|Open / close the console|
|F2|Show / hide the list of debug keys|
|F3 / F4|Increase / decrease the game speed through 0, 0.5, 1, 2, 3, 4, 5 and 6|
|F5|Pause / normal speed|
|F6|Random encounters on / off, in fields and in the world map|
|F7|Screenshot (saved in `user/screenshots/`)|
|F8 / F9|Open / close the begin menu|

Every key that changes something shows a short notice at the top center of the screen (`Game speed: x1.5`, `Random encounters: OFF`...).

## Overlays (Shift + F1 to F9)

Each overlay key cycles through the levels of the overlay, and then turns it off. The ones with just one level switch it on and off. The value is kept in a variable (`debug_fps`, `debug_script`...) that can also be set in the console or in `config.cfg`. All of them are 0 (off) by default.

|Key|Variable|Levels|
|--|--|--|
|Shift + F1|`debug_fps`|on / off|
|Shift + F2|`debug_script`|1 system, 2 entity, 3 ui, 4 all, 0 off|
|Shift + F3|`debug_ui`|1, 2, 0 off|
|Shift + F4|`debug_background2d`|on / off|
|Shift + F5|`debug_axis`|on / off|
|Shift + F6|`debug_walkmesh`|1, 2, 0 off|
|Shift + F7|`debug_trigger`|1, 2, 0 off|
|Shift + F8|`debug_message`|on / off|
|Shift + F9|`debug_entity`|1, 2, 0 off|

### Where each one is drawn

The text overlays have their own area of the screen, so they can be on together:

|Area|Overlay|
|--|--|
|Top left|Script queues (Shift + F2)|
|Top center|Notice of the last debug key, and the list of keys (F2)|
|Top right|FPS (Shift + F1), and under it the entity list (Shift + F9, level 2)|
|Bottom left|Messages (Shift + F8)|
|Bottom right|Background (Shift + F4)|

All the positions are given for a 768 pixel high screen and scale with the window. The debug text of a frame is limited to 16384 letters, shared by all the overlays.

### FPS (Shift + F1)

The current FPS, in the top right corner.

### Script queues (Shift + F2)

The queues of the script entities, which are the scripts that are running or waiting. The levels pick the type of entity: 1 system, 2 entity, 3 ui, 4 all of them.

Each type has a header with the number of entities with something to do (`ENTITY (5 active of 41)`), followed by those entities and their queued scripts as `(priority)function`. Entities with an empty queue are only counted. A script is shown in white if it is running (it started and yielded), orange if it is waiting for a time (`:wait(seconds)`) and grey if it is queued and has not started. The same request many times in a row is shown once with a count (`(100)on_button x12`), because the key events queue the same request in all the UI entities. In battles, a list at the top (`BATTLE ACTIONS (3)`) shows the queue of actions that are going to be executed, in order, as `entity:command:target`. The action that is running is the first one, in white and marked with `>`, and the queued ones are in grey. The command is the name of the attack, spell or item (or the command, if it has none), the target is a name, several names joined by `+`, or `all party` / `all enemies`, and the texts of the enemy scripts show as `entity:text:the text`. A legend is at the bottom, and the list is cut at 34 lines or about 2400 letters (`... n more lines`).

### UI (Shift + F3)

The widgets of the menus and the battle interface.

- **Level 1:** the outline of every visible widget in red, a green line from its parent to its position with a small square, and a red line to its origin. The lines are 50% transparent.
- **Level 2:** adds the name of the widget and the animation it is playing, at its top left corner.

### Background (Shift + F4)

The state of the background of the field, in a box in the bottom right corner:

- **Background scroll:** the position (and the shake, if there is one), and what moves the view: following an entity, a timed scroll, placed by a script or not controlled.
- **Layers:** the parallax, the automatic scroll speed (pixels per second) and the distance scrolled by each of the four layers. Layers that have the default values are grey.
- **Areas:** each scripted area with the layers that are on and the tiles that are drawn out of the total.
- **Palette:** whether the palette of the field is animated by scripts.
- **Last script calls:** the last 8 calls from the scripts to the background (`area_on`, `area_off`, `area_roll`, `area_clear`, `shake`, `set_layer_*` and the `palette_*` calls), newest first, with their age. Equal calls in a row are counted (`x4`) and they disappear after 10 seconds. They are only recorded while the overlay is on.

### Grid and axes (Shift + F5)

A grid on the floor and the three axes (X red, Y green, Z blue), in the units of the engine, which are the numbers in the scripts (`set_position(-1.2, -7.1, 1.4)`). The relation with the units of the original game depends on the scale factor of each field.

- The grid goes from -25 to +25 in X and Y, with a line every unit.
- The axes go from -25 to +25, with a label every 5 units (`X:05`, `Y:10`, `Z:-15`).
- The origin is labelled `0:0:0`.

### Walkmesh (Shift + F6)

The walkmesh of the field.

- **Level 1:** the triangles drawn as edges. Red edges (80%) are borders that can't be crossed: they have no neighbour, or the neighbour is locked. Faint white edges (45%) lead to another triangle. Triangles locked by scripts (`lock_walkmesh`) are hatched in orange, and the triangle the player is on is hatched in green.
- **Level 2:** adds the number of the triangles that are within 8 units of the player. They match the `tri` of the entity list.

### Triggers (Shift + F7)

The trigger lines of the field and the entity points (spawn and connection points).

- **Level 1:** triggers as thick lines, colored by state: grey if disabled, blue if waiting, green if the player is in reach, and yellow for a second after one of its events fired. Entity points are small cyan crosses. Names are only written for triggers and points within 15 units of the player.
- **Level 2:** adds a faint line on each side of an enabled trigger at the reach distance of the player (the zone where `on_approach` and `on_near` fire), and under the name its state (`idle`, `disabled`, `approached`, `crossed`, `near_once`), the events its script has, and the last event fired with its age (`last: on_cross 0.4s`).

The trigger events are `on_approach`, `on_cross`, `on_near`, `on_near_once`, `on_leave` and `on_interact`.

### Messages (Shift + F8)

One line per open message window, with its state and, while it shows text, the characters shown out of the total and the state of the text (pause, overflow, next page, scroll...).

### Entities (Shift + F9)

All the entities of the current module: the ones of the scene in a field or in the world map, and the units of a battle. Effect meshes in battles are not shown. Each entity has the same detail, and the text has the color of the kind of entity: green for the player, orange while it moves, yellow if it can be talked to, white if it is solid and grey if it has no collision. Invisible entities are dimmed.

- **Level 1:** the direction marker, the solid and talk collision shapes (if it has them), and the name and current animation.
- **Level 2:** adds the position, the move state (`NONE`, `WALKMESH`, `LINEAR`, `JUMP`) and the path of the move (a line to the target, the start and end points of a linear move, or the arc of a jump). It also shows a list of the entities at the right of the screen, under the FPS, closest to the player first (alphabetical in a battle), with at most 40 rows. Each row has the name, the distance to the player (not in battles) and some details that depend on the module:
  - **Field:** the walkmesh triangle, and the solid and talk radius when they apply.
  - **World map:** the terrain triangle and the terrain name.
  - **Battle:** the side and number of the unit, its HP, MP and ATB, and its statuses.

  All the rows end with the move state.

## Context keys (Ctrl + Shift + F1 to F9)

Most of them depend on the current module. An empty cell means that the key does nothing there.

|Ctrl + Shift +|Battle|Field|World map|
|--|--|--|--|
|F1|End the battle at once, with no results|Unlock / lock Save|All terrains on / off|
|F2|Win the battle|Unlock / lock PHS||
|F3|Restore the party|||
|F4|Invulnerable party on / off|||
|F5|9999 mode on / off|||
|F6|Next camera of the formation|||
|F7|Fill a limit bar|||
|F8|Party: one level up|Party: one level up|Party: one level up|
|F9|Add 1000 gil|Add 1000 gil|Add 1000 gil|

- **Win the battle:** the living enemies are killed, so the battle ends as a normal victory, with the rewards.
- **Restore the party:** revives the dead and fills the HP and MP. The other statuses stay.
- **Invulnerable party:** the party loses no HP, from attacks, poison or instant death. MP losses and statuses still apply.
- **9999 mode:** the damage and healing that the party does are 9999, for HP and MP, items included. MP costs don't change, and neither do items used from the menu.
- Invulnerability and the 9999 mode only last for the current battle.
- **Fill a limit bar:** only the one of the character whose command window is open.
- **Save and PHS:** the same as the console commands `enable_save`, `disable_save`, `enable_phs` and `disable_phs`. It lasts until a field is loaded or a script changes it.
- **All terrains:** on foot and in vehicles (variable `debug_all_terrain`). Getting off a vehicle still needs ground that can be walked on. Switching it off while standing on a terrain that isn't allowed may leave the player stuck.
- **Level up:** the party members get the experience they are missing for the next level, so the stats grow as in a normal level up.

## On Android

The "DBG" button next to L1 shows buttons named by what they do, in three rows: the F keys, the Shift + F keys, and the Ctrl + Shift + F keys (only the ones that apply to the field, the battle or the world map). Each one sends its key combination. The list of keys (the HELP button) names them by the name of those buttons, like `MSG: Message`, instead of the key combination, with a line for each button (END, SAVE and TERR are three lines) and for all the modules, not only the one that is running. The console is typed with an on-screen keyboard.

## Other debug tools

- The console (F1 or `` ` ``) runs any command (`map`, `set`, `toggle`, `resolution`...). `config_cmd_list` and `config_var_list` list them. `Up` and `Down` browse the history, `Tab` completes.
- The free camera is enabled by `camera_free true`, in `config.cfg` or in the console. **Shift + the movement controls** (the ones set in the game for walking) move it: left and right sideways, up and down forwards and backwards. **Shift + L1 / R1** turn it around the player (around the center of the scene in battles), as L1 and R1 do in the world map. While Shift is held those keys do nothing else, menus included. Holding the right mouse button and moving the mouse turns it. `camera_speed` sets the speed. The models, the grid and the debug overlays follow the camera; the pre-rendered backgrounds of the fields are flat pictures and stay still. `camera_free false` puts the view back; entering the world map turns the free camera on, and loading a field turns it off (a `camera_free true` in `config.cfg` does not survive a field load).

## Where to test

All of these are fields of the installed game.

|What|Fields|
|--|--|
|Locked walkmesh triangles|`astage_a` (locked when it starts), `blinele`, `bonevil`, `anfrst_4` (locked after a cutscene)|
|Triggers and entity points|`ancnt1`, `anfrst_1`, `md1stin`|
|Layer scroll|`bwhlin2`, `bwhlin`, `fr_e`, `fship_12`|
|Layer parallax|`crater_1`, `del3`, `hill`, `hill2`|
|Palette changes|`jail1`, `kuro_3`, `mds7plr2`, `mrkt2` (`palette_add_colors`), `las0_8`, `rcktin5` (`palette_copy_colors`), `semkin_4` (`palette_rotate`)|
|Area roll|`hyou4`|
|Shake|`bonevil2`, `cargoin`, `fship_25`, `gaiin_2`|

## Source code

The keys are defined in `src/engine/input/DebugKeys.cpp`, and checked first in `InputManager::ButtonPressed`. To add a key, add an entry to the table in `GetKeys`. The context keys call functions of `data/engine/scripts/battle/battle_ui.lua` (`UiContainer.BattleUi:debug_...`) and of the `DebugTools` table of `data/engine/scripts/core/system.lua`. They return the text of the notice.
