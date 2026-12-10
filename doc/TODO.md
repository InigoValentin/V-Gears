# TODO

Notes of things found while playing through the fields that still have to be reviewed.

## Long pauses between messages in chrin_1b

Probable cause found and fixed, not tried in the game: the scripts have `ANIME1` followed by `ANIMW`, which become two
`animation_sync()` in a row. The first one ends with the animation, the model goes back to its looping idle, and the
second waited for the end of a whole cycle of the idle. `Entity::ScriptAnimationSync` now returns at once when no
requested animation is playing, as `ANIMW` does. If the pauses remain, the other suspects are the priority of the
talk script (`INTERACT_SCRIPT_PRIORITY` in `EntityTriggers.cpp`) and the durations of `WAIT`; look at the time between
the `dialog_open` and `Start script` lines with log level 3.

## Background parallax

`BGPDH` and `BGSCR` are converted, but the meaning of their values (ratio = distance / 4096, speed in
1/256 of a pixel per frame, sign of the speed) has not been checked against the original game. The far
layer of mds5_4 has no such opcodes and still scrolls with the rest, and it is not known why it should
not.

Played (2026-12-09): the parallax check of the field opcodes fails, both backgrounds move at the same speed and
there is no parallax.

## Field: game over opcode

Tested by hand (2026-12-09): running the command from the test list takes the player to the map, an FMV plays and
the next map loads. The game over never triggers. To find out why (the command, or the opcode).

## Battle: recruits that remain untested

Yuffie, Vincent and Cait Sith remain untested: the level they join with (`Characters.join` in `system.lua`)
and, for Vincent and Cait Sith, the data they get when they are named (`Characters.load_recruit_record`). The
other characters are working fine.

- Yuffie's level comes from the variable at bank 1, address 2. Only the field blackbg4 writes it, so it is not
  known what sets it in a normal game. While it is 0 the average level of the party is used, which is not from
  the original.

## Battle: special limits

Cait Sith's Dice and Slots are done (`BattleUi:get_dice_attack` and `open_slots`), with these points open:

- Transform (the three crowns): its sound is not played (ff7.exe, 0x5d4221, calls 0x430c84 with 0x29, which is not
  worked out). Whether the members that leave get experience in the original is not checked (here they do), and
  neither is what else ff7.exe turns off for the user (0x5df7f0 sets 0x99a46d).
- The reels show words instead of the pictures of the original, and what picture each symbol is has not been checked.
- How fast the reels move is estimated.
- The dice have no models showing their faces: the message has the numbers.
- That the damage of Dice stops at 9999 is an assumption.
- Not played by hand.

Vincent's transformations are done (`BattleUi:transform`), with these points open:

- The transformation itself has no effect (limit effects 45 to 48): the model just changes.
- Satan Slam: the shapes of its effect that are textured with a copy of the screen, to distort it, are left out.
- Which animation script of the form models is the attack (64) and the spell (65), and which attack each value of
  the AI script is, are inferred. Chaos uses one animation for both.
- That the maximum HP stops at 9999 and that a transformed Vincent doesn't counter are assumptions.
- Not played by hand.
- The transformations should use a transparency transition (the model fades from one form to the other).

## Battle: effects that are missing

The installer records the effects from ff7.exe (`EffectRecorder`, the lists `GetSupported...` say why each one
is left out). Without an effect:

- Magic: Escape and Remove.
- Limits: Satellite Beam, Ungarmax, Stardust Ray (a file is missing), the limit effect 77, and Vincent's
  transformations. (The effects 56, the one of Transform, and 78 draw nothing: the first is the growth of Cait
  Sith, and the second is part of the effect of the first attack of Satan Slam.)
- Enemy attacks: effects 52, 119, 143, 150, 151 and 157 of the table of ff7.exe. (52 and Remove read the pixels of
  their textures from the graphics driver, 143, 150 and 151 draw a sky that needs the sky loader of ff7.exe, and 157
  has no function.) The effects 42, 66, 83 and 147 are recorded, but 147 leaves out what is fixed to the camera.

The enemy attack 119 draws on the screen itself, and so does Escape: the recorder doesn't support that. The places
given from the camera need it to see as the one of the original does: it does since 2026-12-10 (a projection
distance of 512, read from ff7.exe), and Pandora's Box and Ultima look right with it (checked by the user).

Many effects that are recorded also add parts to the third list of callbacks of ff7.exe (the one of the
impacts), which is only run for a few (`UsesImpactList`). Around 60 would draw more with it, mostly enemy
attacks, and a few of them fail then.

Not working (2026-12-09), found playing:

- Carry Armor's arm grab (fixed 2026-12-09, waiting for the user to check it): the AI of the arms makes the target
  untargetable when it queues the grab, and then the grab found no target and did nothing. Targets chosen by an AI
  are not checked for targeting now. The character is still not moved to the claw of the arm.
- Bottomswell never used Water Bubble (fixed 2026-12-09, waiting for the user to check it): its AI keeps its phase in the
  actor fields 0x80 and 0x88, which the engine read as 0 and never saved. Fields 0x78, 0x80, 0x88 and 0x98 keep what the
  scripts write now (160 scripts use them). "Appear" and "Banish" are the attacks of the Waterpolos, its bubbles.
- Magic Counter linked with Master Summon: it works when the character has the MP (checked 2026-12-09 in a run): it
  casts Knights of the Round, the last summon, which costs 250 MP, and with less it shows "No MP" and does nothing.
- The projection distance of the battle (the word 0xbf762c of ff7.exe: 0x429acb sets 512 at the start of the battle
  and 0x42d8a1 uses it) is recorded when an effect changes it (2026-12-10, battle-effects version 28): Bahamut,
  Neo Bahamut, Bahamut ZERO, Knights of the Round and summon effect 17 do, all with distances of 96 to 256 (wider).
  Not checked in game against the original. The interpolation of 0x4a4ea9 never showed up in a recording.
- Slow showed a white orb (changed 2026-12-09, waiting for the user to check it): its model was added to the scene
  (white), subtracting it gave a black disc, and now it is mixed with the scene at 35% of its colours (a translucent
  grey disc). All guesses: the blending of the models is not read from ff7.exe (the page of a model only chooses its
  texture); they are set by hand in `MODEL_BLENDS`.
- Still missing after the user's check (2026-12-09): (1) Slow looks wrong (a grey disc, the real blending and look are
  unknown); (2) Roulette shows no animation when its target is picked (the death only plays if the target dies; check
  what the original shows at that moment, and bosses that resist show nothing); (3) Death Sentence shows nothing,
  ff7.exe draws no shapes for it (only a sound and queued battle events at ticks 1, 32 and 36, types 1, 2 and 4/6 of
  the queue at 0x5BFA10, not decoded): find what it should show.
- Death Sentence and Roulette (2026-12-09, waiting for the user to check them): recorded for their sounds and hit
  (Death Sentence draws nothing). Roulette's pointer is drawn by the game (its rectangles are left out): it jumps
  over the living combatants of both sides as the table at 0x89EC40 says (48 jumps, slower at the end) and lands on
  the target, which is picked at random from the targets. Open: the pointer is not the original size and place.
- Reno's Pyramid: each Pyramid is hidden until it holds a member, then goes over them, translucent, and the member can't be targeted by enemies (2026-12-09, waiting for the user to check it). The original place and size of the Pyramids are not verified; they are put at the home position of the member.
- Time Damage was not tested (the user doesn't know how to trigger it, see the test list).
- Cait Sith's Transform and Vincent's Satan Slam were not seen yet.

Tifa's limit has its reels now (2026-12-09, untested by the user): the Limit command goes straight to the reels,
then (it affects all the enemies, and each technique hits a random one; only the first plays the aura) one reel per learned technique of her limit levels spins (strips from ff7.exe 0x910190, Miss / Hit / Yeah), each
press stops one, and every technique that is not a miss is done in order. A Hit is never
critical and a Yeah! always is (the user's rule; ff7.exe clears a flag for Yeah!, not decoded). Open: the speed and
the first position of the reels are guesses, and the reels are letters (- H Y) instead of pictures. The techniques
after the first one use the normal attack animation if their own is missing; their effects were not compared with the original.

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
  - The enemies that blow themselves up are known by the effect of the attack. That one that blows itself up
    gives rewards is not checked in ff7.exe.
  - Magic Counter, Sneak Attack and Final Attack with a summon materia: that they don't spend the uses of the
    summon, and that Master Summon casts the last summon (some guides say a random one).
  - Gil Plus and EXP Plus take their value in sixteenths (x1.5 at the first level). ff7.exe seems to add the
    value of Gil Plus to the sixteen it starts with, up to 32, which would double the gil at any level.

## Battle: names of the attacks

Not every attack should show its name in the bar above the windows. Which ones do has to be checked.

## Battle: not checked in the game

- Enemy attacks: only Search Scope and Tail Laser were checked. Whirlsand, Snowstorm, Cold Breath, Rolling Fire,
  Glass Shatter, Suicide Drop and Throw are expected to look wrong or weak.
- Deaths of enemies: the one that flattens (Tonberry), by poison, in a second battle and of a revived enemy.
- Impacts: gloves, guns, critical hits, misses and the ones of the enemies.
- Limits of Cid, Yuffie and Cait Sith, and the higher levels of the other characters.
- The summons since the animations of the battle models were fixed, the sounds of the spells, Sneak Attack and
  the status timers.

## World map: what is kept

The vehicles and the Diamond, Ultimate and Ruby Weapons stay where they were left, between fields and in saved
games, unless a script places them. ff7.exe keeps them in six places of its saved game (0x75C28B, the table at
0x95F540), which some share: the Buggy with the Highwind, the Tiny Bronco with one of the Chocobos and the three
weapons with each other. Here each one has its own. The Emerald Weapon isn't kept, as in the original.

## World map: battles started by the scripts (what is missing)

`TriggerBattle` ends the events and starts the battle. After it the events start again, and the weapons that don't
exist any more are removed (the enemy scripts record it in the game variables). A weapon that is still there waits
until the player moves away.

- Winning against a weapon has only been checked in a simulation, not in the game.
- The enemy scripts read and write the game variables by one byte of offset (the first 256 bytes). This was checked
  with the scripts of the Ruby, Emerald and Ultimate Weapons only. It affects the battles of the fields too.
- A lost battle shows the game over screen, which goes back to the begin menu. It has not been checked with a
  battle of the world map, nor what is left of the map behind the menu.
- When the time of the battle with the Emerald Weapon runs out, it ends without results and not with a game over.
  What ff7.exe does has not been checked.
- The Ultimate Weapon has the health that its first battle, in Mideel, saves (bytes 91 to 93 of the game variables,
  the highest first: 100000 is 1, 134, 160). Started without them (the test setup) it starts with no health; the
  battle now ends as won in that case.

## World map: catching a Chocobo

Catching one and riding it have been checked in automated runs only. Using it in the stables has not been tested.

An enemy that flees hides before its escape is seen, and if nobody else is left the battle ends without it.

## World map: wrapping around

The overworld wraps around (`WorldmapModule::WrapWorld`): the active entity is kept inside of the map, and the
blocks of the terrain, the entities and the particles are put at their copies closest to it. So the world is seen
up to half of its size in each direction (18 meshes to the sides, 14 up and down). The underwater and snow maps
don't wrap; whether the snow map does in the original has not been checked.

The fog that fades the far land into the sky (`WorldMapSettings.fog`) is not the original one: its distances were
chosen by eye.

## World map: open points from testing

- Yuffie being found after she joins was not reproduced (2026-12-05): after a battle with her, and after the
  bit 3112 is cleared in the field of the scene as it does when she joins, the map comes back without her. The
  dialogs of the scene were not played in that run. A line for that bit in `WorldMapDebug.variables` makes her
  available again every time the map is loaded, as the test setup did. It was also reported that visiting a
  place and leaving it ends it, which that line does not explain. To check by hand, with an empty
  `WorldMapDebug.variables`.
- The Diamond Weapon walked further than the user expects (the script stops it at the frame 4036, 2:14). It now
  skips 320 frames when the splash of its trail ends (`WorldMapSettings.diamond_walk_skip`, so it stops one second
  later, at about 2:00 and much less far): that is a deviation from the script, taken from the user's memory of the
  original (it should stop by the time the splash stops, or a second after). If the exact value is ever found,
  set frames to 0 or to the right number.
- Fixed and waiting for the user to check them (2026-12-09): game over when the clock of a world map battle runs out and
  after losing one (the map closes), the submarine that surfaces by itself (it needs the story bit 6787), and the test
  setups of Ruby and Ultimate Weapon (they need the bit 1020, the Highwind).
- The Meteor sky is still untested.

## World map: estimates and values not compared with the original

- The Midgar Zolom: its speed (`WorldMapSettings.speed.zolom`) and how close it has to get. Its wake uses the
  frames of ff7.exe (0x74cadc), but the palette of the sheet and the blending are guesses. How often the count that
  keeps it away after its battle (system function 8) goes down is not known: once a frame is assumed.
- The particles of the effects and trails: they are moved as ff7.exe does (0x75309d). The effects that the scripts
  don't use are not in the list. The ones that depend on the entity flying take the Highwind as the only one that
  does. The beams of the Ultimate Weapon come out of the bone of its model that is furthest ahead.
- The lights of the points: the sky takes their colours, and the whole picture is multiplied by their ambient
  colour, which is not how ff7.exe lights the world. How much of it they change (half) is an estimate.
- The sky: the colours of its top and horizon are the ones that ff7.exe starts with, how they spread is a guess, and
  so are the place and size of the Meteor and how much the clouds let be seen through them.
- The map over the screen: its sizes and transparency are not the original ones, it only marks the player and where
  the camera looks, and the second image of the game (`midlmap2`) is not used.
- The camera of the scripts: the sense of the turns and angles has not been compared with the original. The scenes
  that only show the view travelling (view 10) hide the Highwind, which is not known to be how ff7.exe does it.
- The camera (since 2026-12-10 the views, lens and rows of ff7.exe, `WorldmapConstants.h`): the camera of the
  Highwind looks lower when it flies higher, which takes the heights of the game to grow up as in the scripts (if
  they grow down it should look higher). The Highwind can't fly as high as in the original yet
  (`HIGHWIND_MAX_HEIGHT` is a guess), so its angle can't be the same at the top. ff7.exe also takes another vehicle
  (type 5 at +0x50 of the entity, with the bit 0x80 of +0x51, 0x75c724) to the camera of the Highwind, which is not
  known and doesn't have it here. The submarine of WM2 has the low view, not the one of the Highwind, and the
  camera of both stays behind them as before (how ff7.exe turns it in flight, 0x745b20, is not worked out). How
  fast the view turns back to the north is a guess (as the rest of the camera moves). The view at the start of a
  new game (0) and the Warship scenes (the `scene` camera of `world_settings.lua`, set by eye) are not from the
  exe.
- The bend of the ground (`WorldmapBend`): the part to the sides takes the pixels of the 640 x 480 screen of ff7.exe
  (mode 2 at 0x741d0b; in the 320 x 240 modes it would be half). The models are lowered as the ground under them, not with
  the formula of ff7.exe for them (0x75914a, at 0x759858), which takes them at the height of the player and without
  the cross term of the ground: with it they floated over the ground (its units were not clear either). The particles (0x75238e) are not lowered. How many blocks of the map ff7.exe draws is not known (V-Gears draws up to the fog of `world_settings.lua`). Not tried
  with a render system without shaders: the terrain is drawn flat if they can't be compiled.
- WM2 reads the bit 6787 (the blue submarine) as set when neither submarine bit is (`world_vm.lua`), because the
  module gives a submarine that the story may not have. It can go when the vehicles depend on the story.
- The sky of the world map (`WorldmapSky`) is drawn on the screen as ff7.exe does (0x74a2c0, 0x74a958), but the turn
  of the screen (0xdd8158) is not applied, and the clouds are half transparent where ff7.exe draws them at half
  brightness (0x74a5e8) with a blending that is not decoded.
- The distance to wait after a battle (`WorldEvents.rearm_distance`).
- Walking into the Diamond Weapon and the rock: the shapes are the ones of ff7.exe, but their models don't stop
  the player on foot here, so the player walks into them.
- The Underwater materia may have to remove the time limit of the battle with the Emerald Weapon. The scripts only
  set it if a flag (983) isn't set, and what sets it has not been found.
- The distances of the scripts count the height under the sea only, as how the height of the Highwind compares
  with the one of ff7.exe is not known.
- The scale of the models that the scripts place was tuned by eye.

## World map: not tested in the game

- The submarine surfacing by itself the first time, and the world loading again after the Ultimate Weapon falls.
- Winning against a weapon (see above).
- The textures of WM2 and WM3, which looked wrong in an earlier test.

## World map: drawing of the terrain

The terrain is built as one `ManualObject` per texture and block, so the blocks out of view are not drawn. It looked
as smooth as before in the game, but the frame rate and the number of batches have not been measured. Loading and
unloading blocks around the player would only be for the load time: the whole map fits in memory.

## World map: the exit of sichi

When the player leaves sichi he appears where he entered (the exit script puts him at the corner of the mesh, which is a mountain, so `WorldVM.prepare` uses the exact position saved by `EnterFieldScene`). The original game position for this exit is not known. The direction that is saved (special 4) is not used for the player.

## World map: the scenes of the Warship (what is missing)

The scenes after jundoc1a (record 36) and shpin_3 (record 37) work: `WorldVM.start_scene` in `world_vm.lua` runs the
function of the Warship (type 8) as a script of the entity, with `Wait`, speed and direction (the speed is
`speed / 8192` of a mesh each frame, from ff7.exe, which draws the world map at 30 frames per second, 0x741EBC).
Not done:

- The scene is not run by `world_events.lua`, so its sound, camera and other calls do nothing.
- The records 38 and 39 also have a Warship scene in `world_function_64`; it is not known which fields lead to them and they
  were not tested. The last move of record 37 (direction 176, facing 48) is a plain move without turning.
- The speeds of the vehicles that the player drives were tuned by eye.

## Field: black corners of diagonal backgrounds (mds5_3)

In mds5_3 the top-right (and bottom-left) corner of the screen can show black when the player walks
near the edge. The data is the same as in the original: layer 0 has 777 sprites in a diagonal band of
816x432 pixels, layer 1 has 531 sprites, layers 2 and 3 are disabled, and the installed `bg.xml` keeps all
of them. The camera range (from the trigger data) is the full rectangle around the art, so the camera can
reach the unpainted corners.

Not known: whether the original game shows the same black corner. It was left as it is. If it needs a fix,
shrink the camera range of such fields so the screen never shows the empty tiles, but that would differ
from the original camera. Other fields with diagonal art may be affected too.

## Field: see-through models

`TRNSP` is converted: the model is drawn with the alpha that ff7.exe gives it (192 of 255). Not tried in the game,
and how ff7.exe blends it with what is behind has not been checked. In ff7.exe `RESET` doesn't seem to undo it.

## Field: background movie and field display

`BGMOVIE` makes the player walk 1.5 times faster, as ff7.exe does in the fields whose background is a movie
(0x634904), and `MPDSP` hides and shows the picture of the field (0x63a4a0). ff7.exe also reads the flag of
`BGMOVIE` in the code of the camera of the field (0x643e3c), which is not worked out. Not tried in the game.

## Field: parts of the models

`SBOBJ` and `RESET` are converted: they show and hide the parts of a model, which are numbered in the order of its
bones (0x64e620). Not tried in the game. ff7.exe hides all the parts first in one field (the map 0x1cd, which seems
to be mtcrl_0), which is not done here. The operations 4, 0xB and 0xC of `KAWAI` do nothing in ff7.exe.

## Field: tinted models

`AMBNT` is converted as ff7.exe runs it (0x64e9b0): it adds a value to the colours of the model, over the original
ones. Most uses add nothing. Not tried in the game. Its last operand is not read there, and what it is for is not
known.

## Field: eyes

`EYETX` and `BLINK` are converted, and the characters blink as ff7.exe makes them (0x6399ac), with the textures of
the closed eyes that the installer takes from `flevel.lgp` (the field models have to be installed again). Not tried
in the game. The frames are taken as 30 in a second. The last operand of `EYETX` is not used.

## Field: the glint of chests and materia

`SHINE` is an approximation: ff7.exe draws a highlight that moves over the model (0x64dc80, with settings for some
models chosen by their polygons), and here the model gets brighter for a moment every 100 frames (`Glint`). The
period, the duration and the peak come from the values that ff7.exe starts with. Not tried in the game.

## Field: colour fades of the models

`LIGHT` and `KAWIW` are converted: `LIGHT` fades the colour added to a model, as ff7.exe runs it (0x64eef0). Not tried
in the game. The frames are taken as 30 in a second.

## Field: sound operations

The operations of `AKAO` that the fields use are converted as ff7.exe runs them (0x736f40): sounds in five channels,
their volume, side and pitch, and the volume of the music. The sounds are the entry before the number that the
scripts give (0x73b320). None of it has been tried in the game.

- The gain of the volumes is interpolated between a few values of the table of ff7.exe, and the side of a sound is
  only heard in mono sounds.
- The sounds that repeat in the original are played once.
- The volume of the music is full again when a new track starts. That is how it is understood from ff7.exe, which has
  not been checked in every way a track can start.
- The volumes and pitches of the channels are kept until a script changes them, also between fields.
- The tempo operations (0xD0 to 0xD2) and the pause ones (0x98 to 0x9D) are not converted. `MUSVT` stops the music.

## Field: palette animations

The palette opcodes that fields use are converted (see `BackgroundPalette`). The installer writes `palette.bin` for
the fields whose script loads colors into a palette (`LDPAL`), and the engine paints the tiles of those palettes
again.

Not checked in the game for every field: the opcode arithmetic comes from the exe, but only the
waterfall of eals_1 was used as a test. The first palette page may not be the "VRAM palette id" in
every field (it is assumed that the id is the index of the page in the field palette file).

## Field: opcodes that are still not complete

- `KAWAI`: only the operations 7, 8 and 9 are not converted (see below). `SHINE` is an approximation.
- `CMUSC` changes the music at once. The original fades the current music out and the new one in (the fade parameters are in the call, see `change_map_music`). A change without fades is played once so the `CHMST` loops that wait for it end, which is what the inns need, but a change that should stay would be played once too.
- `SLIP` is implemented for the player only, as "do not slide along the wall when the move is blocked".
- Scripts that read the Cancel button (key 64) also see it pressed while the "run" key is held (see `EntityManager::IsKeyOn`).

## Field: opcodes that are not converted

They show as `UNIMPLMENTED INSTRUCTION` comments in the generated scripts.

- Looks of the models: the operations 7, 8 and 9 of `KAWAI` (`Unknown07`, `Unknown08` and `Unknown09`, 57 uses in
  a few fields: kuro_3, blackbg1, blue_2, trnad_4, ujunon2, del3, qa, ujunon3 and ujunon5). They are animated
  changes of the colours of the vertices of the model (0x64ea90 and 0x644e00). `Unknown08` and `Unknown09` take a
  light direction, project the model with the matrices of its bones and have special cases for six fields
  (0x639af5), so they may be shadows or reflections, for example of the dolphin in ujunon2, ujunon3 and ujunon5. That
  is a guess. `Unknown03` and `Unknown05` are not used by any field.

## Field: windows, background, music and script opcodes

`WMOVE`, `WREST`, `SWCOL`, `BGROL`, `BGROL2`, `RTPAL`, `CPPAL2`, `ADPAL2`, `SCRLP`, `MULCK`, `FMUSC`, `RETTO` and the
limits of the saturated operations are converted, taken from ff7.exe, but none has been tried in the game.
`DSKCG` and `DMTRA` do nothing (there are no disks to change, and the function of `DMTRA` is empty in ff7.exe).

- `MINUS2!` and `DEC2!` keep their limit as a comment: no field uses them, and the one in ff7.exe looks wrong.
- `FMUSC` is applied when a battle ends. ff7.exe may also use it when it comes back from other screens.

## Field: `SPECIAL` opcodes

- `ARROW` (74/70) hides or shows the pointer over the player. The engine has no pointer (nor the key that toggles
  it), so it is only a comment.
- `PNAME` (no field uses it) is not converted.
- The others are converted, but none of them has been tried in the game. Apart from `ARROW` and an unlock of the
  battles in nvmkin32, the fields that use them are the test ones (`startmap` and `blackbg*`).
- The fields have to be installed again to get them.

## Field: battle opcodes

`BTMD2`, `BTRLD` and `BTLTB` are converted as the handlers of ff7.exe do (0x61febd, 0x61ff9c, 0x61ffd9), but they
have not been tried in the game. In the result of a battle, ff7.exe also sets the escape flag (8) in a case that
looks like enemies leaving the battle (0x431282), which is not worked out: here a battle that ends that way counts
as a victory.

## Field: game logic opcodes

`2BYTE`, `SIN`, `COS`, `HPU`, `HPD`, `MPU`, `MPD`, `HMPMAX1` to `HMPMAX3`, `GETDIR`, `PGTDR`, `PXYZI`, `GETPC` and
`GAMEOVER` are converted as the handlers of ff7.exe do, but they have not been tried in the game.

After a `GAMEOVER` only the script that ran it stops: the rest of the field goes on behind the screens until
another map is loaded, while ff7.exe leaves the field.

## Field: movement opcodes

`PMOVA`, `PDIRA`, `PTURA`, `TURN`, `TURNW`, `ANIMB`, `CCANM` and `FCFIX` are converted, and `TURA` was fixed (its
frames and its way to turn were swapped). None of this has been tried in the game.

- `CCANM` changes the animation of the entity that runs it. ff7.exe changes the one of the controlled character,
  whichever it is.
- `FCFIX`: where ff7.exe reads the flag has not been found. That it keeps the direction until the next walk is taken
  from its name and from how `CMOVE` and `MOVE` set and clear it.
- The speed of the animation of `CCANM` is not used.

## Field: instructions that are silently commented out

- Calls to a function that doesn't exist (30 lines, 11 fields) and jumps past the end of a function, turned into
  returns (141 lines, 50 fields). Whether any of them is wrong has not been checked.

## Minigames

Only the motorbike chase (0) has a first version (`src/modules/minigame`), the others are skipped: chocobo race (1),
snowboard (2 and 6), Fort Condor (3), submarine (4) and speed square (5). Their data is in `data/minigame/*.lgp`.

### Motorbike chase

Taken from ff7.exe (highway code at 0x64ff90 to 0x660000) and the data of the game: the story or arcade mode
(`Banks[3][115]`), the results (0x6505a5 and 0x6f467e), the rules of `modules/minigame/HighwayGame` (spawns 0x653630 and
0x6536ce, movement 0x65399d, steering 0x656350, Motor Ball 0x65416f, sword 0x65456d, damage 0x6560f0, 0x656280 and
0x651314, collisions 0x655a0e and 0x655e31), and the duration, the times the enemies leave and the Motor Ball comes, and
the width of the road (event timelines, blocks 17 and 31 of `baaa.bin`, and road scripts, blocks 15 and 29;
`installer/formats/HighwayData`).

The road is built as ff7.exe does (0x657183, `modules/minigame/HighwayRoad`) from the stretches of blocks 15 and 29:
turns, radius, bank and slope. Its asphalt comes from the patterns of blocks 16 and 30 and its barriers from
0x656b01 and 0x657773. The scenery is ten lists (blocks 5 to 14 and 19 to 28) of patterns (blocks 4 and 18), placed as
0x657fe2 does, and the background is four pieces (0x6590f8) shown and hidden by the timeline (events 10 to 13, 16, 17,
25 and 26).

The repository has no numbers of the original: the installer reads those of the rules from the instructions of ff7.exe
that hold them, and the table of models and animations and the names of the scenery and of the road textures
(`installer/formats/HighwayExe`), and writes them to
`game/minigame/highway/highway.lua`. Only one version of the code of the chase is known (the one of the 1998 USA install
disk); with another ff7.exe the chase is not installed.

Approximated or missing:

- The updates per second (30) are the limit of the FFNx driver, ff7.exe does not seem to have one. The road goes by a
  fixed part of a unit per frame (0x650055 and 0x650b41), and the data counts those units.
- Which model and animation is used for what is chosen in `HighwayModule.h` by their place in the table.
- Positions are kept as floating point numbers, ff7.exe uses 256ths of a unit.
- The circles used for collisions are put ahead of each model, which way ff7.exe puts them has not been checked.
- Which of the three bike models goes with each of the three kinds of enemy is a guess.
- The background is centred under the view by the number ff7.exe takes from the view (0x6596c0), which way it moves
  has not been checked. The road is not darkened with the distance (0x65c6a0).
- The pieces that bank with the road are turned as the road is, the matrix ff7.exe uses for them (0x662598) has not
  been checked.
- The models with a skeleton are drawn 2.3 times as big as their files (0x652b21), which the installer reads.
- The chase raises the near clip of the camera to 1 (the fields use 0.001): with that one the depth buffer cannot tell
  the bikes from the road far from the camera.
- The camera follows 0x65a3ec (`modules/minigame/HighwayCamera`): following Cloud, the paths of the opening and of
  an enemy being defeated, and the roadside view. It banks with the road as far as read from the code; it has not been
  compared side by side with the original.
- Of the events of the timeline (jump table 0x6512b4) the ones of the enemies, the Motor Ball, the background, the
  camera (5, 6, 18, 19), taking Cloud aside (28) and the endings (20, 21) are used. Events 22 to 24 are not.
- ff7.exe builds 80 units of road before the chase starts and its clock counts them, so an event of time T runs when
  T + 45 - 80 units have gone by.
- The endings follow 0x650e2c, 0x650f00 and 0x650fc5, with the recorded paths of blocks 32 to 34. Missing in them:
  the lean of Cloud (and any turning of the vehicles) while they follow their paths, the fade that starts before
  the end, the music fading out in the story (0x65119a), and whatever 0x65161e and the counter at 0xd7d36c change.
  Whether Cloud's bike should stay with him while he gets off it has not been checked.
- Only three sounds are played (the Motor Ball coming, an enemy being defeated and the brakes of the endings), once
  each and by their number; ff7.exe loops some of them and has others. There are no sparks, and the music is the one
  the field was playing. None of the sounds has been heard in game yet.
- The animation Cloud leans with (the fifth one) was picked from its frames.
- The HUD is drawn with the debug draw.
- The arcade has no screen to retry or show the best score.
- The animations of the swings were picked from how they move the sword.
- The bike only plays its riding animation (`lgaa`). The model table gives it `kgaa` first, but that one has the bones
  of the truck. `mgaa` and `ngaa` move it away (probably falls, with `igaa` and `jgaa` of Cloud) and `ogaa` and `pgaa`
  have not been checked.
- Only `high-us.lgp` is read, the name in other languages has not been checked.

Found playing the story route (2026-12-09), to do:

- The hits and the deaths of the enemies have no particles.
- On a slope the models don't turn with it: going up they sink into the road and going down they look like they do a
  wheelie.
- A depth of field mist is missing.
- In the scripted ending Cloud and his bike suddenly separate: Cloud ends up off the road and the bike goes on in a
  straight line.
- The UI (the HP bars) has to be changed.
- The background doesn't look like a picture: it may be behind the camera instead of in front of it.
- In the arcade, after the end the player doesn't go back to the map games_2.

## Field: dialog texts

The codes for numbers in columns (`FE E1`), hexadecimal numbers (`FE DF`), texts kept in the variables (`FE E2`) and
characters of the same width (`FE E9`) are converted as ff7.exe reads them, but they have not been tried in the game.
`FE DA` (flash) and `FE DB` (rainbow) are still ignored. Some debug texts show `[MISSING CHAR ..]`, and the font has
no glyph for the marks around "FIN" (`5E`).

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

## Battle: imprisoned status, what is open

- Nothing is drawn around a trapped character besides the enemy models of the formation (no water bubble effect or
  animation of the character).
- The water bubble drains as fast as the engine's Regen heals. ff7.exe uses the same amount for both, but how often
  it is applied is a guess, and so is that it can kill.
- Actions already chosen are held until the character is freed, as with Stop. ff7.exe seems to drop them.
- Not played in game: Bottomswell and the arm grabs (only their attack was applied, in another battle).

## Battle: hidden and inactive enemies, what is open

The visible, targetable and main script active flags of the formations are applied, and the AI scripts can change
them. All formations were played with their real AI scripts in a simulation outside the engine. Open points:

- The models of the Pyramids are shown at their formation positions. Where the original draws them is not checked.
- Only the HP, MP and statuses are copied when an enemy changes form. ff7.exe (`0x5d9745`) copies some other data
  of the combatant too, which is not identified.
- The party can't be changed during the last battle. Some formations (917 to 919, 921 to 923, 937 to 939) have only
  a torso that makes itself untargetable, and can't be won if they are ever started.
- Enemies marked as not visible that can be targeted are shown (Motor Ball, Safer Sephiroth, the parts of Bizarro
  Sephiroth). What the original does with them is not checked.
- An enemy that disappears or appears has no transition: it should have one (fade or the effect of the original).
- An active enemy that has never been targetable doesn't keep the battle going. Without it formation 577 (and 841 to
  843) would never end. The original may do it in another way.
- How the formation flags are copied to the combatant flags of ff7.exe was not located: they have the same bit
  numbers.
- The meaning of the `direction` flag is not verified, and the engine doesn't read it.

## Field: tutorials of the menus (`TUTOR`)

`TUTOR` is converted: the installer converts the tutorial files (`*.tut`) to `game/field/tutorials/<name>.lua`
(`TutorialConverter`), and `tutorial()` in `menu/tutorial.lua` opens the main menu and plays the steps with
`script:press_button`, while the keys of the player are blocked. Tested only outside the game (unit tests); the waits
(20 frames per key, 80 per text, 60 per window move) and the size of the text window are guesses from ff7.exe
(0x70e4ee), and the field models/files have to be installed again. Not tried in the game.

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

## Android: open points
- Battery use has not been measured.
- The heavier summons (Bahamut ZERO, Knights of the Round) are a bit slow, and the textures of the effects load the first time they are used (a frame of about 70 ms for
  Bahamut). Preloading them was discarded: there are too many summons and effects.
- If Android kills the app in the background, the game starts again from the title: nothing of the game in progress is kept.
- Only arm64 is built.
