# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Battalion 2004: a C / OpenGL (fixed pipeline) / GLUT game where the player is a giant monster destroying cities. Originally by Andrew Johnson (1994-96); the 2004 release by J. Alemany added GLUT, OpenAL, levels and TGA textures. Comments mix English and Spanish.

License (`README.txt`): non-commercial redistribution only, and modified versions may not be distributed without the author's consent.

## Branches

- `master` is the branch to work on.
- `dev` was merged into it on 2026-12-22, with the sound: "Remove sound" (`906d1c8`) is still in the history of `master`, but no longer has any effect.

## Build and run

Dependencies on Ubuntu: `freeglut3-dev`, `libglu1-mesa-dev`, and for sound `libopenal-dev` and `libalut-dev`.

```sh
make                          # with sound
make AUDIOLIB= AUDIODEF=      # without sound
make clean                    # removes the .o files, not the binary
```

- The code builds with the default C standard of GCC 15 (C23) and `-Wall` `-O2` without warnings: keep it that way, and declare new shared functions in `battalion.h`.
- The sources and headers are all in `src/`: the names of files below are relative to it. A new source goes in `NAMES` of the `Makefile`.
- The Makefile follows the headers (`.d` files) and the flags (`.flags`): no need for `make clean`.
- Both variants must keep building: guard every audio call outside `audio.c` with `#ifdef SOUND`.
- Compile options: `-DSOUND`, `-DSPANISHLANG` or `-DFRENCHLANG` (via `LANGUAGEDEF`: first language, instead of the one of the system), `-DWIN32`. `NETPLAY` is dead code (there is no `net.c`).

`./buildBattalion.sh` builds the Linux and the browser versions at the same time (`--linux` or `--web` for one of them).

`./build_website.sh` builds the site of `website/` with the game in it (`make site`), and checks that no file is missing.

`make web` builds the version for the browser in `web/`, with Emscripten and gl4es (see `INSTALL_WEB.md`). `tests/web/run.sh` then checks it in Chromium: run it after any change of `web.c` or of the page.

Run from the repository root:

```sh
./battalion
./battalion -f 1024x768:32    # full screen, GLUT game mode string
```

Sounds are always loaded from `battalion.data/` relative to the current directory. Other data can be relocated with `BATTALIONDATADIR`, and scores with `BATTALIONSCOREDIR` (default `~/.local/share/battalion/`, following `XDG_DATA_HOME`). A `battalion_hiscore` in the current directory (ignored by git) is only read, to initialize the user's file on the first run.

`tests/run.sh [scenario]` builds both variants with AddressSanitizer and plays the scenarios of `tests/scenarios/` on a virtual display (needs `xvfb`, or `BATTALION_TEST_DISPLAY`); it fails on any warning, memory error or wrong `check`. The commands are described in `tests/README.md`. `tests/balance.sh` compares the fourteen monsters with a simulated player (`tests/bot.h`): run it after changing a weapon, a speed or `woundOf()`. There is no linter. `IMPROVEMENTS.md` lists the planned work and `FEATURES.md` what is done: move a point from one to the other, with its number, when it is finished.

## Architecture

**Source files**: the state of the game is made of globals, defined in `main.c` and declared in `game.h`, which every file that plays the game includes. `main.c` starts the program and runs the main loop; `level.c` loads cities and starts games (difficulty, waves, boss); `world.c` runs one step (`doUpdate()`), projectiles, explosions and scenery; `tanks.c` the vehicles; `monsters.c` the computer's monsters; `scores.c`, `keys.c` and `view.c` (camera, interpolation, `doDrawing()`) the rest.

**Main loop (`main.c`)**: `id()`, the GLUT idle callback, runs `stepGame()` every 40 ms (`STEPTIME`) and draws with `doDisplay()` as often as the display allows. A step applies `keycontrol` (bitmask of held keys, set and cleared by the key callbacks), runs `autopilot()` for computer monsters, then `doUpdate()`. Speeds and timers are expressed in steps, so never change game state in drawing code.

**Interpolation**: `doDisplay()` calls `blendStep()`, which temporarily moves entities and view angles between the previous and the current step, then `restoreStep()`. `rememberStep()` saves the previous step. An entity created elsewhere must call `setMotion()`, and anything that teleports the world (new level, new game) must call `rememberStep()`. Counters such as `moveCount` are not interpolated.

**Modes**: the game starts in `DEMOMODE` (computer-played, also the menu). Keys 3-9, 0, `k` and `h` (in the menu) pick a monster and start `PLAYMODE`; the monster's death returns to demo mode. Razing the last city sets `victory`, which freezes the simulation behind the summary until a new game or a timeout. `updateDifficulty()` derives arrival rate, fire rate and accuracy from the elapsed time and the chosen `difficulty`.

**Coordinates**: the player's monster (`Googelon`, whichever type is chosen) always stays at the origin and the world scrolls around it (`globalxshift` / `globalzshift`). Rival monsters are in the `targets` list. Monster and view angles are in tenths of a degree (0-3600); use `BIG_DEG_TO_RAD`.

**State**: almost entirely globals at the top of `main.c`, declared in `game.h`. Entities are linked lists with a dummy head node (`tanklist`, `slaglist` for wrecks, `treelist`, `projectFlight`, `projectboom`, `targets`), so iterate from `->next`. Each frame, nearby or active entities are copied into fixed-size arrays (`allTanksOnPlane`, `allTreesOnPlane`) for drawing and collisions.

**"Tree" means any scenery**: `struct tree` covers trees, buildings, lakes and hills, distinguished by `type` and `treeshape`.

**Update code is split**: despite its name, `update.c` only holds beam/gun handling, monster parameters and helpers. Tanks, projectiles, explosions, trees and targets are updated in `tanks.c`, `world.c` and `monsters.c`.

**Rendering layers**: `gprim.c` (primitives) → `objects.c` (`make*()` functions returning display lists) → `graphics.c` (`makeObjects()` builds all the lists and loads textures once at startup; `draw*()` functions use them). `text.c` draws the HUD, menus and scores with the stroke font in `font.c`. Many objects have several variants by level of detail (`lod`, from -1 to 2).

Adding a building shape therefore touches `makebuildingN()` in `objects.c`, `makeObjects()` and `drawtrees()` in `graphics.c`, `buildingHeight()` in `update.c`, `buildingStrength()` in `city.c`, and the level files.

The shapes 42 to 48 and 52 to 57 (`landmarks.c`) and those after 57 are drawn there without any display list, as are the palm tree (tree shape 2) and the volcano (hill shape 20, whose slopes are added by `addScenery()`). A new city also needs its line in `battalion.skies`, `defenses[]` (`defense.c`) and `bosses[]` (`bosses.c`); a road tile of type 0 at the center would end its file.

Adding a monster touches its constant and `NUMMONSTERS` in `battalion.h`, the tables of `tuning.c`, `make*()` in `objects.c`, `draw*()` in `graphics.c`, `resetMonsterParameters()`, `hasBeam()` and `updateBeam()` in `update.c`, every `switch` on `monster` in `view.c`, `world.c`, `monsters.c`, `scores.c` and `keys.c`, `showName()`, scores and summary in `text.c`, `menuOrder[]` in `input.c`, its sheet (`order[]` and `reach[]` in `sheet.c`, texts `attack_`, `special_` and `tip_`), and its cry and steps in `audio.c`. In the score file, the scores of a new monster go at the end, so that older files can still be read.

**Campaign, survival and city of the day**: `gameMode` and `startCity` are the choices of the menu, `survivalGame` and `dailyGame` tell the mode of the current game. `daily.c` builds the city of the day from the date with its own random numbers: changing the order of the draws changes every city. Show the name of the city with `cityName()`. In a campaign, `bossGone()` brings the boss (a `MECHAG` with `strength > 0`) when the last building falls, and the city ends when it is gone. In survival mode `addWave()` ages the enemies through `danger()`, the city is loaded again when razed, and the scores go to `battalion_survival`. Record scores with `recordScore()`.

**Challenges (`challenge.c`)**: a new one needs a line in `enum challenges`, `missions[]` and `updateChallenge()`, `NUMCHALLENGES` and its two texts (`challenge_`, `rule_`), at the end because `challengesDone` keeps one bit for each. `challengeGame` turns off the medals, the scores and the save.

**Player's powers (`powers.c`)**: combos, special attacks, items. Their places are stored relative to the ground (local position minus `globalxshift`/`globalzshift`), so they do not have to be scrolled. `addScore()` feeds the combo and the gauge.

**Cranes (`crane.c`)**: in survival mode, `rememberRuin()` keeps what `hitTree()` destroys, and a crane (`CRANESHAPE`, one of `isDefense()`) becomes the building again, in the same `struct tree`. In the campaign, `rebuildCity()` puts some in a city which has already given a medal (`cityRemembers()`).

**Modifiers (`mods.c`)**: `modifiers` is the choice of the player, `modGame` the ones of the current game, which counts for nothing. What starts from a monster at some height must multiply it by `monsterSize()`, what hits a vehicle uses `vehicleSize()`, and `GRAVITY` is not a constant.

**Workshop (`workshop.c`)**: the monsters changed by the player (`builds[]`, `tints[]`: one number each, 0 = nothing changed), from their sheet. In a game, the bit `NUMMODS` of `modGame` tells that they are used: take the values of `Googelon` from `playerTuning()`, not from `monsterTuning()`. A new monster needs its lines in `settings[]` and in `choices[]` and `ranges[]` of `replay.c`.

**Ghost (`ghost.c`)**: the places of the best game of the city of the day, kept next to its scores (`battalion_daily_ghost`); `drawAMonster()` receives 2 instead of 1 for it.

**Helping hand (`hand.c`)**: `noteFailure()` counts the defeats in the same city; `offering` is one of the questions of `onHold()`, `helping` is the answer, for the current city.

**Falling buildings (`topple.c`)**: `hitTree()` gives them to `topple()` when they are tall (`tallHeight()`, in `climb.c`); the tree itself is gone, what falls is only drawn, until `crash()`.

**Slow motion (`slow.c`)**: `slowness()` makes the steps last longer in `id()`, nothing else changes; the test bench turns the setting `slowMotion` off.

**Shadows and reflections (`shade.c`)**: `drawShade()` draws again what is near, in the stencil buffer, just after the ground. Something new which stands on the ground goes in `drawSolids()`. The water is drawn there, by `drawLakes()`, when `shadeOn()`. The test bench turns `shadows` off, except where a scenario sets it.

**Replay (`replay.c`)**: a game is recorded as the calls of the players (`recordCall()` at the beginning of each function which they can call, `keycontrol` at each step) and played again from the same state. So: `rand()` is `gameRand()`, whose state is kept, and what is only drawn uses `drawRand()`; a static variable of the game must be reset when a game starts, or be kept in `struct choices`; a new function called by a key needs its `CALL`. `replaying()` guards what is written in the files. A replay which differs stops by itself (`replaybroken` in the test bench).

**Replay in a file (`film.c`)**: `writeFilm()` and `readFilm()` (`replay.c`) keep the state of the beginning as words of four bytes. What is read comes from anybody: a new value in `struct choices` needs its range, a new `CALL` which takes an index its limit in `goodEvent()`; change `FILMVERSION` with the rules of the game.

**Kraken (`kraken.c`)**: `updateTentacles()` finds its prey as the vines do, and takes the water near the prey as a starting point when it is out of reach; the places in `arms[]` are only drawn.

**Hydrax (`hydrax.c`)**: it flies when it walks (`dig` from 0 to 1, as Vermis); `flyOne()` moves its `height` and `bottom`, and `climbHeight()` and `footOf()` include `flyHeight()`. The places in `bolts[]` are only drawn. Mekagon flies there too, with `flyKey()`: its `burst` tells that the jets are on. The rivals of the computer do not use them.

**Kongar (`kongar.c`)**: `updatePound()` is its attack, `root` tells how much it stands up, `burst` that it wears the Glove (`gloveKey()`, called by `flyKey()`) and `dig` how far it is closed. The boulder and the rings are kept there.

**Morphax (`morphax.c`)**: `regrown` is its stage and `sprout` what it has eaten (or the time left in the cocoon). The butterfly is one of the `isDragon()` of `hydrax.c`. `sweep()` (`kongar.c`) hits all that is in front of a monster.

**Medusar (`medusar.c`)**: `updateShock()` is its attack; `takeControl()` frees a vehicle and puts it in `puppets[]`, which is in no list: it follows the player, and its shells belong to `Googelon`. It floats: `sinks()` leaves it above the water.

**Granitor (`granitor.c`)**: `hitTree()` leaves a rubble (`leaveRubble()`), which it picks up; the stones, for the player only, change `monsterSize()`, `height`, `width` and `woundOf()`. `resetGranitor()` gives its size back between two cities, `forgetGranitor()` is called when the monster has just been reset.

**Wrestling (`grip.c`, `parry.c`)**: `gripKey()` lifts a weakened rival; `updateParry()` sends the shells back at the beginning of a strike. The cannon and the dish which are torn off are in `melee.c`, the dive in `hydrax.c`.

**Shield, finishing move and fusion (`wall.c`, `finish.c`, `fusion.c`)**: the wall is one of the things held in `melee.c`; its shells are stopped by `updateWall()`, before `doUpdate()`, and the rays by `takeRay()`. `finishKey()` comes first in `grabOrThrow()`; `finishPose()` lays the boss down when it is drawn. The fusion starts in `tryJoint()`: `monsterSize()` includes `fusionSize()`, and `rideHeight()` raises the second monster as `hillHeight()` does.

**Mutations (`mutation.c`)**: eaten at the place of a power plant (`takeWaste()`), until the end of the city; they go through `woundOf()`, `speedFactor()` and `beamLength()`.

**Sequences (`signature.c`)**: `noteMove()` receives the three keys; a new monster needs its line in `blows[]` and its `blow` text.

**Character of the rivals (`temper.c`)**: the field `temper` of a rival, only in an ordinary game; `friends()` knows the allies.

**One hand (`onehand.c`)**: `helpHand()` presses the keys of `keycontrol` before they are recorded, so a replay does not know about it. What flashes multiplies its light by `flashLight()`, and what trembles takes `flashTime()`.

**Idle monsters (`idle.c`)**: drawn only, by `idlePose()` and `drawIdle()` in `drawAMonster()`; a new monster needs its line in `acts[]`.

**Return of the player (`recall.c`)**: `welcomeBack()` compares the setting `last_day` with today, once, when the program starts.

**Traces (`traces.c`)**: drawn only, places relative to the ground; a new monster needs a line in `feet[]`.

**Visual styles (`style.c`)**: `applyStyle()` works on the image once it is drawn, before the texts, with a small copy read from the screen; only blending functions of OpenGL 1.1, for Windows and gl4es.

**Free camera (`camera.c`)**: `swapFree()` adds the angles of the mouse to `xrot` and `yrot` around the drawing of an image, after `swapCamera()` of the replay; the game never sees them.

**Menu of the pause (`pause.c`)**: `pauseMenu()` tells when it is open; the options and the keys may be shown over a game, which then stays paused. `beginAgain()` ends the recording, then calls `continueGame()` or starts the same game.

**Leaving (`quit.c`, `xclose.c`)**: only `answer()` calls `exit()`; ask with `askQuit()`, which also offers the menu (`backToMenu()`) during a game. While `quitAsked` is set, `runStep()` does nothing. GLUT cannot refuse to close its window, so `xclose.c` takes the message of the cross away from Xlib (X11 only).

**Big wheel (`funfair.c`)**: what rolls once a building of shape `WHEELSHAPE` is destroyed. The sandstorms (`stormForce()`) are in `climate.c`; a new sky goes before `NUMSKIES`, in `skies[]`, in the table of `shade.c` and in the `sky_` texts, but the city of the day only draws those up to `SKYASH`.

**Glossary (`glossary.c`)**: the types of vehicles, then the special ones, then the bosses, with one bit each in `metOnes` (kept with the statistics): a new vehicle goes after the bosses, so that the files stay right, with its `glossattack_` and `glosstip_` texts.

**Special vehicles (`convoy.c`)**: the airship and the decoy truck are a `HELO` and a `LAUNCHER` whose field `kind` is set, like the boats; the false tanks are in no list. The armoured train is in `traffic.c`.

**General (`general.c`)**: `tacticNow()` gives the tactic from the city and the difficulty, so nothing is saved; it goes through `chooseVehicle()` and `arrivalTime`.

**Radio (`radio.c`)**: a new moment goes in `enum moment` and `happens()`, with its two `radio_` texts in the same order; no `rand()`.

**Photo mode (`photo.c`)**: the free camera of the replay, on a stopped game; it changes the sky with `setSky()` and gives it back, and its filters work on the pixels.

**Album (`album.c`)**: the captures and the moments (`noteMoment()`, small pictures in `album/`, the best of each kind for each city), sorted by the code of the city at the end of their names. A new kind goes in `enum moments` with its `moment_` text, in the same order. `readPng()` only reads what `writePng()` writes. `memories[]` keeps those of the last game, without any file, for the summary (`showMemory()`).

**Split screen (`split.c`)**: `drawWorld()` (`view.c`) is called once for each half, after `lookAt()`. What is drawn uses `seenTrees` (not `allTreesOnPlane`), and `eyeX`, `eyeZ` when it needs the middle of the image.

**Bosses (`bosses.c`)**: a boss is a `MECHAG` with a strength, and its field `boss` tells which one it really is (`bossOfCity()`): `moveBoss()`, `bossFires()`, `bossHit()` and `drawBoss()` replace the code of the vehicles. The three of the last cities are in `titans.c`, called when `isTitan()`.

**Two players (`duo.c`)**: the second player is an entry of `targets` whose `monster.human` is set; `driveSecond()` replaces its autopilot. Get it with `secondPlayer()`, which may be NULL. Every weapon must check `friends()` before it hurts a monster. `duoKey()` shares the keyboard; `players` is the choice of the menu, `duoGame` the mode of the current game. In the mode `ALLY` it is driven by the computer (`driveAlly()`): use `twoHumans()` for what depends on a second person.

**Joint attacks (`joint.c`)**: the second monster of a team has its own gauge (`feedPower()`) and special attack; `noteSpecial()` and `startSecondSpecial()` launched within a second start the big ring.

**Tutorial (`tutorial.c`)**: `enum hint` gives the order of the advice, which are the `hint_` texts (`%s` is the key, `|` a new line); `followed()` tells when the player has done what it says.

**Saved campaign (`savegame.c`)**: `saveGame()` is called at the beginning of each new city, `forgetSave()` when the game ends, `continueGame()` from the menu. There are three places, one file each: `current` is the one which is played. What must survive from one city to the next goes in the structure `save`; change `SAVEVERSION` when its format changes.

**Traffic (`traffic.c`)**: cars, passers-by and the train of the railway, which is placed by `findRailway()` where nothing is built. They use their own random numbers, so that they do not change the course of a game.

**Attacks of the body (`melee.c`)**: a pylon taken as a club and the tanks of gas which roll (`rolling[]`) are there too. the strike turns the drawing of the monster (`strikeAngle()`), not its head. What is grabbed is removed from its list; `forgetTank()` must be called before freeing a vehicle.

**Objectives (`objectives.c`)**: `startObjectives()` starts a city, `updateObjectives()` watches the time and the energy, `winMedal()` ends it. The best medals are kept with the settings.

**Evolution (`evolution.c`)**: after each city the player chooses an improvement (`choicesLeft` stops the simulation until then). The player's energy is limited by `maxEnergy()`, not `MAXLIFE`; `resetUpgrades()` starts a game.

**Alert (`alert.c`)**: `addScore()` calls `raiseAlert()`; the stars change the arrivals (`alertArrival()`) and which vehicles can come (`armyAge()`, instead of `danger()`, which still rules their accuracy and fire rate). Nothing changes in demo mode.

**Adaptation of the army (`army.c`)**: in play mode `chooseVehicle()` draws the type of the reinforcements from their usual shares, the losses and the habits of the player. `announce()` shows a few words on the screen.

**Vermis (`worm.c`)**: the worm digs when it walks (`dig` from 0 to 1) and `burst()` when it stops. Use `goesThrough()` for what blocks a monster, and `isHidden()` (under the ground or the water) before a weapon hurts one.

**Florax (`plant.c`)**: the plant takes root when it stands still (`root` from 0 to 1), which gives it energy and protects it (`plantWound()`); `updateVines()` chooses by itself what it hits in front of it, once every `VINETIME` steps. `growAgain()` saves it once per city, before `doUpdate()` lets it die.

**City editor (`editor.c`)**: the mode `GAMEOWN` plays the city drawn by the player, kept in `battalion_city` (then `battalion_city2` to `5`, chosen by `ownSlot`) next to the scores: a line with the sky (plus ten times the boss, in the order of `ownBosses[]`) and the name, then one letter for each cell: the letters of `items[]` must not change. The story is the line after the cells; `slotNow()` is the city played in the mode `GAMETOUR`. A city which came by a link (`receiveCity()`, coded by `cityToLink()` in `tools/web.js`) is in the slot `OWNCITIES`. The turrets and generators are only placed by `placeDefenses()`; `isExtra()` tells what is not counted. While `editing` is set (in `PLAYMODE`), `stepGame()` only calls `updateEditor()`, and the keys and the mouse go to `editorKey()` and `editorButton()`. `ownGame` turns off the scores, the medals, the statistics and the save. A new shape can be offered there with a line in `items[]` and its `item_` text.

**Scenarios (`scenario.c`)**: the objective, the time and the army of a city of the editor, as three numbers after `@` on the line which follows the story (empty if there is none), and after the second `&` of a link; `otherGoal()` tells when the last building does not end the city.

**Second special attack (`second.c`)**: `startSecond()` uses the same gauge as `startPower()`; `durations[]`, the `switch` of `updateSecond()` and `drawSecond()`, and the `second_` texts have one entry for each monster.

**Ground (`terrain.c`)**: `addCrater()` cuts the roads and slows the vehicles down. A bridge is a building of shape `BRIDGESHAPE` on which everybody walks, not counted in `buildingsToDestroy`; it is replaced by water in `updateTerrain()`, not while the scenery is updated.

**Lakes (`swim.c`)**: only the players enter the water (`canSwim()`). A boat is a `LAUNCHER` whose field `boat` is set; `isDiving()` hides the monster from every weapon.

**Military base (`base.c`)**: a building of shape `BASESHAPE`, placed by `placeBase()` where nothing is built; it is not counted in `buildingsToDestroy`. Most of the vehicles leave it.

**Climate (`climate.c`)**: what the sky of the city changes in the rules (speed on snow, sight at night, fires in the rain).

**Values of the monsters and vehicles (`tuning.c`)**: speed, turning rate, cost, energy, resistance and beam of each monster, and speed, range and strength of each vehicle. `battalion.monsters` and `battalion.vehicles` replace the tables of the file: change both together.

**Damage**: what the army or a debris takes from a monster goes through `woundOf()` (`update.c`), with the resistance of `monsterTuning()`.

**Look of the evolution (`growth.c`)**: drawn only; a new monster needs a line in `places[]`.

**Buildings (`city.c`)**: every weapon that hits a tree or a building must call `hitTree()`, never clear `intact` itself: big buildings need several hits (`buildingStrength()`), and show their `wounds`. Those of `explodes()` damage what is around, a few steps later.

**Heights (`floors.c`)**: `chooseFloors()` gives the field `floors` of a building (more, or fewer, than the usual number) from its place, without any random number; `floorsHeight()` is what it adds: take it for whatever depends on the height of a building (`tallHeight()`, `buildingWalls()`), without raising its bottom (the shells are tested between both, in `world.c`), and give `floors` to what draws a copy of it.

**Interiors (`inside.c`)**: drawn only, by `drawtrees()`, in the wall `opened` by the first hit (`openWall()`); the walls and the storeys come from `windows[]` of `lights.c`. The hole uses the bit 0x80 of the stencil buffer, so it is not drawn while `shade.c` uses it.

**Effects (`effects.c`)**: mini-map, smoke, camera shake, sky and weather. At night, `lights.c` draws the windows, headlights and fires over the darkness; a new building shape needs a line in its `windows[]`. Drawn only: they never change the game. They use the same ground-relative places.

**Keys and settings (`settings.c`)**: `translateKey()` turns the key chosen by the player into the original one, which is the only one the rest of the code knows. A new action goes in `enum action`, `bindings[]` and the `action_` lines of `language.h`, in the same order; a new menu key goes in `MENUKEYS`. A new setting goes in `settings[]`, followed by a call to `saveSettings()` where it changes; to put it on the options screen, add it to `enum option`, `options[]`, the `option_` texts and `optionText()`.

**Weak points (`weak.c`)**: what wounds a boss at a place must add `hitWeak()` to its damage; `weakBroken()` changes its weapons in `bosses.c` and `tanks.c`. A new boss needs its place in `touches()` and `weakPlace()`, and its `weak` and `weakdone` texts.

**Defense of the city (`defend.c`)**: in the mode `GAMEDEFEND`, `defendGame` is set: `autopilot()` drives `Googelon` in `PLAYMODE`, the keys move the cursor, and only `placeUnit()` brings vehicles. Test `defendGame && (mode == PLAYMODE)` in what is offered to the player who drives a monster. The wounds use `weakness[]` of this file, and the difficulty of the army is reversed. Check its balance with the bench command `commander`.

**Statistics and achievements (`stats.c`)**: `countStat()` adds to the totals of the player and to those of the current city (`cityStat()`), `achieve()` gives an achievement; both do nothing in demo mode. A new achievement goes in `enum achievement` before `NUMACHIEVEMENTS`, at the end because the file keeps one bit for each, with its two `ach_` texts in the same order. The file `battalion_stats` is next to the scores.

**Colors of the monster (`colors.c`)**: `beginColor()` mixes a color with all that is drawn until `endColor()`, by means of the fog. A new color goes at the end of `colors[]`, with `NUMCOLORS` and its two `color_` texts (name and condition).

**News between two cities (`tv.c`)**: `askRoad()` puts them on the air before the map. A new report needs a line in `subjects[]`, its case in `happened()`, and its two `tv_` texts (headline and comment), before the tickers. They use no `rand()`.

**Map of the campaign (`campaign.c`)**: after a city, `askRoad()` stops the simulation (`onHold()`) until `takeRoad()` loads the chosen one; `hardRoad` keeps the alert at two stars and doubles the points of the city. The scenarios take the easy road by themselves, unless they say `roads 1`.

**Turrets and shields (`defense.c`)**: `defenses[]` gives their number for each city. They are buildings (`TURRETSHAPE`, `GENERATORSHAPE`) not counted in `buildingsToDestroy`; `isDefense()` tells them apart. `hitTree()` asks `shieldStops()`, and what looks for a building to attack must skip those which are `isShielded()`.

**Fires (`blaze.c`)**: `hitTree()` calls `catchFire()`; a fire burns its neighbours through `hitTree()` too, with its own random numbers. The flames of `fires[]` are something else: those of the weapons.

**Electricity (`power.c`)**: a building of shape `POWERSHAPE`, one of those of `isDefense()`; when it falls, `hasPower()` is false around it: ask it for what is lit or armed.

**Vibrations (`feel.c`)**: `feelShock()` is the only door to the motor of the gamepad (evdev on Linux, `vibratePage()` in the page); nothing on Windows.

**Robot of the army (`robot.c`)**: `placeRobot()` puts its yard (`SITESHAPE`, one of `isDefense()`), `updateRobot()` the work; the robot is a `MECHAG` whose `kind` is `ROBOT`. The special vehicles from `ROBOT` are drawn by `drawSpecialModel()` (`convoy.c`); a new one needs its type in `typeOfSpecial()` and its line in the glossary, in the same order.

**Traps (`traps.c`)**: placed by `placeTraps()` from the city, without `rand()`; `inPit()` stops the monster as `underNet()` does, and `pitDepth()` lowers its drawing.

**Squad (`squad.c`)**: the vehicles which help the others (`GUARD`, `MECHANIC`, `SPOTTER`, without any weapon). `guardSaves()` is asked in `updateTanks()` just before a vehicle dies; `lightAccuracy()` multiplies the accuracy of the shots.

**General in person (`chief.c`)**: the vehicle `COMMANDER`; `chiefAway()` is what stays from the previous city (kept in the save), and `tacticNow()` is then -1.

**Climbing (`climb.c`)**: `tallHeight()` gives the towers, `roofHeight()` the roofs on which Kongar can also climb (a new building shape needs its height there). `updateClimb()` moves the world so that the monster follows the tower, and raises `Googelon.height` and `bottom`. What starts from a monster (beam, shells) must add `footOf()`; what is drawn, `climbHeight()`.

**Hills (`hills.c`)**: `updateHills()` raises the monsters of `climbsHills()` with their fields `hill`, `height` and `bottom`; its slopes must stay those of `drawHills()`. `climbHeight()` and `footOf()` include `hillHeight()`. `updateRunUp()` gives the player a run-up downhill (`slopeSpeed()`), whose hits go through `sweep()`.

**Slides (`slide.c`)**: `strike()` (`melee.c`) calls `startSlide()`, which sends the rocks, or the snow, of the nearest hill (`isHill()`).

**Posted vehicles (`perch.c`)**: `placePerched()` puts them on the hills, their field `perched` keeps `updateTanks()` from moving them, and `throwDown()` brings them down.

**Mountain (`mountain.c`)**: `placeMountain()` puts it over the railway of the cities of `inCity()`. `mountainHeight()` is the ground (added by `groundHeight()` in `hills.c`), `cliffStops()` holds those who walk up, and the invisible `CRAGSHAPE` stop the others: what looks at the scenery must not take them for hills (`isHill()`, `walkedOn()`).

**Missile (`missile.c`)**: at five stars, a radar (a building of shape `RADARSHAPE`, one of those of `isDefense()`) must be destroyed before `strikeGround()`.

**Egg (`egg.c`)**: the egg and the little monster are neither in `targets` nor in a list. `updateTanks()` asks `eggHunted()`, which gives a false `monsterInfo` to aim at; `takeShots()` counts the shells. Its energy is kept in `saved`.

**Missions (`missions.c`)**: a new one needs a line in its `enum`, in `seconds[]`, in `progress()` and in the `mission_` texts, in the same order.

**Other modes (`modes.c`)**: the modes from `FIRSTSPECIAL` set `specialGame`, which turns off the scores, the medals, the save, the statistics, the missions, the disasters and the boss; `withoutArmy()` tells whether vehicles come. A new one goes at the end of `enum gamemode`, with its text after those of the modes.

**Golf (`golf.c`)**: one of `modes.c`; every attack of the player must call `golfStroke()` where it starts. The records are kept by `writeTime()`, after the times of the cities. `endsItself()` tells the modes where the last building does not end the city.

**Race (`race.c`)**: one of `modes.c`; `planRace()` places the gates from the city, without any random number, so that the ghost and the record of a city stay right.

**King of the hill (`summit.c`)**: one of `modes.c`; the mound is only drawn, its height is added by `groundHeight()` (`hills.c`), for all the monsters. `comesBack()` tells the modes where a dead monster comes back.

**Story (`story.c`, `pages.c`)**: one of `modes.c`, with the general, the traps and the robot of a campaign (`storyOn()`). A chapter is a line of `chapters[]` and its four texts (`storyname`, `storyfirst`, `storysecond`, `storyradio`), in the same order. A screen which stops the game goes through `pages.c`: `pageWaits()` holds it, and only `takePage()` (recorded) leaves it.

**Tournament (`tourney.c`)**: `arenaGame` is set too, and `updateArena()` asks `tourneyGoesOn()` at the end of a match. `picked` holds the monsters of the players, four bits for each, so that a replay finds them again. The records of the modes are places of one file: `writeTime()` tells which are taken, and `MAXCITIES` must grow with the next one.

**Training (`train.c`)**: one of `modes.c`; the damage is what changes between two steps in the targets of `places[]`. A move to master is a line of `enum drill`, of `wanted[]` and a `drill` text, and calls `noteDrill()`.

**Hide and seek (`hide.c`)**: one of `modes.c`, on top of `defend.c` (`defendGame` is set): `hiding()` changes what the cursor does. The disguise is a building of the scenery kept at the place of the monster, `isDisguise()`; the image stays on the district, so what is drawn must use `eyeX` and `eyeZ`.

**Expedition (`trek.c`)**: one of `modes.c`; `trekGoesOn()` draws the two roads with `rand()`, `roadCity()` and `takeRoad()` (`campaign.c`) use them instead of the ones of the campaign.

**Genes (`gene.c`)**: `genes` is how many are known, `gene` the one of the menu; `has()` is only true in an expedition.

**Army campaign (`war.c`)**: `warGame` is set with `defendGame`, whose code it uses; `warGoesOn()` loads the next city. Its researches are chosen on the screen of the improvements: `chooseUpgrade()` writes in `research[]` instead of `upgrades[]`.

**Arena (`arena.c`)**: in the mode `GAMEARENA`, `arenaGame` is set and `duoGame` is `DUEL` or `VERSUS`, where `driveFoe()` plays the opponent. `updateArena()` counts the rounds; `loadLevel()` is called again for each of them.

**Disasters (`disaster.c`)**: `planDisaster()` draws the moment and the kind when a city is loaded, with its own random numbers (seeded once by the program, except in the city of the day).

**Volcano (`volcano.c`)**: `startEruption()` wakes it up; its rocks and its lava hurt everybody, with their own random numbers. The flows go on from those of the slopes, drawn in `landmarks.c`.

**Evacuation (`evacuate.c`)**: at two stars, buses and a helicopter, with their own random numbers like the traffic; `calmAlert()` when they leave.

**Dam (`dam.c`)**: five buildings of shape `DAMSHAPE` (one of `isDefense()`) in front of a lake; `damBreaks()` starts the wave, which goes along z, and `leaveRiver()` adds the water at the end.

**Monuments (`monuments.c`)**: one in each city, one of `isDefense()`; `hitTree()` calls `monumentFalls()`, and what lasts is in `updateMonuments()`.

**Salvos (`salvo.c`)**: `missileKey()` launches the missiles of a player's Mekagon; the one of the computer launches them with its beam, by `updateMissiles()`. Any `PROJTECHS` of a Mekagon is drawn by `drawRocket()`. Not to be confused with `missile.c`.

**Metro (`metro.c`)**: `placeMetro()` finds the line in the roads of the cities of `metroCity()`; its cells are kept there, because `cutRoads()` moves the pieces of road away. `drawMetroGround()` is drawn without the depth, with the craters.

**Airport (`airport.c`)**: in the cities of `airportCities()` (`tuning.c`), a strip where nothing is built, kept free by `freePlace()`; one airliner, with its own random numbers. `TOWERSHAPE` is one of `isDefense()`; `airShare()` makes the planes of the army rarer.

**Sea bottom (`sea.c`)**: what follows the sky (`underSea()`: speeds, no fire, submarines instead of aircraft) also works in a city of the editor; the domes are only in `SEACITY`, at the places of `DOMES` in `tools/makeCity.py`. `domeStops()` is asked by `hitTree()`, `glassStops()` holds those who walk.

**Tides (`tide.c`)**: only in `TIDECITY` and `MEGACITY`, which has all the infrastructures: add there each new one. `placeTides()` adds the pieces of water of the shore, whose type changes between 2 and `DRYLAKE`: what blocks somebody must not count the dry ones. The freighter, the containers and the submarine (a boat whose `kind` is `SUBMARINE`, `isUnder()` when nothing can hit it) are there too.

**Skyscrapers (`sky.c`)**: two `SKYSHAPE` on the same line are linked, nothing is stored; `walkAcross()` (`climb.c`) takes the monster from a roof to the next one.

**Cows (`herd.c`)**: drawn like the traffic, with their own random numbers. `grab()` can take one, and `eatHeld()` (`melee.c`) eats what is held.

**Cry (`roar.c`)**: the field `dazed` of a vehicle stops its movements and its shots; `frightened()` doubles the distance from which the inhabitants run away.

**Wounds (`hurt.c`)**: drawn only, from the energy; a new monster needs a line in `pieceColor()`.

**Dodge (`dodge.c`)**: `startDodge()` moves the monster aside for a few steps, before `doUpdate()`; `dodgeWound()` protects it meanwhile. The place 1 is the one of the second player.

**Rage (`rage.c`)**: once per city, under 15 of energy; it goes through `speedFactor()`, `woundOf()`, `hitTree()` and `hitTank()`.

**Beams which meet (`clash.c`)**: `updateClash()` runs before `doUpdate()` and holds both monsters while they push each other; `clashPush()` must be called by whatever presses the fire key. `beamOf()` gives the length of a beam, instead of `beamLength()`. `provoke()` makes a rival answer.

**Mouse and gamepad (`input.c`)**: they set the same bits of `keycontrol` and call the same functions as the keys. `clickMenu()` knows the places of the texts of `doOptions()`: change both together. The list of the monsters is in `showMonsters()`, the one on its right in `showPreview()` (`sheet.c`).

**Browser (`web.c`)**: compiled only by `make web`. It holds the functions of GLU, GLUT and ALUT which Emscripten lacks (ALUT is declared in `tools/web/AL/alut.h`): a new one used by the game must be added there. The main loop is `id()` called by the browser, so nothing may wait or call `exit()`; guard what differs with `#ifdef __EMSCRIPTEN__`. The page is `tools/web.html`; `tools/web.js` keeps the home directory in IndexedDB, by itself, whenever a file is written. The fingers (`touchPad` in the page) are read by `readPad()` as a gamepad, in the order of `enum pad` (`input.c`); `driveState()` tells when to show them. `tools/web/sw.js` keeps the files for the days without connection: a new file of the page goes in its list and in `WEBPAGE` (`Makefile`). The functions of `tools/web.js` which only the page calls must be put in `window` at its end, or the compiler removes them; a new directory of saved files goes in `saveDirs`. The music is turned into MP3 files by `make web` and back into WAV files by the page: a new one goes in `musicFiles` (`tools/web.js`) and in the list of `sw.js`. No comma outside parentheses in `EM_ASM`.

**Audio (`audio.c`)**: OpenAL source 0 is the player's monster, sources 1 to 4 the music, and the rest a pool obtained with `getFreeSource()`. Two loops (`calm`, `tense`) take the place of the music of the game little by little: `mood.c` decides how much, `setMood()` mixes them. The theme of the monster (`theme_`, in the order of the monsters) begins with `tense` and lasts as long: a new monster needs its own in `THEMES` (`tools/makeSounds.py`), `soundFiles[]`, `tools/web.js` and `sw.js`. Buffer indices must match the sound constants in `battalion.h`; music starts at `MUSIC_OFFSET`, after the cries (`CRY` + monster). The files are listed in `soundFiles[]`; `tools/makeSounds.py` synthesizes those which are not from the original game.

**Text**: user-visible strings live in `language.h`, one line per text with its Spanish, French and English versions; `T(name)` gives the one of the current `language`. Accented letters are Latin-1 octal escapes, and `font.c` defines their glyphs.

## Levels

`battalion.data/data/battalion.levels` holds the number of levels, then one name per line (no spaces: read with `%s`). `loadLevel(n)` reads `roadNN.data`, `treeNN.data` and `tankNN.data`, with `NN` starting at `00`. The versions without a number are not loaded.

Each file is a list of numeric rows ended by a row of zeros; everything after that is ignored and documents the format and type codes. `battalion.skies` gives the hour and weather of each city. `tools/makeCity.py` generates city files.

A level is won when every `type 1` entry (building) in the tree file is destroyed (then the boss, in a campaign).
