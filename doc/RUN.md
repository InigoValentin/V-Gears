# <picture><source media="(prefers-color-scheme: dark)" srcset="../logo/doc/v-gears-alt.png"/><img src="../logo/doc/v-gears.png" alt="V-Gears" width="50"/></picture> V-Gears Run Guide

## Run the engine

If you have followed the [build](BUILD.md "Building guide") and [installation](INSTALL_DATA.md "Installation guide") guides, you'll have the game data installed to `~/.v-gears/`, and the binaries compiled somewhere (we'll assume they are in `~/V-Gears/build/bin`, change the directories according to your system).

Run the engine from any directory:

```Bash
~/V-Gears/build/bin/v-gears
```

If you installed V-Gears from a package, run `v-gears`, or start it from the applications menu.

The engine looks for its data directory in this order, and changes into it:

1. The directory given with `--data-dir`, for example `v-gears --data-dir ~/games/v-gears`.
2. The directory in the `VGEARS_DATA_DIR` environment variable.
3. The current directory, if it has the V-Gears files (`plugins.cfg` and an `engine` folder).
4. `~/.v-gears/` (`%USERPROFILE%\v-gears\` in Windows), the same default as the data installer.

If the chosen directory doesn't have the V-Gears files yet, the engine copies them there from the `data/` folder of the repository (or from `share/v-gears` in an installed package; `VGEARS_TEMPLATE_DIR` overrides it). Files that are already there are never overwritten. The data of the original game still has to be added with the data installer.

The data installer also has a **Launch game** button, which starts the engine with the installation directory.

## Controls

The default bindings are in `user/config.cfg` of the installation directory, in the `bind_game_event` lines. The game reads them as events, so the menus, the field and the battles share them. They can be changed there.

|Key|Event|Action|
|--|--|--|
|Arrow keys|Up, Down, Left, Right|Move, move through menus|
|Enter, Space|CONFIRM|Confirm, talk, interact|
|Esc|CANCEL|Cancel, go back|
|M|MENU|Open the main menu|
|Backspace|EXTRA|Extra action in some menus|
|P|START|Start|
|V|SELECT|Show or hide the help of the fields (red arrows over the exits, green ones over the ladders and a hand over the character), hidden when the game starts|
|Page Up / Page Down|L1 / R1|Switch tab or character in menus, turn the camera of the world map|
|Home / End|L2 / R2|Change the view of the world map (high or low)|
|Z|run|Run in the field|

The control settings changes made in the in-game config menu are saved with the game settings and loaded on start.

<!-- TODO(review): verify the table against the in-game config menu (control remapping), and check the gamepad status. -->

## Debug keys

The debug keys (F1 to F12, with Shift and Control) are hard coded and can't be used as game controls. They open the console, change the game speed, take screenshots and show overlays for the walkmesh, triggers, scripts, entities and more. Press **F2** in the game for the list, or read the [debug keys guide](DEBUG_KEYS.md "Debug keys").

**Alt + F4** quits.
