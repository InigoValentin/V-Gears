# Changelog

## Unreleased

Changes since 1.2.0. Most of the work went into the battles (timing, messages, effects, the flashback and the arena), the speed and the camera of the world map, the help of the fields, the new submarine game, the sounds of the minigames and the debug tools.

### Battle
- The ATBs of the combatants start between 37.5% and 87.5% of the gauge, as in the original, and the ATBs and the timed statuses stop while the menus stop the time, as the ATB setting of the config menu says: with Recommended while a list is open, with Wait also while a target is chosen.
- The changes of state that the script of an enemy asks for after its texts and attacks (hidden, not targetable) wait for them, so a Chocobo that runs away is not gone before it has been fed or has said anything.
- A Chocobo that is given a green keeps its head down, in the idle animation and the reaction to hits that its script asks for, until the script says otherwise. A green that reaches an enemy that had already decided its turn cancels that turn.
- The results of Steal and Mug, and the messages of counterattacks, sneak attacks, final attacks and the lack of MP, are shown in the message bar at the top. The texts of misses, covers, reflects and status effects are not shown over the combatants.
- The weapons of the party are held rolled 45 degrees around their length, as in the original.
- A spell or an enemy attack with a recorded effect (Fire, Fire2, Ice, Bolt and a few more) plays its effect when it misses and shows Miss, and not only when it hits.
- The spells that the script of a character chooses hit all the targets they aim at without All materia and cost no MP, and the combatants that their scripts make immune to physical or magical damage take none, so the character that fights by itself in the flashbacks casts its spells and can't be hurt.
- The text of the messages of the materia that gains a level, in the screen of the results, can't be left over the icon and the stars.
- A party member with Frog is shown with the frog model until the status ends or they are revived, and a combatant with Small is shown at half size.
- The status immunities of the enemies are read from the clear bits of their status mask (a set bit is a status that can hit them), as the data shows: Zemzelett and the other enemies can be manipulated, the bosses are immune to the harmful statuses, and the enemies with no immunities have none. The battle data has to be installed again.
- The attacks of a manipulated enemy are no longer kept from the covered enemies by the short range rule, so Manipulate doesn't answer "Can't reach".
- The battles of the arena of the Gold Saucer chain up to eight in a row. After each win a window asks if the party keeps going, and the next battle is one of the four that the formation lists, chosen at random; saying no ends the arena with a win. They all happen in the arena, and the party is restored at the end.
- Between the arena battles there is a window with one reel for each battle won. The player stops the one that spins, and the symbol in the middle gives its Battle Points and a handicap or a bonus for the next battles: materia, accessory, weapon or armor broken, the Item command sealed, half speed or accuracy, Mini, Poison or Toad, damage for the hours played, levels down, half HP and MP, zero MP, no handicap, or half of the HP back. The text of the handicap shows in the message bar, the points go to the field script when the arena ends, and the lists of commands, magic and summons and the HP and MP numbers are drawn again when the reels change them.
- The arena battles keep the music of the field, with no battle music, and the fanfare plays when the last enemy of each battle goes down.
- The effect and the damage of a spell, and of an attack of an enemy that has no hit mark, start where the effect step of the animation script says, while the end of the cast and the way back go on, and not when the whole script has ended. Summons, thrown things and limits keep their timing.
- The animation of the run to a target plays once and keeps its last frame until the combatant arrives, and the combatant runs facing where it goes (so diagonally to a target that is not in front) and turns back to its place after returning.
- The eyes and the mouth of the characters are drawn over their skin on every device, and are no longer hidden by the face on Android.

### World map
- Walking, the land vehicles, the flying machines and the Midgar Zolom move at the speeds of the original, which are lower than the ones used before.
- The model of the player, on foot and in the land vehicles, goes under the ground in the forest and the jungle, and a bit less in the swamp and the river crossings, as in the original, so its lower part is hidden. The depths are in the world settings.
- In the angled view, left and right turn the camera, so the player walks in a curve, and it swings round to his back; L1 and R1 turn it the same way.
- The wake of the Midgar Zolom is drawn with its own texture, half as bright and half transparent, so it is a shadow over the swamp and not white pieces.
- The Chocobo that the player gets off, and that the scripts take out of the world, keeps running by itself in a random direction, turning when something is in its way, instead of vanishing at once.

### Fields
- The help of the original is shown over the picture: animated red arrows over the exits, green ones over the ladders, and a hand over the character that can be controlled. It is hidden when the game starts, and Select shows it. It is also hidden in the battles, in the world map, in the minigames and while a movie plays.
- The hidden pixels in the middle of a uniform area of the first color, like the dithered lines of a sky or a wall, are painted instead of hidden, so the skies and walls have less black noise and the pixels of the animated lights don't blink. The field data has to be installed again.
- The script that jumps to another field does not go on while the screen fades out, as the field is left at once in the original, so the desert of the first visit doesn't ask to ride after the first exit.
- After a jump the scripts read the destination triangle as the one of the entity, so the character that comes jumping into the gates of the amusement park doesn't go on to the next area by himself.
- A character that joins a full party takes the third place and is enabled, and Cait Sith and Vincent get their own data and level when they join or are enabled with the slot of a flashback guest, so they show in the PHS and the exchange menu.
- The models that go over a movie with its own camera keep the last pose of their animation while it plays, and the offsets of the models that the scripts read from the variables are signed, so the character is seen over the movie of the mine cart.
- The frames of an animation with values that are not numbers or are far too big are replaced by the previous valid frame, so the Cait Sith model is not drawn only some of the time. The field models have to be installed again.
- The view offset set by field scripts moves the followed point, so the view can't leave the picture and show a black bar.
- The speed of the walks that the scripts order doesn't depend on the scale of the field, as in the original, so the party no longer takes eight times longer to walk in the scenes of some fields. The field data has to be installed again.
- The name of a party member in a text is read from the position that the texts write, from 0 to 2, so it is no longer shown as UNKNOWN_PARTY_POS_0 and the second and third names of the texts are the right ones.
- When a game is loaded, the saved entries of the flashback characters are no longer read over the data of the characters that share their slots, so Cait Sith and Vincent stay in the PHS after loading.

### Menus
- The equipped counter of the shops only counts the characters of the PHS, and not the ones that have not joined or the guests of the flashbacks.

### Minigames
- The cloud over each chocobo in the chocobo race shows the number of that chocobo, the one of the board of bets, and goes with it as the order changes.
- The submarine game of the Gold Saucer and the story is playable: the ship with the controls of the original (gears, turns, depth, the floor and the end of the map stop it), the six stages with their sea floor, mines and enemies, the sonar that locks the nearest enemy in front of the ship and the torpedoes that are fired at it, the enemies that shoot back, the five cameras (R2 goes through them and R1 turns to the map), the panels (depth, speed, compass, sonar, attitude, clock, target and score, the warning lamps and the launchers), the pause and the question to quit, the shake of the screen when the ship is hit, and the end of the mission by winning, by the health or by the time limit. The story and the five levels of the arcade can be started from the begin menu, and the level and the result go through the variables that the fields use. The installer reads its data, models, textures and palettes from the executable.
- The submarine game plays the sounds and the music of the original: the sonar pulse, the launch and the hits of the torpedoes, the engines that get louder and move to the side of what is near, the alarm that the warning lights make louder, and the music that changes with the time in the story.
- The motorbike chase plays the sounds of the original: the two engine loops, the bike of Cloud and the others, the whoosh and the hit of the sword, the collisions, the pop of the engine of Cloud, the defeat of an enemy, the Motor Ball and the brakes at the endings.
- The chocobo race plays the sounds and the music of the original: the music of the bets, of the start and of the finishes, the bump of the player, and the sound of the results.
- The snowboard plays the sounds and the music of the original: the loop of the surface, the landings, the objects, and the music of the story and of the other course.

### Debug tools
- The game speed buttons go through 0, 0.5, 1, 2, 3, 4, 5 and 6, always to the next or the previous value, and the gaps between the buttons of the panel on Android belong to the closest button.
- The script overlay shows in battles the queue of actions as entity:command:target, with the running action first.

## 1.2.0

Changes since 1.1.0. Most of the work went into the fields (scripts, ladders, the Gold Saucer and the Junon minigames), the chocobo race, the snowboard, the battles (rules, materia and damage) and the menus, plus the fixes found playing the game on a phone.

### Battle
- The physical attacks of the party add the attack of the weapon to the strength, as the menus show: the battle did not read it, so they did much less damage.
- A materia that reaches its last level in a battle leaves a new one of its kind with no AP in the inventory, as in the original (not the ones with a single level, like Master Magic). The AP won are multiplied by the growth rate of the weapon or armor: none, normal, double or triple (Enemy Skill materia never gets AP). The slots of one equipment that have no growth are not kept by the installer.
- In the screen of the results, the messages of a materia that gains a level or is mastered are in two lines (the name and what happened, and under it the icon and the stars) and don't overlap the ones of the next character.
- Consecutive battles are fought in the same scene, with one results screen for all of them at the end. Melee attacks and Steal don't reach the far rows without Long Range, and short range attacks at a covered enemy go to one that isn't. The reach rules are read from ff7.exe (the kernel data has to be installed again).
- The installer reads from ff7.exe where each layout places both sides. Some side attacks were installed as pincer attacks, with the party inside the enemies.
- Enemy skills are learned when an enemy uses them on a character with Enemy Skill materia, with a turn of the character and the message "<skill> learned!". A command that several materia give appears once in the command window.
- The All materia has a limited number of uses again: the spells it can widen were taken for spells that always hit all the targets, so no use was counted.
- The battles of the flashback play again: the young Cloud had no battle model, so every battle with them was cancelled; they use the one of Cloud and take his name.
- The battle against Reno and Rude in Gongaga ends 1.5 seconds after the last Turk is down or gone, without waiting for the end of the flee animation.
- Sephiroth fights by himself in the flashback battles, following the AI script that the kernel has for him (attacks, and the spells Fire3, Ice3, Bolt3, Quake3 and Life2) instead of waiting for commands. The kernel data has to be installed again (data version 77). The characters of the flashbacks, which have no growth data, don't fail any more when the results give them experience.
- The attacks that always hit all their targets (Matra Magic) hit all the party when an enemy uses them from its script, not only the one the script aimed at.
- An enemy whose death script queues a final attack stays in the battle until it has done it, and only then does its death effect show and the battle end. An enemy that dies by the final attack of its own script only shows the death effect of its model if the script starts it.
- The attacks of the enemies show their name in the bar only when the script of their animation says so, at the point where it says so: the plain attacks and the moves like vanish or advance show none.
- The actions that an enemy does on itself don't trigger its counterattack, and an enemy doesn't counterattack while the actions of its own turn are waiting (the guard scorpion no longer fires its laser before raising its tail). The texts of the enemy scripts are shown in order, with the names of the party members.
- In a back attack the rows of the party are swapped, and the party faces away from the enemies until each member acts or is attacked. The first physical attack of an enemy on a member that faces away always hits and does double damage.
- The combatants with poison, berserk, darkness or regen pulse a colour every second and a half. The stopped and paralysed ones freeze their idle animation, the slow ones play it at half speed, the hasted ones at double, and the confused ones spin.
- A battle that starts while the field has its music locked goes on with the field music, which is not restarted when the battle ends (the first battle of a new game).

### Menus
- The limit, status and magic menus change to the previous or next character of the party with L1 and R1, as the equip and materia menus do. In the magic menu, switching goes back to the choice of magic, summons or enemy skills, because the new character may not have the same ones.
- The exchange menu doesn't list young Cloud and Sephiroth, the guests of the flashbacks: their equipment and materia can't be changed in the other menus either (they can still be checked, and the materia arranged and trashed). The guests don't enable Cait Sith and Vincent, whose slots they use, and saves made before are repaired when loaded.
- The exchange menu can select and swap whole weapons, armors and characters, and the menu button unequips the materia of the cursor. The materia that don't have a slot in the other weapon or armor go to the inventory.
- The portraits of the characters on the right of the PHS screen (the ones that are not in the party) have the same proportion as the ones on the left, and were too tall.
- The names and descriptions of the kernel keep the characters that are not letters, like the dot of the A·M Cannon of Barret, whose name was cut to "A". The kernel data has to be installed again (data version 60).
- Cure heals the same from the magic menu as in battle, (magic + level) * 6 + power * 22, and two thirds of it when cast on several characters.
- The Fury and Sadness texts don't overlap the level of the character. The dialog to change the limit level fits its window, has two lines of text, and the cursor matches its options.
- The tutorials of the menus are played by the menu itself, so they run while the game is paused.
- Changing the colour of a text applies to what is already written: in the shops each new stat had the colour of the item highlighted before.
- The tutorials of the menus show their texts over the menu, move the cursor and open the submenus, unlock Save and PHS while they play and give the control back to the field script when they end. The windows of their texts no longer leave the next dialog unable to be closed, and the materia menu starts with the cursor on the first slot of the weapon.

### Minigames
- The pause menu of the game is off while the snowboard race is running: the race has its own pause on START, and the two got out of step (the race stayed paused after closing the menu).
- The snowboard race uses the field of view of the original and a camera that the scroll of the field background does not move. At the goal of the story the rider goes on without the buttons, jumps in the last rows, goes off the end of the course and, after a wait, the picture goes white and then black before the next field loads. The sky materials are removed when the race ends, so the next field loads instead of staying hidden.
- The motorbike chase, the chocobo race and the snowboard follow the game speed, and stop when the game is paused.
- The chocobo race is playable, from the begin menu (long or short track) and from the fields of the Gold Saucer, which now play the real race (it was counted as won). The tracks have a colour for each vertex and their scenery (flowers, trees, animals), the racers are simulated with the movement of the original, are tinted by their type and bump into each other, the camera looks along the track, the left and right keys change lane, and it plays the music and sounds of the original. Who watches a race can bet on the first two racers on a board of prizes, and the prize is given when the player comes first or second. The data comes from the game files (field models data).
- The screen where who watches the chocobo race bets is the one of the original: the board of 5 by 3 cells with the tile and the racers of each, the badge of each bet, the list of gifts, the top speed, stamina, number and name of the racer (L1 and R1 change it), and its 3D model in the big panel. The results screen of each class has the pictures and the winner of the original. The data is recorded from ff7.exe by the installer (field models data).
- The chocobo race has the camera, field of view and colours of the original: the camera follows the racer close behind and low, goes around the chocobo from above at the end, the racers have their colours, the heads and the map of the track are over the race, and the tracks of the music are the ones the original asks for. The track draws no faces that look away and has its scenery standing on the floor, and the riders sit on the chocobo.

### Fields
- The triggers of a line that are still waiting are dropped once a jump to another field has been asked for, as the original stops the script at the jump. The winding tunnels count each screen once and the way out opens (the counter grew by two).
- The step counter of the original game grows while the player walks, in every field, so the cold of the snow fields makes the player faint and wake up in the cabin after enough steps.
- The party is mirrored in the variables 9 to 11 of the bank 3 as the original does, so the scripts that check who leads the party (the crew member of the Highwind who opens the character menu) work for every character. The party command of the scripts keeps the members it doesn't name, and the names of the characters in the dialogs are refreshed when a character joins, so the dialogs of the third recruit no longer show the name of the first.
- The line at the top of a ladder starts when the player ends the climb on it. A ladder that is climbed back to its start leaves the character in the triangle where it started, and the ladders whose script checks the destination triangle take the player to the next map. The winding tunnels send the player back instead of forward.
- A scripted move that reaches its target within one frame, or that is under two field units, doesn't turn the character, so the vehicle that is nudged into place in the motorbike chase keeps facing along its track.
- A field that is fading out can't replace the change of field that is being made, and a map change that a field asks for while the previous one is still fading in is not lost any more (the first visit to Cosmo Canyon left the player locked at the entrance).
- The disk change command of the scripts sets the disk of the game, which is saved, and the movies that are different in each disk play the version of the disk the game is in. The installer keeps every version of them (the videos have to be installed again).
- The key items that the scripts give with the bits of the game variables are in the key items menu, and loading a game keeps them. The prints of the scripts and the party changes are written in the log, as the standard output goes nowhere on Android.
- The animation of a model keeps its place when the script changes the default animation (the rolling stones turn in step with their flags), and the placement command keeps the walkmesh triangle (the excavation spots are found). The player stands with the right animation after walking on the maps where it isn't the one called Idle.
- The models with their own scale are drawn at their real size: the pickup of the Junon hotel is a small figure. The counter of the Junon weapon shop has no green areas or dark squares, and the chocobos of the pen of the chocobo farm are yellow.
- The send-off minigame of the Junon dock can be won: the president's mood goes up when the soldiers turn and move together.
- The exits of the Corel prison map with the save point work, and going through the maps with the gateways turned off no longer leaves them off in the next map.
- The colours a script paints on the background don't stay after leaving the map (the shelves of the Shinra mansion library were black after the reading scene).
- The numbers of the dial of the safe in the Shinra mansion show all their digits, and the field scripts that wait a frame run at 30 frames per second as in the original, so the dial can be controlled on a fast screen.
- Talking to an entity or pushing it doesn't cancel its scripts that only poll (in pillar_3 Barret runs around in a loop until he is talked to).
- Background colours: the yellow that fills what the first layer leaves empty is hidden like the green one, the isolated holes of the glows (lights) are painted and not hidden, and the first layer has no animation groups, so the noise, black dots and blinking tile of some fields are gone. The field data has to be installed again.
- The screen follows a point over the feet of the character at the height the field says (the elevator glass covers the bottom of the screen), and in the fields whose picture is a diagonal it moves along the diagonal of the camera range, so the empty corners no longer show.
- While a dialog with a choice is open, the direction keys and the confirm button only use its cursor, so the player no longer walks or talks to somebody while choosing.
- A script that waits some time or a frame no longer keeps the other scripts of its entity from running (the long pauses of the dialogs of some characters are gone), and the command that sets the default animation no longer cuts short an animation that a script asked for. A choice that a script closes before the player answers keeps the default option.
- The party members that come out of the leader or go back to it move at the same time. The entities moved by the scripts use the run animation only at the speed at which the player runs.
- A loaded game keeps the player where it was saved: the scripts that the field starts when it loads are removed and the movement and animations are restored.
- The entrances to a field are at the height of the floor of their triangle. The background triggers (doors) are applied on every frame as the original does. The dialog windows no longer flash across the screen before they open.
- Movies: one that is followed by a change of map fades to black in its last second, and one that ends on a black frame keeps it until the next scene covers the field. They have black bars above and below, and the models and the walk mesh stay where they were when a movie that shows the field starts.
- With no party set, as in a new game, the models of all the characters are hidden when a script links them to a character (Barret is not seen in the opening before the scene shows him).

### World map
- The submarine that is driven under the water has the colour that the map asks for, red or blue, and not always the grey of the model.
- The wake of the Midgar Zolom and the particles go down with the ground that bends away, like the models, and don't float over the far ground when the camera flies high.
- The Junon cannon is turned the right way, with the barrel pointing out to the sea.
- The places that start a script when entered (the towns) can't be walked over by the player and the vehicles on the ground: touching them runs the script and stops the movement, as in the original, so the player no longer walks over the town before the fade starts. The flying machines and the submarine go over them.

### Android
- The models that become see-through, change their blend or get another texture show it, as the generated shader of their material is made again.

### Engine
- The log no longer lists every resource script that Ogre parses and every resource group it creates (about 80% of the lines of the log of a phone).

### Installer
- The battle data part has the version 38, the one that changed it last. It had 36, so installations with a data version 36 or 37 were not asked to install it again.
- The kernel data has the AI scripts of the characters (data version 77).

## 1.1.0

Changes since 1.0.0. Most of the work went into the battles (the camera, the lights, the reels and the rules of the
original), the fields (scripts, background layers, sound, text and many fixes), the world map camera and the snowboard
minigame, plus the fixes found playing the game from the start on a phone.

### Battle
- The character that is choosing an action has a marker over their head, as in the original: a yellow pyramid upside down that turns and floats. It is made of triangles every frame, with no model. The dynamic meshes of the battle use the colours of their vertices with no texture too (also on Android).
- The target window of the battle is wider: both columns fit names of 11 characters, so the enemy names no longer overlap the ones of the party. The list of enemies scrolls when there are more than four, and it could never reach the last one before. The targets selected in the window have a cursor over them in the scene (all of them when the whole group is selected).
- The story and boss battles can't be escaped from: Reno, Air Buster, Aps, Rufus and the other battles whose scene has an escape counter of 9 or more (the random battles have 1 to 3). This rule comes from the data, not from ff7.exe. The scene flag only marked the Weapons and a few more.
- The queue of actions in battle has priorities: the counters go first, then the limits, then the rest in the order they were chosen. A limit is executed as soon as the action in progress ends, and not after everyone who had chosen before. The rule is not read from ff7.exe, whose queue is a plain one.
- The uses of All in battle belong to the materia it is linked to: all the spells of that materia share them (Fire, Fire2 and Fire3 of a Fire materia with All level 2 can be cast on all the targets twice in total). They were counted for each spell, so each spell had all the uses.
- In the battles where the party surrounds the enemies (Air Buster), the party is on the axis of the walkway of the arena, as in the other battles, and inside the view of the camera: the members alternate, the first and the third at one end, one behind the other, and the second one alone at the other, and the enemy faces one of the groups. Before, they were across the walkway, two of them over the void, and out of the view.
- Escaping from a battle fades the screen to black while the party runs away, and fades in on the field or the world map, instead of going back at once.
- The enemies that hover or fly (Blugu and others) are above the ground, not below it: the data gives their height with the Y axis of the battle models, that points down, and the installer took it as it was. The data of the battles has to be installed again (data version 35).
- Omnislash, Tifa's limits and the other limits whose data picks a random target hit only enemies again. Only Roulette picks anyone, from both sides.
- The battle camera sees as the one of the original does: ff7.exe uses a projection distance of 512 for a screen 240 high, a field of view of about 26 degrees, centred on the whole screen. It was a guess of 45 degrees, moved down for the battle menus, and everything looked about half as big. The shapes of the effects that are placed from the camera are in their place with it (Pandora's Box and Ultima).
- The summons that zoom in the original (Bahamut, Neo Bahamut, Bahamut ZERO, Knights of the Round) change the field of view as they play. The data installer records when an effect changes the projection distance (battle effects, data version 28).
- The lights of the scene shade the colours of the models instead of adding white to them: the faces that looked at the light were too white (the uniforms of the soldiers). Fields too.
- The cursor of the battle commands is in the same place for the commands of the second and third columns as for the first.
- The reels of the Slots of Cait Sith and of the limit of Tifa are pictures that spin, as ff7.exe draws them, instead of names that changed: Cait Sith's symbols (a third of his face in each reel, the bar, the crown, the heart, the star and the moogle) and Tifa's (Yeah!, Hit and Miss), moving down a few pixels for each position, cut by the window of the reels and darker at its top and bottom. The window of the Slots shows one symbol of each reel and the one of Tifa three, centred, over the windows of the battle. The data installer saves the symbols of Cait Sith (images, data version 31).
- Holding EXTRA hides the windows with cursors of the battle (the commands, Change and Defend, the lists, the targets and the pointer of the target), to see the battle, and releasing it shows them again as they were. They can't be used meanwhile; the party can still run away. The help bar, the party's windows, the messages and the countdown stay.
- After a victory, once the victory poses end, the battle fades to black and the results fade in ("Gained EXP and AP."), instead of messages in the battle: the EXP and AP won, and a row for each party member with the level, the experience and the experience left for the next level, with its bar. When the player confirms, the experience counts up and the level goes up as it is reached (the row turns yellow). Then a window over the row of each character shows the limit techniques learned ("... gained!") and the materia that gained a level ("... level up!" or "... mastered!", with the icon and the stars), one per confirm. After it, a second screen ("Gained gil and item(s).") shows the gil won, the gil the party has now and the list of the items won, which are already in the inventory: unlike the original, nothing is picked in it, and confirming closes it and ends the battle, fading to black and then to the field, the world map or the next battle.

### Menus

- A spell cast from the magic menu (Cure, Life) that has the All materia linked can be cast on the whole party: in the window to choose the target, left selects the party, with a cursor on each character, and right goes back to one. The MP are paid once, and the spell has no limit of uses out of battle.

### Minigames

- The motorbike chase draws what ff7.exe draws over it, instead of debug bars: in the story, the portrait of each character in its frame with a green health bar (Tifa and Barret on the left, Aeris and Red XIII on the right, Cloud at the bottom), the portraits blink now and then while they have health, the bar of a character who is hit flashes red and fades back to green, and a portrait goes dark when its health is gone; in the arcade version, the banners HI-SCORE and SCORE with their numbers. The installer records the pictures by running the code of ff7.exe that draws them, and saves their textures (field models, data version 32). The keys to ride and slash are still written at the bottom.
- The snowboard minigame is playable: the installer runs the object code of ff7.exe and records what each kind of object does (tips over, flies off, moves when the rider gets close, breaks into pieces), and the engine plays it back. It has the balloons, the timer, the score, the results, the pause menus (the story pauses with START, the Gold Saucer has CONTINUE / RETRY / EXIT and OPTION) and it starts from the MINIGAME opcode (2 story, 6 Gold Saucer). The first steps are the installed models and textures (data/minigame/snowboard-us.lgp). Not tried in the game; the sounds, the music, the ghost and the snow trail are missing (see doc/TODO.md).

### Fields

- Loading a game while the player is the dressed Cloud of Wall Market, the camera pointed at the hidden Cloud and didn't follow him until the next map. The load took the player entity before the scripts of the field changed it; it takes it after, and puts the saved position and the camera on it.
- The player stands normally after walking when the model has no Idle animation (the dressed Cloud of Wall Market stood running in place after moving). The stand animation is only set back when the model has it, and the default one of the script stays otherwise.
- The rooms seen through the keyholes of the Honey Bee Inn (the Peek of the corridor) are no longer black. The fades of type 1 and 2 with a grey that is not near black or white subtracted four times the inverse of the colour, so every grey under 192 left the screen black, and only the flashes showed it. ff7.exe uses the inverse as it is for those colours (0x61deb5), and the extremes are as before. The mask of the keyhole is fixed to the screen, so the offset of the view (VWOFT) doesn't move it any more: a layer is moved by the offset as much as it follows the camera. It was 100 pixels low and showed the room in a band over it.
- The semitransparent models (the Cloud of the rooms of the Honey Bee Inn) are seen. They didn't write the depth, so the layers of the background, that are drawn after the models, covered them completely.
- The party members that split (SPLIT) end facing the direction of the script. The directions were converted as coordinates, so Aerith did not face the old man that she talks to in the restaurant of Wall Market (data version 37).
- The fade between fields is black. The cover of the screen was white until the first battle set it to black.
- A character whose script runs when the player touches it (the man of the second part of Wall Market that asks to stay) doesn't run it again when the dialog ends and the player is still touching him. The player is locked while the script runs, and the touch was forgotten, so it started again at once and there was no way out. Now the player has to move away and touch again, and a touch that starts while the player is locked doesn't run it.
- A dialog with an empty text is not shown, and a choice dialog with an empty text chooses nothing. Some scripts keep dialogs that were removed from the game (the ones of Aerith in the entrance of the Honey Bee Inn), whose text is empty in ff7.exe's data, and an empty window with two empty choices appeared. The windows of timers and numbers are still shown. A script that waits for the close of a window that was not shown goes on at once, as it would have waited for ever with the player locked.
- The countdown timer and the play time follow the game speed (F3, F4 and F5) as the rest of the game: they counted the real time, so speeding the game up did not make them go faster, and pausing it did not stop them.
- The variables of bank 6 (the temporary ones read as words) start at zero in every field, as the ones of bank 5 do. They kept the values of the previous fields, so the counters of the scripts that wait for a number of frames (the timer of the barrels of the church, in `chrin_2`) could start past the number they wait for and never finish, and the scene that follows never happened. The fields have to be installed again (data version 36).
- The scripts add characters to the party and remove them even if they are locked in the PHS, as ff7.exe does: the lock only stops the player in the PHS menu. Before, a character locked by an earlier scene (Cloud, since the first mission) could not be added again, so Cloud was missing from the party in the battle of Air Buster.
- The random encounters only count the steps of the player walking on the walkmesh, as in the original: they no longer happen while climbing a ladder or jumping with the directional keys held, or pushing against a wall without moving.
- The characters that join the party show in the PHS, in the shops and in the menus, as in ff7.exe: setting the party and adding a character (PRTYP, PRTYE, SPTYE) make them available. Before, only the ones the scripts showed with MMBUD did, so in the first shop only Tifa appeared.
- The countdown of a scene does not appear in the dialogs of the next maps: the window that showed it kept being the timer after the field changed, and the time was drawn over any dialog that used the same window.
- The far background layers (2 and 3) move as in ff7.exe: each one by its own parallax, from the triggers section of the field (0 in crater_1 and hill, where they stay still, 256 in junonl2, where they move with the camera), plus the scroll of BGSCR, which was 16 times too slow, and they repeat with their size. The layer of each tile was written by the installer but not read, so every layer moved with the rest.
- CMUSC changes the music with a fade where the scripts ask for one (the Temple of the Ancients and the Black Materia): the music fades out to a low volume in half the time, and the new one starts there and fades in, as AKAO 0x18 does in ff7.exe. The two values of CMUSC that were taken as the fades are the AKAO operation and its time.
- The texts of the dialogs that go through the colours (FE DB) do, and the ones that flash (FE DA) would, as ff7.exe draws them. The characters after 'z' (accents and signs, and the marks around "FIN" in the Moogle house) are shown with the glyphs of the font of the game, which were there but not used (fields, data version 30).
- The sounds that repeat in the original loop, from where audio.fmt says, until the channel gets another sound (sounds, data version 30).
- MUSVT plays a track of the field as ff7.exe does (as CMUSC with the AKAO operation 0x14): at the end of the parades of Junon the track the script asks for plays, instead of the music stopping.
- CCANM changes the stand, walk and run animations of the character the player controls, as ff7.exe does, not of the entity that runs it.
- SLIP is a flag of a line, as in ff7.exe: near it the player barely slides along the walls. It was taken as a switch of the sliding of the player, and a SLIP 0 stopped the player from sliding anywhere in the field.
- While a movie plays the scroll of the field stops, unless the background of the field is the movie (BGMOVIE), as ff7.exe does.
- A GAMEOVER of a field (when the time of the bombing mission runs out) unloads the field once the screen is black, and the begin menu no longer has a field behind it, also after a battle lost in a field.
- BGPDH sets the depth of the layer 2 or 3, not a parallax. The layer 2 starts behind everything and the layer 3 in front of everything, as in ff7.exe, until a script moves them: in crater_1 the far layer was drawn over the background and the models. The data installer writes how the layers move and the scripts call `set_layer_depth` (fields, data version 29).

### World map

- The camera sees as the one of the original does, with the views of ff7.exe: the default one is high (2.44 units away, 48 degrees over the ground) and looks north, and the other one is low (1.71 units, 22 degrees) and turns. L1 and R1 change to the low one and turn it, and L2 and R2 change between both. The lens is the one of the game (a field of view of 33 degrees, it was 45), and in the low view the player is drawn below the middle of the screen. The Highwind has its own camera: closer, with a wider lens, and lower the higher it flies. The camera looks at the feet of the player, not at the middle. The view is saved with the game.
- The ground bends down further from the camera, as ff7.exe does (0x75525d): the world looks round and the far land goes under the horizon. It is done by shaders of the terrain, which draw its texture and fog too. The models go down with it, as the ground under them.
- When the player can't go straight on, they go 60 degrees to a side if they can, so it is easy to follow coasts and rivers (not in the original). On foot, in the Chocobo, the Buggy, the Tiny Bronco and the submarine, on the surface and under the water; not in the Highwind.
- Under the water the Gelnika can be entered: its script runs all the time, as the one of the other submarine, and neither of them stops the submarine any more, which never got near enough. The Gelnika and the Key to the Ancients also work when the story has not given a submarine (V-Gears gives one anyway): the scripts of WM2 take it as the blue one.
- The sky is drawn on the screen as ff7.exe does: its horizon is below the far land, which bends down, and not at the horizon of a flat world, so the sky and the clouds are seen with the low camera. On Android the sky was white: it has the colours of the game now.
- The scripts that move the camera use the angle as ff7.exe does (it was 6 degrees too high in the default view, and much more in the others).

### Controls

- L2 and R2 have keys (Home and End by default, and the triggers of a gamepad), a row in the controller settings and buttons on Android, on top of L1 and R1 (with << and >>). Running with a gamepad is a click of a stick now (it was L2 and R2).

### Debug

- A new game starts with the real data of the game: the test items, money, materia, equipment and stats (`debug_data.lua`) are only given by the test entries of the begin menu (Quick map, World map test and Test Battle), as are the debug options of the world map. The HP and MP of the test data are filled up to the maximums (they were 99999).
- The debug entries of the begin menu are grouped: after NEW GAME, LOAD GAME and Debug Room, the greyed entries Fields (Quick map, Entity testarea and twelve places of the story: Sector 5, Wall Market, Kalm and its inn, the Gold Saucer gate, arcade and chocobo races, Cosmo Canyon and its inn, Icicle Inn, the Great Glacier and the Crater, with the story counter their scripts expect), World Map (the test, WM2, WM3 and seven places of the first map at different points of the story, with the vehicles of that point next to the player), Battles (the test battle, Reno, Air Buster, Carry Armor and three with several enemies, each with its own party, raised to a level that fits it as Ctrl + Shift + F8 does) and Mini games (the motorbike chase in its story and arcade versions, and the snowboard of the story and of the Gold Saucer) open a window with their choices; cancelling closes it. A minigame played from there plays the music it has in the game (the one of the field that starts it, and the one that ff7.exe asks for in the Gold Saucer snowboard) and comes back to the begin menu when it ends.

### Android

- The minigames look right on Android: the vehicles of the motorbike chase faced backwards (a turn made before Ogre had set its constants) and the slope of the snowboard was white (the vertex colours were ignored).
- The window has a depth buffer of 24 bits, as on the desktop: Ogre took one of 16 bits, because the ones of 24 bits have 8 bits of stencil and it allowed none, and the tiles of the fields far away were drawn over the models. The log says the bits of the buffers of the window.

### Windows

- The GCC and linker options are no longer passed to the resource compiler, which rejected them and stopped the build since the icons were added.

## 1.0.0

Changes since 0.7.0. V-Gears runs on Android phones, and it has a new logo.

### Android

- The engine runs on arm64 phones as an app (OpenGL ES): the title, the fields, the battles, the menus, the world map with its vehicles and sky, sound, music, videos and saving and loading.
- Touch controls in the black bars at the sides of the 4:3 game: a stick, grey buttons with the letters A (confirm), C (cancel), M (menu) and E (extra), run, L1, R1, start and select, and a panel with the debug keys. A gamepad can be used too, and it hides them.
- The console has an on-screen keyboard.
- The sound stops while the app is in the background, and the time spent there doesn't make the game jump ahead.
- Without game data, the app shows a message that says to install it from a computer, instead of closing.
- `android/build-apk.sh` builds the APKs: the debug one (`com.inigovalentin.vgears.debug`) and, with `--release`, the signed release one (`com.inigovalentin.vgears`), which can be installed together. The release skill builds and publishes the APK.
- The textures made in code were black on Android (the world map terrain, water and minimap): they use a format OpenGL ES can load.
- See the new Android notes (`doc/ANDROID.md`) to build the app.

### Installer

- A **Copy to Android** button copies the installation to a phone with adb. The window looks for adb and a phone, and explains how to install adb and turn on USB debugging.
- `--copy-to-android` does the same from the command line, with `--device`, `--package` and `--no-user`.
- The copied files get open permissions, as on Android 16 the app can't use the ones adb copies as its own user.

### Logo

- New logo, for V-Gears and for the installer, in every size: the menu icons on Linux, the icons of the Windows executables, the windows of the game and the installer, the Android launcher (an adaptive icon), and the documentation, with a version for dark backgrounds.
- The begin menu shows the logo and the version in the bottom left corner. Existing installations get it when the data installer runs again, which copies the engine files.
- The game window tells the desktop that it is V-Gears, so it can show it on the V-Gears entry of the task bar.
- `logo/generate.sh` makes all the sizes from the originals in `logo/`.

### Fields and camera

- Loading a field turns the free camera off (it stopped the 2D scroll from moving the models), and the default configuration no longer turns it on.
- The near plane of the camera is 0.05 in battles only; fields and the world map keep 0.001.

### Building

- Fixed the Linux build failing to find Boost and OgreBites with `USE_DETERMINISTIC_FALLBACKS` off: the MinGW block of `src/CMakeLists.txt` skipped the library detection on the other platforms.

## 0.7.0

Changes since 0.6.1. Most of the work went into the battles: the effects of limits, summons and enemy attacks, and the enemy scripts. The motorbike chase is the first minigame.

**The kernel data, the battle data, the battle effects and the field models have to be installed again.**

### Battles

- Cait Sith's Transform works: the other members leave the battle, Cait Sith gets their HP and MP and averaged and boosted stats, and everyone shares what is left when the battle ends. The kernel data has to be installed again.
- Fixed Satan Slam doing no damage: its second attack now follows the first, in the middle of its effect.
- Cait Sith grows to twice the size with Transform. The kernel data has to be installed again.
- Fixed the attacks of Vincent's forms (Beast Flare, Livewire, Nightmare, Satan Slam) showing no effect.
- The message with the debug keys is no longer shown when a battle starts, and the message window is only there while it has a message, which now goes away by itself by the battle message speed. Its text is centered.
- The bar above the battle windows describes the command, spell or item under the cursor, and SELECT shows and hides it.
- Fixed the target window of the actions that only aim at one side (summons, limits, some items) showing placeholder texts instead of the names.
- Enemies that change form keep their HP, MP and statuses (Mighty Grunt, Hell House, Aero Combatant, Lost Number, Scissors and the Manhole).
- The enemy scripts can bring defeated enemies back, as the Pyramids of Reno do and the parts of some bosses.
- Fixed enemy scripts counting wrongly, which made some of them pick the wrong target or partner.
- Enemies that join the battle later start hidden and can't be targeted until the enemy scripts bring them in, and the ones that are not active take no turns (for example Mighty Grunt, the arms of the Guardian or the parts of Hell House).
- Fixed enemy scripts that read the magic defence of an enemy stopping with an error.
- Chocobuckle and Time Damage do their damage: one point per battle escaped from, and the time played read as hours and minutes. The escapes are counted and saved from now on.
- Fixed the attacks that imprison (Reno's Pyramid, the water bubble of Bottomswell and the arm grabs): the Waterball and arm grabs killed their target instead of trapping it, and a trapped character could keep acting. Trapped characters can't act now, the water bubble drains their HP, being all in pyramids or grabbed loses the battle, and a grabbed character can't be targeted.
- The battles fought are counted too, which some field scripts read (the chocobo farm, for example).
- Vincent's limits transform him into Galian Beast, Death Gigas, Hellmasker or Chaos: the model, stats and HP change, he attacks by himself with the moves of the form, and he goes back when he dies or the battle ends. **The kernel data has to be installed again.**
- Cait Sith's limits work: Dice rolls one die per 10 levels, and Slots stops three reels with the confirm button (Toy Box, Toy Soldier, Mog Dance, Lucky Girl, a summon, Death Joker or Game Over). Transform does nothing yet. **The kernel data has to be installed again.**
- Tifa's limits have their effects, shown when each one hits, and so do Blade Beam, Finishing Touch, Satan Slam and one more limit. **The battle effects have to be installed again.**
- Fixed Tifa and many enemies doing their damage after going back to their place, instead of when they hit.
- Slow, Ultima and Pandora's Box have their effects, and some others show shapes that were missing. **The battle effects have to be installed again.**
- Magic Counter, Sneak Attack and Final Attack work with summon materia.
- Reno's Pyramid appears over the trapped character once it is assigned, is translucent and makes the character untargetable. Ultima's flash is drawn under the battle windows.
- Tifa's limit has reels and chains the techniques she has learned, each hit on a random enemy with its own animation. Yeah! is always critical and Hit never is.
- Death Sentence and Roulette have their effects. Roulette's pointer jumps over the living combatants of both sides and picks a random target. Slow's clock is a translucent disc.
- The arm grab of Carry Armor reaches its target, and Bottomswell keeps its phase and uses Water Bubble.
- The effects of the enemy attacks 42, 66, 83 and 147 and of one more limit are recorded. A few effects (Escape, Remove, and the enemy attacks 52, 119, 143, 150, 151 and 157) still have none.
- Enemies that flee are known by the data of their attack, so the Mystery Ninja now leaves with its last Throw. **The battle data has to be installed again.**
- Pre-emptive attacks happen as in the original: in random encounters only, with a small chance without materia, which Pre-Emptive materia raises. Once mastered it also halves the chance of back, side and pincer attacks.
- Enemy Away and Enemy Lure change the encounter rate as much as in the original, and now also in the world map.
- A battle that can't be loaded (for example, a model is missing) is now skipped and logged, instead of leaving the game stuck.

**The field models have to be installed again to play the motorbike chase.**

### Minigames

- The chase lasts as long as the original (about two minutes): the times of its data are distances down the road.
- First version of the motorbike chase, in the story and in the arcade, with the original models. Enemies, steering, the sword, hits on the truck and on Cloud, bumping into each other and the Motor Ball at the end of the story follow ff7.exe; The highway has the curves, banks and slopes of the original, with its asphalt, barriers, street lamps, scenery and background. The numbers of the rules are read from ff7.exe when installing. The movement keys ride, the **Menu** or **Extra** key slashes to the left and the **Confirm** key to the right; the screen shows which keys those are.
- The camera is the original one, with its opening sweep, closer looks at enemies being defeated and roadside view, and both versions end with their scenes: in the story the Motor Ball, the truck and Cloud stop where the highway is unfinished.
- The results are applied as the original game does: in the story the HP of the characters is scaled by the damage they took, and in the arcade the score is stored for the GP reward.
- Parts of the chase are approximations. The other minigames are still skipped.

### World map

- A battle on the world map ends in the game over when its clock runs out, and losing one closes the map and stops its music.
- The Diamond Weapon stops walking sooner, a battle that starts with every enemy down ends as won, and the Chocobos and the game speed were fixed.

### Fields

- Numbers in columns, the names of the chocobos and the columns of some lists show in the dialogs instead of `[MISSING 0xFE ..]` marks. The fields have to be installed again.
- A script waiting for a background animation no longer stays stopped if the animation is started again.

### Installer

- Recording the battle effects is much faster (under 2 minutes instead of 25 in a debug build on a 14 core computer): the files of the effects are read once, effects that are the same are recorded once, and up to 8 are recorded at the same time. What is installed doesn't change.
- After an update, only the parts that the installer now converts differently are reported as outdated, instead of all of them. A change to the minigame no longer asks to record the battle effects again.

## 0.6.1

Changes since 0.6.0. Most of the work went into the debug tools and into making the game work at any window size and in full screen.

**To get the fix of the field backgrounds, the fields have to be installed again.**

### Display

- The game is drawn in a centered 4:3 area of the window, with black bars around it, and follows the size of the window. The menus, the console and the debug text are scaled with it.
- The config menu has a new **Display** option (Windowed or Fullscreen), which is saved in `user/display.cfg`.
- New console command `fullscreen`, which sets, clears or toggles the full screen mode at the resolution of the desktop. `resolution` takes only a width and a height.
- Fixed changing the resolution leaving the menus, fields, world map and battles broken.

### Controls

- The default key of Run is now **Z**.
- The function keys, Shift and Control can't be used as game controls.

### Debug tools

- The debug keys are hard coded and can't be changed in the configuration files. They are described in the new `doc/DEBUG_KEYS.md`, and **F2** shows the list in the game.
- **F1** to **F9**: console, key help, game speed, pause, random encounters (also in the world map), screenshot and begin menu.
- **Shift+F1** to **F9**: the overlays, redesigned to be easier to read, some with several levels of detail. All are off by default.
- **Ctrl+F1** to **F3**: end the battle, win it with its rewards and use the next camera of the formation.
- **Ctrl+Shift+F1** to **F9**: tools of battles (restore the party, invulnerability, 9999 damage and healing, fill the limit and others), fields (lock and unlock Save and PHS) and the world map (cross any terrain), add 1000 gil and level up the party.
- The old debug keys, the overlay options of the begin menu and the letter keys of the battles are removed.
- Fixed the free camera, which could not be moved with the keyboard. The debug lines and labels follow it, and turning it off puts the view back.

### Field

- Fixed the skin of the face covering one or both eyes of some characters.
- Fixed a choice cursor of a dialog showing in the next text of the same window.
- Fixed parts of the background being drawn in front of the characters in `rootmap` and `nvdun31`.

## 0.6.0

Changes since 0.5.0. The effects of the battles are now the ones of the original game: the installer runs their code in `ff7.exe` and records what they draw. The world map runs much more of its original scripts, and the game can be saved on it. The menus work as in the original, with the story events that use them.

**The game data has to be installed again.**

### Installer

**Battle effects**
- The effects of ff7.exe are run in an x86 emulator and recorded to `game/battle/effects`: 50 of the 54 magic spells, the 16 summons (with their creatures, cameras and sounds), 21 of the 24 enemy skills, 148 effects of the enemy attacks, 57 limit break effects and 72 impacts of the physical attacks. What is missing or not exact is listed in the TODO.
- New part **Extract battle effects** (`battle-effects`) to install them. Recording them takes much longer than the rest of the battle data, so it can be left out.
- The preset *Battle data and models* is now called *Battle data*, and includes the new part.
- `--verify` reports missing battle effects.

**World map**
- The names of the areas, the texts, the battles with Yuffie and with wild Chocobos, and the particles of the world map are installed.
- The world map scripts are converted with the calls between entities, the distances, the parameters of the windows, the camera, the heights and the sound, and the functions of the system.
- The main track of the world map is the right one.
- `--verify` reports the new world map files if they are missing.

**Menus and story**
- New kernel data: what the characters say about the limit manuals, how much each materia is worth to a thief and the order of the spells in the magic lists.
- The field scripts convert the calls to the menus that steal, return, remove and restore materia, make the special materia, record the levels, make teams and name chocobos.

**Field scripts**
- Converted the opcodes after `SPECIAL`, the battle mode, result and encounter table, the HP and MP of the party, the positions and directions, 2BYTE, SIN, COS and GAMEOVER.
- Converted the movement of the characters towards the party, the spins, the animations to stand, walk and run, and the animation and direction locks. The turns towards another character had their duration and way swapped.
- Converted the window, background palette and animation, camera and music opcodes, the jumps between scripts and the limits of the math operations.
- Converted the sound operations (AKAO). The sounds were one number off, and two operations played the side of the sound as the sound.
- The characters blink, close their eyes, turn see-through and are tinted (BLINK and the EYETX, TRNSP and AMBNT operations of KAWAI). The field models include the textures of the closed eyes.
- Converted the rest of the model operations of KAWAI: LIGHT and KAWIW (colour fades), SHINE (the glint of chests and materia, an approximation), SBOBJ and RESET (parts of a model). Converted BGMOVIE (the player walks faster in the fields with a movie as background) and MPDSP (hide the picture of the field).
- Converted the tutorials of the menus (TUTOR): the installer converts the tutorial files of the game to `game/field/tutorials`, and the main menu plays them by itself.
- Fixed the pauses between messages in scenes like the one in chrin_1b: a wait for an animation that had already ended waited for a whole cycle of the idle animation.

**Converted data**
- Fixed the defense and magic defense of the enemies, which were half of the ones used in battle.
- Fixed the animations of the battle models: the movement of the whole model went backward and its rotation was lost, so runs, charges and spins went or faced the wrong way.
- The battle models say how big they are and how they die as enemies.
- The weapons have the sounds of their hits, critical hits and misses.
- Fixed the model of the tentacle of Ruby Weapon, which was saved with a name that the game didn't find.

### Battle

**Effects**
- Spells, summons, enemy skills, enemy attacks, limits and physical hits show the recorded effects, which replace the ones made by hand.
- Effects can subtract colour from the scene (smoke and gravity), and the ones that go from the caster to the target start at the caster.
- Chocobuckle shows its chocobo.
- Enemies die with the effect of their model: they turn red and fade, and some twist, rise, flatten or shake with white flashes.

**Limit breaks**
- The limit animations pause and start their effect where their scripts say, and every limit shows the aura.
- Omnislash goes to the target of each hit.
- Limits that hit several times keep the defeated enemies until they are over.

**Rules**
- The enemy scripts change the strength, magic, dexterity, defenses and maximum HP of the enemies. Safer Sephiroth gets the strength that depends on the levels of the party, Knights of the Round and the fight before.
- The spells are listed in a row for each kind of materia, also with Master Magic, in the order chosen in the config menu.
- The battle message speed of the config menu sets how long the messages are shown.
- Life, Life2 and Angel Whisper play on living targets, which they miss.
- Enemies that escape leave the battle without giving rewards, and the ones that blow themselves up die and give them.
- Master Magic gives all the spells, and Master Summon all the summons.

**Enemy scripts**
- Enemy scripts read and write the game variables, in battles started anywhere. Defeated bosses, such as the weapons, are recorded this way.

**Timed battles**
- The time left is shown during the battle.

### Menus

**Rewritten menus**
- The materia, equip and item menus are new, with cursors that stay in place. L1 and R1 change the character, Triangle removes a materia or the accessory, and Square goes between the materia and equip menus.
- The item menu sorts the items, also by hand, and shows the key items in their places.
- The name menu is the one of the original, where the letters are chosen one by one, and works again.
- The begin menu works like the rest of the menus.

**Fixes**
- The magic menu shows what the linked materia add to each ability.
- The main menu skips the empty places of the party.
- Fixed the first key item being lost when a game is saved.
- Young Cloud and Sephiroth show the weapon icon of Cloud.

**Saving and items**
- Save and PHS are locked and unlocked as the fields and the world map say, and hidden entries of the main menu are not shown.
- The Tent can only be used where the game can be saved, and the Save Crystal creates a save point.
- The limit manuals show what the character says.
- New console commands: `/enable_save`, `/disable_save`, `/enable_phs` and `/disable_phs`.

**Config and sounds**
- The battle message, field message and magic order options work.
- Equipping, using items and learning a limit break from a manual have their sounds.

### Field and story

- The play time is counted, shown in the main menu and saved. The countdown of the scenes follows it, also in menus and battles, and is saved.
- Yuffie steals the materia of the party and gives them back.
- The scenes with a fixed party take the materia off the characters, and the tutorial removes and restores them.
- The special materia can be made at Cosmo Canyon.
- The party can be split in teams before the last battle.
- Chocobos can be named.

### World map

**Wrapping**
- The overworld has no edges: leaving it by a side enters it by the other one, and the other side is seen before crossing.
- The far land fades into the colour of the sky.

**Saving**
- The game can be saved and loaded on the world map, with the player, the vehicles, the camera and the poles of the snow map.
- The vehicles stay where they were left after visiting a field, also in saved games, and so do the weapons. The Highwind keeps the height that it was flying at, and a vehicle left at an entrance is solid again once you walk away.
- The main menu and the save slots show the name of the area.

**Events**
- The scripts of the player and the vehicles run: messages, questions and instructions, locks of the controls, fades and waits.
- Vehicles are boarded and left as their scripts say, and the entrances to places depend on the vehicle.
- Leaving a field can put the player in a vehicle, as in the original.
- Landing the Highwind on the northern crater goes down into the cave, and the Gold Saucer pushes the Highwind back.
- Scripts can start battles, after which the events go on and the defeated weapons are gone.
- The four weapons move and start their battles: Ultimate Weapon flies, Diamond Weapon rises and walks, Ruby Weapon waits in the desert and Emerald Weapon swims under the sea. After a battle that doesn't defeat one, it waits until you move away.
- The distances of the scripts are measured as in the original, with the height under the sea.
- The effects of the scripts show: splashes, blasts and the trails behind the weapons, and the lights of Midgar, the northern crater and Cosmo Canyon colour the sky and the world.
- The menu button in the Highwind goes inside it.
- Tifa or Cid are seen on the map when Cloud isn't in the party.
- Scripts move entities up and down, play their animations (the jumps on and off the Chocobo, Ruby Weapon rising), move and shake the camera, fade the screen and change the volume of the music.
- The sound effects of the scripts are the right ones, and the Buggy and the Tiny Bronco have the sounds of their engines.
- Walking into the Diamond Weapon or into the rock of the map enters their scenes, with the collision shapes of the original.
- The battle with the Emerald Weapon has its time limit, with the time on the screen.
- The scenes after the Ultimate Weapon falls load the world again, the submarine surfaces by itself the first time, you jump back off a Chocobo, and the screen flashes white with two of the sounds.

**Chocobos and the Midgar Zolom**
- Chocobo Lure materia brings battles with Chocobos on their tracks, with their own music, and a caught Chocobo is ridden after the battle.
- The Chocobos of the player and the submarines have their colours.
- The Midgar Zolom swims in its swamp and attacks players who walk or ride a Chocobo through it. Escaping puts the party out of the swamp.

**Random battles**
- Yuffie can be found in the forests and jungles when the story allows it, and the scene with her follows the battle that is won.
- There are random battles in the Buggy too.

**Map**
- The terrain changes as the story advances.
- The music follows the rules of the original: by story, vehicle and map.
- Only the parts of the terrain that are in view are drawn.
- Cloud is seen riding the Chocobo.
- A sky with clouds, and the Meteor when the story has it.
- A map of the world over the screen with your position and where the camera looks. The Select button changes it between small, big and hidden.
- The Warship scenes and everything that the scripts move run at the 30 frames per second of the original, twice as fast as before.
- Fixed the battles that start under the sea, which were black.

What is still missing is listed in the TODO.

### Build, tests and documentation

- Building the installer needs libx86emu (`libx86emu-dev`).
- V-Gears and the installer build and run on Windows (MSYS2/MinGW), with a ZIP package that includes the libraries and their licenses. Binary data written by the installer (field models, menu textures, MIDI) is no longer corrupted by Windows line endings.
- Unit tests for the engine, the file formats, the installer converters, the field decompiler and the Lua scripts (a LuaJIT harness), which run in any order. The battle hit and damage formulas moved to `battle_formulas.lua` and are tested against recorded fights.
- A CI workflow runs the tests on pushes and pull requests, also with sanitizers and with coverage (`ENABLE_SANITIZERS` and `ENABLE_COVERAGE`).
- Fixed the bugs that the tests found: the file readers (LGP, textures, LZS, backgrounds, walkmeshes, palettes, cameras, model files, battle scenes) check the sizes and counts they read, so damaged files give an error and not a crash; the console crashed drawing a text that didn't fit; names of 8 characters in the field scripts were read past their end.
- Building the installer creates the folder of the generated window header first.
- Updated the data installation guide and the TODO.

## 0.5.0

Changes since 0.4.0. Most of the work is in the data installer and in reorganizing the code, with the bugs found along the way.

**The game data has to be installed again.**

### Installer

**Command line**
- The installer also works from the command line (`v-gears-installer --iso <file>`), with presets and parts to choose what to install, `--verify` to check an installation, and exit statuses for scripts.
- Installing doesn't need a display, a window or a graphics driver.
- In a terminal it shows a single progress line, with the warnings and errors above it. Ctrl+C says that the installation didn't finish.

**Installing**
- Clean install works: it deletes the data of a previous installation and keeps your saves, settings and videos.
- The installer keeps a record of the installation (`install.info`). The verifier and the game report unfinished installations and outdated data.
- The extracted disk and the original files are deleted at the end, unless Preserve original data is selected, which is now off by default.
- The progress covers the whole installation, including the extraction of the disk, and the window can install again without being closed.
- Two installations of the same disk produce identical files.
- A failed extraction of a file of the disk now fails the installation. Damaged disk images are handled safely.
- The verifier looks for the Ogre plugins where the game looks for them.
- Skipping the kernel data no longer skips the images and the fonts, and skipping the field models no longer says that the field maps were skipped.
- Fixed crashes when no field had been converted or there were no field models, warnings about the language of the French releases, and the escaped characters in the log of the window.

**Converted data**
- Enemy attacks are no longer duplicated with broken animations.
- Enemies drop and have the right items to steal: armors and accessories became other items.
- Attacks that target all rows are read correctly, as are the formation flags of the enemies (the game doesn't apply them yet).
- Each character is listed once in the character list, with its different models.
- Fields are no longer skipped on purpose, and fields without texts are converted.
- Fixed the textures of effect models, empty battle models, truncated animations and the garbage in some field tile images.
- Fixed the third gateway and ladder arrows and the images of the "level" and "status" texts.

### Installation directory
- New layout: `engine/` (the files of V-Gears), `defaults/`, `game/` (converted game data, by area), `user/` (settings, controls, saves and screenshots) and `logs/`. Saves, settings and videos of older installations are moved to their new places.
- The shipped files are replaced on every installation. Your settings are kept.
- The Japanese and Russian languages are removed, as the font of the game can't show them.

### Saving
- Saving no longer keeps items, materia and data that were gone since the last save.
- Saving to one slot no longer changes the others.
- The key items, the learned enemy skills, the control key and the slot are read correctly.

### Field and engine
- Texts set by scripts are no longer cut after a tag.
- Invalid texts no longer crash the game.
- Fixed the scroll limits at the start of a field.
- A map jump to a walkmesh triangle that doesn't exist uses the triangle under the position.

### Code, build and documentation
- The source code is organized by layer and subsystem, large classes and functions are split, and unused code is removed.
- Each source folder has its own `CMakeLists.txt`.
- Removed the data of the original game that was in the repository. The installer builds the fonts from the files of the game.
- New tests, and a rewritten data installation guide.

## 0.4.0

Changes since 0.3.5. Most of the work is in the battle and menu modules (rules, cameras, shops and materia), and in fixes from playing through the fields and the world map.

### Menus

**Shops**
- New shop menu to buy and sell items, weapons, armor, accessories and materia, opened by the field scripts. The installer reads the inventory of each shop from the game executable.
- New console command `/shop <shop_id>`.
- Fixed the ids and prices of the accessories.

**Materia**
- The Check, Order and Exchange options of the materia menu work.

**Party, items and saving**
- The Order option of the main menu swaps party slots and rows. The character controlled in the field is set by the scripts, saved with the game, and doesn't change with the party order.
- Locked characters can change slots, but can't leave or join the party.
- Item menu: Order > Custom swaps items by hand.
- The save menu asks before saving over a slot and confirms when the game is saved.
- New console command `/phs <character_id|all> [on|off]`.
- The console is drawn over the menus.

### Battle

**Rules**
- Enemy HP and MP are read from the game data. Enemies pay the MP of their attacks, and fail the ones they can't pay.
- Source bonuses count in the stats (capped at 255). Equipped materia and accessories modify the stats.
- Accuracy and evasion fixes, including magic hit chance, Darkness, evade modifiers and several commands.
- Per character divisors for the limit bar.
- Fixed MP usage and spell strength with support materia.
- Only felled enemies give rewards.

**Characters**
- Characters level up with the growth curves of the original game.
- Recruits get their level from the party average, and reused characters get their own data first.
- Fields can enable every character in the PHS, not only the first two. Hiding a character removes it from the party.

**Statuses**
- Silence, Frog and Small restrict the actions they should.
- Only physical hits cure Sleep, Confusion and Manipulate. Haste and Slow replace each other, and Petrify removes Sleep, Poison, Confusion and Regen. Actions of combatants that can't act wait until they can.
- Confused combatants attack or cast a random spell at the opposite side. Berserk party members only use the plain Attack.

**Cameras and animation**
- Fixed the camera axes, and the depth, aim and scale of the scripted attack cameras.
- Items and limits use their own cameras. New camera instructions (orbit, target group, single target and model view).
- Added the camera at the start of a battle, the victory camera, and the shots and view changes of the enemy animations.
- Fixed the scale of party members, enemies and backgrounds.
- Unknown animation sequences are skipped.
- Fixed consecutive battles.

### Field

**Installer and decompiler**
- New opcodes: `SMTRA` (give materia), `GTPYE` and `SPTYE` (store and restore the party), `MENU` 17 (unequip materia), `MINIGAME` (skips to the return field), `MVCAM` (movie camera), `MUSVT` (stop music), `WNUMB` (number windows), `SLINE` (move a line trigger) and party requests by party slot.
- Fixed the menu lock, byte arithmetic wrapping, `KAWAI` sub-opcodes (party members could wait forever), and scripts falling through after `RETTO`.
- Fields no longer fail to convert because of a request to a missing script. frcyo and del3 are no longer skipped.
- Fixed the intensity of additive tiles. Music tracks 14, 64, 87 and 96 are converted.

**Engine**
- Touching an entity runs its contact script. Fixes to script priorities, movement and turn syncs, scripted walks off the walkmesh, player entity changes and party followers.
- Fixed the camera limits of off-center ranges and the height of characters in some scripted walks.
- Backgrounds hold up to 4096 tiles of each kind, and tile intensity scales their colour.
- Movies can be drawn behind the models, and fades don't cover them.
- Dialogs handle long texts and number windows, and text pauses are counted in frames.
- The party and save menus can be opened by scripts. The pause menu doesn't open when a script reads Start.
- `/map` uses the field list, and `/screenshot` saves PNG files.

### World map

- Entering a field from the world no longer makes the player walk on their own.
- Flags set by fields are seen by the world scripts.
- The Warship scenes after jundoc1a and shpin_3 play.
- Placed models face the right way.
- Exits back to the world map put the player where they entered.

### Build and documentation

- The tests build again.
- Updated the README and the build, run and authors documentation. `INSTALL.md` was removed.

## 0.3.5

Changes since 0.3.4. Most of the work is in the world map module, which now runs the original world scripts, and in the field module and its installer.

### World map

**Story and scripts**
- The world script decompiler handles more opcodes (0x11d, 0x31b, 0x33c, 0x355, 0x01b), and fixes `Write(Read(N), v)` stores and address collisions between local, byte, word and bit banks. The scripts of the animated world models now decompile correctly.
- The world memory shares the field memory banks, so the story counter and the vehicle flags set by the field scripts are visible to the world scripts.
- The world situation (Midgar era, cannon destroyed, Ultimate Weapon killed...) is chosen from the story and flags instead of a debug value.
- Vehicles the story has not given yet are hidden; the positions in the scripts are used as spawns.
- Scenery models are placed from the world scripts. New bindings `get_animation_name`, `play_animation_index` and `set_default_animation_index`.
- Entering from a field: the world script selects the map and the player spawn; the player appears at the exit point set by the field script. `vehicles.lua` is reloaded on entering the world and on returning from a field.
- The installer writes the world map exit locations.

**Settings**
- New `world_settings.lua`: speed and camera (distance and pitch) per vehicle, walking speed, music tracks and overrides, and town entry rules.
- Music depends on the vehicle and on the story progress.
- Towns can only be entered under the conditions of each vehicle.

**Visuals and mechanics**
- Animated water textures in WM0.
- Fog in WM2, and WM2/WM3 texture mapping fixed with the texture table.
- WM3: snow overlay, camera behaviour and poles.
- Cliff terrain can't be walked on foot.
- Faster search of the triangle under a position (spatial grid).

### Field

**Decompiler and installer**
- Entities without a model (Director, AD, MES) are handled, so the model opcodes are harmless on them; names that aren't valid Lua identifiers are skipped.
- `LSTMP` fixed: the previous field id is stored from each script header, and a destination in bank 0 is guarded.
- Scripts that fall through into the next one now call it explicitly.
- New opcodes `PREQ`, `PRQSW`, `PRQEW` (`party_request`) and `CKITM` (key item check).
- The Director uses the entity named "cloud" for `place_player_at_map_entry` and autoscroll.
- Text colour tags left open at the end of a dialog are closed.

**Engine**
- Background palettes (`BackgroundPalette`): the palette opcodes repaint the tiles of the animated palettes (for example waterfalls).
- Background scrolling: scripted scrolls are not clamped, scrolls that follow an entity are clamped to the range.
- Changing the player entity moves the autoscroll to the new player and copies the position of the previous one if the new one has none.
- Single-frame animations are held, and a running offset is cancelled by `AT_NONE`.
- Additive screen fade (type 6) fixed.
- Timer dialog windows: rendering and padding.
- Movies without a sound file are skipped quietly. `play_sounds` takes optional arguments.
- `field.lua`: `party_request` helper; fixed the map change race that erased a request made in the first frame of a field.
- `system.lua`: `NullEntity`; `Timer` updates the dialog.

## 0.3.4

Changes since 0.3.2. Most of the work is in the battle module, which now uses data extracted from the original game for cameras, effects and rules.

### Battle

**Rules**
- Damage formulas checked against ff7.exe: physical, magical, cure, critical, row, Berserk/Frog/Defend/Sadness and level attacks.
- Physical and magical hit/evade formulas fixed, including luck, auto-hit statuses and Fury. Armor defense, magic defense and evasion now count for party members.
- Statuses with timers, Fury/Sadness (limit bar speed and colour) and Near Death.
- ATB speed and turn order, counterattacks and action priority.
- Change and Defend side commands.

**Cameras**
- Original battle camera scripts are extracted by the installer (`gamedata/battle_cameras.lua`) and interpreted by `battle_camera.lua`: camera chosen per attack or enemy attack, file chosen by battle layout, random variants, smooth return to the formation camera.
- `effect_camera.lua` runs the summon camera scripts.
- Upright battle camera, with the UI compensation scaled with distance.

**Effects**
- Summons Shiva, Ifrit and Ramuh built from the original data: morphing ground/mountain meshes, sprite animations, ice spikes that shatter with the exe's physics, storm, snow, crystals, debris and screen shake.
- Effect sprites are anchored to the combatant so they follow the moving camera.
- Caster auras: stacked, expanding light tubes with the original textures and sounds, for spells, limits, enemy skills and summons.

**Materia**
- Linked support materia (adjacent slot pairs): All, MP Turbo, HP/MP Absorb, Quadra Magic, Counter, Magic Counter, Final Attack, Sneak Attack, Added Cut, Steal as well, Elemental, Added Effect.
- Independent materia: Cover, HP<->MP swap, encounter rate, EXP/Gil Plus.
- Magic list with one row per materia and modifier tags (ALL, MPT...).
- HP and MP are capped when the equipment changes.

**Commands**
- Steal, Mug (formulas fixed), Sense (now shows elements and statuses), Throw, Coin (gil window), Morph, D.blow, Manipulate and Mime.
- Double commands W-Magic, W-Summon and W-Item.
- Attack commands 2x-Cut, 4x-Cut, Slash-All and Flash.
- E.Skill lists and casts the skills learned by the equipped Enemy Skill materia.

**Limits**
- Limit bar filling, flashing and reset on death; Limit command and menu; pink limit windows and messages; Aerith's and Red XIII's limits.
- Limit attack data found in ff7.exe and written by the kernel installer; non-physical limits read from the kernel data.
- Limit animations extracted from magic.lgp and added to the party model; limit aura.
- Multi-hit limits (Omnislash...) hit as many times as the data says, spread over the animation, at random enemies when flagged.
- Limit progression: kills are credited to characters and each level's first technique is learned from the kernel kill thresholds.

**Engine and scripting**
- `get_camera()` script binding for the formation camera; effect entities hidden from `/debug_entity`.
- Enemy bindings `get_morph`, `get_manip_count`, `get_manip_attack`; the enemy XML reads the manipulate attack list.
- `EntityModel` supports effect models.
- Test helpers: debug enemy HP and debug party setups.

### Field

- Fixed a crash (eals_1) when a dialog started with a character-name tag: `TextHandler::GetDialogText` now builds the text from all parts of the node.
- Decompiler: the check that stops the events of a line while it is off now also covers `on_near_once`.
- Debug text no longer scrolls wrongly: `DebugDraw` resets the world, view and projection matrices before drawing screen-space text and quads.

### World map

- No changes.

### Menu

- Minor change in the materia menu script to support the new battle materia.

### Installer

- Extracts battle camera scripts, effect camera scripts, morphing meshes and ice shard meshes from ff7.exe.
- Effect sprite frames written with the exact `.s` file layout.
- Item, armor and accessory throwable flags, attack additional effects, limit animation conversion and item status decoding fixes.
- Fixed fuzzy match problems.
- Fixed a data race in `InstallLog` that crashed the installer.
- Removed leftover movie-frame, audio player and scroll diagnostics from logging.

### Tests

- Added `TextHandler` text extraction tests (plain, character tag first, other tags) and a decompiler case for the events of a line that is off.
