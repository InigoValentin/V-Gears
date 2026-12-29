# TODO

Notes of things found while playing through the fields that still have to be reviewed.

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

## Battle: timing of the animations

- `BattleAnimations.SPEED` is 0.4, a guess: the animations are converted at 30 frames per second and played at 12, while the `wait` steps of the scripts and the effects run at 15 ticks per second. If the battle runs at 15 ticks, the speed should be 0.5 (animations 20% faster). Not found in ff7.exe. It can be tried live with `script_run_string BattleAnimations.SPEED=0.5` in the console.
- Summons start their effect after the cast pose, not at the `effect` step of the script as the spells do. Not checked whether the caster should stay in the cast pose during the sequence.
- The run to a target plays the run animation once and keeps its last frame; not seen on the phone.

## Battle: sounds and music of the results

The results screens after a victory ("Gained EXP and AP." and "Gained gil and item(s).") have no sounds but the
cursor one when confirming, and no music of their own: the victory fanfare goes on. The original has sounds (the
experience counting up, the level ups, the windows of the limits and the materia) and its own music for them.

## Battle: not checked in the game

- Enemy attacks: only Search Scope and Tail Laser were checked. Whirlsand, Snowstorm, Cold Breath, Rolling Fire,
  Glass Shatter, Suicide Drop and Throw are expected to look wrong or weak.
- Deaths of enemies: the one that flattens (Tonberry), by poison, in a second battle and of a revived enemy.
- Impacts: gloves, guns, critical hits, misses and the ones of the enemies.
- Limits of Cid, Yuffie and Cait Sith, and the higher levels of the other characters.
- The summons since the animations of the battle models were fixed, the sounds of the spells, Sneak Attack and
  the status timers.

## Battle: Sephiroth in the flashbacks

Sephiroth fights by himself with the AI script that the kernel has for him (`Game.CharacterAi`, run by `queue_ai_member_action` in `battle_ui.lua`). Seen in the game: his attacks. Not seen: his spells (Fire3, Ice3, Bolt3, Quake3 and Life2, the action type 2 of the script, which is aimed from the mask the script writes), and the camera and animation of those spells for a character that nobody chose, which use the ones of a normal spell. The actions of the scripts of the other characters (the kernel has them for Cloud, Barret, Tifa, Aerith, Red XIII and Vincent) are installed but not used; only Sephiroth's is run. Young Cloud and Sephiroth don't level up: their growth curves are not in the growth data.

## World map: the places that can't be entered on foot

The triangles with the function 7 (the towns) stop the ground entities and run their script when touched, as ff7.exe does (0x75c1c4 and 0x758a65 undo the movement of every entity but the submarine and the ones that fly). The Highwind and the submarine go over them in V-Gears. Not checked in the game: the vehicles on the ground (the Buggy, the Tiny Bronco and the Chocobo) with the towns, and whether the Tiny Bronco should be stopped like the others.

## Battle: materia and AP, what is open

- The growth rate is read from the whole weapon or armor. The original also has slots with no growth (the raw slot values 5 to 7), which the installer doesn't keep, so those slots give AP as the others.
- A new materia that a mastered one leaves (`Materia.add`) is lost without a message if the inventory is full.
- Not checked in the game: the damage of the physical attacks of the party after the weapon attack was added to the strength (it was not counted before), and the AP with the growth rates.

## Battle: rules that are estimates

- Escaping: a formation can't be escaped from if its scene has an escape counter of 9 or more (the story and boss
  battles; the random ones have 1 to 3) or its setup flag 0x02 is set. This comes from the data, not from ff7.exe, whose
  reader of the setup flags was not found. Some of the 202 formations that can't be escaped from now could be escapable
  in the original (the first Guard Hound and MP fights, the submarine crew). The begin menu test battle (372) is one.
- The queue of actions has priorities: counters first, then limits, then the rest in the order they were chosen. The
  rule is not read from ff7.exe, whose queue is a plain one. The attack data has no priority field (byte 3 is 0xff).
- The uses of All are counted for each materia (all its spells share them). Not checked in ff7.exe. The Quadra Magic and
  Mega All counts were not looked at.
- Party layout of the battles where the party surrounds the enemies (Air Buster): 9 units from the enemy and the
  alternating sides are estimates from a screenshot of the original.
- The marker over the character that is choosing: size, height, speed, shading and half transparency are estimates from
  a screenshot. It has the same height for every character and it also shows for the Coin window.
- The target window: the cursors over the targets are at a fixed height (1 unit over the origin of the model), so they
  may sit low or high on very big or small enemies. There is no arrow that says that the enemy list scrolls, and the
  party members that are grabbed also get a cursor when the whole party is selected.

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

- The Midgar Zolom: how close it has to get. Its wake uses the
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

## World map: shading of the models

The models of the world map have flat vertex colours, and the ones that are very dark in the data (the rocket of Rocket Town, whose texture has a single palette of dark olive colours) look almost black. ff7.exe lights them with Direct3D lights (a directional light of 0x6e6e6e and an ambient of 0x6e, at 0x754cdd) and shades them by their normals, so they are as dark or darker in the original, and nothing brightens them. V-Gears doesn't shade by normals. It could, if the dark look is not liked, but it would be an addition, not a fix.

The wake of the Midgar Zolom and the particles were lowered with the bend of the ground (they floated when the camera flew high): not checked in the game.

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

## Field: open points from the playthrough (2026-12-24)

- Yougan and some other maps entered from the world map: Cloud starts walking in a straight line without the stick being pressed, and stops when he hits a character or a wall. Seen on the phone with the stick held while the town trigger fired; not reproduced on the desktop.
- corel1, first scene: Barret is sometimes drawn at other places of the map for a moment. His script and his animations were checked (he only hops in place) and none has large movements. Needs a screenshot of the DBG overlay when it happens, to see if his position changes or only the drawing.

## Battle: effects without a recording

A spell without a recorded effect uses a simple one made by the engine (the needles of Slow, the fire, ice and bolt of the elements). It is only shown when the spell hits, as the recorded ones used to be; the spells that were checked (Fire, Ice, Bolt, Slow and the rest of the magic) have a recording in the installed data, so it only matters for an attack without one. Not all the attacks were checked.

## Field: the door of nmkin_2 near Gateway1 (background triggers)

Reported on the phone: the door next to the trigger Gateway1 of nmkin_2 should open when the player is near and close when far, and it does not. The engine now applies the background triggers (BgTrigger lines, with area, layer and behavior in map.xml as `bg_area`, `bg_state` and `bg_behavior`) on every frame as ff7.exe does (0x6380e7 with the state setter 0x637fe4): near the line the layer is turned on for the even behaviors and off for the odd ones, away from it the opposite, and the behaviors 4 and 5 act away from the line only on the side where the cross product with the line is not positive. On the desktop (arriving from nmkin_3 at Spawn_nmkin_3_0, walking with the scripted moves) it behaves as that: closed on arrival, open near the line, open past it towards the exit, closed again coming back. On the phone it was still reported wrong, the door open when the map loads and Cloud seen in front of it. Not found why. To check: the arrival of the real game (not the begin menu), whether the player is solid and at the spawn when the first frames are drawn, whether `Background2D::IsAreaLayerOn` and the tiles agree with the picture (which of the two pictures of the door is the open one), the depth of the tiles of the door against the model of Cloud, and the real near radius of the player in ff7.exe (the engine uses the solid radius, 0.21 when a script did not set it). The sound the original plays when the state changes (the sound id of the trigger) is not played.

## Field: the ladder of rcktin1 gets stuck on the phone

Reported on the phone: climbing the ladder of rcktin1 (the one of the shaft, started with the confirm button at its foot) the character gets stuck, and stands in the idle animation. Not reproduced on the desktop: with the climb direction held, the climb up ends and loads rcktin4, and the arrival from rcktin4 climbs down to the floor (both checked by injecting the held direction into the engine). The ladder is driven by the player (up to climb, down to descend), so it only moves while the direction is held. To compare the desktop and the phone with the same save, and to check whether the touch stick gives the walk up and walk down events at the top and the bottom of the ladder, and the log of the phone (files/logs/v-gears.log) when it happens.

## Field: the hanging Cloud in the scene of the crater (trnad_52)

Reported on the phone: in the scene with the line "Sephiroth... So we finally meet again." there is no Cloud model, and it should be there upside down above the party. The scene puts Cloud about 9 units above the floor and never shows him with a script, so his visibility depends only on the party. Checked on the desktop: with Cloud leading (or no party) the model is drawn upside down at the top as expected; with another leader it is hidden (set_entity_to_character hides a playable character who is not the leader, and ff7.exe does the same in PC, 0x61bc47, which clears the visible byte at +0x62). Not known: who led the party in the save of the report, and whether the original has Cloud in the first slot here. If it does, the leader handling is wrong (Party.leader is independent of the order and of the Order menu); if not, the scene needs Cloud forced visible. To check with a save from just before the scene.

## Field: the top strip of the keyhole view of the Honey Bee Inn (onna_5)

The black corners of the diagonal backgrounds (mds5_3, mds5_2 and ship_1) are fixed: in ff7.exe the screen that follows the player is projected onto the diagonal of the camera range when the first flag byte of the triggers header is 1 or 2 (0x6432d8), and the engine does it now (`BackgroundScroll::SetFollowPosition`, bg.xml `scroll_diagonal`).

The top of the keyhole view of the Honey Bee Inn (onna_5) shows a strip of about 24 pixels of the room that the original probably hides with its 224 lines of picture; the 240 lines are drawn. Not known how the original limits it.

## Field: Aerith runs in place in the scene of the pillar base (mds7plr1)

Reported on the phone: when Cloud kneels next to Wedge, Aerith keeps running in place. She is not blocked: she reaches her destination exactly (checked on the desktop). Her script of that scene makes the run animation her default one before the forced move and, unlike the script of her first entrance in the same field, never puts the standing animation back, so she stays in the run pose until another script changes it (after the speech of Cloud). The decompiled script does the same as the data, so it is most likely how the original is written. Not fixed, because there is no generic rule: a general fix (for example, returning to the standing animation when a forced move ends) would change other scenes that rely on the default animation. To check: how the original game shows this scene (whether the default animation of an entity that is not moving is played in the original while a script leaves it as the run one), and then decide whether to patch this one script.

## Field: see-through models

`TRNSP` is converted: the model is drawn with the alpha that ff7.exe gives it (192 of 255). Not tried in the game,
and how ff7.exe blends it with what is behind has not been checked. In ff7.exe `RESET` doesn't seem to undo it.

## Field: background movie and field display

`BGMOVIE` makes the player walk 1.5 times faster, as ff7.exe does in the fields whose background is a movie
(0x634904), and keeps the scroll of the field going while a movie plays (0x643e3c); in the other fields the scroll
stops while a movie plays. `MPDSP` hides and shows the picture of the field (0x63a4a0). Not tried in the game.

## Field: the models that fall with the bridge (mtnvl3)

While a movie plays behind the models, a model whose script animation ends keeps its last pose, so the three
characters that fall with the bridge don't stand again at their positions in the middle of the shot. In ff7.exe
`ANIME2` goes back to the idle animation when it ends (the state machine at 0x60cd96 sets state 0), so this is a
guess that is limited to movies, not what the original does. Tried only with console commands, not in the natural
course of the game. The fall animations last 3.3 s at 30 frames per second, and the bridge in the movie breaks at
about 5.2 s: if the original plays the field animations at 15 frames per second they would last 6.6 s, and the hold
would not be needed. How fast ff7.exe advances the frame counter of the entities (offset 0x68, speed at 0x66) has
not been found.

## Field: characters that are not in the party are shown (clsin2_1)

In the first visit to clsin2_1 (story progress 442) all the playable characters are drawn stacked in the same point, whether they are in the party or not: only Cloud, Cait Sith (both mandatory) and one optional member should be there. The script of each character does `CHAR`, `PC`, places it and does `VISI 1`, the same as Cait Sith in games, who has to be shown without being in the party, so the engine does what the script says and a rule that hides the non-party characters breaks games. In ff7.exe the `PC` opcode (0x61bc47) only hides the entity at the start, and a later `VISI 1` shows it again. There is a routine at 0x60c73b that marks the models of the party and unbinds the rest (slot set to 0xff, so `VISI` does nothing), but nothing in the exe calls it (no direct or relative call, jump or stored address), and the flag it sets in the model records is not read anywhere else. Possible explanations: it is left over from the PlayStation version and the original also draws them there, or it is called in a way that was not found. A special case for this field was tried and discarded. Nothing is changed in the engine.

## Field: parts of the models

`SBOBJ` and `RESET` are converted: they show and hide the parts of a model, which are numbered in the order of its
bones (0x64e620). Not tried in the game. ff7.exe hides all the parts first in one field (the map 0x1cd, which seems
to be mtcrl_0), which is not done here. The operations 4, 0xB and 0xC of `KAWAI` do nothing in ff7.exe. The operation 7 has no visible effect either: it keeps
30 bytes in the slot of the model (0xcf2458, 60 bytes per model, shared with other operations), 4 colours and 3 directions
of lamps, and with a second call it converts them to matrices (0x64e730) in local variables that are dropped, then calls a
printing function (0x6846b8). Nothing else reads them. Only the rolling stones of the temple (the three stone entities of
kuro_3) use it, repeating it every frame. It is left as a no-op; the lighting of the models is a different matter (see
the notes about the lights of the models).

## Field: tinted models

`AMBNT` is converted as ff7.exe runs it (0x64e9b0): it adds a value to the colours of the model, over the original
ones. Most uses add nothing. Not tried in the game. Its last operand is not read there, and what it is for is not
known.

## Field: eyes

`EYETX` and `BLINK` are converted, and the characters blink as ff7.exe makes them (0x6399ac), with the textures of
the closed eyes that the installer takes from `flevel.lgp` (the field models have to be installed again). Not tried
in the game. The frames are taken as 30 in a second. The last operand of `EYETX` is not used.

The eyes and the mouth of a model are pieces of the head with a texture, drawn on the same surface as the skin. Which of the two is drawn last depends on the renderer (the order it gives to the materials), so on some devices (seen on Android, in the fields and in the battles) the skin covers them and the eyes are not seen. The fix is a small bias in the depth of those pieces (`FACE_DEPTH_BIAS` in `EntityModel.cpp`), which brings them forward whatever the order is. `FindEyes` does it for the pieces named `head/<number>` of the field models, and, since 2026-12-29, for the pieces of the battle models that have a texture and a part 0 without one on the same bone. If the eyes are still hidden in some model, check that its face pieces get the bias: the names of its pieces, and that they have a texture. The battle characters don't blink.

## Field: colour fades of the models

`LIGHT` and `KAWIW` are converted: `LIGHT` fades the colour added to a model, as ff7.exe runs it (0x64eef0). Not tried
in the game. The frames are taken as 30 in a second.

## Field: sound operations

The operations of `AKAO` that the fields use are converted as ff7.exe runs them (0x736f40): sounds in five channels,
their volume, side and pitch, and the volume of the music. The sounds are the entry before the number that the
scripts give (0x73b320). None of it has been tried in the game.

- The gain of the volumes is interpolated between a few values of the table of ff7.exe, and the side of a sound is
  only heard in mono sounds.
- The sounds that repeat in the original (audio.fmt) loop from their loop start to the end of the file; the end of
  the loop in audio.fmt is not used (it is always near the end). Not tried in the game.
- The volume of the music is full again when a new track starts. That is how it is understood from ff7.exe, which has
  not been checked in every way a track can start.
- The volumes and pitches of the channels are kept until a script changes them, also between fields.
- The tempo operations (0xD0 to 0xD2) and the pause ones (0x98 to 0x9D) are not converted, but no field uses them.

## Field: palette animations

The palette opcodes that fields use are converted (see `BackgroundPalette`). The installer writes `palette.bin` for
the fields whose script loads colors into a palette (`LDPAL`), and the engine paints the tiles of those palettes
again.

Not checked in the game for every field: the opcode arithmetic comes from the exe, but only the
waterfall of eals_1 was used as a test. The first palette page may not be the "VRAM palette id" in
every field (it is assumed that the id is the index of the page in the field palette file).

## Field: opcodes that are still not complete

- `SHINE` is an approximation, which is kept.
- `CMUSC` runs an AKAO operation with the track (0x613b13). The fields use 0x14, which plays it (the jingle of the inns, played once so the `CHMST` loops that wait for it end), and 0x18, which changes the music with a fade (jtemplb, jtemplc and kuro_82). The fade is taken from ff7.exe but not tried in the game, and the time is taken as frames at 60 per second.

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
`GAMEOVER` are converted as the handlers of ff7.exe do. Only `GAMEOVER` has been tried in the game (2026-12-11).

## Field: movement opcodes

`PMOVA`, `PDIRA`, `PTURA`, `TURN`, `TURNW`, `ANIMB`, `CCANM` and `FCFIX` are converted, and `TURA` was fixed (its
frames and its way to turn were swapped). None of this has been tried in the game.

- `CCANM` changes the animations of the entity the player controls, as ff7.exe does, but the animation is named from
  the model of the entity that runs it (the same one in the fields that use it).
- `FCFIX`: where ff7.exe reads the flag has not been found. That it keeps the direction until the next walk is taken
  from its name and from how `CMOVE` and `MOVE` set and clear it.
- `SLIP` is a flag of each line: near an enabled one with it on, the step of the player has 2 tries to slide along a
  wall instead of 16 (0x637a2b, 0x636eaf). Not tried in the game.

## Field: instructions that are silently commented out

- Calls to a function that doesn't exist (30 lines, 11 fields) and jumps past the end of a function, turned into
  returns (141 lines, 50 fields). Whether any of them is wrong has not been checked.

## Minigames

Only the motorbike chase (0) has a first version (`src/modules/minigame`), the others are skipped: chocobo race (1),
snowboard (2 and 6, in progress), Fort Condor (3), submarine (4) and speed square (5). Their data is in `data/minigame/*.lgp`.

### Submarine

Started (MINIGAME 4, called by `subin_1b` and `games_2`; `modules/minigame/SubmarineModule`, `SubmarineShip`,
`scripts/minigame/submarine.lua`): the first stage is shown as in the game and the player drives a ship, with the
controls and movement of ff7.exe (0x78e730 and 0x78f376: gears with TRIANGLE and CROSS, the arrows turn it, L1 and L2 go
up and down, the floor and the end of the map stop it), with the pause and the question to quit of the game (START). The data comes from the installer
(`installer/formats/SubmarineExe`, `installer/extractors/SubmarineInstaller`, to `game/minigame/submarine/`): the
textures of `sub.lgp` (the panels, gauges and font of the HUD, as PNG), and from ff7.exe the six stages (two maps of 64
by 64 digits, the table of 128 points that the enemies go through, linked by the number of the next one, and 512 numbers
of parameters), the table of types, the mesh of the mines, the four models of the ships (a hull in three colours, the
player's among them, and a bigger one) and what the ship needs to be driven (speeds, tables of the controls and the
numbers of the code). The code is at 0x768000 to 0x798000 (init 0x7731e0, exit 0x773c9d, frame 0x774122); only that
version is known.

The panels (`SubmarineHud`, `ui/submarine/submarine_hud.*`): the installer runs 0x789705 (fills the table of pictures) and
0x785650 (draws them) in the emulator, with the sprite function 0x7992c0 replaced, and records every picture (place on
a screen of 640 by 480, part of the 512 by 512 texture that is kept as the four quarters hud a to d, mode, colours);
the pictures that cross a quarter are cut into pieces. The textures are in `ui/images/submarine`. The depth, the speed
and the compass are updated by the script (`update`) with formulas that were measured by running 0x78935e, 0x788e96,
0x7890df, 0x7883c6 and 0x788b61 (they fill the table from the state) with other states: the depth box goes down 7 rows
in 32 units and shows the depth, the speed box shows 100 times the speed over 12288 (the marker is only approximate,
one or two rows off) and the compass is a window of 125 pixels of a strip that moves 1/16 of a pixel for each unit of
the heading.

The texts (the `text` textures, from the same table): 0x785650 ends with a test of the bits of the flags 0xe65d40, and
each bit draws more pictures, which the installer records one bit at a time (the `flag` of a piece; the `texture` says
if it is from hud or from text). They are: 1 the help window (KEY Control), 2 "QUIT? Y/N", 4 "PAUSE", 8 "MISSION
COMPLETE", 0x10 "MISSION INCOMPLETE", 0x20 "TIMELIMIT", 0x40 "TARGET 00/00", 0x80 "SCORE 00000" (the digits are zeros: the
code that fills the numbers is not run, and 0x100 draws nothing). The frame code sets them (0x774451 to 0x7746ce): START
toggles the pause (bit 0 of 0xe65d54), which shows the help with PAUSE (5) and skips the controls (0x78e730); while
paused, SELECT asks to quit (2; again goes back to the pause), left chooses yes (bit 8), right no and CONFIRM does it.
`submarine.lua` does that, and the pause freezes the ship and the enemies (the exe only skips the controls, and it is not
known what else it stops). The seventh argument of the call that draws a picture (the `mode` of a piece) is the palette
of the texture, which has 8 of 16 colours (white, yellow, blue, red, magenta, white, dark and green): the installer saves
the quarters of the textures with all of them (`submarine_huda_p3.png` is the palette 3, without `_p` is the 0) and the
screen takes the image of each piece by its mode. The parts that change are drawn by `update` with what was measured in
the exe: the clock (the digits at 0x97248c, the time that is left in sixtieths of a second, as minutes and seconds in the
green palette; the mission lasts 36000, read by the installer from 0x979bb8), the health (a bar of 2 pixels for each
1/128 of 16384 that goes from red at its left to a colour that goes from red to green with the health, drawn by 0x67184f
and not by the picture call) and the pitch (the arrow goes up 2 pixels for each 32 of pitch, and the label TRIM is in the
palette 7 when the ship is not level). The mission ends as in 0x774a37: with no health (MISSION INCOMPLETE) or when the
time is over (TIMELIMIT, and after 7.5 seconds MISSION INCOMPLETE), and 15 seconds after it (20 in the arcade, where TARGET
shows 10 seconds after the end and SCORE 2.5 later) the game leaves; the exe computes a fade of the 3D scene
(0 to 80 in that time, in 0x774e12) but nothing reads it, so there is no fade to black in the game. Nothing hurts the ship yet and the mission can't be completed (it ends
when the targets are destroyed, 0xe897a8 and 0xe897ac). The cursor on Y or N (0x7896d0: the answer that is not chosen uses the palette 6 and the chosen one the 5), the four
lamps of the launchers (0x7889c9: ready, charging or idle row) and the red flash of the screen at the end by health or by
time (0x7878a7, colour 0x7f7f0000, flag 0x100) are done. The two circular gauges (the "horizon balls") are not
updated by any function of the exe (measured by running the update functions with other angles), so they stay as drawn.
The two warning lamps of the middle are done (the flags 0x400 and 0x800 of 0x978a94): the first is lit while the sonar
shows an enemy that is still there (0x7890df, any distance) and the second while a shot of an enemy is in the water
(0x788e96, any distance); the lamp of the upper left is the one of the ship stopped by the edge or the floor. The enemy
shot lamp is not seen in the game yet. Missing: getting the formulas of the HUD from the code instead of measuring them.

The sonar is not a drawing of blips: the code of the panels (0x785650) never reads the enemies. What the exe does with
the enemies is in 0x788e96 and 0x7890df (called every frame, after the ones that move them): they go through the 32
records of 0xc8 bytes at 0xeb2e20 and the records of 0x97b868 (0x70 bytes), add up the distance (0x140 minus the number
at +0x58) and the side (+0x5c, +0x60) of the ones that are near, and play two sounds with that (0xa6 with the volume, 0xae
with the pan, through 0x736f40), so the sonar is a ping that gets louder with the enemies near. The same code raises bits
of the warnings (0x978a94): 0x200 and 0x800 in 0x788e96, 0x100 and 0x400 in 0x7890df. 0x788b61 draws one picture for
bits 0x2 (the upper left corner, "CONFLICT", yellow), 0x400 and 0x800 (the ones of the middle, in the red palette; bits
0x1 and 0x4 are never raised), and plays the alarm (0x73ef29, 0x73f24d and 0x73f38b). The installer records these three
pictures (flags 0x1000, 0x2000 and 0x4000 of the panels) and the engine lights the first when the ship is stopped by the
edge of the map or by the floor (what raises bit 0x2 in 0x78f3b2). The two other lights and the sounds are done (see
below), and so are the alarm and the changes of the music of the story.

The sounds of the minigame are played as ff7.exe does (0x736f40, 0x773b97 and after; the numbers are places in its table, counted from 1 (0x73b320), so the file of each is the number minus one): the sonar pulse (sound 405,
channel 1), the launch of a torpedo (466, channel 4), a torpedo that hits a target (554) or a mine (553), the ship that
hits a mine (553), and two loops from the start, the one of the enemies (568, channel 2, 0x7755f1) and the one of the
shots (560, channel 3, 0x77560e), whose volume and pan follow what is near (distance under 320 units, 0x788e96 and
0x7890df), with a volume of 1 when nothing is. The exe plays no sound for a torpedo that hits the floor. The music is
track 70 in the story and 88 in the arcade (the files are one number less); when the mission ends (0x774b9b) the music and all the channels fade to
nothing in 300 sixtieths of a second (5 seconds), and the loops and the alarm are not updated any more. The alarm
(0x788b61, 0x73ef29, 0x73f38b, 0x73f24d) is sound 579 on a loop (the file 578, on the fifth channel here), centred, and
its volume is what the lit warning lights add: 32 for the corner, 48 for the first of the middle and 58 for the
second (42 for the one that is never raised), up to 127; with no light it stops. In the story the music changes with
the time (0x7748c4 to 0x774935, 0x77491a): the first track (70) plays until second 16 of the mission, when it fades
to volume 1 in 30 sixtieths; at second 17 the track 88 starts, and from the next second its volume follows the one of
the alarm every frame (so it is heard only while a warning light is on). The arcade has no such changes. The installer
reads all these numbers from the exe (data version 110), and the times of the sound commands are taken as sixtieths of
a second, as in the fields. Missing: the side of the pan is the component along the right of the ship, which is a
guess where the exe is ambiguous.

The sonar pulse and the lock are in the engine (SubmarineEnemies::Sonar): the pulse grows from the ship by the speed of
the camera of the game (0x78f19d, in units: 16 each frame, range 512, window 512, which the installer reads) and starts
again when it is past the range plus the window; an enemy that it reaches goes through the states of the exe (0x7841c6 to
0x7843b8) and the nearest lockable one is locked (0x7844a8). A target also has to be in front of the ship (the flag 4 of
+0x34, 0x783c1e): the direction to it has to be within the cone of the ship's heading (the dot product over 2560 of 4096,
51 degrees, read by the installer from 0x9786d8), and a locked enemy that leaves the cone fades and the nearest lockable one
in front is locked instead (0x7844f8, 0x78453d). The distance is the real one (the exe uses a table). The locked enemy has a
yellow square as a mark, which is not the picture of the original (unknown). SQUARE fires a torpedo at the locked enemy
(SubmarineTorpedoes, 0x7952c4): four launchers that recharge in 96 frames, sixteen torpedoes that steer to the target by a
sixteenth of the angle each frame, lose it when it is more than 60 degrees away or has no health, last 48 frames, explode
when they get within 32 units of the target (512 of its health) or when they touch the floor, as 0x7930f7 and 0x79268f do.
The angles of the steering use direct geometry, not the matrices of 0x7921e0, and the torpedoes and the explosions are
small copies of the model of the ship (the shapes of the original are unknown). A torpedo starts at half of the top speed
(or at the speed of the ship, if it is more) and goes to the top one by a quarter of the difference each frame while it is
guided (0x792ac2 to 0x792b19); without this the torpedoes ran out of their 48 frames short of an enemy at 300 units or more.
The enemies shoot (0x783d40 to 0x783fb6): when the sonar has shown them, they are within 512 units, they look at the ship
within 45 degrees and one of their four launchers is charged (96 frames); the shot is a torpedo that follows the ship
(speed half of the top one) and takes 512 health on a hit. The mines (0x7958ff) are put at random when the stage starts:
350, in cells of the sea that are not within two cells of the start, 512 to 1024 units deep but never under the floor; a mine
blows up (and takes 2048 health) when the ship is above it by less than 64 units, and also when a torpedo or a shot is. The
installer reads the number of mines, the damage of the mines and of the hits, the shake and the mesh of the mines (red and
dark yellow faces, one more model). The health is in the module, and the health bar, the end of the mission by health and
the end of the mission use it.
An enemy with no health (0x783d40, 0x783666) stops being a target and a shooter and sinks to the floor: each frame it
goes down by 0x800 (half a unit), its pitch and its roll go down by 4 until -0x300, and while the roll is still turning it
drifts forward by a quarter of the direction it was moving in; when it reaches the floor of its cell it is gone. No
explosion or effect of its own is drawn (the one of the torpedo that killed it is). The engine does it the same way, but
it was seen sinking on the screen. The mission is won (0x774a37 to 0x774aec) when every enemy is down (sunk or sinking) or,
in the story, when the first enemy of the stage is (the big ship); it is lost when the health runs out or the time does,
and a win wins over a loss in the same frame. The level is the byte 0xdb2221 (Banks[13][93]: 0 is the story, 1 to 5 the
missions of the Gold Saucer, which are also the stage), and the result goes back in the word 0xdb2222 (Banks[14][94]: 1 won,
0 not) for the fields to read, as the exe does; the field scripts of the story and of the Gold Saucer read it. The score
that a win stores (0x97248c, the time that is left) is not used, as the exe only shows it. 
The terrain is drawn as the exe does (0x798d01 builds a vertex at the centre of each cell, 0x796340 draws the quads of a
24 by 24 window around the ship): a smooth surface through the cell centres, and not columns. A vertex is at the depth
digit * 64 + 511 (the floor of the collision is one unit deeper) and has the colour (0, 128 - 16 * digit, 192 - 21 * digit),
so the sea goes from light blue to dark blue the deeper it is; there are no textures. The window starts 12 cells before the
ship and moves to stay inside the map, and the module rebuilds it when the ship changes of cell. The installer reads the
eight numbers (top, blue base and step, green base and shift, the centre of a cell, the cells before the ship and the cells
of the window) from the instructions of the exe. The sonar pulse does not light the floor: nothing in the exe writes the colours of the terrain after it is built, and
the drawer of the terrain (0x796340) never reads the pulse (0xeb2e10), which is only used by the mines and the enemies.

The torpedoes and the shots of the enemies are drawn as the exe does (0x79365d), and not as models: a ribbon through the
place of the torpedo and the five places that it remembers (it takes a new one every 16 frames, 0x79304d, and at the start
they are all the place of the launch), as wide as the vector of its roll (4096 long, shifted by 10, so 4 units on each side),
and half transparent. The colours are the twenty of the setup (0x782a33, five sets of four): the head is the first of the
set of the state of the torpedo (guided grey, lost yellow, hit red, on a mine green, timed out blue), the next one is the same
one, and the rest of the ribbon takes the first six of the table (grey, dark grey, then olive and dark yellow). An explosion
is the same ribbon staying where the torpedo stopped for 12 frames, in the colour of its state. The installer reads the
colours, the shift and the frames between places. The explosion of an enemy that dies is only its sinking.

The marks of the sonar contacts are the ones of the exe (0x784b7e and 0x7851b0), and not a placeholder: each enemy that the
sonar has shown (ping green, fading dark yellow, lockable yellow, locked red) gets a hollow square on the screen, whose half
side in pixels of the 480 high screen is 1 + 8 minus the distance to the ship over 100 (at least 1, and 8 when it is over 5),
and a line down from it to the depth 1024. The game also only draws an enemy while the sonar shows it and it is in range, or
while it sinks, and the engine does the same now. The installer reads the colours and the numbers of the size. The line down is a bar two
pixels wide of the screen of 640 by 480 (0x7853f5 adds twice the scale of a point to its x), as in the original; the sides of the
square are lines of one pixel. The sonar circle of the HUD has no blips, as the exe draws none.
The mines are drawn only while the sonar shows them (0x7907ce, 0x790b78 to 0x790bb0): a mine is shown when it is nearer than the
range (512) and the pulse passed it not more than the window (512) ago, so the field of mines lights up in a ring around the ship
as the pulse grows. Each mine has a translucent column under it (0x790f6d to 0x792146): a square with the width of its cell, from
the depth of the mine rounded up to a cell down to 1023, in a light red that is transparent at the bottom. The alpha of the mines
and of the tops of the columns goes down by 4 for each frame, from 255, and comes back up when it wraps (a sawtooth of 64 frames,
0xeb2e08 counts the frames), so they pulse. The installer reads the numbers of the column and of the fade. In the view of the map (R1,
the flag 0x978a68) the mines have a fixed alpha of 0x7f and no column (0x7908f6, 0x791854); the installer reads the alpha.
The game also draws a white bar two pixels wide from the ship down to the floor of its cell (0x79032e) while the ship is
above the floor, in every view.
The numbers of the panels: TARGET shows the enemies that are destroyed (sunk or sinking) and the enemies of the stage (0x789679 and
0x789201, 0xe897ac plus 0xe897b0 and 0xe897a8) and SCORE (0x789485, computed once when it comes on, 450 ticks before the end) is
the health that the enemies lost (their health at the start minus the one of those that have not sunk to the floor, without
the stop at zero), plus the health of the ship, plus the time that is left (the clock, in ticks, only if the mission was won),
minus 100 for each torpedo of the player that lost its target or ran out of time (each of the two counts), from 0 to 99999, with
the zeros before the first digit blank (the font digit 14). The digits are the font of the texts, 32 pixels to the right of the
one before, and the engine draws them in the places of the zeros of the panels. The misses are counted where the torpedo goes to
the lost or the time out state; the exe counts them in 0x7934d1 and 0x793550, and which exact cases the second one covers (it is
also where a torpedo ends in the state 0x10 after hitting nothing) was not checked.

Known: the depth of the floor of a cell is its digit plus 8 (read from the exe, 0x979bbc), in units of 64 (so the sea is
never shallower than 8 cells and nothing is land), the player's ship is set up from a static record at 0x979be4 (start in
cells, health, angles, the factor 12288 that scales the speeds by factor over 16, the camera preset and the model, all
read by the installer), the cell of a position (0x78f41b) and the
cells in 16 byte records at 0xeb9090 (+0xa flags, +0xc depth, +0xe floor); the position is in 1/4096 of a unit (a cell is
64 units), x and z in 0x800000 either way, the depth down.

Not done or not known:
- The enemies are the active records (flag 1) of the 12 that follow the first 21 numbers of the parameters of a stage
  (position in cells, health, pitch and yaw, speed, speed to reach, flags, model, first point); they go through the
  points of the stage (0x782d80 aims, 0x783242 turns by 4 in pitch and 8 in yaw, moves, goes on to the next point when
  it is nearer than the radius of the point), and the engine does that (`SubmarineEnemies`). The rest of the enemy update
  (0x783242 to 0x78448e) is mapped: the cones (0x783970: the one in front of the ship for the lock and the one of its own
  heading for the shots, 45 degrees from 0x9786dc, which the installer reads now), the shots, the sonar states and the four
  launchers that recharge (0x7843c9); the enemies do not chase the ship, they only follow their points. The flag 0x20 of an
  enemy makes the game draw it at once (it is the sinking). The inactive records (flag 0) are unused
  slots: the exe copies them (0x784a6e) but skips every record whose flags have neither bit 0 nor bit 1 (0x783259,
  0x783d31, 0x784497...), nothing ever turns those bits on (the only writes to the flags are bits 4, 8 and 0x10 of the
  cones and the sonar, 2 when it stops at the edge at 0x7835a9, 0x20 and 0), and they are not counted in the target,
  so nothing makes them appear and the engine already ignores them. Not done: the 'types' table (it is the copy of the points of the stage), what the first 21 numbers of the
  parameters are (the ones at 0x979bb8 are used as they are in the exe, and the stage ones are not copied there by the
  setup), the second map of a stage (it looks like a copy of the first), the rules (mines, torpedoes with SQUARE, damage, sonar, the effects) and the rest of the HUD.
- The camera is the one of ff7.exe (`SubmarineCamera`, 0x78e310, 0x78e997, 0x78ef0a, 0x78f1f3 and 0x775618): five views
  (the table at 0x9788e0, 0x38 bytes each; the record of the ship picks the first), R2 goes through the first four and
  R1 to the map and back, a change takes 16 frames, the start of a stage is a swoop of 128 frames that turns once and
  the end of the mission one of 256 (the script calls `end_view`). The angles of the camera are the offsets of the
  view plus what the arrows tilt plus the lag, which follows the ship by 4 (pitch) and 8 (yaw) a frame; the views from
  above, the cockpit and the map look where the arrows ask. The lens (projection distance) gives the field of view as
  2 atan(120 / lens), as in the battles. The screen shakes when the ship is hit (`SubmarineShake`, 0x78935e): a shot that
  hits adds 512 to an amplitude that goes down by 128 a frame, a mine adds 6 times that, and a ship that is destroyed
  twice with a decay of 16; two phases turn at 0x673 and 0x623 a frame and the offset is amplitude times sine scaled
  by 256, in pixels of a screen of 640 by 480 (the frustum is moved, so the HUD does not shake; whether the original
  moves the HUD too is not known). Not done: the cockpit view draws the ship as in the others (0x795cd0 has no
  view test, the camera is at the ship), and the engine hides the model when the distance is under 64 units, which is a
  guess that looks the same as the culled inside of the hull; and the second use of the flag 0x978a8c (the arrows tilt the ship only where it is set, and not at the gear 9).
- The mines, the enemies and the sea are drawn in the game with the helpers of the PlayStation library (0x660acd,
  0x6612a9, 0x67c95f); the terrain is drawn by 0x796340.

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
- The sounds follow ff7.exe (0x736f40, through the helpers at 0x65161e to 0x651a45; the numbers are places in its table
  counted from 1, so the file is the number minus one). Two loops start with the chase, the engine of the bike of Cloud
  on the fourth channel (179) and the ones of the others on the third (299); every frame (0x65a3ec to 0x65ab6e) their
  volume is 127 minus how far the camera is from what they follow in steps of 32 units (at most 90), and their side
  comes from where it is on the screen (a sixteenth of the circle is all the way to a side): the first and the fourth
  channel follow Cloud, the third the nearest of the enemies and the Motor Ball, and is silent with none. The Motor
  Ball takes over the third channel with its own loop (294), the defeat of an enemy plays 312 on the first, and in the
  endings the brakes (577) play on the third and the fourth, stop at the frame the exe says (25 in the arcade, 203 in
  the story) and all the channels fade out in 4 seconds a little later (265, 315).
  The sword whooshes (5, on the second channel) in the part of the swing that hits and sounds again (18) when it
  reaches an enemy (0x654805, 0x654964), a collision of Cloud or the truck with an enemy or the Motor Ball plays 145 (0x655e31),
  and Cloud's engine pops now and then (301, one in 30 frames when he is not swinging, 0x654a25 to 0x654a71). The first
  two channels keep from playing another effect for some frames after one (the lock of 0x6516cc), unless the lock is
  negative. Missing: the random pop that the exe also gives the objects in its state 10 (0x65399d), which is not
  understood, and the side of the effects (the exe has none there: the pan is that of Cloud, which the second channel
  takes every frame). The music is the one of the field, as the exe plays none in the chase. None of the sounds has been
  heard in game yet.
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
`FE DA` (flash) and `FE DB` (rainbow) follow the rules of ff7.exe (0x6dd82a), counted at 30 frames a second, which is
not verified; only rainbow is used (games_1, fship_25, jetin1). The characters after 'z' are written with the glyphs
of the font; `E6` in one debug text has none.

## Field: colne_3, the guards can trap the player

After the cutscene the guards (ZAKOB, ZAKOc, ZAKOD, ZAKOE) chase the player with the original loop (move
to the player, repeat) until the scene ends, which is intended: the way out is to talk to three of them
and then to SOTCH. Their speed was measured (about 0.22 units/s against 0.7 of the player walking), so
they should not catch a moving player, but the player has been trapped a couple of times in the game
(probably surrounded by solid models). Left as is. If it is looked at again: check how the player
collides with several solid NPCs that stop around it (`WalkmeshMovement::CheckSolidCollisions`).

## Field: Vincent disappears from the PHS

In a playthrough (2026-12-16), after the Wutai part where Yuffie steals the materia, Vincent was not available in the PHS at the Gold Saucer, although he had been in the party in Wutai. The scene of the theft (yufy1, script_6 of YUFI) hides the characters that are available but not in the party, and shows them again afterwards; it is correct for a character in the party, and nothing in the Gold Saucer fields hides him. A possible cause was found later, and fixed: loading a game read the saved entries 9 and 10 (young Cloud and Sephiroth, which share the slots of Cait Sith and Vincent) over the entries of those two, so they came back disabled with the data of the guests. Confirm that Vincent is no longer lost after loading a game. Every change of the PHS flags (`set_character_enable`, `set_party_lock`) is now written in the log as `PHS: character N hidden in field "..."`: when it happens again, look for those lines to see which field does it.

## Battle: status immunities of the enemies

The installer reads the status mask of each enemy (the 32 bits at offset 0xB0 of its data) as "a set bit is a status that can hit the enemy, a clear bit is an immunity". This was decided from the data (the bosses have few bits set, the enemies with a mask of all ones have no immunities, and all the enemies that are immune to the Manipulate status are not manipulable by their data), not from the loader of ff7.exe, which was not found: the check of the status context there is `statuses & ~mask`. Check it in the game with some bosses and common enemies (Sleep, Poison, Death, Confuse on them). The status-immune rates are all 100%.

## Field: Gold Saucer arena battles

The battles of the arena of the Gold Saucer chain up to eight in a row: after each win a "Keep goin'?" window asks if the party goes on ("Of course!" starts a random one of the four formations that the formation lists as `next_candidate`, "No way!" ends the arena with a win). The first battle is chosen by the field script (clsin2_1), with a single party member. Not done yet:

- The reels between the battles work (data version 114): after "Of course!" a window shows one reel for each battle won, the player stops the one that spins with confirm, and the symbol in the middle gives its Battle Points and its handicap or bonus (the table is in `data/battle/co.bin`: 128 sets of 3 rows of 7 reels, one set at random for each run, read by the installer into `game/battle/arena.lua` with the pictures of the symbols). Done: materia of a kind or all of it broken, accessory broken, Item command sealed, armor and weapon broken (half defense and attack), half speed, Mini, Poison, Toad, time x30 damage (30 for each hour played), 5 and 10 levels down, half HP, half MP, half HP and MP, zero MP, no handicap and the bonus that restores half the HP. The party is restored when the arena ends, the battles give no EXP, AP nor gil, and the points go to `Banks[2][112]` for the field script. Not done: symbol 11 (half accuracy) never comes up in the data so it does nothing; the original draws the reels bigger and the window in another place; a defeat gives no points (assumed, not read from the exe); the sounds of the window.
- Music: the arena battles keep the music of the field (no battle music), and the fanfare plays when the last enemy of each battle goes down, after which the music of the field goes on (the mode opcode has no bit for this, so it is decided by the arena bit). Not checked by ear.
- Battle Points: the "Current Battle Points" window and the prize at the end (the points of the reels are given).
- The rest of the exe's rules in 0x431800 (state machine of the end of the battle).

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
(0x70e4ee), and the field models/files have to be installed again. Tried in the game on 2026-12-21: the texts are over
the menu, the cursor moves and the menus open. The save tutorial doesn't work as in the original, because the save menu
of V-Gears is different from the one the steps were made for (the presses that move through the slots don't match).

## Field: ending credits

The field menu 5 (`ending_credits` in `field.lua`) does nothing. las4_0 opens it after the last battle (925). The
data of the credits is in data/cd/cr_us.lgp: the staff list (people.bin), its fonts (font*.tex), and the images of the
opening credits (name*, ff7logo*, opback*). ff7.exe runs it as a module of its own, not reversed yet.

## Menus: not checked in the game

- The dot of the name of the A·M Cannon of Barret (a character of the kernel names that was cut before, data version 60): not known if the font of the menu has it, or shows a gap.
- L1 and R1 in the limit, status and magic menus, and the exchange menu without the guests of the flashbacks.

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

### Chocobo race sounds

The race plays the sounds and the music of ff7.exe (module code 0x75e000 to 0x773000, main state function 0x772612),
with the sound numbers counted from 1, so the file is the number minus 1. The numbers are typed in
`scripts/minigame/chocobo.lua`, not read from the executable at install time.

- Music: 61 (file 60) on the screen of bets, 8 (file 7) when the race starts, 59 (file 58) when the first racer crosses
  the line and 59 or 60 when the player does (60 if he is not first). It fades out in 1 second when START is pressed
  after the player has finished, and all sounds and music stop at the end.
- Bump of the player (0x769964): sound 276 or 277 (file 275 or 276, at random) on the fourth channel, with the volume
  127 minus the depth of the racer from the camera in steps of 32 and the side of the racer on the track as the pan.
  Only the bumps of the player play it, those of the others don't.
- Results: sound 132 (file 131) at frame 10 of the results.
- Not done: the music is not dimmed to 30 at the results (0x76f2ff), the data-driven sound command (0x76c0cd, from the
  table at [0xe62714] + 0x44) and the command 0xe4 (0x772e2a) are not decoded, and some audio calls in the range
  (0x73beb3 and others) have not been examined. The earlier code had the tracks of the submarine (70 and 88) in the race.

### Snowboard

Taken from ff7.exe (code at 0x718000 to 0x736fff), `modules/minigame/Snowboard*` and the installer's `SnowboardExe`,
`SnowboardObjects` and `SnowboardModels`. Started by the MINIGAME opcode (2 story, 6 Gold Saucer). Not tried in game
yet: the tipping, flying and breaking objects, the objects that start when the rider comes near, the ranking times
and the pause menus (the autopilot only checks that they run). Missing:
- Sounds (the numbers of ff7.exe count from 1, so the file is the number minus 1; the installer reads them): done are
  the loop of the surface (0x722a64: the sound of the state of the rider from the table 0x947cb8, on the first
  channel, with the volume of the speed over 8, and none while the rider is in the air), the sound of the bounces
  (0x722935: 239, or 309 for the slow one, on the third channel), the music of the ride (65 in the story, 44 in the
  Gold Saucer, at full volume) and the sounds of the objects (now with the right file). Missing: the loop 0x105 that
  replaces 0xed on some surfaces (the byte at 0x13a of the rider, from the block record), the fade of the fourth channel
  at the goal (0xa7, 5 seconds), the new record sound 441 of the results, the fade of all the channels when the ride is
  left (0xb9, 0.5 s), the volume of the music at the end (0xc0), the pause (0x98 and 0x99), and the sound of the
  ranking window.
- The ghost (0x71bc21, 0x71be0c, 0x71c049) and the snow trail (0x7290cb) that the OPTION menu of the time attack
  chooses (kept in `Snowboard.ghost` and `Snowboard.surface`, but with no effect).
- The end of the story is done (0x71a855, 0x71a924, 0x71aa0b: the rider jumps in the last rows of the last block, goes
  off the end of the course lifted by a force, and after 60 frames the picture goes white and then black), but the
  numbers of the fade were only checked by the headless ride and one run in the game with the end forced, and ff7.exe
  may draw the texts over the white or not. The camera of the end (0x71a708 moves the block of the camera) is not
  done. Whatever the story sets after the race has not been found (no variables or GP are written by the snowboard
  code).
- The objects whose trigger distance is not the same on every side (732c6c, only when fast), the random hopping
  (72dcbb, loops a 49-frame sample) and the walking animals (72b8a5, 72c073, 72c349, 72c8be, 72cb94): no course uses
  the animals. The objects that break into pieces record the pieces the exe makes while one track plays, no more.
- The poses of the rider blend close to ff7.exe's, not the same. The Gold Saucer rider comes from the field variable
  Banks[11][127] (2 and 8 choose the others); not checked against a playthrough. The best times, the rankings and the
  totals are saved in `user/snowboard.lua`, not in the savemap where ff7.exe keeps them (0xdb2134).

## Menus and begin menu: estimates

- The magic menu casts with All on the whole party with the left arrow. In the menu there is no limit on the uses of All
  and it costs the normal MP: from memory of the game, not checked in ff7.exe.
- The entries of the debug windows of the begin menu (Fields, World Map, Battles, Mini games) use values that were
  estimated: the story counters of the fields and of the world map places, the vehicles placed by an offset from the
  player (they may land on water or a mountain), the levels of the party for each battle and the music of each minigame
  (the Gold Saucer snowboard asks for track 65 with command 0x10, read as "play music"). Only a few were opened in the game.
  Battles has few entries because few battle ids are known to be right.

## Android: open points
- Battery use has not been measured.
- The heavier summons (Bahamut ZERO, Knights of the Round) are a bit slow, and the textures of the effects load the first time they are used (a frame of about 70 ms for
  Bahamut). Preloading them was discarded: there are too many summons and effects.
- If Android kills the app in the background, the game starts again from the title: nothing of the game in progress is kept.
- Only arm64 is built.
