# TODO

Notes of things found while playing through the fields that still have to be reviewed.

## Long pauses between messages in chrin_1b

Some scenes in chrin_1b (the opening, and the ones after it) wait a long time between messages, so
it looks as if the game had frozen. Not investigated yet.

Suspects:

- The script scheduling in `ScriptManager::Update`: a script that yields with `wait(0)` now lets the
  next script of its entity run in the same cycle.
- The priority of the talk script, `INTERACT_SCRIPT_PRIORITY` in `EntityTriggers.cpp`.
- The durations of `WAIT` and `script:wait` that the installer converts (frames to seconds).

First step: play the scene with log level 3 and look at the time between the `dialog_open` and
`Start script` lines.

## Background parallax

`BGPDH` and `BGSCR` are converted, but the meaning of their values (ratio = distance / 4096, speed in
1/256 of a pixel per frame, sign of the speed) has not been checked against the original game. The far
layer of mds5_4 has no such opcodes and still scrolls with the rest, and it is not known why it should
not.

## Battle: recruits that remain untested

Yuffie, Vincent and Cait Sith remain untested: the level they join with (`Characters.join` in `system.lua`)
and, for Vincent and Cait Sith, the data they get when they are named (`Characters.load_recruit_record`). The
other characters are working fine.

- Yuffie's level comes from the variable at bank 1, address 2. Only the field blackbg4 writes it, so it is not
  known what sets it in a normal game. While it is 0 the average level of the party is used, which is not from
  the original.

## Battle: special limits

Not done yet (kernel data in ff7.exe, ids 170-176, see `get_special_limit` in `battle_ui.lua`):

- Cait Sith's Slots and Dice (additional effects 8 and 15, formula 6 with power 255): they need a small
  interactive piece and the random effects of the reels.
- Vincent's transformations (additional effect 3 with modifiers 0 to 3): they change the model, the
  stats and the commands during the battle.

## Battle: a missing model leaves the game stuck

If a model of a formation can't be loaded, the exception stops `BattleManager::StartBattle` half way: the screen
stays faded to white, the player can move on the map or the field behind it, and the next battles are black. Found
with the model of enemy 12 (fixed in the installer). The battle should be cancelled, going back to where it was
started, or the enemy left out.

## Battle: attacks that do no damage yet

The Chocobuckle and Time Damage attacks (formula 6, modifiers 9 and 11) read counters of the savegame (escapes
and play time), and do no damage (see `calculate_attack` in `battle_ui.lua`). The play time is counted now
(`timer:get_play_time`), so Time Damage can be done. The escapes are not counted.

## Battle: effects that are missing

The installer records the effects from ff7.exe (`EffectRecorder`, the lists `GetSupported...` say why each one
is left out). Without an effect:

- Magic: Slow, Ultima, Escape and Remove.
- Enemy skills: Death Sentence, Roulette and Pandora's Box.
- Limits: Blade Beam, Finishing Touch, Satellite Beam, Ungarmax, the ones of Tifa, Stardust Ray (a file is
  missing), the Cait Sith slots and the Vincent transformations.
- Enemy attacks: effects 42, 52, 66, 83, 119, 143, 147, 150, 151 and 157 of the table of ff7.exe.

## Battle: effects that are not exact

- Tail Laser starts too low. It ends where it should, and a simulation of the player outside the game shows the
  start raised to the point of the model, so the cause is not known.
- The shapes that are fixed to the screen are left out (for example in Demi3 and Freeze), and some effects have
  approximate places. The installer says which ones.
- The summons have small problems in their animations. When the creature changes animation is guessed.
- Barrier, MBarrier, Reflect, Wall and Shield look a bit too big, and Death Force has something odd in its
  animation.
- Set by hand, not as ff7.exe does it:
  - Omnislash goes to the target of each hit. In the original the effect moves the user (limit effect 6, from
    0x46b97b) relative to its own place, and how that combines with the animations is not worked out.
  - The fireball of Big Shot and Mindblow follows the gun arm of Barret.
  - The model and the animations of the chocobo of Chocobuckle.
  - Which spells and enemy skills are turned when cast on the party (`TURNING_SPELLS` and `TURNING_SKILLS`).
  - The enemies that escape or blow themselves up are known by the name or the effect of the attack. In the
    original, escaping is the additional effect 27 of the attack. That an enemy that blows itself up gives
    rewards is not checked in ff7.exe.

## Battle: not checked in the game

- Enemy attacks: only Search Scope and Tail Laser were checked. Whirlsand, Snowstorm, Cold Breath, Rolling Fire,
  Glass Shatter, Suicide Drop and Throw are expected to look wrong or weak.
- Deaths of enemies: the one that flattens (Tonberry), by poison, in a second battle and of a revived enemy.
- Impacts: gloves, guns, critical hits, misses and the ones of the enemies.
- Limits of Cid, Yuffie and Cait Sith's Dice, and the higher levels of the other characters.
- The summons since the animations of the battle models were fixed, the sounds of the spells, Sneak Attack and
  the status timers.

## Installer: recording the battle effects is slow

It takes most of the time of the battle parts (about 25 minutes in a debug build), because ff7.exe runs in an x86
emulator on one core, several times for each effect. It is a separate part (`battle-effects`) so the rest can be
installed without it. To try: an optimized build (not measured), and recording several effects in parallel.

## World map: the Ruby Weapon stays after a battle that is not won

Found testing in the game: after ending the battle with the Ruby Weapon with the debug key `K`, its model is still
on the map but nothing happens when the player flies into it. It should either be gone (defeated) or be possible to
fight again. Not fixed yet.

The cause, from the code: a battle ended with `K` is neither won nor escaped, so the defeated flag (bit 987) is not
set and the model is right to stay, but `WorldEvents.battle_ended` holds the script that started the battle until
the map is loaded again, so that it doesn't start the same battle at once. The same happens with the Emerald Weapon
(bit 988). The battle itself can't be escaped, and there is no game over, so this only happens with the debug key.
To decide: what should happen after a battle that is lost, and let the script run again once the player has moved
away.

## World map: the positions of the vehicles

They are kept when entering a field and saved in every game (`WorldSave.kept`), unless a script places them. The
original keeps them in variables that have not been looked for: a vehicle left at the entrance of a place is not
solid until the map is loaded again, and the height of the Highwind is not kept (it is on the ground).

## World map: what a saved game doesn't keep

- The color of the chocobo, which the module doesn't have either.
- Where the Emerald Weapon is and the route that it swims: they are chosen again each time the map is loaded. What
  ff7.exe keeps of it has not been checked.

## World map: scripts that don't run

`world_events.lua` runs the functions of the scripts as ff7.exe does. It starts the inits of the player, of some
vehicles and of the Emerald Weapon, the functions of the triangles, boarding and leaving the vehicles, the loop of
the Highwind, of the submarine of WM2 and of the Ruby and Emerald Weapons, and what all those call. Not started
yet:

- The loops of the other weapons (function 2 of the types 10, 11 and 28), so the Ultimate and Diamond Weapons can't
  be fought. They need the vertical movement of the entities (0x30A, 0x30B, 0x33A and 0x34F) and others.
- Touching an entity (function 3), which needs the collisions of the entities (0x758B43).
- The Midgar Zolom, which ff7.exe handles itself: it calls the system function 7 (battle 469). The init branch
  after that battle puts the player at a side of the swamp if the party escaped, which is not applied, and the
  value that says the side (special 11) is not given to the scripts. The special 9 is not given either.
- The init of the Highwind (type 3), which is a scene with camera calls, and the system functions 6 (it enters
  the Highwind: which button starts it has to be checked) and 8.

## World map: battles started by the scripts (what is missing)

`TriggerBattle` ends the events and starts the battle. After it the events start again, and the weapons that don't
exist any more are removed (the enemy scripts record it in the game variables).

- Winning against a weapon has only been checked in a simulation, not in the game.
- The enemy scripts read and write the game variables by one byte of offset (the first 256 bytes). This was checked
  with the scripts of the Ruby, Emerald and Ultimate Weapons only. It affects the battles of the fields too.
- There is no game over, so a lost battle goes back to the map.
- The Ruby Weapon doesn't rise from the sand, and the effects and the screen shake before the battles are missing.
- The Emerald Weapon swims at the height of the seabed where it started, and its distance to the submarine doesn't
  count the depth. The call before one of its battles (0x355) is not decoded.

## World map: stubbed script functions

`SetMeteorTexture`, `SetChocoboType`, `SetSubmarineColor` and the animations (`PlayAnimation` does nothing: the
module plays the walking one while a script moves the player). `FadeIn`, `FadeOut` and `PlaySoundEffect` only work
in events, without the speed of the fades, and the sound ids are not checked. The distances of the scripts don't
count the height.

## World map: unknown kernel calls

The decompiled scripts call `kernel_unknown_0x<opcode>` functions, all stubs. By what the handlers in ff7.exe
(jump table at 0x75bfb9, kernel dispatcher 0x75b14c) do: 0x30A, 0x30B, 0x33A and 0x34F move an entity up and
down; 0x319, 0x31C, 0x31F, 0x329, 0x32A and 0x32F look like the camera of the scenes; 0x313 to 0x316, 0x34D
and 0x34E set the colors of the points; 0x34A is an effect on an entity; 0x351 the volume of the music and
0x352 shakes the screen; 0x302 sets the entity of the player; 0x353 puts the player at a saved position (after
getting off a Chocobo). Their parameters have to be added to the decompiler (`WorldKernelCallInstruction`).

## World map: features not implemented

- The chocobo tracks, the capture of chocobos, the minimap and the sky: no code was found for them.
- The jumps on and off the Chocobo (animations of Cloud's world model), and the Highwind going down into the
  northern cave.
- The player is always Cloud, also on the Chocobo, whoever leads the party.
- The battle music while riding a Chocobo and the sound of the Buggy.

## World map: values to check in the game

The textures of WM2 and WM3 looked wrong in an earlier test (not checked since), and the scale of the models
that the scripts place was tuned by eye.

## World map: drawing of the terrain

The terrain is built as one `ManualObject` per texture and block, so the blocks out of view are not drawn. It looked
as smooth as before in the game, but the frame rate and the number of batches have not been measured. Loading and
unloading blocks around the player would only be for the load time: the whole map fits in memory.

## World map: the exit of sichi

When the player leaves sichi he appears where he entered (the exit script puts him at the corner of the mesh, which is a mountain, so `WorldVM.prepare` uses the exact position saved by `EnterFieldScene`). The original game position for this exit is not known. The direction that is saved (special 4) is not used for the player.

## World map: the scenes of the Warship (what is missing)

The scenes after jundoc1a (record 36) and shpin_3 (record 37) work: `WorldVM.start_scene` in `world_vm.lua` runs the
function of the Warship (type 8) as a script of the entity, with `Wait`, speed and direction (the speed is
`speed / 8192` of a mesh each frame, from ff7.exe; the scripts run at 15 frames per second, which is what the user
remembers of the original). Not done:

- `PlaySoundEffect(381)` at the start is a stub (the sound id is not mapped to an audio file).
- `kernel_unknown_0x319`, `0x31C`, `0x31F`, `0x329`, `0x32A` and `0x32F` are stubs: they may be camera moves, fades or
  sound state, and the original may use them to frame the ship or fade out at the end. They can be decoded from the
  jump table at 0x75bfb9 of ff7.exe (kernel dispatcher 0x75b14c).
- The records 38 and 39 also have a Warship scene in `world_function_64`; it is not known which fields lead to them and they
  were not tested. The last move of record 37 (direction 176, facing 48) is a plain move without turning.
- The vehicles may run at 15 frames per second as well (their speeds were tuned by eye).

## Field: black corners of diagonal backgrounds (mds5_3)

In mds5_3 the top-right (and bottom-left) corner of the screen can show black when the player walks
near the edge. The data is the same as in the original: layer 0 has 777 sprites in a diagonal band of
816x432 pixels, layer 1 has 531 sprites, layers 2 and 3 are disabled, and the installed `bg.xml` keeps all
of them. The camera range (from the trigger data) is the full rectangle around the art, so the camera can
reach the unpainted corners.

Not known: whether the original game shows the same black corner. It was left as it is. If it needs a fix,
shrink the camera range of such fields so the screen never shows the empty tiles, but that would differ
from the original camera. Other fields with diagonal art may be affected too.

## Field: palette animations that are not implemented

The palette opcodes that fields use for waterfalls, lights and fades are implemented (`STPAL`, `LDPAL`,
`CPPAL`, `ADPAL`, `MPPAL`, `MPPAL2`): the installer writes `palette.bin` for the fields whose script loads
colors into a palette (`LDPAL`), and the engine paints the tiles of those palettes again (see
`BackgroundPalette`). These are still comments in the generated scripts: `STPLS` and `LDPLS` (partial
palettes, 5 uses), `CPPAL2` (8), `ADPAL2` (22), `RTPAL` (1) and `RTPAL2` (0). Their handlers are in
ff7.exe next to the others (0x61a9b8, 0x61ab52, 0x61ad32, 0x61b3e9, 0x61ae43, 0x61af9c).

Not checked in the game for every field: the opcode arithmetic comes from the exe, but only the
waterfall of eals_1 was used as a test. The first palette page may not be the "VRAM palette id" in
every field (it is assumed that the id is the index of the page in the field palette file).

## Field: opcodes that are still not complete

- `KAWAI` (eyes, transparency, light, shine...) and `KAWIW`: none of the `KAWAI` operations is implemented (for example `EYETX`, which closes and opens the eyes of the models in ealin_2), so `KAWIW` has nothing to wait for. The converted models may not even keep the eye textures.
- `CMUSC` changes the music at once. The original fades the current music out and the new one in (the fade parameters are in the call, see `change_map_music`). A change without fades is played once so the `CHMST` loops that wait for it end, which is what the inns need, but a change that should stay would be played once too.
- `SLIP` is implemented for the player only, as "do not slide along the wall when the move is blocked".
- Scripts that read the Cancel button (key 64) also see it pressed while the "run" key is held (see `EntityManager::IsKeyOn`).

## Field: dialog text codes that are not converted

The variable code (`FE DE`, a number given by `MPARA` or `MPRA2`) is implemented. These codes still show as
`[MISSING 0xFE xx]` in the converted dialogs: `E1` (about 30 uses, it looks like a tab or spacing, as in
"Current GP[E1] GP"), `E2` (7 uses, button icons, followed by characters such as `@#&`) and `E9` (32 uses,
it looks like a spacer, as in "1BET [E9]100[E9]gil"). Their meaning has not been checked. No documentation
for them was found.

## Field: colne_3, the guards can trap the player

After the cutscene the guards (ZAKOB, ZAKOc, ZAKOD, ZAKOE) chase the player with the original loop (move
to the player, repeat) until the scene ends, which is intended: the way out is to talk to three of them
and then to SOTCH. Their speed was measured (about 0.22 units/s against 0.7 of the player walking), so
they should not catch a moving player, but the player has been trapped a couple of times in the game
(probably surrounded by solid models). Left as is. If it is looked at again: check how the player
collides with several solid NPCs that stop around it (`WalkmeshMovement::CheckSolidCollisions`).

## Field: pillar_3, Ren not visible (to test)

The model of Ren was invisible. The probable cause (an instant `OFST` did not cancel a running smooth
offset, so Ren stayed 4 units away) was fixed in `Entity::ScriptOffsetToPosition`, but it has not been
tested in the game. Check the helicopter intro of pillar_3 and that Ren appears and jumps down.

## Fonts: possible improvements

The fonts are built by the installer from WINDOW.BIN (see `WindowFonts`) and drawn as a texture atlas: the PNG is loaded once, each letter is a quad with its cell as texture coordinates, and the geometry is only rebuilt when the text or the position changes. Converting the fonts to TTF was considered and discarded: an engine that loads TTF files rasterizes them into the same kind of atlas, the FF7 font is a two colour pixel font (glyph and shadow) that an outline format can't keep, and the installer would need a font writing library. Possible improvements, not planned yet:

- `UiFont::GetCharData` searches the list of characters for every letter each time the geometry is rebuilt. An array indexed by the character code would make it a direct lookup.
- The PC version has a font twice the resolution (24x24 cells) in `usfont_a_h.tex` and `usfont_b_h.tex` of menu_us.lgp, split in two textures. The installer could merge them in one image and write the XML for it, for sharper text at high resolutions.
- The installer could write `ffvii_en.xml` from the width table in WINDOW.BIN (third file, one byte per character: 3 bits of lead, 5 bits of width) instead of keeping it by hand. The XML in the repository matches the table except for `! " , . : ?`, which were made tighter by hand.
- Loading TTF files makes sense only to support fonts made by users, not for the fonts of the game.

## Changing the resolution breaks the display

The console command `/resolution <width> <height> [full screen]` leaves menus, fields, the world map and battles broken. Screenshots (`/screenshot`) work. It doesn't seem new: the resize functions (`CmdResolution`, `GameFrameListener::windowResized` and the `OnResize` of the managers and widgets) are the same as before the code reorganization, but it hasn't been compared in the game with an older build.

To check, not verified: whether `windowResized` is called at all when the size is changed with `Ogre::RenderWindow::resize` or `setFullscreen`, and not by the window system. Several `OnResize` functions are also empty (battle, world map, dialogs).

## Battle: the formation flags of the enemies are not applied

Each enemy of a formation has the flags visible, targetable and main script active (`visible`, `targeteable` and
`main_script_active` in the formation files). In the original data all of them are set for 2057 of the 2401 enemies,
and the cleared ones are mostly enemies that join the battle later: Bizarro Sephiroth's parts, Mighty Grunt, Pyramid,
the arms of the Guardian, etc. (199 invisible in 83 formations, 212 untargetable in 95 and 186 inactive in 85). The
installer writes them, but the engine ignores them, so all the enemies are in the battle from the start.

To apply them:

- Hide the models of the invisible enemies when the battle starts, and mark them as hidden for the AI
  (`combatant.hidden` in `battle_ui.lua`).
- Leave the untargetable enemies out of the target selection.
- Give no turns to the inactive enemies until a script activates them.

Before that, check in the AI scripts of those formations how each hidden or inactive enemy is activated. This is not
checked yet. A hidden enemy counts as alive (`is_defeated`), so a battle can't be won if the AI doesn't support what
reveals it. The AI can already hide and reveal enemies (bit 14 of the status fields, `ai_write_actor`).

The meaning of the `direction` flag (cleared for 95 enemies) is not verified, and the engine doesn't read it.

## Field: replaying a background animation can leave scripts waiting forever

`Background2D::PlayAnimation` removes the entry of an animation that is already playing, with the list of the scripts
that wait for it (`animation_sync`), and doesn't let them continue. Replaying an animation that a script waits for
would leave that script stopped.

Found by reading the code. No case is known in the game: no use of these functions was found in the installer or in
the engine scripts. The fix is to continue the waiting scripts, or to move them to the new entry.

## Menus: materia tutorials

The `TUTOR` opcode, that plays the tutorials of the menus, is not implemented (20 uses in 4 fields).

## Field: ending credits

The field menu 5 (`ending_credits` in `field.lua`) does nothing.

## Menus: not checked in the game

These passed only tests outside the game:

- Naming a chocobo, from the console and at the farm.
- The party menu opened by a field, the third team of two characters and the split of the last dungeon (lastmap).
- The save menu opened by a field (elminn_2, fship_3).
- The tutorial that removes and restores materia, and the special materia of Cosmo Canyon.
- The changes of Safer Sephiroth.

## Menus: differences with the original

- The PHS lets locked characters swap places inside the party, except while making teams. ff7.exe doesn't let them
  be moved at all (mask at savemap 0x10A4).
- The help of the PHS opened by a field changes every 128 frames, as in ff7.exe, assuming that the menus run at 60
  frames per second.
- The names given to the chocobos are left in the field variables, but whether they are shown anywhere has not been
  checked.
- The shop seems to play the sound 264 of ff7.exe, and the engine plays another one. Not checked.

