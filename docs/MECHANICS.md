# Ultima VII: the game's mechanics, read from its source

This is how *Ultima VII: The Black Gate* (Origin, 1992) actually works: the clock, the attributes,
training, real-time combat and its AI, the 72 spells, money and food, Britannia and its moongates,
the dungeons, the NPCs and their schedules, crime, the party, death, the random numbers and the
end of the game. A last part says what *Serpent Isle* (1993) changes. It is read from the
decompilation at `C:\Users\karl9\Downloads\Claude\Ultima7_Decomp\decompiled\`:

- **The Black Gate engine** (`Black Gate/U7/`: `main/`, `main/combat/`, `main/schedule/`,
  `common/`, `inter/`, `zevent/`, `include/`). The C was recovered with AI help and recompiles
  byte for byte under Borland C++ 2.0, so **the logic is exact but the function names are
  inferred**. The launcher (`Black Gate/ultima7/`), menu (`Black Gate/mainmenu/`) and endgame
  (`Black Gate/endgame/`) executables are decompiled beside it and are cited where they matter.
- **The Black Gate usecode** (`Black Gate/U7/usecode/*.use`, 688 routines plus `usecode.uh`, which
  names the flags, shapes and constants). Usecode is the game's script language: spells,
  conversations, trainers, shops, healers, item use and the plot all live there.
- **Serpent Isle**: the engine in `Serpent Isle/si/` and its usecode in `Serpent Isle/si/usecode/`,
  used for section 16 only.
- **The games' own data files**, read from the GOG installs' `STATIC` folders (`C:/GOG Games/Ultima 7/STATIC/`
  and `C:/GOG Games/Ultima 7 - Serpent Isle/STATIC/`; the initial state only, no mods, patches or saves):
  WEAPONS, AMMO, ARMOR, MONSTERS, READY, EQUIP and WGTVOL tables, TFA, TEXT.FLX (names) and
  INITGAME.DAT (the initial NPCs and the map's movable objects and eggs). They were decoded with the
  record layouts the engine code itself uses. The decompiled usecode is the shipped one: the
  sha256 of each install's `STATIC/USECODE` equals the `expect_sha256` in the decompilation's
  `usecode/project.u7p` (BG `49a3fcaf…0a8576`, SI `87a86e47…7026c4`), so every fee, price and formula
  quoted from usecode is what the installed game runs.

Not from the manual, wikis or memory of the game: where those disagree, this is what the program does.
A secondary source, `u7-vs-exult-detailed-findings.md` (a comparison of the original engine with
Exult), was used as a map of where things live; everything taken from it was checked against the
decompilation, and the places where it is wrong are listed in 18.3.

**Conventions**

- **Citations.** `BG:U7/main/file.c:Function` is Black Gate engine C (paths below `Black Gate/`);
  `BG:usecode/NAME.use:Routine` is Black Gate usecode; `SI:si/...` is Serpent Isle. Inside a
  paragraph the path is sometimes shortened once named.
- **Marks.** **(inferred)** marks a conclusion drawn from how several pieces of code interact,
  or from names and text, rather than read from one routine. **[data: STATIC/FILE]** marks a value
  read from that data file, decoded with the layouts of `BG:U7/main/combat/weapons.h`, `ammo.h`,
  `monsters.h`, `ready.h`, `BG:U7/main/combat/damage.c` (ArmorRecord), `randstat.c` (EQUIP),
  `BG:U7/common/weight.c`, `BG:U7/common/itemovr2.c:LoadNpcs` (NPC.DAT),
  `BG:U7/common/itemovr1.c:ReadItemRecord` and `BG:U7/common/loadreg.c:LoadRegion` (the U7IREG
  region files) and `BG:U7/main/trigger.h:EggRecord`. A bare **[data]** marks something still
  unresolved.
  **[map]** marks a rule taken from the findings file's own citation into the decompilation, where
  the routine was located but not re-read line by line.
- **Usecode argument order.** The decompiler prints an intrinsic's arguments last-first: in
  `ChangeNPCStat_i(delta, stat, npc)` the engine receives `npc` first
  (`BG:U7/inter/uccomm1.c:UC_SetNpcProp`). The text below always says which argument is which.
- **Random numbers** (section 12 has the generator):
  - `rand(n)` = `GenerateRandomIntegerInRange(n)`, a value 0..n-1 (0 when n = 0)
    (`BG:U7/common/random.asm:_GenerateRandomIntegerInRange`).
  - `RandomBetween(lo, hi)` = `rand(hi-lo+1)+lo`, or `hi` when hi < lo, so `RandomBetween(1,0)` = 0
    (`BG:U7/common/random.h`).
  - `RollChance(n)` is true when `rand(n) == 0`: "1 in n".
  - In usecode, printed `rndRange(A, B)` is uniform over **B..A inclusive**
    (`BG:U7/inter/uccomm8.c:UC_DieRoll`); `Random(n)` is 1..n (`UC_Random`).
  - `RollToWin(att, def)`: roll r = 1..30; r = 1 always fails, r = 30 always succeeds, otherwise
    success when `r + att - def >= 15` (`BG:U7/main/combat/damage.c:RollToWin`). With
    d = att − def the chance is exactly **clamp(16 + d, 1, 29) / 30**: each point of difference is
    worth 1/30, pinned between 1/30 and 29/30.
- **Time.** A *tick* is 1/25 of a game minute: 25 ticks a minute, 1500 an hour, 36000 a day
  (`BG:U7/main/gtimer.h`). The clock advances one tick per *step* of the main loop (1.3). "Per
  tick" chances in this document are per step.
- **Integer arithmetic** is C: signed 16-bit unless stated, division truncates toward zero. In
  usecode, division by zero gives 32767 (`BG:U7/inter/uclist.c`, OP_DIVIDE).
- **Names.** *Avatar* is the player character; *party* the Avatar plus companions; *NPC* any
  creature with an NPC record (townsfolk and monsters alike); *slot* an equipment slot.

Contents: [1 Overview](#1-overview--core-game-loop) · [2 Creation & attributes](#2-character-creation--attributes) ·
[3 Progression](#3-progression) · [4 Combat](#4-combat) · [5 Magic](#5-magic) ·
[6 Inventory & economy](#6-inventory-equipment--economy) · [7 World & travel](#7-world-structure--travel) ·
[8 Dungeons](#8-dungeons) · [9 NPCs](#9-npcs--conversation) · [10 Party](#10-party) ·
[11 Survival](#11-survival-food-hp-healing-status-death--resurrection) · [12 RNG](#12-random-number-generation) ·
[13 Quest & endgame](#13-quest-structure--endgame) · [14 Commands](#14-commands) ·
[15 Bugs & quirks](#15-notable-bugs-quirks--dead-code) · [16 Serpent Isle](#16-serpent-isle-what-changes) ·
[17 Changes since Martian Dreams](#17-changes-since-martian-dreams) ·
[18 Open questions](#18-open-questions--unverified)

---

## At a glance

Things the code does that a player would not expect:

- **Game time is counted in main-loop steps, not seconds.** One step is one tick (2.4 game seconds);
  the Black Gate engine has no frame limiter, so its day runs faster on a faster PC. Serpent Isle
  caps the loop at 10 steps a second (1.3, 16.1).
- **When the Avatar runs, the world waits.** A right-click far from the Avatar queues 2 or 3 steps;
  until they are taken, no other NPC moves, fights or follows its schedule, though the clock ticks
  (1.4).
- **Every experience award is halved**, and a level is worth exactly **3 training points**:
  no hit points, no attributes. Maximum hit points *are* Strength. A level is
  `1 + the number of halvings of exp/100`, so the levels sit at 100, 200, 400, 800 ... experience,
  up to level 15 (3.1).
- **Training with exactly the trainer's fee in hand skips the training-point check**, and the
  training points then wrap from 0 to 255 (3.4, 15).
- **Combat experience is given only for knocking a foe out or killing it in one blow**, never for
  wounding, and finishing off an unconscious foe gives nothing (4.13).
- **Only the Avatar casts spells** and only the Avatar's mana regenerates usefully; a companion's
  Magic stat is shown as "n/a". Mana cost equals the circle; the Avatar's level must be at least
  the circle. There is **no failure roll**: a spell fails only in "sparkle" weather or on a bad
  target, after the reagents and mana are spent (5.2).
- **The ether disruption is only talk.** After the Tetrahedron falls, mages say magic is unreliable,
  but nothing in the casting code or the spells tests it. The only magic-off switch is the
  "sparkle" weather set by certain map eggs (5.6).
- **Casting from a readied spellbook in combat wastes most spells**: the spell runs with the
  "combat" event, which only six spells understand, after the mana and reagents are taken (5.7).
- **Status effects wear off by chance every tick, with no fixed duration**: curse, charm,
  protection, invisibility, Might 5/1000 a tick (mean 8 game minutes), sleep and paralysis
  10/1000 (4 minutes), poison only 5/10000 (80 minutes) (11.3).
- **No spell works inside the three generators**: a never-ending sparkle-weather egg sits at each
  arrival point (5.6). **Ghosts are immune to normal damage**, so only magic, fire or lightning
  weapons hurt them (4.4, 4.15).
- **Light is cosmetic in the Black Gate.** Torches and darkness change only the palette; no rule
  in combat, theft or AI reads the light level (1.7, 8.1).
- **Theft is never reported in a dungeon**, and only neutral, sentient NPCs within 20 tiles with
  line of fire are witnesses. A theft nobody sees makes a companion scold you, and once in 8
  times Dupre, Shamino or Iolo walks out (9.6).
- **Dying is free.** After the Trinsic gate is open the Avatar wakes in the Paws shelter with every
  item, full health and mana, and dead companions within 40 tiles are raised too. Die before the
  gate opens and the game deletes the save directory and restarts from the intro (11.6).
- **Mordra resurrects for free** every body within 25 tiles the moment you greet her; a healer's
  resurrection takes the *nearest* body, not necessarily your friend's (11.6).
- **Armageddon kills every NPC in the world except Lord British and Batlin**, and after it no egg
  ever hatches again and no guard ever comes (5.3).
- **Failing the Book of Fellowship quiz (the copy protection) turns the whole game into "Oink"**:
  every NPC but Batlin talks nonsense and every engine string becomes "Oink" (9.5).
- **The game is won by using Rudyom's wand on the Black Gate** once no Batlin is within 80 tiles
  and no energy beam within 12 of the wand. **Stepping onto the Gate instead loses**: the Black Gate
  object is itself an egg that runs the losing end when the Avatar walks into it (13.4).

---

## 1. Overview & core game loop

### 1.1 Programs

`ULTIMA7.COM` is a launcher (`BG:ultima7/ULTIMA7.ASM:Dispatch`) that runs `mainmenu.exe`,
`u7.exe` (the game), `endgame.exe` and the credits by exit code. `u7.exe` refuses to start
without the launcher's `p` argument ("Run ULTIMA7 to play Ultima VII.")
(`BG:U7/main/preload.c:ParseCommandLine`).

| Exit code from u7.exe | Launcher action | Cause |
|---|---|---|
| 3 | rerun u7.exe (new game) | the menu's New Game; `RestartGame_i` (the Avatar's death before the Trinsic gate, 11.6) |
| 4 | run `endgame.exe` (the winning movie) | `playEndgame(true)` (13.4) |
| 9 | run `mainmenu l` ("The End" text only) | `playEndgame(false)`: the Avatar steps onto the Black Gate (13.4) |

(`BG:U7/main/main.c:MainGameLoop`, `BG:U7/main/init.c:EndGame`, `ExitForEndgame`, `QuitToDos`.)

### 1.2 The step

The whole game runs in one loop, `BG:U7/main/main.c:MainGameLoop`, which calls `RunGameStep` until
the player quits or a restart or ending is requested. One step does, in order
(`BG:U7/main/main.c:RunGameStep`):

1. Continue speech and the Avatar's autoroute (the walk started by a right double-click, 14).
2. `UpdatePartyFollow`: companions keep formation (10.3).
3. `UpdateNPCStatus` (11.2, 11.3), **if the clock is on an hour boundary or the Avatar has no
   queued steps**.
4. `RunActionQueue`: run every queued item script whose time has come (1.5).
5. `UpdateNPCs`: every 15 game minutes `UpdateNpcSchedules` (9.3); then, **unless the Avatar is in
   the middle of a multi-step move**, `UpdateCombatNPCs`, which runs every active NPC's schedule
   and every combatant's turn (4.2) (`BG:U7/main/combat/attack.c:UpdateNPCs`).
6. Draw the world, unless steps are queued or time is being advanced.
7. `GameTime.tick()` (1.3).
8. Read one key or mouse event and act on it (`PollAndProcessKey`, 14), or, if usecode asked for
   it, advance time (1.9).

There are no turns: everybody acts in the same loop, at a pace set by their schedules and, in combat,
by Dexterity (4.2).

### 1.3 The clock

- **Units.** 25 ticks a minute, 1500 an hour, 36000 a day (`BG:U7/main/gtimer.h`).
- **Advance.** `GameTimer::tick` adds `rate` ticks a step, unless `hold > 0`, in which case it
  counts `hold` down instead (Time Stop, 5.3) (`BG:U7/main/gtimer.c:GameTimer::tick`).
- **Rate.** `rate` is 1 (`GameTimer GameTime(6, 1)`); only the cheat menu changes it, 1..25
  (`BG:U7/main/cheat.c`, keys = and −). So **one step = one tick = 2.4 game seconds**.
- **Start.** A new game starts at 06:00 on day 0 (`GameTime(6, 1)`, `GameTimer::init`).
- **Calendar.** `getDay() = days % 7` (a 7-day week), `getMonth() = days/28 % 13`,
  `getYear() = days/364`: 13 months of 28 days, 364 days a year (`GameTimer::getDay`, `getDate`).
  (Ultima VI used 28-day months too, but a 336-day year.)
- **Real time.** Black Gate has no frame limiter: `speed.c` only measures the frame rate and never
  uses it (`BG:U7/main/speed.c:MeasureFrameRate`). The only brake is waiting for the vertical
  retrace when a frame is copied, so **the game day is as long as the PC is slow**. Players confirm
  this: the original's speed varies with the machine and is erratic.
  Serpent Isle adds a limiter (16.1).
- **Frozen time.** `RunGameStep` is not called while a conversation, gump (inventory, stats,
  spellbook), dialog or book is open, so **the clock and every NPC stop there**
  **[map: palette/palfade.c]**. Those loops still update the palette every ~0.25 s, which is why a
  light spell drains while you read (5.3).
- **Night** for game rules is `hour < 5 || hour > 20` (`BG:U7/main/gtimer.c:IsNight`); "day" for
  lamplighters is `hour > 4 && hour < 21` (`gtimer.h:IsDaytime`). The usecode time
  `GetTime()` is `hour / 3`, a 3-hour period 0..7 (`BG:U7/inter/uccomm12.c:UC_GetTime`); NPC
  schedules use the same periods (9.3).

### 1.4 Moving the Avatar, and the frozen world

`ProcessKey` (`BG:U7/main/mainctrl.c:ProcessKey`) turns input into queued steps:

| Input | Steps queued |
|---|---|
| Right mouse button held | 1, 2 or 3, by how far the pointer is from the Avatar: 3 outside the box (10..310, ..190), 2 outside the inner box, else 1. **In combat, or while battle music plays, 3 becomes 2** (`BG:U7/zevent/u7point.c:GetArrowLength`) |
| Keypad Home..PgDn | 1 |
| Number keys 1..9 | 3 |

Each step calls `StepAvatar` (or `SteerVehicle` on a ship or carpet, 7.3) and the queue counts down.
**While steps remain queued, step 5 of 1.2 skips `UpdateCombatNPCs`**, so no NPC acts on the
intermediate steps of a run, while the clock still ticks (`BG:U7/main/main.c:RunGameStep`,
`BG:U7/main/combat/attack.c:UpdateNPCs`). Running three steps at a time therefore covers ground
three times as fast relative to everyone else, and is why running is disabled in combat
**(inferred)**. Any step also drops the Avatar's combat target (`RemoveFromCombat`).

### 1.5 The action queue (the event queue)

Animations, delayed spell effects, barks, schedules' sub-steps and egg triggers are *scripts*: byte
strings of opcodes (frame changes, waits, usecode calls, "wait until the Avatar is near",
"hatch", ...) attached to an item and run by `RunActionQueue` (`BG:U7/main/actqueue.c`,
`BG:U7/main/action.c:Action::execute`). Usecode posts them with `PostInFuture(n)`, which fires after
n+1 queue ticks (`BG:U7/inter/uccomm9.c:UC_PostInFuture`), so spell delays such as "after 6 ticks"
in section 5 are game ticks. While the clock is held (Time Stop), actions of non-party NPCs do not
run (`BG:U7/main/action.c:Action::canRun`).

### 1.6 Periodic updates

| Period | What runs | Citation |
|---|---|---|
| every step | status wear-off rolls, poison, hunger effects, contact hazards (10 % per step), KO recovery | `BG:U7/main/itable.c:UpdateNPCStatus` |
| every step (not during a run) | NPC schedules and combat turns | `BG:U7/main/combat/attack.c:UpdateCombatNPCs` |
| every 15 game minutes (`ticks % 375 == 0`, clock running) | schedule changes, stray-NPC recall | `attack.c:UpdateNPCs` → `BG:U7/main/appts.c:UpdateNpcSchedules` |
| every hour (`ticks % 1500 == 0`) | HP and mana regeneration, food −1 | `itable.c:UpdateNPCStatus` |
| each 3-hour period | which schedule entry applies | `BG:U7/common/sche.c` |

### 1.7 Day, night and light

The world is lit by whole-screen palette swaps; there is no per-tile lighting
(`BG:U7/main/palette/worldpal.c:ScreenPalette::update`).

- **Priority:** fades and flashes; the Avatar invisible (Invisible palette overrides all); a light
  spell; carried or nearby light sources; a dungeon (Night); otherwise the weather (daytime only)
  and the hour.
- **Hour:** 21:00–04:59 Night; 05:00 Dawn/Dusk; 06:00–19:59 Day; 20:00 Dusk. Each change creeps
  over 60 steps of one per game minute, starting on the hour: night→dawn 05–06, dawn→day 06–07,
  day→dusk 20–21, dusk→night 21–22 (`worldpal.c:update`).
- **Light sources** count only at night (`IsNight()`) or in a dungeon (`setLightLevel`). Every
  *drawn* light-flagged item adds `strength × max(0, 75 − 3|dy| − 2|dx|)` (tiles from the Avatar),
  and any drawn NPC with a lit item in its hand slots adds its light; the total `>> 5` is the level
  (`BG:U7/common/mapview.c`, `BG:U7/main/wihh.c:GetLightStrength`). Level 1..6 = Candle palette,
  7..19 Single light, 20+ Many lights; 0 = darkness. Strengths: torch 701 = 5, lamp 526 and
  campfire 825 = 7, firepit = frame × 2, light source 338 by frame (1..5), fire sword 551 /
  firedoom staff 553 / flaming oil 782 = 5, everything else with the light flag = 1 **[map]**.
- **Light spells** set a counter (5.3) that counts down only while its palette shows, i.e. only in
  the dark (`worldpal.c:updateLight`).
- **What light does:** nothing but the palette. No combat, theft, AI or schedule rule in the Black
  Gate engine reads the light level **(inferred from the absence of any reader; the findings map
  found the only mechanical use of darkness in Serpent Isle's goblin village, 16.9)**.

Ultima VI, by contrast, had per-tile light that limited what the party could see.

### 1.8 Weather

One global weather type (0 clear, 1 snow, 2 rain, 3 sparkle, 4 fog, 5 overcast, 6 unnamed, drawn with the day palette; names from `BG:usecode/usecode.uh`), saved in
`WEATHER.DAT` (`BG:U7/main/weather.c`). Snow, rain and overcast give the Overcast palette by day,
fog the Fog palette; rain brings a 3/99 chance per palette update of a lightning flash by day
(`worldpal.c:updateWeather`). Rain and snow are not drawn under a roof. Weather eggs set a type
for a stated number of minutes (0 = 100 hours) and only if the sky is clear, else they wait
(`BG:U7/main/trigger.c:Egg_addWeather`, `BG:U7/main/itemcmd.c`). Weather set by usecode (spells)
lasts until something clears it **[map]**. **Sparkle (3) disables magic** (5.6).

### 1.9 Advancing time: sleep and waiting

Usecode `AdvanceTime_i(n)` sets `TimeAdvanceRate`; after the current step, `AdvanceTime` does **one**
tick of `n` ticks (e.g. hours × 1500), runs `UpdateNpcSchedules` once, then 30 ordinary steps of
NPC updates (`BG:U7/main/main.c:AdvanceTime`). `UpdateNPCStatus` is not called inside the jump, so
**a night's sleep skips the engine's hourly regeneration and hunger**; the sleep routine applies
its own healing and food cost instead (11.4).

### 1.10 Pause and combat mode

There is no pause key. Opening any gump or conversation stops time (1.3). Combat mode is a toggle
(`C`), not a separate screen: the party's schedules switch between Combat and Follow
(`BG:U7/main/combat/combat.c:BeginCombat`, `BreakOffCombat`), and the same real-time loop goes on
(section 4).

---

## 2. Character creation & attributes

### 2.1 Creation

The main menu's New Game asks only for **a name (14 characters) and a sex**, which swaps the male
and female portrait; an empty name is refused ("Avatar! You must choose a name.")
(`BG:mainmenu/mainmenu.c:RunMainMenu`). It writes `gameargs.dat` (byte 0 = sex, then the name) and
exits with code 3 (`WriteGameArgs`). The game then **deletes the GAMEDAT directory**, unpacks
`INITGAME.DAT` (the initial map state and NPC records), stores the Avatar's sex and name, sets the
Avatar's mana to its maximum and saves (`BG:U7/main/savegame.c:MakeNewGame`,
`BG:U7/main/colbuf.c:LoadGameArgs`, `BG:U7/common/itemovr1.c:RestoreAvatarMana`).

**There are no start-up questions and no stat choice** (Ultima IV–VI's gypsy questions are gone).
The starting attributes and inventory are the NPC records in `INITGAME.DAT`; no code or usecode sets
them. The first save of a new game goes through `NpcSaver::refresh`, which calls `ResetNpcSchedules`
and **sets every NPC's food to 18** (`BG:U7/main/savegame.c:restoreGame` → `saveGame(-1, 0, 1)`,
`BG:U7/main/u7npc.c:NpcSaver::refresh`, `BG:U7/main/appts.c:ResetNpcSchedules`); the records
themselves hold food 0. Ordinary saves do not refresh.

The joinable characters as they start [data: STATIC/INITGAME.DAT, NPC.DAT records; quantities are
`quality & 0x7F` per `BG:U7/common/item.c:Item_getQuantity`]:

| # | NPC | Str | Dex | Int | Cbt | HP | MaxMagic | Exp (level) | TP | Carries |
|---|---|---|---|---|---|---|---|---|---|---|
| 0 | Avatar | 18 | 18 | 18 | 14 | 18 | 10 (mana 15 in the record, set to 10 at the start) | 200 (3) | 3 | leather armour, leather leggings, boots; backpack: cloth map, dagger, 3 lockpicks, torch, 10 gold, cup, bottle, 12 apples, 12 loaves |
| 1 | Iolo | 18 | 19 | 20 | 19 | 18 | 0 | 200 (3) | 0 | leather armour, leather leggings, boots; backpack: crossbow, 60 bolts, 16 gold, food, cup, bottle |
| 2 | Spark | 14 | 22 | 18 | 10 | 14 | 0 | 75 (1) | 3 | sling, leather armour; backpack: 24 food |
| 3 | Shamino | 18 | 21 | 19 | 16 | 18 | 0 | 200 (3) | 0 | sword, wooden shield; backpack: 12 beef, 16 gold, cup |
| 4 | Dupre | 21 | 20 | 18 | 18 | 20 | 0 | 240 (3) | 0 | sword, curved heater, chain armour, chain leggings, chain coif; backpack: 12 beef, a bottle |
| 5 | Jaana | 13 | 16 | 18 | 8 | 13 | 12 | 200 (3) | 0 | dagger, hawk; bag: 12 apples, 100 gold |
| 7 | Sentri | 18 | 20 | 18 | 16 | 18 | 0 | 200 (3) | 0 | sword, spiked shield; backpack: food, 80 gold |
| 8 | Julia | 12 | 14 | 18 | 8 | 12 | 0 | 200 (3) | 0 | hammer, 12 food |
| 9 | Katrina | 11 | 15 | 18 | 8 | 11 | 0 | 200 (3) | 0 | dagger, 12 food |
| 10 | Tseramed | 16 | 17 | 18 | 12 | 16 | 0 | 220 (3) | 0 | bow, 25 arrows, 10 Tseramed arrows, 12 food |

Everyone but Spark starts at level 3; the Avatar is the only one with training points. The
Avatar starts at (1079, 2214) in Trinsic with Iolo beside it at (1069, 2212).

### 2.2 The NPC record

Every NPC (the Avatar, companions, townsfolk, monsters) has the same record (`BG:U7/main/u7npc.h`
`NpcBuffer`; usecode stat numbers from `BG:usecode/usecode.uh`):

| Stat (usecode #) | Field | Range | Meaning |
|---|---|---|---|
| Str (0) | `strength` | byte | strength; **also the maximum hit points** |
| Dex (1) | `dexterity` | byte | dexterity |
| Int (2) | `intelligence` | byte | intelligence |
| Hits (3) | hit points (live value on the item) | signed | current health |
| Combat (4) | `combat` | byte, trained ≤ 30 | combat skill |
| Mag (5) | `mana` | byte | current mana |
| MaxMagic (6) | `magic` | byte, trained ≤ 30 | maximum mana (the stats gump's "Magic") |
| TrainingPoints (7) | `training` | unsigned byte | training points |
| Experience (8) | `experience` | long, ≤ 999999 | experience |
| FoodLevel (9) | `food` | 0..31 | nourishment |

Engine changes to Combat and MaxMagic through usecode are capped at 30
(`BG:U7/inter/uccomm1.c:UC_SetNpcProp`, `STAT_TRAINED_MAX`); Str, Dex and Int have **no clamp**.
The stats gump shows Magic and Mana only for the Avatar; for anyone else it prints "n/a"
(`BG:U7/main/inv_ov2.c`).

### 2.3 Effective attributes

Combat rules use *effective* values (`BG:U7/common/npcref.c`):

| Stat | Effective value |
|---|---|
| Strength `Npc_getStrength` | base; −3 if cursed; then Might (below): if < 5 → 10, else × 2; at least 1; capped at 30 unless the base is already above 30 |
| Dexterity `Npc_getDexterity` | **0** if paralysed, dead, asleep or HP ≤ 0; else base, −3 cursed, Might; clamped 0..30 |
| Intelligence `Npc_getIntelligence` | 1 if dead; else base −3 cursed, −1 charmed, −1 asleep, Might; clamped 1..30 |
| Combat `Npc_getCombat` | **1** if paralysed, dead, asleep or HP ≤ 0; else base, −3 cursed, Might; at least 1; capped 30 unless base > 30 |

"Might" is NPC type flag 0x10 (set by Mass Might, 5.3), cleared by chance like the other statuses
(11.3). A helpless target (Combat 1) is hit by almost any attack (4.3).

### 2.4 What each attribute does

| Attribute | Used for | Citation |
|---|---|---|
| Strength | max HP; damage bonus `RandomBetween(1, Str/3)`; carrying capacity `Str × 20` tenths of a stone; death threshold `HP < −Str/3`; thrown-weapon range; hourly regeneration `Str/16`; resisting poison and paralysis | 4.4, 4.5, 6.1, 11.2 |
| Dexterity | combat move points (+Dex a tick, cap 56): both speed and attack rate in combat; Dexterity training raises Combat proportionally; lockpicking | 4.2, 3.4, 6.6 |
| Intelligence | resisting sleep, charm and curse; the resistance of zero-damage spell missiles cast at others; the ceiling Magic is trained toward; AI: approach by A* at ≥ 15, kiting at ≥ 18, teleport/invisibility/summon odds ("sentience", Int ≥ 6, is read from the shape's MONSTERS.DAT record, 9.2) | 4.6, 4.10, 3.4 |
| Combat | to-hit and defence; thrown range (Combat is itself trained toward Dex) | 4.3, 4.7 |
| Magic (MaxMagic) | maximum mana | 5.5 |
| Level | spell circle gate (Avatar); Conjure and Detect Trap power | 5.2 |

### 2.5 The starting party

The Avatar arrives through a red moongate in Trinsic and Iolo joins at once (13.2). Shamino, Dupre,
Spark, Jaana, Sentri, Julia, Katrina and Tseramed join through conversation; their starting
attributes are in the table of 2.1. The party holds at most 8 including the Avatar (10.1).

### 2.6 Monsters' attributes

A spawned creature's four attributes are rolled from its MONSTERS.DAT values v
(`BG:U7/main/combat/randstat.c:RandomizeCreature`):

- if v < 8: `rand(v) + rand(v) + 1` (1..2v−1);
- else: `v + rand(5) + rand(5) − 4` (v−4..v+4).

HP = Str; MaxMagic = mana = Int. The creature is temporary; it starts invisible if its record says
so; it gets walk/swim/fly/ethereal movement from the record, and its equipment list rolls each
entry with its percentage chance (`EquipCreature`; items are temporary and okay to take).

---

## 3. Progression

### 3.1 Experience and level

**All experience goes through `AwardExperience`** (`BG:U7/main/death.c:AwardExperience`):

- amounts ≤ 0 are ignored;
- **the NPC gets `amount >> 1`: every award is halved**; experience is capped at 999999;
- the NPC gets **3 training points for every threshold 100·2^k (100, 200, 400, 800, ...) the new
  total passes**; training points are capped at 255.

Usecode experience (`ChangeNPCStat_i(x, _Experience, npc)`) goes through the same routine, so a
quest reward of 500 is 250 (`BG:U7/inter/uccomm1.c:UC_SetNpcProp`); a usecode delta of 32768 or more
is negative as a signed word and is ignored. `GivePartyExp_i` gives the amount to each active
(standing) member (`BG:usecode/UTIL.use:GivePartyExp_i`, `BG:U7/inter/uccomm8.c:UC_GetPartyList`).
Combat experience is in 4.13.

**Level** = 1 + the number of times `exp/100` can be halved before reaching 0
(`BG:U7/common/npcref.c:Npc_getLevel`):

| Experience | <100 | 100 | 200 | 400 | 800 | 1600 | 3200 | 6400 | 12800 | 25600 | 51200 | 102400 | 204800 | 409600 | 819200 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Level | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | **15** |

With the 999999 cap, **level 15 is the maximum**. The level thresholds are the training-point
thresholds, so **a level-up is exactly +3 training points** and nothing else: no hit points, no
attributes, no mana. The usecode copy `~NPCLevel_i` reads experience into a 16-bit value and is wrong
above 32767 (15).

### 3.2 What raises attributes

| Source | Effect | Citation |
|---|---|---|
| Trainers (3.4) | +1 or +2 per session to listed stats, for gold and training points | `BG:usecode/UTIL.use` |
| Shrines of the Isle of Fire (Forge of Virtue) | Truth: Int, MaxMagic and Mag to 30; Love: Dex and Combat to 30; Courage: Str and Hits to 30 (each only if lower) | `BG:usecode/Statue.use` |
| Lord British after the Exodus exile | Avatar Str and Hits raised to **60** if lower (flag 781) | `BG:usecode/LordBritish.use` |
| Arcadion (Black Sword) "restore magic" | adds MaxMagic to current mana: mana overfills | `BG:usecode/ArcadionUsable_i.use:ArcadionRestoresMagic_i` |
| Mass Might (temporary) | doubles effective Str, Dex, Int, Combat | 2.3 |

### 3.3 Training points

Training points come only from experience thresholds (3.1) and are spent one per training step. A
companion earns them from its own experience (combat KOs and kills, and party-wide usecode grants).

### 3.4 Trainers

Every trainer calls a shared check and shared training steps in `BG:usecode/UTIL.use`.

**The check, `~CanTrain(tpCost, npc, goldCost, statList)`:**

1. If the party's gold coins are **not greater than** the fee → return 1 ("count your gold").
2. Else if the student's training points < tpCost → return 0 ("thou dost need more experience").
3. Else if every stat in the list is ≥ 30 → return 2 ("already as good as I").
4. Else → 3 (train).

**The wrapper in each trainer's file** (e.g. `BG:usecode/Zaksam.use:ZaksamTrains_i`): on 1, it
counts the gold aloud and stops if `gold < fee`; then, unless the result was 2, it takes the fee and
trains. Each step is guarded by its own `stat < 30` test.

**Exploit:** with gold **exactly equal** to the fee, step 1 returns 1 *before* the training-point
and cap checks; the wrapper's `gold < fee` is false, so training goes ahead. Each step subtracts 1
from the `unsigned char` training points without a floor, so **0 training points become 255**. With
exactly the fee in hand, any student can train regardless of experience. (Sentri, while in the
party, charges 0; with 0 gold he trains anyone.) Otherwise the rule is gold **> fee**, while every
shop, healer and inn needs gold **≥** price.

**The steps** (each costs 1 training point, `BG:usecode/UTIL.use`):

| Routine | One step |
|---|---|
| `StrTrain` | Str +1 **and current Hits +1** |
| `DexTrain` | Dex +1, then Combat := ⌈Combat × (Dex+1) / Dex⌉ (old Dex): **Combat scales with Dexterity** |
| `IntTrain_i` | Int +1 only (it reads the old Int and never uses it: no Magic scaling) |
| `CombatTrain_i` | new = (Combat + Dex + 1) / 2; if new ≥ Dex then new = Combat + 1, capped 30. **Combat jumps halfway to Dex** when it is 2+ below Dex, else +1 |
| `MagicTrain_i` | the same toward **Int**: MaxMagic jumps halfway to Int, else +1, cap 30 |

There is no randomness. Str, Dex and Int have no engine cap, so a "+2" session at 29 ends at 31.
The training-point cost the trainer asks equals the number of steps, but the deduction happens per
step actually taken.

**The trainers** (gold and step lists from each NPC's `XTrains_i` call; town from dialogue where it
says, else "?"):

| Trainer | Town | Trains (steps) | Gold | TP | Notes | Citation |
|---|---|---|---|---|---|---|
| Bradman | Yew | Dex ×2 | 30 (15 for Iolo or Tseramed) | 2 | | `BG:usecode/Bradman.use:BradmanTrains_i` |
| Chad | Moonglow | Combat ×1, Dex ×2 | 45 | 3 | not 18:00–23:59; **caps swapped** (Combat step tests Dex < 30 and vice versa) | `Chad.use:ChadTrains_i` |
| Denby | ? | Dex, Int, Magic ×1 | 75 | 3 | while tending shop | `Denby.use:DenbyTrains_i` |
| De Snel | Jhelom | Combat ×2 | 40 | 2 | attacks instead after the serpent-dagger talk (flag 364) | `DeSnel.use:DeSnelTrains_i` |
| Inforlem (warrior) | Terfin | Str, Dex, Combat ×1 | 50 | 3 | 09:00–17:59 | `Inforlem.use:InforlemTrainsCombat_i` |
| Inforlem (mage) | Terfin | Int ×2, Magic ×1 | 50 | 3 | 09:00–17:59 | `Inforlem.use:InforlemTrainsMagic_i` |
| Jakher | Minoc | Int ×1, Str ×1 | 20 | 2 | while on Duel | `Jakher.use:JakherTrains_i` |
| Jillian | Moonglow | Magic ×1, Int ×1 | 35 | 2 | time gate `(t>=3) or (t<=6)` always true | `Jillian.use:Jillian` |
| Karenna | Minoc | Dex ×2, Combat ×1 | 20 | 3 | Duel | `Karenna.use:KarennaTrains_i` |
| Lucky | Buccaneer's Den | Int ×1 | 35 | 1 | tending shop | `Lucky.use:LuckyTrains_i` |
| Markus | Trinsic | Combat ×1 | 20 | 1 | **you must answer "No" to "Too costly, right?"** | `Markus.use:Markus` |
| Menion | ? (a forge) | Str ×2, Combat ×1 | 45 | 3 | tending shop | `Menion.use:MenionTrains_i` |
| Penni | Yew | Str ×1, Combat ×1 | 35 | 2 | tending shop | `Penni.use:PenniTrains_i` |
| Perrin | Empath Abbey | Int ×2, Magic ×1 | 45 | 3 | | `Perrin.use:PerrinTrains_i` |
| Rayburt | Cove | Dex, Int, Combat ×1 | 60 | 3 | Duel | `Rayburt.use:RayburtTrains_i` |
| Sentri | Britain | Dex ×1 | 30; **0 while in the party** (flag 219) | 1 | cannot train himself | `Sentri.use:SentriTrains_i` |
| Zaksam | Vesper | Str ×1, Combat ×2 | 40 | 3 | tending shop | `Zaksam.use:ZaksamTrains_i` |
| Zella | ? | Dex ×1, Combat ×1 | 45 | 2 | on Patrol | `Zella.use:ZellaTrains_i` |

### 3.5 The Avatar and the companions

The rules are the same for everyone with two exceptions: **only the Avatar casts spells** (5.2), so
a companion's Magic is useless; and the Avatar has its own death sequence (11.6). Companions level
from their own experience. (In Ultima VI levels raised maximum HP and Lord British raised
attributes; Ultima VII has neither.)

---

## 4. Combat

### 4.1 Combat mode

- **Toggle.** `C` (or Alt-C) calls `BeginCombat` or `BreakOffCombat` (`BG:U7/main/mainctrl.c:ProcessKey`).
  Beginning sets every party member and conjured creature not on Wait to the Combat schedule,
  leaves any vehicle and clears party missile flags; ending sets them to Follow
  (`BG:U7/main/combat/combat.c:BeginCombat`, `BreakOffCombat`).
- **Automatic start.** If the Avatar is knocked out, combat begins **[map: combatai.c]**.
- **No automatic end.** Combat goes on until the player toggles it off; battle music stops when
  `countEnemies() == 0` **[map: crime.c]**.
- **Double-click in combat attacks** whatever is under the pointer with the weapon in the weapon
  hand, or casts the bookmarked spell if that hand holds the spellbook (`BG:U7/main/use.c:Use`, 5.7).
  Containers still open; a double-clicked party member shows its inventory.
- **Hostility** is by alignment: good, evil and chaotic are each hostile to the other two; neutral is
  hostile to no one **[map: combpick.c]**. Party members are good.

### 4.2 The action economy

Every tick, `UpdateCombatNPCs` (`BG:U7/main/combat/attack.c`) first calls `Combat::addMovePoints`
(`BG:U7/main/combat/combstat.c`): each NPC in the loaded window that is not busy or unconscious gets
**+effective Dexterity move points, capped at 56**. It then loops over the NPCs until a whole pass
passes with nobody acting. Costs (`BG:U7/main/combat/combatai.c`):

| Action | Cost |
|---|---|
| a step | 16 |
| an attack, a teleport, a summoning, turning invisible | 24 |
| a panic step while fleeing | 12 |

So **Dexterity sets both how fast a combatant moves and how often it strikes**: Dex 12 earns one
attack every 2 ticks; Dex 6 one every 4. A paralysed, sleeping or downed NPC has Dex 0 and earns
nothing. When the Avatar attacks by double-click its move points are set to 0
(`BG:U7/main/use.c:Use`). (Ultima VI also spent DEX-based move points, but once per game minute.)

### 4.3 To-hit

**Melee** (`BG:U7/main/combat/cbattack.c`, `BG:U7/main/combat/damage.c:RollToHit`):

    hit = RollToWin(attacker.Combat + bonus + 6, target.Combat + (target Protected ? 3 : 0))

- `bonus` = +3 if the weapon is "lucky", +3 if the ammunition is lucky (the lucky ones are marked
  in the tables of 4.15).
- A weapon or ammunition with the auto-hit flag skips the roll; a non-NPC target is always hit.
- Melee does not check line of fire.

With equal Combat the attacker needs `r ≥ 9`: **22/30 (73 %)**. Against a helpless target (Combat 1)
an attacker with Combat 10 needs `r ≥ 0`: everything but a 1, 29/30.

**Ranged and thrown** (`cbattack.c`, `BG:U7/main/combat/missile.c`): the missile is a real object
flying a 3-D line at 1/8-tile resolution with no scatter.

- The value `Combat + bonus + 6` is stored in the missile; for thrown weapons with the "fast"
  setting it is first reduced by the distance (uses = 1) or half the distance (uses = 2).
- **That stored value is only used against a bystander in the way**: chance = (fraction of the
  path flown) × value, rolled as `RollToWin(chance, bystander.Combat)`; a win hits the bystander for
  certain, a loss lets the missile fly on.
- **On reaching the intended target the roll is `RollToHit(attacker, target, 0)`**: the attacker's
  *current* Combat + 6 against the target's Combat, without the lucky bonus or distance penalty.
- A miss with flight left clears the target and flies on to the weapon's full reach, so it can hit
  someone behind; where it stops, an exploding weapon explodes (`missile.c`, `misstrac.c`).
- Homing weapons, and returning weapons on the way back, always hit [map].

### 4.4 Damage and armour

`DealDamage(strength, damage, type, target, attacker)` (`BG:U7/main/combat/damage.c:DealDamage`):

1. **Damage 127 is a fixed, lethal 127** with no rolls.
2. Otherwise `total = RandomBetween(1, Str/3)` (skipped for damage type 3, or a non-NPC attacker)
   `+ RandomBetween(1, weaponDamage + ammoDamage)`. Str is the attacker's effective strength.
3. If the target is an NPC: **protection** = its monster record's armour + the ARMOR.DAT armour of
   **every equipped item except slot 3** (the belt). If **any** equipped item is immune to the damage
   type, the hit is a clang and does nothing.
4. Unless the damage is 127 or the type is 3, 4 or 5: `total -= RandomBetween(1, protection)`.
5. If `total ≤ 0` and the target is helpless (paralysed, asleep, HP ≤ 0, dead):
   `total = rand(Str/3) + 1`, at least 1.
6. If still ≤ 0: a harmless hit (sound only).
7. Else `ReduceHealth` (4.5).

Armour is subtracted as a random amount 1..protection each hit, not a flat value. Damage types 3,
4 and 5 ignore armour; type 3 also gets no Strength bonus.

**Damage types.** The engine only numbers them; the names below are **(inferred)** from which weapons
carry each type in WEAPONS.DAT and which armour is immune [data: STATIC/WEAPONS.DAT, ARMOR.DAT]:

| Type | Name | Carried by | Rules |
|---|---|---|---|
| 0 | normal | ordinary weapons, natural attacks | armour applies |
| 1 | fire | fire sword, torch, fire bolt, fire wand, powder keg, dragon breath; also campfires and fire fields | armour applies |
| 2 | magic | magic sword, magic axe, Black Sword, Death Scythe, Magebane, Hoe of Destruction, magic arrows and bolts, ghosts' touch | armour applies |
| 3 | lightning | lightning (spell, reaper, wand), Death Vortex, **Glass Sword**; also poison ticks, starvation, Magic Storm and Serpent Isle's cold | **no armour, no Str bonus** |
| 4 | ether | the "ether" missile (shape 11); the Ethereal Ring is immune | no armour |
| 5 | sonic | no weapon; the Caddellite Helmet is immune (the Cube's field) | no armour |

The names of types 4 and 5 are not in the code or data; they are the names Exult uses, which a player
familiar with the game confirms.

Monster immunities and vulnerabilities use the same bits (4.15): for example **ghosts are immune to
type 0**, so only magic, fire or lightning hurt them; skeletons are immune to fire and vulnerable to
magic; liches are immune to normal and fire damage.

**Monster natural attacks:** if the attacker has no weapon record in hand or for its own shape,
damage is the 4-bit `damage` of its MONSTERS.DAT record, type 0, and range its `range`
(`cbattack.c`, `BG:U7/main/combat/monsters.h`). A townsperson with no record does Str bonus + 0.

### 4.5 Wounds, knock-outs and death

`ReduceHealth(target, damage, type, attacker)` (`damage.c:ReduceHealth`):

- No effect on a dead NPC, a `cantDie` monster, the Avatar with the PowerAvatar cheat, or a monster
  immune to the type (MONSTERS.DAT `immune` bits).
- **Vulnerability doubles** damage below 127.
- The Avatar's screen flashes red when the type is 3, or damage > Str/3, or Str/4 > HP before the hit.
- **Bleeding:** type 0, no "no blood" flag, and `rand(10) < damage`: a blood splat.
- **Splitting** monsters (slimes) split **every** time they survive a hit of a type they are not
  vulnerable to (`BG:U7/main/combat/daze.c:SplitCreature`, up to 8 placement tries).
- **Death:** remaining HP `< −(Str / 3)` (raw strength) → `KillNpc`.
- **Knock-out:** remaining ≤ 0 and HP before > 0 → `KnockOut`: the NPC lies down asleep; a flyer
  falls and takes 1..5 (`BG:U7/main/death.c:KnockOut`).
- An NPC already at HP ≤ 0 that is hit again keeps losing HP until it passes the death threshold.

Non-NPC objects: a powder keg hit by fire explodes; other breakable objects lose HP and break (run
usecode 0x626) unless the type is 3 or 4 (`damage.c:ReduceHealth`, `BreakHitItem`). Quality-0
locked chests and kegs have 4 HP and some doors 6, so they can be smashed
(`BG:U7/main/special.c:GetEffectiveHitPoints`).

### 4.6 Weapon powers

After a hit that did damage, or from any weapon with damage 0, unless the target is Protected
(`BG:U7/main/combat/combwpn.c:ApplyHit`):

- the resistance value R is 16, or **the attacker's Intelligence if the weapon's damage is 0**
  (spell missiles), in which case no damage is dealt;
- **sleep, charm, curse** apply if the target fails `RollToWin(target Int, R)`;
- **poison, paralysis** apply if it fails `RollToWin(target Str, R)`;
- drain mana (human-class targets): `mana = RandomBetween(0, mana)`;
- drain health: sets the NPC record's `hitPoints` byte, which is not the live HP, so **it does
  nothing** **[map, consistent with the code]**.

Immunities (`BG:U7/main/combat/daze.c`): `powerSafe` blocks sleep, curse and paralysis but **not
poison**; `sleepSafe`, `curseSafe`, `paralysisSafe`, `poisonSafe` block their own; charm is blocked
by powerSafe, charmSafe or death (`crime.c:CharmNpc`).

With R = 16 a target with stat 10 resists when `r + 10 − 16 ≥ 15`, i.e. r ≥ 21: it is affected
20/30 of the time.

### 4.7 Weapons, ranges, ammunition

The weapon data is a 21-byte WEAPONS.DAT record per weapon shape (the values are in 4.15); its fields are
(`BG:U7/main/combat/weapons.h:WeaponRecord`): ammunition family (or −1 none, −2 charges in the
weapon's quality, −3 the weapon is thrown itself), projectile shape, damage, the lucky, explodes,
passes-blockers, consumed and auto-hit flags, damage type (4 bits), **uses** (0 melee, 1 poor
thrown, 2 good thrown, 3 missile), range (5 bits), returns, homing, missile speed, the seven powers,
a usecode function and a sound.

| Rule | Detail | Citation |
|---|---|---|
| Range, melee or missile | the record's range | `damage.c:GetWeaponRange` |
| Range, poor thrown (uses 1) | `max(range, min(Combat, Str))` | same |
| Range, good thrown (uses 2) | `max(range, min(2·Combat, 2·Str))` | same |
| No weapon | the monster record's range | same |
| Ammunition | only from the quiver (slot 8), matching type or family | `damage.c:FindWeaponAmmo` |
| Charges (−2) | quality is the charge count; −1 a shot; deleted at 0 if "consumed" | `cbattack.c` |
| Thrown (−3) | counted in pack and equipment; **the pack copy is found first and thrown first** | `FindWeaponAmmo`, `cbattack.c` |
| Triple crossbow (projectile 948) | 3 bolts a shot; the ammo count is divided by 3 | same |
| Two-handed | ready type 20 fills slots 1 and 2; both must be empty | `BG:U7/main/equip.c:CanEquipInSlot` |
| Powder keg as weapon | explodes the target | `cbattack.c` |
| Glass sword (604) | its own hit sound | `cbattack.c` |

Fired missiles stay where they stop unless the weapon uses charges or explodes, or the ammunition
says otherwise [map: misstrac.c]. The weapon's usecode function, if any, runs on every hit
(`combwpn.c:ApplyHit`).

### 4.8 Explosions and powder kegs

`Explode` (`BG:U7/main/explode.c:Explode`) scans a box of ±radius tiles: radius 7 for 856 (fire
bolt), 78 (explosion), 621 (delayed blast), 704 (powder keg), 702 (cannon) and the default; 6 for
287 (Swordstrike); 5 for 554; 4 for 565 and 639 (Death Vortex); 3 for 399 (Energy Mist) and 769.
Each item in the box with line of fire from the centre (unless the weapon passes blockers) takes a
full weapon hit, with no fall-off and the attacker's Strength bonus. Excluded: the attacker, dead
NPCs, invisible items, and party members **only** when the Avatar fires a continuous explosive
(Death Vortex, Energy Mist). An explosion happens only if the weapon or its ammunition has the
"explodes" flag (`combwpn.c:ApplyHit`); the radius table is consulted only then. **Lightning,
Explosion, Swordstrike, Delayed Blast, burst arrows and kegs hit the party; Fire Blast does not
explode at all**: its fire bolt (856) has no explodes flag [data: STATIC/WEAPONS.DAT], and the
856 entry in the radius table serves the firedoom staff, which fires 856 and does explode.
Cannon hits from a non-NPC source credit the Avatar.

A powder keg sets off every keg within 5 tiles after (distance + 2) ticks and deletes each listed
door frame within 6 tiles with a 50 % chance [map: powder.c].

### 4.9 Attack modes

An NPC's current attack mode is kept in its item quality (`BG:U7/main/combat/combmode.h`):

| # | Mode | Behaviour |
|---|---|---|
| 0 | Nearest | nearest enemy (Chebyshev), downed or fleeing ones included |
| 1 | Weakest | lowest current HP |
| 2 | Strongest | highest current HP |
| 3 | Berserk | Random 1/3 of the time, Nearest 2/3; never flees; never recruited as a protector |
| 4 | Protect | guard the side's leader: attack whoever targets it (below) |
| 5 | Defend | Nearest, or Weakest when own HP ≤ Str/2 |
| 6 | Flank | walk to a flanking position, then Defend (below) |
| 7 | Flee | run from the attacker (4.11) |
| 8 | Random | a random enemy |
| 9 | Manual | the Avatar only: no automatic attacks |

**How modes are assigned** (`BG:U7/main/u7npc.c:Npc_setSchedule`, `BG:U7/main/eggspawn.c`):
party members and conjured creatures get their `defaultAttackMode` (set by the player) on every
schedule change; joining or leaving the party resets it to Nearest
(`BG:U7/main/party.c:AddToParty`). **Everyone else re-rolls the mode from its MONSTERS.DAT category on
every schedule change**, by `for grade 0..2: if rand(odds[grade]) == 0 break`
(`BG:U7/main/eggspawn.c:CategoryAttackModes`, `CategoryAttackOdds`):

| Category | Result |
|---|---|
| 1 | Nearest 1/5, Random 2/5, Flee 2/5 |
| 2 | Weakest always |
| 3 | Nearest 1/2, Random 1/2 |
| 4 | Flank 1/2, Defend 1/4, Weakest 1/8, Strongest 1/8 |
| 5 | Berserk always |

The mode buttons cycle companions through modes 0..8 (Protect is skipped for the protected member)
and the Avatar through Nearest, Weakest, Strongest, Defend and Manual only [map: inv_ov2.c].

### 4.10 The combat AI

**Targets** (`BG:U7/main/combat/combpick.c:ChooseTarget`) [map]: every enemy by alignment in the
loaded window within 100 tiles (12 for a fresh spawn), alive, visible unless the chooser sees
invisible; NPCs already in the chooser's primary or secondary slot are skipped. **Downed and fleeing
NPCs are valid targets**, so monsters keep beating an unconscious companion. Each NPC has a primary
target, a secondary (whoever hit it) and an "oppressor".

**The Avatar's own targeting** (`attack.c`) [map]: only when it has no target, by Nearest, Weakest
or Strongest within **10 tiles**, never a downed or fleeing NPC; it drops a target that falls or
flees unless the player double-clicked it (`KillNpcMode`, `BG:U7/main/use.c:Use`).

**Turn logic** (`combatai.c:TakeCombatTurn`) [map]:

- **Approach:** Int ≥ 15 and not flying: A* to a tile beside the target (limit 60); otherwise a
  short pathfind or a greedy step.
- **Kiting:** a ranged attacker inside the target's reach with 16 more move points than the target
  (or 50 %) and **Int ≥ 18** steps back while keeping line of fire.
- **Teleport** (types 445, 446, 154, 317, 299, 382, 534, 519, 354): `rand(45) < Int` and conditions,
  or 1/5 when ≥ 15 tiles away; lands within ±17×±8 of the *Avatar* and leaves a fire field.
- **Invisibility** (445, 446, 154, 317, 299, 519, 504, 511, 354): `rand(375) < Int`.
- **Summoning** (445, 446, 154, 519, 354): `rand(600) < Int`; the table is skeleton 528 ×4 50 %,
  514 ×4 15 %, 532 ×2 4 %, 337/501/505/504 ×1 4 % each, 530 ×4 4 %, 517 ×8 6 %, 661 ×3 5 %; counts
  above 1 become ×1.5 or ×0.5 (`BG:U7/main/combat/combmode.c`).
- **Fliers** change altitude toward the target 1/4 of turns.

**Protect** (`attack.c`, `combpick.c:RallyProtectors`) [map]: the party's leader is the member with
the halo in the paperdoll; protectors attack enemies targeting the leader, return to it when more
than 6 tiles away, and revert to Nearest 1/10 of the time when they cannot reach. When a sentient
(Int ≥ 6) monster or NPC is knocked down and its side has no leader, allies convert to Protect with
chance 100 % (neutral), 75 % (good), 50 % (evil), 25 % (chaotic).

**Flank** [map: attack.c]: compute the centres of the NPC's own side and of the enemies; flankers
are assigned alternately to the two sides of the line between them, walk a near point and a far
point, then switch to Defend. A hit flanker becomes Nearest (not yet fighting) or Defend.

**Responding to attacks** (`BG:U7/main/combat/combatai.c:RespondToAttack`):

- The victim takes the attacker as its secondary target, unless it has a valid one in reach.
- **Call for help:** a sentient victim hit by an enemy recruits up to 2 same-side sentient allies
  within line of fire or 25 tiles, with chance 100/85/70/55 % for neutral/good/evil/chaotic [map].
- **Guards:** a non-party victim hit by another alignment, outside a dungeon, not a liche or ghost,
  with a 1/3 roll: a named neutral NPC barks and calls guards if another named neutral is in the
  window; a guard (946) calls guards 1/3 of the time (`RespondToAttack`, `Combat::callGuards`,
  9.6).
- When a party member hits or engages a named neutral NPC not yet in combat, usecode 0x63A runs
  (the party scolds you) **[map]**.

**Weapon choice** (`BG:U7/main/selweap.c:SelectWeapon`) [map]: on entering combat each fighter
rates its weapons: damage + 20·sleep + 15·charm + 20·paralyse + curse + 10·poison + range;
explosives 29000, usecode 0x689 30000; ammunition required. A free off hand readies the best shield.
Non-party NPCs re-rate with random scores 1/5 of attacks.

**Idling:** party combatants with nothing to do stay within a few tiles of the Avatar; others
loiter. Off-screen combatants are reset to their schedule every 15 minutes
(`BG:U7/main/appts.c:UpdateNpcSchedules`).

### 4.11 Fleeing

- **Automatic:** any NPC that is not the Avatar, not Berserk and not already fleeing, hit in combat
  with **HP ≤ Str/4** (raw strength), switches to Flee; party members included
  (`combatai.c:RespondToAttack`). A party member's default mode returns at the next combat.
- **Flee step:** one of the three directions away from the oppressor, 12 points a step; a bleeding
  fleer leaves blood 1/20 and **drops an item 1/25 of steps**: a party member its weapon, shield or
  ammunition (slots 1, 2, 8, 9) unless its default mode is Flee; anyone else its first non-food
  item; spell items are deleted (`combatai.c:FleeStep`).
- **Cornered:** a fleer that cannot step away, is hit and out-ranged turns on its attacker, Berserk
  1/4 or Nearest 3/4 (`RespondToAttack`).
- The party has no "flee" command; walking away is the only way to leave a fight.

### 4.12 Criticals

There are none. The only automatic results are the 1-in-30 roll at each end of `RollToWin` and the
always-lethal damage value 127 (used by Death Bolt) (`damage.c`).

### 4.13 Experience from combat

`ApplyHit` awards the attacker `AwardExperience(result)` when the hit's result is neither 0 nor −1
(`combwpn.c:ApplyHit`). `DealDamage` returns −1 for an ordinary wound, so **only a knock-out or a kill
pays**: `KnockOut` and `KillNpc` return the victim's `GetCombatStrength`, and **`KillNpc` returns 0
if the victim was already unconscious** (`BG:U7/main/death.c`). The award is halved like all others.

`GetCombatStrength` (`BG:U7/main/death.c:GetCombatStrength`), with raw stats:

    (Str + Combat) + (Dex + 1)/3 + Int/5
    + sleepSafe + charmSafe + paralysisSafe + poisonSafe + intFlag + deathSafe + fly + swim
    + armour + damage + (range > 3) + (range > 5) + 8·(powerSafe + startInvisible)
    + 2·(ethereal + splits + gazer + seeInvisible) + curseSafe
    + 1 per immunity bit − 1 per vulnerability bit
    + for each equipped weapon: damage + explodes + passesBlockers + 10·autoHit + 2·(each power)
        + (melee: (range>3)+(range>5); poor thrown: Combat/5; good thrown: Combat/3; missile: range/2)
    + for each equipped armour: its protection
    at least 1

### 4.14 Monster special attacks

Special attacks are weapon powers on the monster's natural weapon or carried weapon (4.15), plus the
hard-coded teleport, invisibility and summoning lists (4.10). Spellcasting monsters fire WEAPONS.DAT
missiles; they do not use the spell system (`combatai.c`). A summoned creature (NPC number > 255
with flag 0x80) turns chaotic and hostile with a 1/1000 chance per tick (`BG:U7/main/itable.c`).

### 4.15 Weapons, armour and monsters (data)

All values [data: STATIC/WEAPONS.DAT, AMMO.DAT, ARMOR.DAT, MONSTERS.DAT, READY.DAT, EQUIP.DAT,
WGTVOL.DAT; names from TEXT.FLX]. "Hands" is the READY.DAT slot type: 1 = one hand (slot 1 or 2), 2 =
two-handed (ready type 20). "Ammo: itself" means a thrown weapon that is used up or must be picked up
(−3); "charges" means the item's quality counts shots (−2). Range is the record's; thrown weapons'
range also grows with Combat and Strength (4.7). Weight is in WGTVOL units (capacity is Str × 20, 6.1).
Damage adds `RandomBetween(1, Str/3)` except for type 3 (4.4).

**Player weapons** (115 records in all; these are the ones with a hand slot and a name):

| Shape | Weapon | Dmg | Type | Use | Range | Hands | Ammo | Flags, powers | Wgt |
|---|---|---|---|---|---|---|---|---|---|
| 563 | blowgun | 1 | normal | missile | 12 | 2 | – | sleep, poison | 1 |
| 605 | boomerang | 1 | normal | missile | 16 | 1 | itself | returns | 5 |
| 597 | bow | 8 | normal | missile | 20 | 2 | arrow | – | 25 |
| 614 | cleaver | 2 | normal | melee | 3 | 1 | – | – | 4 |
| 590 | club | 2 | normal | melee | 3 | 1 | itself | – | 15 |
| 598 | crossbow | 10 | normal | missile | 25 | 2 | bolt | – | 30 |
| 635 | custom sword | 6 | normal | melee | 3 | 1 | – | lucky | 15 |
| 594 | dagger | 1 | normal | thrown (poor) | 3 | 1 | itself | – | 5 |
| 608 | decorative sword | 4 | normal | melee | 3 | 1 | – | – | 20 |
| 885 | Fellowship Staff | 6 | normal | melee | 4 | 2 | – | – | 20 |
| 551 | fire sword | 8 | fire | melee | 3 | 1 | – | – | 25 |
| 630 | fire wand | 10 | fire | missile | 16 | 1 | charges | – | 1 |
| 553 | firedoom staff | 20 | fire | missile | 20 | 2 | charges | explodes, homing | 25 |
| 782 | flaming oil | 0 | fire | thrown (poor) | 0 | 1 | itself | usecode 0x30e | 1 |
| 604 | Glass Sword | 127 | lightning | melee | 3 | 1 | charges | consumed, auto-hit | 5 |
| 561 | great dagger | 5 | normal | melee | 4 | 1 | – | – | 3 |
| 603 | halberd | 10 | normal | melee | 5 | 2 | – | – | 45 |
| 623 | hammer | 4 | normal | thrown (poor) | 3 | 1 | itself | – | 10 |
| 555 | hawk | 5 | normal | missile | 17 | 1 | itself | auto-hit, returns, homing | 10 |
| 626 | hoe | 2 | normal | melee | 5 | 2 | – | – | 15 |
| 548 | Hoe of Destruction | 20 | magic | melee | 5 | 2 | – | lucky | 20 |
| 557 | juggernaut hammer | 25 | magic | missile | 31 | 2 | itself | lucky, returns | 50 |
| 615 | knife | 2 | normal | thrown (poor) | 3 | 1 | itself | – | 2 |
| 629 | lightning wand | 8 | lightning | missile | 16 | 1 | charges | paralyse | 1 |
| 549 | lightning whip | 10 | magic | melee | 5 | 1 | – | – | 5 |
| 701 | lit torch | 6 | fire | melee | 3 | 1 | – | – | 5 |
| 659 | mace | 5 | normal | melee | 3 | 1 | – | – | 15 |
| 559 | Magebane | 7 | magic | melee | 3 | 1 | – | drain-mana | 20 |
| 552 | magic axe | 8 | magic | missile | 16 | 1 | itself | lucky, returns | 10 |
| 550 | magic boomerang | 2 | magic | missile | 31 | 1 | itself | passes blockers, auto-hit, returns | 5 |
| 606 | magic bow | 12 | normal | missile | 31 | 2 | arrow | lucky | 8 |
| 547 | magic sword | 7 | magic | melee | 4 | 1 | – | lucky | 10 |
| 792 | Magician's Wand | 8 | magic | missile | 20 | 1 | – | lucky | 1 |
| 591 | main gauche | 2 | normal | melee | 3 | 1 | – | – | 5 |
| 596 | morning star | 5 | normal | melee | 4 | 1 | – | – | 20 |
| 278 | musket | 9 | normal | missile | 28 | 2 | ammunition | – | 40 |
| 624 | pick | 4 | normal | melee | 4 | 2 | – | – | 10 |
| 589 | pitchfork | 2 | normal | melee | 4 | 2 | – | – | 15 |
| 564 | poison dagger | 1 | normal | melee | 3 | 1 | – | consumed, poison | 2 |
| 620 | rake | 2 | normal | melee | 4 | 2 | – | – | 20 |
| 618 | scythe | 7 | normal | melee | 4 | 2 | – | – | 20 |
| 636 | serpentine dagger | 1 | normal | melee | 3 | 1 | – | – | 5 |
| 637 | serpentine sword | 6 | normal | melee | 3 | 1 | – | – | 20 |
| 698 | shears | 6 | normal | melee | 3 | 2 | – | – | 2 |
| 625 | shovel | 6 | normal | melee | 4 | 2 | – | – | 18 |
| 474 | sling | 3 | normal | missile | 16 | 2 | – | – | 2 |
| 592 | spear | 6 | normal | thrown (good) | 4 | 1 | itself | – | 15 |
| 578 | spiked shield | 2 | normal | melee | 3 | 1 | – | – | 20 |
| 565 | starburst | 6 | normal | thrown (good) | 0 | 1 | itself | explodes | 1 |
| 599 | sword | 6 | normal | melee | 3 | 1 | itself | – | 20 |
| 567 | sword of defense | 6 | magic | melee | 3 | 1 | – | – | 20 |
| 707 | The Black Sword | 25 | magic | melee | 4 | 2 | – | auto-hit | 5 |
| 562 | The Death Scythe | 50 | magic | melee | 4 | 2 | – | auto-hit, curse, drain-mana | 45 |
| 593 | throwing axe | 4 | normal | thrown (good) | 3 | 1 | itself | – | 15 |
| 595 | torch | 3 | normal | melee | 3 | 1 | itself | – | 5 |
| 647 | triple crossbow | 28 | normal | missile | 24 | 2 | bolt | lucky | 50 |
| 601 | two handed axe | 10 | normal | melee | 4 | 2 | – | – | 40 |
| 600 | two-handed hammer | 9 | normal | melee | 5 | 2 | – | – | 40 |
| 602 | two-handed sword | 11 | normal | melee | 4 | 2 | – | – | 40 |
| 622 | whip | 4 | normal | melee | 5 | 1 | – | – | 5 |

Notes: the **Glass Sword** does a fixed lethal 127 of lightning damage and always hits, but its
quality is a charge count and it is deleted when the charges run out (the "consumed" flag); the
**Magician's Wand** has no ammunition at all (unlimited magic bolts); the **fire and lightning wands**
use charges but lack the "consumed" flag, so an empty wand stays in the pack; shears are two-handed;
the sling and blowgun fire without using ammunition (ammo −1).

**Natural attacks and spell missiles** (monsters' own shapes, spell projectiles and the four unnamed
"spell items" 397, 398, 676, 731 that liches, mages and the hydra carry as charged weapons):

| Shape | Name | Dmg | Type | Use | Range | Projectile | Flags, powers |
|---|---|---|---|---|---|---|---|
| 3 | lightning | 6 | lightning | missile | 12 | lightning | lucky |
| 6 | arrow | 6 | normal | missile | 12 | arrow | – |
| 9 | fireball | 12 | fire | missile | 12 | fire bolt | lucky, explodes |
| 11 | ether | 10 | ether | missile | 10 | lightning | passes blockers, auto-hit |
| 68 | enchant missiles | 0 | normal | missile | 12 | douse | passes blockers, auto-hit, usecode 0x651 |
| 69 | heal | 0 | normal | missile | 18 | douse | passes blockers, auto-hit, usecode 0x659 |
| 70 | light | 0 | normal | missile | 10 | glimmer | – |
| 71 | destroy trap | 0 | normal | missile | 16 | dispel magic | – |
| 72 | sleep | 0 | magic | missile | 24 | douse | auto-hit, sleep |
| 73 | unlock magic | 0 | normal | missile | 12 | douse | usecode 0x667 |
| 74 | light | 0 | normal | missile | 31 | glimmer | homing |
| 75 | dispel field | 0 | normal | missile | 16 | dispel magic | usecode 0x66b |
| 76 | heal | 0 | normal | missile | 24 | glimmer | passes blockers, auto-hit, usecode 0x66d |
| 78 | explosion | 16 | fire | missile | 16 | fire bolt | explodes |
| 79 | reveal | 0 | normal | missile | 8 | douse | explodes, auto-hit, usecode 0x666 |
| 80 | charm | 0 | normal | missile | 31 | douse | passes blockers, auto-hit, charm |
| 81 | flamestrike | 0 | normal | melee | 0 | – | explodes, auto-hit, usecode 0x672 |
| 82 | delayed explosion | 0 | normal | missile | 18 | delayed explosion | auto-hit, usecode 0x67a |
| 280 | ignite | 0 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x646 |
| 281 | curse | 0 | normal | missile | 31 | – | curse |
| 287 | swordstrike | 35 | normal | missile | 30 | – | lucky, explodes |
| 299 | ghost | 6 | magic | melee | 3 | – | paralyse, drain-mana |
| 317 | ghost | 6 | magic | melee | 3 | – | paralyse, drain-mana |
| 337 | ghost | 4 | magic | melee | 3 | – | paralyse, drain-mana |
| 339 | dispel magic | 0 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x64a |
| 397 | (unnamed 397) | 0 | magic | missile | 15 | death bolt | consumed, auto-hit, usecode 0x689, ammo: charges |
| 398 | (unnamed 398) | 1 | lightning | missile | 16 | – | consumed, auto-hit, sleep, curse, poison, paralyse, ammo: charges |
| 399 | energy mist | 10 | magic | missile | 30 | – | explodes, auto-hit, homing |
| 408 | paralyze | 0 | normal | missile | 30 | – | lucky, passes blockers, paralyse |
| 424 | poison | 0 | normal | missile | 30 | – | passes blockers, auto-hit, poison |
| 443 | telekinesis | 0 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x656 |
| 494 | bee | 3 | normal | melee | 3 | – | sleep, poison |
| 499 | corpser | 7 | normal | melee | 5 | – | lucky, paralyse |
| 511 | gazer | 0 | magic | missile | 8 | paralyze | auto-hit, paralyse |
| 513 | gremlin | 2 | normal | melee | 3 | – | usecode 0x627 |
| 517 | insects | 0 | normal | melee | 3 | – | passes blockers, drain-health |
| 523 | rat | 3 | normal | melee | 3 | – | poison |
| 524 | reaper | 8 | normal | missile | 12 | lightning | lucky |
| 525 | sea serpent | 10 | fire | missile | 7 | fire bolt | lucky |
| 527 | death bolt | 0 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x679 |
| 529 | slime | 6 | normal | missile | 3 | slime attack | poison |
| 530 | snake | 4 | normal | melee | 3 | – | poison |
| 540 | douse | 0 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x642 |
| 566 | glimmer | 0 | magic | missile | 6 | – | – |
| 621 | delayed explosion | 30 | fire | melee | 31 | – | explodes, passes blockers |
| 639 | death vortex | 12 | lightning | missile | 30 | – | explodes, homing |
| 676 | (unnamed 676) | 8 | fire | missile | 15 | fire bolt | lucky, explodes, consumed, ammo: charges |
| 702 | cannon | 90 | normal | missile | 16 | cannon ball | explodes, usecode 0x2be |
| 704 | powder keg | 40 | fire | melee | 31 | – | explodes |
| 706 | scorpion | 6 | normal | melee | 3 | – | poison |
| 731 | (unnamed 731) | 7 | lightning | missile | 12 | lightning | lucky, consumed, ammo: charges |
| 807 | lightning | 8 | lightning | missile | 30 | – | lucky, explodes |
| 856 | fire bolt | 10 | fire | missile | 24 | – | – |
| 857 | dragon breath | 14 | fire | missile | 12 | – | auto-hit |
| 865 | spider | 3 | normal | melee | 3 | – | poison |

**Ammunition** (family = which launcher accepts it):

| Shape | Ammunition | Family | Dmg | Type | Flags, powers |
|---|---|---|---|---|---|
| 722 | arrow | arrow | 0 | normal | – |
| 552 | magic axe | magic axe | 0 | normal | kept on stop |
| 723 | bolt | bolt | 0 | normal | removed on stop |
| 417 | magic bolt | bolt | 2 | magic | lucky |
| 605 | boomerang | boomerang | 0 | normal | kept on stop |
| 554 | burst arrow | arrow | 2 | normal | lucky, removed on stop, explodes |
| 702 | cannon | cannon | 0 | normal | removed on stop |
| 782 | flaming oil | flaming oil | 0 | fire | removed on stop |
| 555 | hawk | hawk | 0 | normal | kept on stop |
| 557 | juggernaut hammer | juggernaut hammer | 0 | normal | kept on stop |
| 560 | love arrow | arrow | 0 | magic | removed on stop, charm |
| 558 | lucky arrow | arrow | 1 | normal | auto-hit, removed on stop |
| 639 | death vortex | death vortex | 0 | normal | removed on stop, kept on stop |
| 399 | energy mist | energy mist | 0 | normal | removed on stop, kept on stop |
| 566 | glimmer | glimmer | 0 | normal | removed on stop, kept on stop |
| 556 | magic arrow | arrow | 4 | magic | lucky |
| 550 | magic boomerang | magic boomerang | 0 | normal | kept on stop |
| 565 | starburst | starburst | 0 | normal | removed on stop |
| 568 | Tseramed Arrow | arrow | 1 | normal | sleep |
| 74 | light | light | 0 | normal | removed on stop, kept on stop |
| 70 | light | light | 0 | normal | removed on stop, kept on stop |

**Armour** (slot = READY.DAT type: 1 hand, 4 neck, 5 torso, 6 finger, 9 head, 10 legs, 11 feet, 21
both hands/gloves; the belt slot 3 never counts):

| Shape | Armour | Protection | Slot | Immune to | Wgt |
|---|---|---|---|---|---|
| 663 | magic shield | 4 | 1 | – | 5 |
| 545 | curved heater | 3 | 1 | – | 30 |
| 609 | kite shield | 3 | 1 | – | 25 |
| 578 | spiked shield | 3 | 1 | – | 20 |
| 567 | sword of defense | 3 | 1 | – | 20 |
| 572 | wooden shield | 2 | 1 | – | 15 |
| 543 | buckler | 1 | 1 | – | 7 |
| 591 | main gauche | 1 | 1 | – | 5 |
| 843 | magic gorget | 4 | 4 | – | 1 |
| 586 | gorget | 3 | 4 | – | 10 |
| 582 | leather collar | 1 | 4 | – | 3 |
| 666 | magic armor | 5 | 5 | – | 15 |
| 573 | plate armour | 4 | 5 | – | 100 |
| 836 | antique armor | 3 | 5 | – | 100 |
| 571 | chain armour | 2 | 5 | – | 70 |
| 570 | scale armour | 2 | 5 | – | 60 |
| 569 | leather armour | 1 | 5 | – | 20 |
| 297 | ring of protection | 2 | 6 | – | 1 |
| 759 | ethereal ring | 0 | 6 | ether | 1 |
| 383 | magic helm | 5 | 9 | – | 1 |
| 541 | great helm | 4 | 9 | – | 20 |
| 542 | crested helm | 3 | 9 | – | 15 |
| 638 | Caddellite Helmet | 3 | 9 | sonic | 30 |
| 539 | chain coif | 2 | 9 | – | 10 |
| 1004 | leather helm | 1 | 9 | – | 5 |
| 686 | magic leggings | 4 | 10 | – | 5 |
| 576 | plate leggings | 3 | 10 | – | 30 |
| 575 | chain leggings | 2 | 10 | – | 30 |
| 353 | greaves | 2 | 10 | – | 20 |
| 574 | leather leggings | 1 | 10 | – | 8 |
| 587 | boots | 1 | 11 | – | 5 |
| 588 | swamp boots | 1 | 11 | – | 6 |
| 835 | magic gauntlets | 3 | 21 | – | 1 |
| 580 | gauntlets | 2 | 21 | – | 7 |
| 579 | leather gloves | 1 | 21 | – | 3 |

The **ring of protection** is +2 armour like any other piece; the **Ethereal Ring** is 0 armour with
immunity to ether; the **Caddellite Helmet** is immune to type 5. The main gauche and the sword of
defense are also armour (+1, +3) while held.

**Monsters** (65 records; attributes are the base values rolled as in 2.6; "weapon" natural damage
means the shape's own WEAPONS.DAT record or a carried weapon is used; category as in 4.9; equip =
EQUIP.DAT list below):

| Shape | Monster | Str | Dex | Int | Cbt | Align | Arm | Natural dmg / range | Cat | Immune / safe | Vulnerable | Moves, other | Equip |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 491 | acid slug | 15 | 6 | 3 | 12 | chaotic | 3 | 5 / 3 | 5 | safe: sleep | fire | walk, mute, no blood | – |
| 492 | alligator | 16 | 9 | 5 | 13 | evil | 4 | 12 / 3 | 3 | safe: poison | – | swim, walk, mute | – |
| 493 | bat | 2 | 18 | 3 | 10 | chaotic | 0 | 3 / 3 | 3 | – | normal | fly, no body, mute | – |
| 403 | Batlin | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 2 | safe: sleep,charm,curse,paralysis,poison,death,all powers | – | walk, cannot die | – |
| 482 | Batlin | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 3 | – | – | walk, cannot die | – |
| 494 | bee | 7 | 25 | 5 | 18 | chaotic | 4 | weapon / 3 | 4 | safe: sleep,poison | – | fly, walk, mute | 8 |
| 716 | bird | 3 | 12 | 5 | 5 | neutral | 0 | 2 / 3 | 1 | – | – | fly, no body, mute | – |
| 495 | cat | 3 | 10 | 5 | 5 | neutral | 1 | 1 / 3 | 2 | – | – | walk, mute | – |
| 498 | chicken | 3 | 4 | 4 | 3 | neutral | 0 | 2 / 3 | 1 | – | – | walk, mute | 15 |
| 499 | corpser | 13 | 2 | 10 | 10 | evil | 4 | 4 / 4 | 3 | safe: sleep | fire | walk, no body, int-flag, mute, no blood | – |
| 500 | cow | 16 | 3 | 5 | 2 | neutral | 2 | 1 / 3 | 1 | – | – | walk, mute | 16 |
| 501 | cyclops | 22 | 17 | 6 | 15 | chaotic | 3 | 8 / 4 | 3 | – | – | walk | 4 |
| 502 | deer | 9 | 20 | 5 | 5 | neutral | 2 | 3 / 3 | 1 | – | – | walk, mute | 16 |
| 496 | dog | 6 | 12 | 5 | 10 | neutral | 2 | 1 / 3 | 2 | – | – | walk, mute | – |
| 504 | dragon | 40 | 12 | 20 | 20 | evil | 7 | 10 / 5 | 4 | dmg: fire; safe: charm,death | – | walk, sees invisible, mute | 1 |
| 505 | drake | 25 | 13 | 10 | 17 | evil | 5 | 6 / 4 | 4 | dmg: fire; safe: death | – | fly, walk, sees invisible, mute | 1 |
| 784 | emp | 7 | 15 | 17 | 0 | neutral | 0 | weapon / 3 | 1 | – | – | walk, mute | – |
| 230 | ethereal monster | 30 | 30 | 30 | 30 | evil | 15 | 12 / 5 | 5 | dmg: normal; safe: sleep,charm,curse,paralysis,poison,death | – | walk, no body, sees invisible, mute, no blood | – |
| 929 | Fellowship member | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 5 | – | – | walk | 3 |
| 884 | Fellowship member | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 5 | – | – | walk | 3 |
| 259 | fighter | 20 | 18 | 12 | 18 | neutral | 0 | weapon / 3 | 3 | – | – | walk | 12 |
| 509 | fish | 2 | 13 | 4 | 3 | neutral | 1 | weapon / 3 | 1 | – | – | swim, mute, no blood | – |
| 510 | fox | 4 | 12 | 5 | 6 | neutral | 1 | 2 / 3 | 2 | – | – | walk, mute | – |
| 511 | gazer | 7 | 20 | 14 | 8 | evil | 3 | weapon / 3 | 3 | safe: sleep | – | walk, no body, gazer, mute, no blood | 10 |
| 337 | ghost | 11 | 14 | 13 | 11 | evil | 3 | weapon / 3 | 5 | dmg: normal; safe: sleep,charm,curse,paralysis,poison,death | – | fly, ethereal, no body, mute, no blood | – |
| 299 | ghost | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 3 | dmg: normal; safe: sleep,charm,curse,paralysis,poison,death | – | walk, no body, mute | – |
| 317 | ghost | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 3 | dmg: normal; safe: sleep,charm,curse,paralysis,poison,death | – | walk, no body, mute | – |
| 1015 | Golem | 30 | 20 | 10 | 20 | neutral | 7 | 15 / 3 | 3 | dmg: normal,fire,lightning,ether,sonic; safe: sleep,charm,curse,paralysis,poison | – | walk, int-flag, mute, no blood | – |
| 513 | gremlin | 6 | 16 | 12 | 10 | evil | 2 | 2 / 3 | 2 | – | – | walk, no body | 5 |
| 946 | guard | 20 | 20 | 25 | 20 | neutral | 6 | weapon / 3 | 4 | – | – | walk | 2 |
| 394 | guard | 20 | 20 | 25 | 20 | neutral | 0 | weapon / 3 | 4 | – | – | walk | 2 |
| 806 | guard | 20 | 17 | 15 | 20 | evil | 0 | weapon / 3 | 4 | – | – | walk | 2 |
| 532 | harpie | 15 | 15 | 7 | 15 | evil | 1 | weapon / 3 | 2 | – | – | fly, walk | 6 |
| 514 | headless | 16 | 12 | 6 | 15 | evil | 3 | weapon / 3 | 5 | – | – | walk, mute | 4 |
| 506 | Hook | 15 | 15 | 15 | 15 | evil | 0 | 2 / 3 | 3 | – | – | walk, gazer | 6 |
| 727 | horse | 16 | 17 | 5 | 10 | neutral | 1 | 2 / 3 | 1 | – | – | walk, mute | 15 |
| 517 | insects | 2 | 16 | 2 | 2 | neutral | 0 | weapon / 3 | 3 | safe: sleep | – | fly, no body, mute, no blood | – |
| 382 | Kissme | 15 | 15 | 15 | 15 | neutral | 0 | weapon / 3 | 3 | safe: sleep,charm | – | fly, sees invisible | – |
| 354 | liche | 15 | 15 | 20 | 15 | evil | 0 | weapon / 3 | 5 | dmg: normal,fire; safe: sleep,charm,curse,poison,death,all powers | – | walk, mute, no blood | 9 |
| 519 | liche | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 3 | dmg: normal,fire; safe: sleep,charm,curse,poison,death | – | walk, cannot die, no blood | – |
| 466 | Lord British | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 3 | – | – | walk, sees invisible, cannot die | – |
| 154 | mage | 12 | 15 | 18 | 12 | neutral | 0 | weapon / 3 | 3 | – | – | walk | 10 |
| 661 | mongbat | 11 | 13 | 8 | 12 | chaotic | 2 | 3 / 3 | 5 | – | – | fly, mute | – |
| 521 | mouse | 2 | 15 | 5 | 2 | neutral | 0 | 1 / 3 | 1 | – | – | walk, mute | – |
| 247 | paladin | 18 | 18 | 15 | 20 | neutral | 0 | weapon / 3 | 3 | – | – | walk | 11 |
| 401 | pirate | 15 | 19 | 14 | 19 | evil | 0 | weapon / 3 | 4 | – | – | walk | 13 |
| 811 | rabbit | 2 | 12 | 5 | 4 | neutral | 0 | 1 / 3 | 1 | – | – | walk, mute | 15 |
| 523 | rat | 9 | 10 | 5 | 7 | chaotic | 1 | 2 / 2 | 2 | dmg: 6; safe: poison | – | walk, mute | – |
| 524 | reaper | 18 | 15 | 7 | 15 | evil | 3 | 6 / 3 | 5 | safe: sleep | fire | mute, no blood | – |
| 706 | scorpion | 12 | 12 | 5 | 14 | evil | 1 | weapon / 3 | 2 | safe: poison | – | walk, mute | – |
| 525 | sea serpent | 17 | 6 | 10 | 15 | evil | 5 | 10 / 5 | 3 | – | – | swim, no body, mute, no blood | – |
| 970 | sheep | 1 | 3 | 1 | 1 | neutral | 0 | 1 / 3 | 1 | – | – | walk, mute | 15 |
| 528 | skeleton | 14 | 13 | 4 | 10 | evil | 2 | 2 / 3 | 5 | dmg: fire; safe: sleep,charm,curse,paralysis,poison,death | magic | walk, mute, no blood | – |
| 529 | slime | 7 | 2 | 2 | 10 | chaotic | 2 | weapon / 3 | 5 | safe: sleep,charm,curse,poison | fire | swim, walk, no body, splits, mute, no blood | – |
| 530 | snake | 6 | 14 | 5 | 6 | neutral | 2 | 2 / 3 | 3 | safe: poison | – | walk, mute | – |
| 865 | spider | 9 | 18 | 12 | 10 | evil | 3 | 3 / 2 | 2 | safe: poison | – | walk, mute | – |
| 753 | stone harpie | 23 | 21 | 12 | 17 | evil | 10 | 15 / 3 | 5 | dmg: fire,magic; safe: sleep,charm,curse,paralysis,poison,death,all powers | – | fly, walk, mute, no blood | 6 |
| 536 | tentacles | 20 | 15 | 15 | 15 | evil | 0 | 2 / 5 | 4 | – | – | swim, no body, mute, no blood | – |
| 952 | The Ferryman | 15 | 15 | 15 | 15 | neutral | 0 | weapon / 3 | 3 | safe: sleep,charm,curse,paralysis,poison,death,all powers | – | swim, walk, sees invisible, cannot die | – |
| 381 | three headed hydra | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 3 | dmg: fire | – | walk, sees invisible, mute | 14 |
| 533 | troll | 16 | 10 | 6 | 13 | evil | 2 | 6 / 3 | 5 | – | – | walk | 7 |
| 883 | wingless Gargoyle | 22 | 15 | 6 | 15 | evil | 1 | 2 / 4 | 3 | – | – | walk, mute | – |
| 534 | wisp | 10 | 25 | 25 | 20 | evil | 10 | weapon / 3 | 4 | dmg: magic; safe: sleep,death | – | ethereal, no body, cannot die, mute, no blood | – |
| 537 | wolf | 13 | 15 | 5 | 14 | evil | 2 | 3 / 3 | 2 | – | – | walk, mute | – |
| 447 | wounded man | 15 | 15 | 15 | 15 | neutral | 0 | weapon / 2 | 3 | – | – | – | – |

Facts worth noting from this table: **Lord British and both Batlins cannot die** (`cantDie`), as
can liche 519, the wisp and the Ferryman; the ethereal monster has armour 15 and immunity to normal
damage; dragons are immune to fire and have Str 40; the guard (946) has Str 20, Int 25, Combat 20,
armour 6 and is a category-4 tactician.

**EQUIP.DAT lists** (each entry rolls its own percentage; "×n" is a count, or charges for charged
items). List 1 belongs to dragons and drakes, 2 guards, 3 Fellowship members, 4 cyclopes and
headless, 5 gremlins, 6 harpies and Hook, 7 trolls, 8 bees, 9 the liche, 10 mages and gazers, 11
paladins, 12 fighters, 13 pirates, 14 the hydra, 15 and 16 animals (their meat):

| List | Contents |
|---|---|
| 1 | dragon breath 100%; gem 50% ×4; gem 50% ×4 |
| 2 | crossbow 35%; two-handed sword 50%; sword 100%; chain armour 75%; chain coif 50%; chain leggings 50%; curved heater 50%; gold coin 50% ×12; gold nugget 10%; gold bar 5% |
| 3 | bow 20%; two-handed sword 15%; sword 50%; plate armour 25%; chain armour 50%; leather armour 50%; boots 100%; leather helm 30%; leather leggings 40% |
| 4 | wooden shield 25%; club 70%; sling 20%; gold nugget 50% ×2 |
| 5 | food item 50%; food item 50%; food item 50% |
| 6 | gold coin 50% ×10; gold nugget 10% |
| 7 | sling 90%; leather armour 50%; boots 50%; leather helm 25%; gold nugget 10%; gold coin 50% ×8 |
| 8 | bee stinger 75% |
| 9 | (unnamed 397) 100% ×2; (unnamed 676) 100% ×99; (unnamed 731) 100% ×99; (unnamed 398) 100% ×99; gold coin 25% ×25; (unnamed 731) 75% ×3; (unnamed 731) 75% ×3 |
| 10 | (unnamed 676) 75% ×7; (unnamed 398) 50% ×99; (unnamed 397) 50% ×2; (unnamed 731) 90% ×3; (unnamed 731) 50%; curse 50%; fire bolt 75% ×4; paralyze 100%; gold coin 80% ×75; gold nugget 40% ×2 |
| 11 | plate armour 50%; chain armour 50%; plate leggings 50%; chain leggings 50%; chain coif 100%; crossbow 40%; curved heater 50%; sword 90%; two-handed sword 50%; gold coin 50% ×36 |
| 12 | chain armour 90%; chain coif 90%; chain leggings 90%; blowgun 10%; gold coin 90% ×36; boomerang 25%; buckler 50%; crossbow 20%; halberd 30%; sword 90% |
| 13 | leather armour 100%; boots 100%; leather gloves 100%; leather helm 100%; leather leggings 100%; gold coin 100% ×40; gold nugget 25% ×2; sword 100%; poison dagger 20%; dagger 100% ×10 |
| 14 | (unnamed 676) 50% ×12; (unnamed 398) 50% ×15; (unnamed 397) 50%; (unnamed 731) 50% ×10; dragon breath 100% |
| 15 | food item 100% |
| 16 | food item 100% ×5 |

---

## 5. Magic

### 5.1 Where magic lives

| Piece | Where | Citation |
|---|---|---|
| Spell number s = 0..71; circle = s / 8 (circle 0 is the "linear" circle) | engine | `BG:U7/main/cast.c:CanCastSpell` |
| Reagents: a bit mask per spell, bit i = reagent frame i | engine table `SpellReagents[72]` | `BG:U7/main/spell.c` |
| **Mana cost = the circle** (no table) | engine | `cast.c:CanCastSpell` (`SpellCost = circle`) |
| The spell's effect: usecode function 0x640 + s | usecode `*Spell_i.use` | `cast.c:TryToCastSpell` |
| Words of power | the bark in each spell routine | `BG:usecode/*Spell_i.use` |
| Spells known | a bit array in the spellbook's own records (room for 12 circles) | `spell.c:DoesSpellbookHaveSpell`, `AddSpellToSpellbook` |
| Damage, range and powers of spell missiles | WEAPONS.DAT records of the missile shapes (below, and 4.15) | [data: STATIC/WEAPONS.DAT] |

**Reagents** are shape 842; the frame is the reagent (confirmed by the shop lists in
`BG:usecode/Nystul.use:NystulSellsReagents_i`, `Mariah.use`, `Nicodemus.use`):

| Frame | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| Reagent | Black Pearl (BP) | Blood Moss (BM) | Nightshade (NS) | Mandrake Root (MR) | Garlic (Ga) | Ginseng (Gi) | Spider Silk (SS) | Sulfurous Ash (SA) |

A stack of ten reagents weighs as one (6.1); garlic can be eaten (+2 food).

### 5.2 Casting

`CanCastSpell(caster, spell)` then `TryToCastSpell` (`BG:U7/main/cast.c`):

1. With the HackMover cheat on, every check is skipped.
2. **Mana:** fails if `circle > mana`.
3. **Level:** fails if `Npc_getLevel(caster) < circle` (3.1). Circle 8 needs level 8 (6400
   experience); linear spells cost 0 and pass.
4. **Reagents:** each needed reagent must be found in **the caster's own inventory** (any depth);
   companions' packs do not count.
5. **Success:** each needed reagent stack loses 1, mana −= circle, any vehicle is left
   (`LeaveVehicle`), then the spell's usecode runs **with the HackMover flag forced on** (so the
   spell's own item moves skip reach and theft checks), and the casting hand is drawn for 14 frames.
6. **There is no failure roll and no Intelligence check.** A spell "fizzles" only inside its usecode:
   when `IsMagicOK_i()` is false (5.6) or the target is wrong. Reagents and mana are already spent.
   If `CanCastSpell` fails the game says it cannot, and nothing is spent.

**Who casts: only the Avatar.** The spellbook gump always casts as `AvatarRef`
(`BG:U7/main/gumpmgr.c`, GUMP_CAST_SPELL); double-click in combat casts only for the Avatar with the
spellbook (761) in the weapon hand (`BG:U7/main/use.c:Use`); the combat AI auto-casts only for the
Avatar with the book in slot 1, with an attack range of 9 (`combatai.c:PrepareAttack`,
`GetAttackRange`). Companions never cast; monster "spells" are weapons (4.14).

**The spellbook** (`BG:U7/main/spellbk.c`): click a spell to set the bookmark (kept in the book);
double-click to check `CanCastSpell` for the book's holder, close the book and cast the bookmark.
The readied combat spell is that bookmark. The reagent count for each spell (the minimum held of
each needed reagent) is shown only when the holder is the Avatar, and never for linear spells.

**Learning spells:** only by buying them from a mage, which writes the bit into the first
spellbook found in the party (`BG:usecode/UTIL.use:SellSpell_i`, `BG:U7/inter/uccomm4.c:UC_AddSpell`).
There are no spell scrolls in the Black Gate (scroll 797 is text). Linear spells are never sold, so
they must come pre-set in the starting book **(inferred)**. Vendors and prices are in 6.4.

### 5.3 The spells

Mana = circle. Target: **NPC** = must click an NPC or it fizzles; **item** = an object; **any** =
object or ground; **self**; **party** = every member. "After n ticks" is a `PostInFuture` delay.
Effects are in `BG:usecode/<Name>Spell_i.use:<Name>Spell_i` unless noted.

| C | # | Spell (words) | Reagents | Target | Effect (exact) |
|---|---|---|---|---|---|
| 0 | 0 | Awaken (An Zu) | – | item | after 6 ticks clears Asleep if an NPC |
| 0 | 1 | Weather (Rel Hur) | – | self | clear sky → snow or rain 50/50; otherwise clear, **unless sparkle** |
| 0 | 2 | Douse (An Flam) | – | any | missile 540; a lit torch, lamp, light source or sconce is put out |
| 0 | 3 | Fireworks (Bet Ort) | – | self | sprite only |
| 0 | 4 | Glimmer (Bet Lor) | – | self | light counter = 110 |
| 0 | 5 | Help (Kal Lor) | – | party | fizzles unless the Trinsic password is known (`$SEARCHED_STABLES`, flag 61); clears poison, curse, charm, paralysis; teleports the party to (936,1146,0), by Lord British's castle |
| 0 | 6 | Ignite (In Flam) | – | any | missile 280; lights an unlit torch, lamp post, light source or sconce |
| 0 | 7 | Thunder (Vas Kal) | – | self | sound only |
| 1 | 8 | Create Food (In Mani Ylem) | MR Ga Gi | party | one temporary food item of random frame 1..30 at each member's feet |
| 1 | 9 | Cure (An Nox) | Ga Gi | NPC | after 7 ticks clears Poisoned and Paralyzed |
| 1 | 10 | Detect Trap (Wis Jux) | NS SS | self | marks traps and quality-255 (trapped) chests within 21 + level |
| 1 | 11 | Great Douse (Vas An Flam) | Ga SS | self | every lit light within 25 put out after dist/3 + 2 ticks |
| 1 | 12 | Great Ignite (Vas In Flam) | SS SA | self | every unlit light within 25 lit likewise |
| 1 | 13 | Light (In Lor) | SA | self | light counter = 500 |
| 1 | 14 | Locate (In Wis) | NS | self | barks the sextant position ((y−1134)/10 N/S, (x−933)/10 E/W) |
| 1 | 15 | Awaken All (Vas An Zu) | Ga Gi | self | clears Asleep on every NPC within 25 |
| 2 | 16 | Destroy Trap (An Jux) | BM SA | any | destroys traps within 2 of the target; un-traps quality-255 chests within 2 **of the caster** |
| 2 | 17 | Enchant (Ort Ylem) | BP MR | item | arrows (722) → magic arrows (556), bolts (723) → magic bolts (417), the whole stack |
| 2 | 18 | Fire Blast (Vas Flam) | BP SA | any | fire bolt 856: 10 fire damage to one target; **no explosion** (the record has no explodes flag) |
| 2 | 19 | Great Light (Vas Lor) | MR SA | self | light counter = 5000 |
| 2 | 20 | Mass Cure (Vas An Nox) | MR Ga Gi | party | clears Poisoned and Paralyzed |
| 2 | 21 | Protection (Uus Sanct) | Ga Gi SA | NPC | after 6 ticks sets Protected |
| 2 | 22 | Telekinesis (Ort Por Ylem) | BP BM MR | item | missile 443; on arrival "uses" the target remotely (levers, switches, winches; not looms, wells, beds, the Orb and similar) |
| 2 | 23 | Wizard Eye (Por Ort Wis) | all but Ga Gi | self | a remote camera for 45 input polls, 4 tiles a poll (`BG:U7/main/tools.c:RunWizardEye`) |
| 3 | 24 | Curse (Des Sanct) | NS Ga SA | any | curse missile 281 |
| 3 | 25 | Heal (Mani) | Ga Gi SS | NPC | after 6 ticks, if Hits ≤ Str: **Hits += (Str − Hits) / 2** |
| 3 | 26 | Swarm (Kal Bet Xen) | BM NS MR | self | 7..10 insects (517) |
| 3 | 27 | Protect All (Vas Uus Sanct) | MR Ga Gi SA | party | Protected |
| 3 | 28 | Paralyze (An Por) | NS SS | item | missile 408 |
| 3 | 29 | Peer (Vas Wis) | NS MR | self | shows the map |
| 3 | 30 | Poison (In Nox) | BP BM NS | item | missile 424 |
| 3 | 31 | Sleep (In Zu) | BP NS SS | item | missile 72 |
| 4 | 32 | Conjure (Kal Xen) | MR SS | self | L = level clamped 2..7, lo = max(1, L/2); count = `rndRange(L, lo)`, each a random pick from bird, rabbit, rat, fox, snake, deer, wolf (index lo..L) |
| 4 | 33 | Lightning (Ort Grav) | BP MR SA | any | missile 807: 8 lightning (no armour, no Str bonus), lucky, explodes, radius 7 |
| 4 | 34 | Mark (Kal Por Ylem) | BP BM MR | item | target must be a **virtue stone** (330); stores the Avatar's x,y in the stone and z in its quality; fizzles on a vehicle or while the party is told to wait (flag 57) (`BG:U7/inter/uccomm4.c:UC_MarkVirtueStone`) |
| 4 | 35 | Mass Curse (Vas Des Sanct) | NS MR Ga SA | self | each non-party enemy within 30, 2/3 chance: Cursed after dist/3 + 5 ticks |
| 4 | 36 | Recall (Kal Ort Por) | BP BM MR | item | a virtue stone: after 7 ticks the party is set to follow and teleports to its mark (`UC_RecallVirtueStone`) |
| 4 | 37 | Reveal (Wis Quas) | BM SA | self | clears Invisible on items in 12 probes around the Avatar (x ±22, y −14..+18) |
| 4 | 38 | Seance (Kal Wis Corp) | BM NS MR SS SA | self | lets the party talk to Skara Brae's ghosts (flags 434–443) until 07:00 if cast before 06:00, else until midnight |
| 4 | 39 | Unlock Magic (Ex Por) | BM SA | item | a magically locked door or wall (frame with (f+1) % 4 = 0): frame −= 3 after 7 ticks |
| 5 | 40 | Charm (An Xen Ex) | BP NS SS | any | missile 80 |
| 5 | 41 | Dance (Por Xen) | BM MR Ga | self | enemies within 25 with 5 < Int < 25 dance for 50..75 ticks |
| 5 | 42 | Dispel Field (An Grav) | BP Ga SS SA | item | deletes an energy (768), fire (895), poison (900) or sleep (902) field |
| 5 | 43 | Explosion (Vas Flam Hur) | BP BM MR SA | any | missile 78: 16 fire, explodes, radius 7 |
| 5 | 44 | Great Heal (Vas Mani) | MR Ga Gi SS | any | at once: an NPC's Hits = Str (full heal); no fizzle on a non-NPC |
| 5 | 45 | Invisibility (Sanct Lor) | BM NS | any | after 5 ticks Invisible |
| 5 | 46 | Fire Field (In Flam Grav) | BP SS SA | any | fire field at (x+1, y+1) for 101 ticks |
| 5 | 47 | Mass Sleep (Vas Zu) | NS Gi SS | self | every non-party NPC within 25: Asleep (no resistance roll) |
| 6 | 48 | Cause Fear (Quas Wis) | NS MR Ga | self | live non-party NPCs within 25 with Int > 5: combat, Flee mode, fleeing the Avatar |
| 6 | 49 | Clone (In Quas Xen) | BM NS MR Gi SS SA | NPC | after 5 ticks a temporary copy of the NPC beside it, with its schedule, not in the party (`BG:U7/inter/uccomm2.c:UC_Clone`) |
| 6 | 50 | Fire Ring (Kal Flam Grav) | BP MR SS SA | any | 12 fire fields on a 5×5 ring around the target, each for 31..35 ticks |
| 6 | 51 | Flame Strike (Vas In Flam Grav) | BP BM SA | self | a fire field under each enemy within 25, at z = 0, for 31..45 ticks |
| 6 | 52 | Magic Storm (Vas Oort Hur) | BM NS MR SA | self | rain; from tick 9 to 71 a lightning strike every 3..8 ticks on a random enemy within 45, 1..12 damage of type 3 |
| 6 | 53 | Poison Field (In Nox Grav) | BP NS SS | any | poison field, **never expires** |
| 6 | 54 | Sleep Field (In Zu Grav) | BP Gi SS | any | sleep field, never expires |
| 6 | 55 | Tremor (Vas Por Ylem) | BM MR SA | self | NPCs within 40 stagger; screen shake; **no damage or status** |
| 7 | 56 | Create Gold (Rel Ylem) | MR SS | item | lead chunks (915) → gold nuggets (645), quantity × 10 |
| 7 | 57 | Death Bolt (Corp Por) | BP NS SA | any | missile 527 (below) |
| 7 | 58 | Delayed Blast (Tym Vas Flam) | BP BM MR SS SA | any | an invisible marker explodes at tick 13: weapon 621, 30 fire, radius 7 |
| 7 | 59 | Energy Field (In Sanct Grav) | BP MR SS SA | any | energy field for 201 ticks (blocks; no contact effect) |
| 7 | 60 | Energy Mist (In Hur Grav Ylem) | BM NS MR SA | any | continuous missile 399: 10 magic, homing, auto-hit, explodes, radius 3, spares the party |
| 7 | 61 | Mass Charm (Vas An Xen Ex) | BP NS MR SS | self | each enemy within 25, 2/3 chance: charmed |
| 7 | 62 | Mass Might (In Vas Por) | BP MR Gi | party | Might (2.3) |
| 7 | 63 | Restoration (Vas Mani) | MR Ga Gi SS | party | clears paralysis and poison; full heal |
| 8 | 64 | Armageddon (Vas Kal An Mani In Corp Hur Tym) | all eight | self | below |
| 8 | 65 | Death Vortex (Vas Corp Hur) | BM NS MR SA | any | continuous missile 639: 12 lightning, homing, explodes, radius 4, spares the party |
| 8 | 66 | Mass Death (Vas Corp) | BM NS MR Ga Gi | self | below |
| 8 | 67 | Invisible All (Vas Sact Lor, sic) | BP BM NS MR | party | Invisible |
| 8 | 68 | Resurrect (In Mani Corp) | Ga Gi SS SA | item | a body: below |
| 8 | 69 | Summon (Kal Vas Xen) | BM MR Ga | self | below |
| 8 | 70 | Swordstrike (In Jux Por Ylem) | BP NS MR | any | missile 287: 35 normal (+ Str bonus), lucky, explodes, radius 6 |
| 8 | 71 | Time Stop (An Tym) | BM MR Ga | self | clock hold = 100 steps |

**Missile spells** (Curse, Paralyze, Poison, Sleep, Charm and the damage spells) call
`SetAttack_i(weapon, target, caster)` and resolve as weapon hits (4.4–4.6): a zero-damage missile
uses **the caster's Intelligence as the resistance R**, so a high-Int Avatar lands sleep and charm
more often. In the Black Gate every status missile has damage 0 [data: STATIC/WEAPONS.DAT]: Curse
(281), Paralyze (408), Poison (424), Sleep (72, type magic) and Charm (80). **Sleep, Charm, Poison and
Death Bolt are auto-hit; Curse and Paralyze are not**, so they must first pass the ranged to-hit roll
(caster's Combat + 6 against the target's Combat, 4.3) before the resistance roll.

**Light.** `CauseLight(n)` **overwrites** the counter (Light after Great Light shortens it); the
counter drops by 1 per palette update, only while the light palette shows, i.e. at night or in a
dungeon; by day it is banked (`BG:U7/inter/uccomm4.c:UC_CauseLight`,
`BG:U7/main/palette/worldpal.c:updateLight`).

**Death Bolt.** Two usecode paths exist. On the `_Combat` event with a non-Avatar target,
`DeathBoltSpell_i` kills outright (127 damage) **if the Avatar's Int exceeds the target's** and the
target can die. `DeathBoltHit_i` (0x689) instead does `if RollToWin(targetInt, 16)` then Hits−1 and
50 damage: as written, **a higher-Int target dies more often**, the reverse of every other
resistance (a bug). The data settles which runs where [data: STATIC/WEAPONS.DAT]: the spell's
missile 527 has usecode **0x679 = `DeathBoltSpell_i`**, so the Avatar's Death Bolt kills any mortal
target of lower Intelligence outright and does nothing to the rest; `DeathBoltHit_i` (0x689) is the
usecode of shape 397, the charged death-bolt item that liches (two charges) and some mages carry
(EQUIP lists 9, 10, 14), so the inverted roll is what **monsters' death bolts** do to the party.

**Mass Death.** Every NPC within 25 except the party, Lord British and Batlin, unless `cantDie`,
takes Hits − 2 then 50 damage (type 0: ignores armour, respects immunity) after dist/3 + 5 ticks;
**if anyone was hit, every active party member takes Hits − 2**, left at about 2 HP.

**Armageddon** (`BG:U7/inter/uccomm2.c:UC_Armageddon`): for NPC numbers 1..356 inclusive, unless the
shape is Lord British (466) or Batlin (482): frame 13, HP −10, Dead. The Avatar (NPC 0) is never
touched; companions die; no bodies are made. Then `ArmageddonDone = 1` (saved): **no egg ever hatches
again** (`BG:U7/main/itemcmd.c:Item_hatch`) **and no guard is ever called**
(`BG:U7/main/combat/crime.c:Combat::callGuards`). The usecode also sets rain, shakes the screen and
sets `$CAST_ARMAGEDDON` (flag 30).

**Resurrect.** The NPC number is read from the body: `n = (quality & 3)·128 + (quantity & 0x7F)`.
It fails if bit 4 of the quality is set (a temporary creature's body), n = 0 (the Avatar), or **the
Avatar is on a vehicle** (`BG:U7/main/death.c:GetBodyNpc`). `ResurrectBody` moves the body's
contents back, clears Dead, Asleep, Charmed, Cursed, Paralyzed, Poisoned, Protected and Invisible,
sets HP = Str and the Loiter schedule, and rejoins the party if the NPC was on the dead-party list.
The usecode queues `Resurrect_i` **before** testing `IsMagicOK`, so in sparkle weather the body
still rises while the spell "fizzles".

**Summon.** Pick one of 13 types uniformly and accept with probability weight/100, repeating until
one is accepted (so P ∝ weight); count = base ± `rndRange(max(1, base/2), 1)`, sign 50/50:

| Creature | Weight | Base | | Creature | Weight | Base |
|---|---|---|---|---|---|---|
| Skeleton | 5 | 5 | | Wingless gargoyle | 5 | 1 |
| Dragon | 15 | 1 | | Gargoyle warrior | 14 | 1 |
| Ghost | 5 | 5 | | Headless | 5 | 3 |
| Troll | 5 | 1 | | Liche | 10 | 1 |
| Mage | 5 | 2 | | Mongbat | 5 | 5 |
| Cyclops | 5 | 2 | | Scorpion | 5 | 2 |
| Drake | 5 | 2 | | | | |

Base 1 gives 0 or 2, so **a summoned dragon fails half the time**. Summoned creatures join the
good side, in combat if the Avatar is, else following (`BG:U7/inter/uccomm5.c:UC_Summon`).

**Time Stop:** `GameTime.hold = 100`; each step counts it down instead of advancing the clock; actions
of non-party NPCs do not run and non-party combatants skip their turns
(`BG:U7/main/gtimer.c`, `BG:U7/main/action.c:Action::canRun`, `attack.c`): 100 steps of party-only time.

**Fields** (`BG:U7/main/collide.c:ApplyContactEffect`; checked when an NPC moves and 10 % of steps
for each standing NPC): fire field and campfire 2..3 damage of type 1; poison field at frame ≥ 6
poisons (no roll) and then shrinks; sleep field at frame ≥ 6 sleeps and shrinks; caltrops 1.

### 5.4 Magic items

| Item | Effect | Citation |
|---|---|---|
| Potion 340, frame 0 (blue) | Asleep | `BG:usecode/Potion.use:Potion` |
| frame 1 (yellow) | heal `rndRange(12, 3)` = 3..12, capped at Str | same; `UTIL.use:ChangeHits_i` |
| frame 2 (red) | clears poison, paralysis, sleep, charm, curse | same |
| frame 3 (green) | Poisoned | same |
| frame 4 (orange) | clears Asleep (and puts Penumbra back to work) | same |
| frame 5 (purple) | Protected | same |
| frame 6 (white) | light counter = 100 | same |
| frame 7 (black) | Invisible | same |
| Ring of invisibility (296) | equip: Invisible; unequip: visible. While worn, invisibility ends only at 5/10000 a tick, **and then the ring is destroyed** | `RingOfInvisibility.use`; `BG:U7/main/bogus.c:WearOffInvisibility` |
| Ring of regeneration (298) | worn: every 101 ticks, if Hits < Str, +1 HP, then a 1/100 chance the ring is destroyed | `RingOfRegeneration.use` |
| Ring of protection (297) | no usecode, no engine case: **+2 armour** while worn, no immunity [data: STATIC/ARMOR.DAT] | — |
| Fire wand (630), lightning wand (629) | `SetAttack_i(wand, target, _Avatar)`: **always fired as the Avatar**, whoever holds it. Fire wand: 10 fire, range 16; lightning wand: 8 lightning, range 16, paralyses; both use charges (quality) and are **not** deleted when empty [data: STATIC/WEAPONS.DAT] | wand usecode; `cbattack.c` |
| Magician's Wand (792) | a weapon: 8 magic damage, range 20, lucky, **no ammunition or charges** [data: STATIC/WEAPONS.DAT] | — |
| Firedoom staff (553) | two-handed: 20 fire, range 20, homing, explodes (radius 7), charges [data: STATIC/WEAPONS.DAT] | — |
| Arcadion (the Black Sword's gem) | "restores" mana by adding MaxMagic: overfills | `ArcadionUsable_i.use:ArcadionRestoresMagic_i` |
| Statue of Truth (Isle of Fire) | once: Int, MaxMagic, Mag set to 30 | `Statue.use` |

Colour names come from shop lists and the apothecary's book (`BG:usecode/Book.use`); frames 1 and 3
by elimination. A potion drunk counts as taking it (`StealItem_i`), so drinking someone else's is
theft.

### 5.5 Mana

- **Maximum mana** is the separate `magic` field (MaxMagic), not Intelligence; trained toward Int
  (3.4), capped at 30 by the engine.
- **Hourly regeneration** for every human-class NPC with mana < MaxMagic:
  `mana = (unsigned char)(mana + MaxMagic + 1) / 2`, and +1 if that changed nothing: half the deficit,
  at least 1 (`BG:U7/main/itable.c:UpdateNPCStatus`). No food condition.
- **Sleeping** h hours: +2 mana an hour up to the maximum, for members with food ≥ 10 (11.4).
- **New game:** the Avatar's mana is set to its maximum (`BG:U7/common/itemovr1.c:RestoreAvatarMana`).
- Drain-mana weapons: `mana = RandomBetween(0, mana)` (4.6).

### 5.6 When magic does not work

- **The only switch is "sparkle" weather.** `IsMagicOK_i` is false exactly when the weather is 3
  (`BG:usecode/UTIL.use:IsMagicOK_i`); every spell tests it. Sparkle is set by weather eggs
  (`BG:U7/main/trigger.c:Egg_addWeather`); the Weather spell will not clear it; rain from Magic
  Storm or Armageddon replaces it.
- **Where the sparkle eggs are** [data: STATIC/INITGAME.DAT, U7IREG regions]: 14 of the map's 317
  weather eggs set sparkle, all with 100 % probability and (but one) no time limit:
  - **inside each generator**: (2664, 831) by the Tetrahedron's arrival point (2663, 845);
    (599, 1271) by the Sphere's (600, 1288); (1855, 2819) by the Cube's (1855, 2846) — **no spell works
    inside the three generators**;
  - (2918, 2411), beside the permanent moongate at (2921, 2400) (7.2), the spot the north-west Orb destination leads to once the Time Lord has fixed
    the Orb (2919, 2402);
  - ten eggs in a haunted complex in the far north-east, x 2759–2911, y 219–385 (with "Fear",
    "GetMad" and haunting eggs; crystal ball quality 4 shows (2807, 215)), one of them limited to 10
    minutes.
- **The ether disruption is dialogue only.** When the Tetrahedron is destroyed (`$TetraGone`, flag 3,
  `BG:usecode/EnclosedPrism.use:DestroyTetra_i`) mages say magic and the carpet are unreliable
  (Nystul, Rudyom, Wis-Sur), but no spell, the casting code or `LaunchCarpet_i` tests the flag. The
  Avatar's magic works throughout.
- The Ethereal Ring only admits the Avatar to the Tetrahedron (8.4).
- After Armageddon, magic still works but eggs and guards are gone (5.3).

### 5.7 Casting in combat

Combat casting (double-click with the book in hand, or the Avatar's AI) passes event 4 (`_Combat`)
(`BG:U7/main/use.c:Use`, `combatai.c`). **Only Fire Blast, Paralyze, Lightning, Explosion,
Swordstrike and Death Bolt treat `_Combat` as a cast**; every other spell does nothing on that event,
**but the mana and reagents are spent first** (`cast.c:TryToCastSpell`). Douse, Ignite and
Telekinesis run their hit branch on the caster; Create Gold tries to turn the caster into gold and is
refused by the engine **(inferred from the usecode; not play-tested)**. Heal and the like must be
cast from the open spellbook.

---

## 6. Inventory, equipment & economy

### 6.1 Weight and bulk

- **Weight** of an item = WGTVOL weight × quantity for stackable types; **gold coins (644) and
  reagents (842) weigh a tenth**, minimum 1 (`BG:U7/common/weight.c:Item_getWeight`). A container
  weighs its contents recursively (`DetermineWeightOfContents`).
- **Carrying capacity** of a person: `added + contents > effective Str × 2 × 10` fails
  (`BG:U7/main/bogus.c:CanCarryWeight`); units are tenths of a stone **(inferred from the ×10)**.
  It applies to any NPC body, curse and Might included (2.3).
- **Bulk** of a container: `addedBulk + contentsBulk >= capacity` fails, capacity 0 = unlimited;
  contents are counted one level deep and quantity is ignored, so a stack of 50 arrows has the bulk
  of one (`bogus.c:CanHoldBulk`, `weight.c:DetermineBulkOfContents`).
- The HackMover cheat skips both.
- **Values** [data: STATIC/WGTVOL.DAT, 1024 × (weight, bulk) bytes]: weapons and armour are in 4.15
  (plate armour 100, chain armour 70, two-handed sword 40, sword 20, bow 25). Others: gold coin 1 per
  coin before the ÷10 (so 10 coins weigh 1), gold nugget 1, gold bar 10, reagent 1 (÷10), food 2,
  bottle 1, torch 5, spellbook 20, gem 5, powder keg 120. A body or crate weighs 100–150. Container
  bulk capacities: **backpack 150**, bag 70, basket 50, box 30, chest 200, crate and barrel 250. The
  starting Avatar (Str 18) can carry 360.
- Lit light sources may only be held in the hands, and never put in containers (except the fire
  sword and firedoom staff) (`BG:U7/main/equip.c:CanEquipInSlot`). Locked chests (522) and sealed
  boxes (798) refuse items (`bogus.c`).

### 6.2 Equipment slots

Twelve slots per NPC (`BG:U7/main/equip.c`, `NUM_EQUIP_SLOTS 12`). The engine fixes some uses;
the rest come from each shape's READY.DAT slot type, which now names them [data: STATIC/READY.DAT,
159 records; a shape with no record gets type 0]:

| Slot | Use | Evidence |
|---|---|---|
| 0 | backpack; **any** item may go here (shapes without a READY record, the backpack included, have type 0) | `UnequipItem` puts items into slot 0's container; `CanEquipInSlot` lets any item into slots 0–2; READY.DAT |
| 1 | weapon hand | `Use`, `SelectWeapon`, light sources |
| 2 | off hand: any one-handed item, shields included (shields are type 1, so either hand takes one) | two-handed items fill 1 + 2 (ready type 20); no READY record uses type 2 |
| 3 | belt: accepts only weapons (ready types 1, 2, 20); a container here takes unequipped items; excluded from armour; no READY record uses type 3 | `CanEquipInSlot`, `DealDamage` |
| 4 | neck: amulets (955), gorgets, leather collar | `BG:U7/inter/uccomm7.c:UC_WearingFellowship`; READY.DAT |
| 5 | torso: body armour, cloak, top, kidney belt, the Avatar costume | READY.DAT |
| 6, 7 | rings (ready type 6 fits either); **gloves and gauntlets fill both** (ready type 21) | `CanEquipInSlot`; READY.DAT; the Ethereal Ring is tested in 6 or 7 |
| 8 | quiver: arrows, bolts, sling and musket ammunition | `FindWeaponAmmo`; READY.DAT |
| 9 | head: helms, coif, hood; dropped by a fleeing companion after slots 1, 2, 8 | READY.DAT; `combatai.c:FleeStep` |
| 10 | legs: leggings, greaves, pants (and a diaper) | READY.DAT |
| 11 | feet: shoes, boots, swamp boots (588 tested here) | `BG:U7/common/sortitem.c` (`FEET_SLOT 11`); READY.DAT |

READY.DAT also has types 15 (the triple crossbow's bolt projectile 948) and 18 (tongs), which match
no slot and so can never be worn, and type 0 with the "spell" bit for every spell missile and the
dragon breath.

Equipping or unequipping rings 296/298, torches and light sources runs their usecode at once
(`equip.c:HasEquipUsecode`). Taking something off a party member puts it in the backpack, else in
the belt container, else in the belt slot, else on the ground (`equip.c:UnequipItem`).

### 6.3 Money

- **Gold coins (644)** are the only currency shops accept. **Party gold** = coins carried by
  standing (not downed) members, excluding coins inside locked chests (522) or sealed boxes (798)
  (`BG:U7/main/bogus.c:CountHeldItems`); paying fails without taking anything if the total is short
  (`BG:U7/inter/uccomm6.c:UC_RemovePartyItems`).
- **Gold nuggets (645) and bars (646)** are exchanged by Cynthia at the Britain mint: 10 gold a
  nugget, 100 a bar, all at once, only while she is at her desk (`BG:usecode/Cynthia.use:Cynthia`).
- **Gems** sell to Sean the jeweller for 30 each (he sells them for 75); he refuses the whole lot if
  you carry a worthless gem (frames 12–13) (`BG:usecode/Sean.use`).
- **There is no general buy-back.** The only buyers are the mint, Sean, Kessler (50 per vial of
  silver serpent venom), Willy (bread, 1 a loaf in lots of 5; flour 4 a sack), Brownie (pumpkins, 1),
  Mack (eggs, 1) and Thurston (a sack of wheat, 10 once) (`BG:usecode/<name>.use`).
- Create Gold turns lead into nuggets (5.3); thieves (the Thief schedule) steal the first gold or
  temporary item from the Avatar's top-level inventory (9.3).

### 6.4 Shops

**The shared sale** (`BG:usecode/UTIL.use:~SellItem_i`): a quantity slider (usually 1..20, 1..5 at
some shops), gold ≥ price × units, the goods given to the party (frame 0 for "any frame"), and gold
taken **only after** the goods fit; otherwise "cannot carry" or "not enough gold". Goods sold this
way get the engine's *temporary* flag (`BG:U7/main/bogus.c:GiveItemsToParty`); what that does to
carried goods was not traced (18.1). **No shop checks the Fellowship medallion: there is no
Fellowship discount.** The only haggling is Wis-Sur's (below).

**Weapons** (gold):

| Shop | Goods |
|---|---|
| Budo (Buccaneer's Den) | club 20, dagger 20, bow 40, sword 100, halberd 250, arrows 25/12, bolts 30/12 |
| Dell | dagger 10, mace 15, sword 50, two-handed hammer 60, two-handed sword 80, club 15, sling 10, bow 30, arrows 10/12, bolts 15/12 |
| Grayson (Britain) | sling 20, dagger 20, spear 25, mace 20, sword 100, throwing axe 25, two-handed axe 100, two-handed sword 250 |
| Kliftin (Jhelom) | club 5, main gauche 20, dagger 10, mace 15, morning star 15, sword 60, halberd 150 |
| Richter | dagger 12, spear 25, morning star 25, mace 20, sword 65, two-handed sword 175, halberd 200 |
| Zorn (Minoc) | throwing axe 20, dagger 12, mace 15, sword 70, two-handed sword 125, two-handed axe 70 |
| Inforlem (Terfin) | throwing axe 18, two-handed axe 50, boomerang 12 |
| Coop (bowyer) | bow 40, crossbow 125, triple crossbow 400, arrows 25/12, bolts 30/12 |
| Jordan (bowyer) | bow 35, crossbow 110, triple crossbow 350, **magic bow 400**, arrows 20/12, bolts 20/12 |

**Armour and clothing:**

| Shop | Goods |
|---|---|
| Budo | great helm 200, plate armour 325, plate leggings 200, gorget 40, scale armour 100, gauntlets 25 |
| Dell | leather helm 25, wooden shield 15, leather leggings 25, chain leggings 70, leather armour 40 |
| Grayson | crested helm 75, spiked shield 60, leather armour 50, chain armour 150, plate armour 300, leather gloves 20 |
| Kliftin | crested helm 150, scale armour 120, gorget 30 |
| Richter | greaves 40, gauntlets 18, buckler 18, curved heater 35, spiked shield 22, great helm 150, plate leggings 160, **gorget 175** |
| Zorn | chain coif 80, chain armour 100, chain leggings 50, gauntlets 20, great helm 150, plate armour 300, plate leggings 120, crested helm 60 |
| Carlyn | heavy cloak 50, tunic 30, pants 30, dress 45, hood 10 |
| Gaye (Britain) | shoes 20, kidney belt 20, leather boots 40, tunic 30, dress 30, pants 30, swamp boots 50 |

**Provisions:**

| Shop | Goods |
|---|---|
| Greg (Britain) | torch 5, oil flasks 72/12, backpack 15, bag 8, shovel 20, powder keg 35, lockpick 10, hoe 20, bucket 8 |
| Dell | torch 4, backpack 12, lockpick 8, bucket 2, swamp boots 40, bedroll 15 |
| Budo | torch 5, lockpick 10 (**1 after you buy his ship**, flag 694) |
| Eldroth (Vesper) | torch 3, oil flasks 48/12, backpack 10, bag 3, shovel 10, hoe 10, powder keg 30, pick 12, bedroll 16 |
| Jehanne (Serpent's Hold) | torch 4, oil flasks **60 each** (offered "for a dozen" but sold singly), backpack 13, lockpick 10, powder keg 30, jug 3, cannon balls 10 |
| Aurvidlem (Vesper) | torch 4, oil flasks 60/12, shovel 12, powder keg 25, bucket 4, jar 2, cloth 3 |
| Betra (Terfin) | torch 4, oil flasks 72/12, bag 6, shovel 14, powder keg 35, bucket 3, jar 3, jug 2, wing scratcher 5, nail file 5, horn polish 2 |

**Food and drink** (food shape 377 frame in brackets; drinks are bottle 616: mead, ale, wine, milk):

| Shop | Goods |
|---|---|
| Lucy (Blue Boar, Britain) | mutton 6, beef 20, mead 15, trout 5, ham 20, Silverleaf 50, bread 4, cake 3, ale 5, wine 5 |
| Jeanette (Blue Boar) | the same, cheaper: 5, 18, 12, 4, 18, 45, 3, 2, 4, 4 |
| Apollonia (Trinsic) | mutton 3, bread 2, mead 7, flounder 3, Silverleaf 30, cake 2, wine 3, ale 2 |
| Zinaida | mutton 3, bread 2, mead 7, trout 3, Silverleaf 30, cake 2, wine 3, ale 2 |
| Mandy | mutton 6, bread 5, flounder 5, Silverleaf 50, wine 5, ale 5 |
| Carlyn / Phearcy | rations 12 for 10, trout 2, Silverleaf 25, cake 2, ham 10, wine 4, ale 3 |
| Denton (Serpent's Hold) | rations 16 for 10, bread 6, trout 3, ham 15, cake 1, grapes 3, cheese 3, mead 10, wine 5, ale 2, milk 4 |
| Daphne (Jhelom) | jerky 25 for 10, mead 5, fish 3, ham 10, Silverleaf 20, ale 2, wine 2 |
| Boris (New Magincia) | jerky 12 for 10, mead 5, fish 5, ale 2, wine 1 |
| Polly (Paws) | jerky 12 for 10, mead 4, grapes 1, cheese 4, bread 2, ale 1, wine 2 |
| Rutherford (Minoc) | cheese 7, mead 10, grapes 2, Silverleaf 35, bread 3, ale 3, wine 5 |
| Fred (butcher) | mutton 3, beef 20, fowl 3, ham 20, trout 5, flounder 7, meat on a spit 3, dried meat 2 for 10 |
| Kelly (produce) | eggs 12 for 12, apple 3, banana 3, carrot 3, pumpkin 4, grapes 3 |
| Willy (baker) | bread 4, cake 3, rolls 4, pastry 3 |
| Ansikart (Vesper) | rations 14 for 10, cake 5, ham 10, wine 9, ale 2 |
| Forbrak | jerky 12 for 10, flounder 2, ham 9, bread 1, cheese 3, grapes 1, milk 3, mead 7, ale 1, wine 2 |
| Yongi (Vesper) | rations 20 for 10, bread 4, flounder 4, mead 5, wine 1, ale 1 |

Silverleaf is "no more" once the Yew logger stops cutting (flag 299). Morfin (Paws) sells meat outside
the shared routine and takes the gold first (`Morfin.use`).

**Reagents** (gold each):

| Shop | BP | BM | NS | MR | Ga | Gi | SS | SA |
|---|---|---|---|---|---|---|---|---|
| Mariah (Lycaeum) | 8 | – | 6 | 7 | 1 | 2 | – | – |
| Nicodemus | – | 3 | 5 | 5 | 2 | – | 3 | – |
| Nystul (Britain) | 10 | 6 | – | 10 | – | 4 | – | 8 |
| Rudyom (Cove) | 5 | 3 | – | 5 | – | 2 | – | 4 |
| Sarpling | – | 2 | – | – | 1 | 1 | – | 3 |
| Wis-Sur (after `$TetraGone`; before it he haggles from BP 34, BM 16, MR 32, SS 20, SA 25) | 8 | 4 | – | 8 | – | – | 5 | 6 |

**Potions:** Kessler (Britain): poison 15, curative 150, illumination 50, sleep 15, protection 150,
invisibility 100, healing 150, awakening 30. Sarpling: invisibility 60, illumination 110. Wis-Sur:
sleep 30, protection 150, curative 150, awakening 10 (haggled before `$TetraGone`).

**Spells** (`~SellSpell_i`; a spellbook in the party, gold ≥ price, refused if known; no level check):

| Vendor | C1 | C2 | C3 | C4 | C5 | C6 | C7 | C8 |
|---|---|---|---|---|---|---|---|---|
| Nicodemus, Rudyom | 25 | 45 | 65 | 85 | 115 | 135 | 155 | 185 |
| Nystul | 35 | 55 | 85 | 95 | 125 | 145 | 165 | 195 |
| Mariah | **40, 60, 80, 100 by list position**, whatever the circle (bug, 15) | | | | | | | |
| Wis-Sur | 30 | 50 | 70 | 90 | 120 | 140 | – | – |

Each vendor sells four spells per circle; together they cover all 64 spells of circles 1–8
(lists in `BG:usecode/Mariah.use:MariahSellsSpells_i`, `Nystul.use`, `Nicodemus.use`, `Rudyom.use`,
`WisSur.use`).

**Vehicles** (deeds are scrolls whose quality matches the vehicle): ships from Budo ("The Lusty
Wench", 800), Clint ("The Beast", 800), Gargan ("The Scaly Eel", 600), Russell ("The Nymphet", 600),
Jehanne ("Constellation", 600), Owen (1000); Lord British gives one free (`LordBritishGivesShip_i`).
Horse-and-carriage titles: Diane (Britain) 120, Petre (Trinsic) 60.

**Jewellery:** Sean: gem 75, gold ring 100, wedding ring 150, ankh 200.

**Wis-Sur's gargoyle haggle** (`BG:usecode/WisSur.use:~GargoyleHaggle_i`), list price p: you offer
0..1.5p on a slider. 0 = no sale; ≥ his asking price = accepted (you can overpay); < p/4 = insulted,
the talk ends. Otherwise r = Random(100): at ≥ p/2, r ≥ 30 gives a counter-price, else he accepts;
at p/4..p/2, r ≥ 15 counter, 5..14 refuse, < 5 "sold too cheaply" but charges the asking price.
Counter = p − Random(2(p − offer)), at least offer + 1. **There is only one round**: the loop's back
edge is unreachable.

### 6.5 Food and nourishment

- **Scale:** 0..31 (`BG:U7/common/npcref.c:Npc_changeFood`). ≥ 10 fed; 5–9 hungry; 1–4 very
  hungry; 0 famished (`BG:U7/main/u7npc.h`, `BG:U7/main/itable.c`).
- **Consumption:** a party member loses **1 point an hour** while above 0 (`itable.c:UpdateNPCStatus`).
  A full stomach (31) lasts 21 hours before hunger (food 9).
- **Effects** are in 11.2.
- **Eating** (`BG:usecode/BargeType_i.use:FeedMember_i`): use the food, then click a party member who
  is not asleep, paralysed or dead. Above 24 they say "No, thank thee." and **the food is not used
  up, but its value is added anyway** (the add sits outside the else); otherwise one item is consumed
  and its value added (clamped at 31).

Food item 377, nourishment by frame. The values live in usecode, not in a data file
(`BG:usecode/FoodItem.use:FoodItem`); the names are the game's own frame names [data: STATIC/TEXT.FLX
entries 1291–1322, which follow the reagent names 1280–1287 in frame order]:

| Frame | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Item | bread | bread | rolls | fruitcake | cake | pie | pastry | sausage | mutton | beef | fowl | ham | trout | flounder | meat | dried meat |
| Food | 4 | 6 | 2 | 5 | 3 | 3 | 1 | 12 | 24 | 16 | 24 | 24 | 4 | 8 | 16 | 6 |

| Frame | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 31 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Item | apple | bananas | carrots | grapes | pumpkin | pumpkin | leeks | ribs | egg | butter | cheese | cheese | green cheese | potatoes | fish and chips | **silverleaf meal** |
| Food | 2 | 3 | 2 | 1 | 4 | 3 | 1 | 24 | 3 | 1 | 9 | 2 | 31 | 8 | 6 | **0** |

Most shops that offer "cake" hand over frame 5, which the game names a **pie**; rations and jerky are
"dried meat" (frame 15). **Silverleaf, the 20–50 gold delicacy, is worth 0**, while green cheese
(frame 28) fills a stomach completely. Any bottle (wine, ale, mead, milk, water) gives
1 (`Bottle.use`); garlic 2 (`Reagent.use`). **There is no drunkenness mechanic**; cups and goblets
give nothing.

### 6.6 Everyday items

| Item | Mechanic | Citation |
|---|---|---|
| Bandage | heals `rndRange(4,1)` = 1..4 HP, capped at Str; consumed | `BG:usecode/Bandage.use` |
| Lockpick | success if `rndRange(30,1) < Avatar's Dex` (always the Avatar's Dex): (Dex−1)/30. A quality-0 locked chest or door opens; a quality-255 chest is **trapped**: a powder-keg blast, then it opens; any keyed lock (quality ≠ 0) breaks the pick on chests and "strangely" fails on doors | `Lockpick.use` |
| Key | works when the key's quality equals the lock's; toggles closed ↔ locked | `Key.use:ToggleDoorLock_i` |
| Torch, lamp | lit with fuel `rndRange(60,30)`, −1 per 50 ticks while carried or placed: **1–2 game hours**; a spent torch (quality 255) cannot be relit | `UTIL.use:IgniteLight_i`; `BurnLight_i.use` |
| Sextant | position `((x−933)/10 E/W, (y−1134)/10 N/S)`; not under a roof | `Sextant.use` |
| Pocketwatch, clock, sundial | the time (the watch shows noon as "12 am"; the sundial works 06:00–20:59) | `Pocketwatch.use`, `Sundial.use` |
| Fishing rod | on water: P(catch) = min(fish within 15 tiles, 10)/10; a trout | `FishingRod.use` |
| Chicken coop | once per 3-hour period, 3/4 chance of an egg, **not okay to take** | `ChickenCoop.use` |
| Wool → thread → cloth → bandages | spinning wheel, loom, shears; no failure roll | `SpinningWheel.use`, `Loom.use`, `Shears.use` |
| Flour → dough → bread | flour on a table, dough in an oven with a hearth within 2 tiles: bread 60 ticks later | `KitchenItems.use`, `Dough.use`, `BakeBreadEgg_i.use` |
| Powder keg | used on the ground: explodes, the Avatar as attacker (4.8) | `PowderKeg.use` |
| Strength tester | a level from the user's Str band, −0..2 at random above 3; level 8 (Str ≥ 30, 1/3 chance) rings the bell and wins a stuffed dragon every time | `StrengthTester.use` |
| Crystal ball | quality 1..7 show fixed map areas | `CrystalBall.use` |
| Bedroll | unrolls into a bed (11.4) | `BedRoll.use` |

---

## 7. World structure & travel

### 7.1 The map

| Fact | Value | Citation |
|---|---|---|
| Size | 3072 × 3072 tiles; coordinates wrap | `BG:U7/common/coord.h`, `BG:U7/main/collide.c` |
| Regions | 12 × 12 superchunks of 256 × 256 tiles; each 16 × 16 chunks of 16 × 16 tiles (192 × 192 chunks) | `BG:U7/common/maps.c:GetRegionAt` |
| Resident | 4 regions in memory at a time | `maps.c:SetCurrentMap` |
| Height | z 0..15 | `BG:U7/common/barge.c` |
| Active window | the "cell window" around the camera (80 × 80 tiles): NPCs outside it are frozen except for the 15-minute schedule moves | `attack.c`, `BG:U7/main/appts.c` |
| Sextant origin | (933, 1134) = 0°, 0° | `Sextant.use` |

The engine supports several maps (`AddMap`), unused in the Black Gate **(inferred: for Serpent Isle)**.

### 7.2 Moongates and the Orb of the Moons

`BG:usecode/OrbOfTheMoons.use`:

- **Destination by direction.** Using the Orb, you click a spot; **the direction from the Avatar to
  the spot (0 = N clockwise to 7 = NW) becomes the gate's quality**, which indexes a fixed table
  (`~MoongateDestination_i`). A temporary gate (157 or 779) opens 2 tiles that way; the Avatar walks
  in; the Orb returns to the pack.
- **Throw-back.** Entering a gate, 1 time in 3 (`rndRange(3,1) = 1`, unless quality 8) **the Avatar
  alone is thrown back**, takes 3 damage of type 4 and lies down; otherwise the whole party moves
  (`EnterMoongate_i`).
- **Disabled** for good once the Sphere generator is destroyed (`$SphereGone`, flag 4); inside
  Trinsic it works only after the gate is opened (flag 87). Permanent map gates (776/777) near the
  Sphere are removed after it falls (`RemoveMoongatesEgg_i.use`).

| Direction | Destination (x, y, z) | Sextant |
|---|---|---|
| N | 1231, 1314, 0 | 18 S 29 E |
| NE | 261, 2826, 0 | 169 S 67 W |
| E | 519, 491, 0 | 64 N 41 W |
| SE | 1855, 402, 0 | 73 N 92 E |
| S | 1023, 2435, 1 | 130 S 9 E |
| SW | 2175, 2338, 0 | 120 S 124 E |
| W | 567, 1609, 0 | 47 S 36 W |
| NW, after the Time Lord fixes the Orb (flag 308) | 2919, 2402, 2 | 126 S 198 E |
| NW before that | 2879, 1810, 0 | 67 S 194 E |

**The permanent moongates are eggs.** Shapes 776 and 777 (and the Black Gate, 305, and the trap
shape 200) have type class 7, the egg class, in TFA.DAT, so a placed moongate carries an egg record
[data: STATIC/TFA.DAT, INITGAME.DAT]. The nine map moongates are step-on eggs (criteria 4: the Avatar
walks into them) running `MoongateEgg_i`, which calls `EnterMoongate_i` with the gate itself; the
gate's quality (the egg's data1) picks the destination by the same table, quality + 1 being the
list index (`OrbOfTheMoons.use:~MoongateDestination_i`):

| Gate at | Quality | Leads to |
|---|---|---|
| (2881, 1807) | 0 | (1231, 1314) |
| (1233, 1311) | 1 | (261, 2826) |
| (263, 2823) | 2 | (519, 491) |
| (521, 488) | 3 | (1855, 402) |
| (1857, 399) | 4 | (1023, 2435) |
| (1026, 2432) | 5 | (2175, 2338) |
| (2177, 2335) | 6 | (567, 1609) |
| (569, 1607) | 7 | (2919, 2402) once the Orb is fixed, else (2879, 1810) |
| (2921, 2400) | 8 | (2879, 1810), and quality 8 is never thrown back |

So the permanent gates form a chain round Britannia; the 1-in-3 throw-back applies to them and moves
the Avatar back 2 tiles (`EnterMoongate_i` tests shapes 776/777/779). The eight
`RemoveMoongatesEgg_i` chunk-load eggs, which delete gates 776/777 within 10 tiles once the Sphere is
gone, sit beside eight of these gates; the ninth, at (2921, 2400), has none. Another 24 gate-shaped
eggs are plain teleporters (the Sphere's maze of gates at x 585-617, y 1258-1290 links them in pairs),
Isle of Fire teleporters, the Sphere's hourglass check and two "GetMad" eggs [data: same]. The code
never names gate colours.

### 7.3 Ships, the carpet and carts

Vehicles are *barges*: groups of objects that move together (`BG:U7/common/barge.c`).

| Rule | Detail | Citation |
|---|---|---|
| Steering | keys or mouse move the active barge **4 tiles a step** | `BG:U7/main/mainctrl.c:SteerVehicle` |
| Turning | 90° or 180° about the centre, refused unless width and height are both odd or both even; never 45° | `barge.c:Barge_canTurn` |
| Ships | at z 0, if the corner tile is water every tile of the new strip must be water | `Barge_isStripFree`, `Barge_checkTerrain` |
| Carts | on land every tile must be non-solid terrain | same |
| Carpet aloft (z > 0) | only object blocking is checked; terrain ignored; z ≤ 15 | `Barge_rise`, `Barge_descend` |
| Landing | the column from z 0 up clear and no solid terrain; else "I do not believe that we can land here safely." | `Barge_isOkayToLand`; `BG:usecode/FlyingCarpet.use` |
| Everyone seated | every member must be sitting (frames 10/26) before a launch | `BargeType_i.use:~IsPartySeated_i` |
| Ship deed | a scroll in the party with the sails' quality, else "The deed for this vessel must first be purchased." | `Sails.use` |
| Launching | every gangplank within 12 swings up (a blocked plank stops the launch); the sails unfurl | `LaunchShip_i.use` |
| Carts | need a draft horse within 16 tiles and a title scroll matching the horse | `CartUsable_i.use` |
| Carpet | no deed | `FlyingCarpet.use` |
| Casting a spell | leaves the vehicle | `cast.c:TryToCastSpell` |
| Resurrection | fails while the Avatar is on a vehicle | `death.c:GetBodyNpc` |

The Skara Brae ferryman ignores you until the Seance spell (flag 435); 2 gold out, free back
(`TheFerryman.use`).

### 7.4 Teleports

| Kind | Rule | Citation |
|---|---|---|
| Teleport egg | linked: to the egg (275) with matching quality in a 512 × 512 box; unlinked: to a region and cell; the whole party moves; the Avatar must stand at the egg's exact z | `BG:U7/main/itemcmd.c:Item_teleport` |
| Help spell | to (936, 1146, 0) once the password is known | 5.3 |
| Mark / Recall | virtue stones | 5.3 |
| Generator entries | only the Avatar enters; the party waits (flag 57) | 8.4 |
| Isle of Fire | 21 quality-coded destinations gated by flags and amulets | `IsleOfFireTeleportEgg_i.use` |

### 7.5 Horses

Horses only pull carts (7.3); there is no riding.

---

## 8. Dungeons

### 8.1 What changes underground

`InDungeon` is set when a mountain or cave roof shape (969, 983, 180, 182, 183, 324) covers the
Avatar's footprint above its head and the ceiling is below 15 (`BG:U7/main/collide.c:IsUnderMountain`,
`SetInDungeon`). Then:

| Effect | Citation |
|---|---|
| Night palette at any hour, unless a light spell or light source applies; the ceiling is masked from the view | `worldpal.c:updateDungeon`; `BG:U7/main/camera.c` |
| **Theft is never reported** | `BG:U7/main/combat/crime.c:ReportCrime` |
| Attacked NPCs never call guards | `combatai.c:RespondToAttack` |
| Monster and usecode eggs fire **only when their own roofed state matches** the Avatar's: dungeon eggs stay dormant while you are outside, and vice versa | `BG:U7/main/trigger.c:Egg_hatch`, `BG:U7/main/itemcmd.c:Item_runUsecode` |
| Music 52 on entering, 6 on leaving | `collide.c` |

Darkness has no rule beyond the palette (1.7): a party with no light fights and is seen as well as one
with torches **(inferred)**.

### 8.2 Traps and hazards

| Hazard | Mechanics | Citation |
|---|---|---|
| Missile-trap egg (usually the visible trap shape 200, itself an egg: 48 such traps fire arrows, fireballs, lightning or ether [data: STATIC/INITGAME.DAT]) | fires its weapon at the Avatar (range 60) or in a fixed direction (25); repeats every delay × 25 ticks if it has a delay | `trigger.c:Egg_fireMissile` |
| Fields | fire 2..3, poison, sleep, caltrops 1 (5.3) | `collide.c:ApplyContactEffect` |
| Swamp (flats 22, 67, 334, 335, at z 0) | **3 % per step** to poison, unless wearing swamp boots (588) in the feet slot or flying | `BG:U7/common/sortitem.c` |
| Damage eggs | each member (or one random member) takes 1..quality | `DamageParty.use`, `DamageGuyInParty.use` |
| Trapped chest | quality 255: a lockpick sets off a keg blast (6.6); Detect Trap shows it, Destroy Trap disarms it | `Lockpick.use` |
| Cube field | while the Cube stands, anyone without a caddellite helmet takes 30 (or 1..quality) | `CubeDamageEgg_i.use` |
| Tremors | screen shake only | `CauseTremor_i.use`, `Tremor.use` |

### 8.3 Levers, switches and doors

| Device | Rule | Citation |
|---|---|---|
| Lever quality 1..250 | swings every wall 845/828 with the same quality within 80 tiles | `BG:usecode/Lever.use:PullLever_i` |
| Lever quality 251..253 | a three-winch selector; a fourth lever opens the wall of quality 230/220/210 | `Lever.use:SelectWinch_i` |
| Lever quality 0 | meant to toggle lamp posts; always leaves them lit (15) | `Lever.use` |
| Switch | toggles drawbridges with matching quality within 15, and metal walls/portcullises in the region | `Switch.use` |
| Winch | toggles drawbridges within 15; a drawbridge with anything on it is blocked | `WinchUsable_i.use` |
| Slider eggs | open, close or toggle portcullises by quality | `Open/Close/ToggleSlidersEgg_i.use` |
| Secret walls | usable by hand only at quality 0 | `Wall_033C.use` |
| Magic locks | doors whose frame has (f+1) % 4 = 0; opened by Unlock Magic | 5.3 |
| Doors | NPCs open and close them on their paths (not non-sentient ones) [map: npcpath.c] | |

### 8.4 The generators

Three generators (Tetrahedron, Sphere, Cube) power Batlin's plan (`BG:usecode/EnclosedPrism.use`):

| | Tetrahedron | Sphere | Cube |
|---|---|---|---|
| Entry | Ethereal Ring worn (slot 6 or 7); only the Avatar goes in (party waits) | the Avatar alone | the Avatar alone; caddellite helmets against the field |
| Destroyed by | using the Enclosed Prism (frame 2), refused if an awake ethereal monster is within 40 | prism frame 0 | prism frame 1 |
| Result | `$TetraGone` (flag 3): mages' dialogue changes | `$SphereGone` (4): the Orb stops working; the Time Lord appears | `$CubeGone` (5) |

The prisms then become the keys of the Black Gate's barrier (13.4). First sight of each generator
gives 1000 party experience (500 each after halving) (`Seen*Egg_i.use`). Zorn makes one caddellite
helmet per chunk, needing at least as many chunks as party members (`Zorn.use`).

### 8.5 The Isle of Fire (Forge of Virtue)

Three shrine tests (Truth, Love, Courage) each grant a talisman and a permanent boost (3.2); Arcadion
is freed into the Black Sword; the three talismans placed around the Dark Core, with two lit sconces,
exile Exodus (flag 780), after which Lord British raises the Avatar's Str and Hits to 60
(`Statue.use`, `IsleOfFireTeleportEgg_i.use`, `ExileExodusEgg_i.use`, `LordBritish.use`). None of
this is required to win.

---

## 9. NPCs & conversation

### 9.1 Talking

Double-clicking an NPC out of combat runs its usecode with event 1, provided it is not in combat, is
within 3 z-levels and time is running (`BG:U7/main/use.c:Use`). Double-clicking a party member out
of combat also talks; in combat it opens the inventory.

**Conversation is a menu of keywords, not typing.** The usecode keeps a list of offered answers
(`TurnOn`/`TurnOff`, `push`/`pop`), the player clicks one, and a `converse { key("...") {...} }`
block runs the matching branch (`BG:U7/inter/keywords.c:AnswerList`, `BG:U7/main/convmgr.c`,
e.g. `BG:usecode/Markus.use:Markus`). New topics appear as the NPC mentions them. Time stops during a
conversation (1.3). (Ultima VI parsed typed words against keyword lists; Ultima VII replaced that
with the click list.)

Usecode can also tell whether the Avatar is wearing the Fellowship medallion (amulet frame 1 in the
neck slot, `BG:U7/inter/uccomm7.c:UC_WearingFellowship`): 54 NPC files react to it.

### 9.2 NPC states

| Property | Values | Citation |
|---|---|---|
| Alignment | neutral, good, evil, chaotic (`status & 0x18`); party = good | `BG:U7/main/u7npc.h` |
| Status flags | in party, dead, asleep, poisoned, paralysed, charmed, cursed, protected | same |
| Type flags | Might (0x10), fly/walk/swim/ethereal, "wants primary target", ... | `npcref.c`, `randstat.c` |
| Item flags | invisible (quality flag), temporary, okay to take | `BG:U7/common/item.c` |
| Schedule stack | 6 deep: a main work type plus helpers pushed on top | `BG:U7/main/u7npc.c:Npc_pushSchedule` |

"Sentient" means **the shape's MONSTERS.DAT Intelligence** is ≥ 6, not the NPC's own Int
(`BG:U7/main/combat/combatai.c:IsSentient`): only sentient NPCs witness crimes, call for help or
rally protectors (`crime.c:ReportCrime`, `combatai.c`). NPC numbers 0..255 are named NPCs with schedules; 256..355 are
spawned monsters and temporary creatures (`BG:U7/main/u7npc.h`, `NPC_COUNT 356`).

### 9.3 Schedules

`SCHEDULE.DAT` holds up to 8 entries per named NPC, each a 3-hour period, a work type and a place;
an NPC with no entry for the current period keeps its latest earlier entry
(`BG:U7/common/sche.c`) [map].

**Every 15 game minutes** `UpdateNpcSchedules` (`BG:U7/main/appts.c`) visits NPCs 0..255, skipping
party members, the paralysed, the dead, sleepers not on the Sleep schedule, NPCs on Wait, and
combatants in the window. An NPC already doing its scheduled work **within 25 tiles of the place**
(or on Patrol) is left alone. Otherwise it is woken if asleep and given the new schedule; inside the
window it walks there; outside, it is **teleported** straight there if the Avatar is ≥ 24 tiles from
the place, else placed 24–32 tiles from the Avatar and walks in (`BG:U7/main/actitem.c:PlaceNpcNearAvatar`),
or set to Wander if no spot is found. Stray NPCs are therefore pulled back every 15 minutes, and
**NPCs are never teleported in sight** [map: actmove.c].

Outside the active window NPCs do not move at all except for these jumps.

Work types (`BG:U7/include/activity.h`; behaviours from `BG:U7/main/schedule/*.c`) [map]:

| # | Type | What it does |
|---|---|---|
| 0 | combat | section 4 |
| 1, 2 | pace | walk W–E or N–S until blocked; bark at an NPC in the way |
| 3 | talk | walk to the Avatar and start a conversation at ≤ 3 tiles (`schetalk.c`) |
| 4 | dance | poses on the spot (`schedanc.c`) |
| 5 | eat | food onto a plate, sit, eat (`schefood.c`) |
| 6 | farm | cut crops with knife or scythe; crops never regrow (`schefarm.c`) |
| 7 | tend shop | wander near the counter; **walk up to the Avatar half the time when he is within 20 of the shop** (`scheshop.c`) |
| 8 | miner | break ore; at frame 0, 1/10 a gold nugget or gem (`schemine.c`) |
| 9 | hound | stay within 5 of the Avatar (`schehoun.c`) |
| 10 | stand | stand |
| 11 | loiter | random spots within 15 of the start, 1/3 street maintenance (`scheloit.c`) |
| 12 | wander | random spots within 15 of the *current* place (`schewand.c`) |
| 13 | blacksmith | the forge sequence (`scheforg.c`) |
| 14 | sleep | go to bed; light/shutter maintenance first (`scheslep.c`) |
| 15 | wait | nothing (companions told to wait) |
| 16 | sit | a random chair within 12 (`schesit.c`) |
| 17 | graze | animals within 7 (`schegraz.c`) |
| 18 | bake | flour to bread (`schebake.c`) |
| 19 | sew | wool to cloth to pants (`schesew.c`) |
| 20 | shy | keep away from the Avatar (`scheflee.c`) |
| 21 | lab | read, stir, make potions (`schealch.c`) |
| 22 | thief | follow the Avatar; at ≤ 2 tiles steal the first gold or temporary item in his top-level inventory (`schethef.c`) |
| 23 | waiter | conjure plates and food before seated diners (`scheserv.c`) |
| 24 | special | nothing in the Black Gate |
| 25 | kid games | tag (`schekids.c`, `schetag.c`) |
| 26 | eat at inn | sit, eat food in front, call for more (`scheeat.c`) |
| 27 | duel | archery or fencing practice; no real fights (`scheprac.c`) |
| 28 | preach | the Fellowship podium (`scheprch.c`) |
| 29 | patrol | follow path eggs (`schepatr.c`) |
| 30 | desk work | sit at a desk (`schedesk.c`) |
| 31 | follow Avatar | party members (10.3) |

"Street maintenance" (`schearea.c`, `schelght.c`, `scheshut.c`): lamplighters switch lamps off by day
(05:00–20:59) and on at night and open or close shutters.

### 9.4 Barks

NPCs bark short lines over their heads (hunger, fleeing, theft, schedules). A bark is not shown off
screen, occluded, above the ceiling, for an unconscious NPC or a mute monster [map: bark.c].

### 9.5 The Fellowship

- **The exam** (`BG:usecode/Batlin.use:BatlinGivesExam_i`): eight two-choice questions; **the answers
  do not matter**; any set gives flag 150 and Batlin's errand.
- **The induction** (`AskFellowshipQuiz_i`) **is the copy protection**: two of six questions about
  the Book of Fellowship, drawn once and stored (flags 50–55), answered on a 0..60 slider (ginseng
  reboilings 40; runes in the archaic script 31; natural places for mandrake 2; bandits in the
  illustration 6; body parts to armour 6; black pearls fewer than 1 in 10,000).
  - **Fail:** flag 56 and **Oink mode**, a global saved flag: every NPC except Batlin (NPC 26) runs
    the "cretin" routine of nonsense sentences and every engine text string reads "Oink"
    (`BG:U7/inter/usehook.c`, `BG:U7/main/text.c:GetGameText`, `BG:usecode/CretinUsable_i.use`).
    Passing a retake clears it.
  - **Pass:** the medallion (amulet frame 1), `$JoinFellow`, flag 145, and 500 party experience
    (250 each).
- **Membership changes no price.** Its only mechanical perk is **doubled gambling payouts**: Virtue
  Roulette 7× → 14×, Rat Race 3× → 6×, Triples doubled (`EndRouletteSpin_i.use`, `EndRatRace_i.use`,
  `EndTriplesSpin_i.use`). Batlin will not talk to a non-member wearing the medallion.

### 9.6 Crime

**What counts as theft** (`BG:U7/main/gamegump.c`, `BG:U7/main/bogus.c:MarkItemOkayToTake`):

- moving any item not flagged "okay to take" anywhere on the map: reported once per gump session
  (`ReportCrime(item, not hostile)`);
- putting such an item into a pack: BG's test is inverted, so this is reported (as **hostile**) only
  after a map-move theft has already been reported in the same session, and then every time (15);
- drinking a potion or eating that is not yours (`StealItem_i`); attacking innocents (4.10).

**`ReportCrime`** (`BG:U7/main/combat/crime.c:ReportCrime`):

1. Nothing in a dungeon.
2. **Witnesses:** NPCs in the window within **20 tiles** of the Avatar or of the item's outermost
   container, not in the party, not fleeing, sentient, **neutral**, not summoned, not on Wait, not a
   liche or ghost, alive and not paralysed. A sleeper on the Sleep schedule wakes and witnesses 1/3
   of the time (never NPC 150). The witness needs line of fire from the Avatar or the item; **there
   is no facing check**.
3. A witness already hounding you (1/3) or in combat makes the crime hostile.
4. If the Avatar is invisible the witness barks "I cannot see" but the crime is still noticed.
5. **Hostile:** the witness attacks the Avatar. **Not hostile:** it barks and starts the Hound
   schedule (following you).
6. Guards are called only if the crime was hostile and someone was alerted.
7. **If nobody noticed**, usecode 0x633 (hostile: `ReactToTheft_i`) or 0x63A (`ScoldTheft_i`) runs:
   party members scold; `ReactToTheft_i` then makes, 1 time in 8, **Dupre, else Shamino, else Iolo
   leave the party** (flags 746–748) (`BG:usecode/ReactToTheft_i.use`).

**Guards** (`crime.c:Combat::callGuards`): nothing after Armageddon; else n = 1..3 guards (shape 946)
appear near the Avatar, capped so hostile guards + n ≤ party size + 2; they are temporary and chaotic,
on an Arrest schedule over Combat. A guard within 2 tiles with line of fire runs usecode 0x625
(`ArrestAvatar_i`: bribe, jail or fight) [map: actmove.c]. Calls from a hit townsperson make the
guards attack outright unless one is already arresting (`RespondToAttack`).

**Murder** of a named NPC is simply combat: the victim's friends answer calls for help (4.10) and
guards come. There is no karma (Ultima VI's karma is gone); companions react only through the theft
scripts above.

---

## 10. Party

### 10.1 Size, joining and leaving

- **At most 8 including the Avatar** (`PartyMembers[8]`, `AddToParty`: `PartySize + 1 <= 8`; the
  Avatar is added as member 0, `BG:U7/main/party.c`). **A ninth join is a fatal error**: `AddToParty`
  calls `ReportError(0x6A01)`, which ends the program (`BG:U7/main/mem/errors.c:ReportError`). The
  usecode "join" topics test "party count < 8" first, but Spark's "hook" topic calls `JoinParty`
  with no check (`BG:usecode/Spark.use:Spark`), so meeting him with a full party crashes the game
  **(inferred from the two routines)**.
- **Joining** (`AddToParty`): in-party flag, alignment good, Follow schedule, attack mode Nearest,
  every carried item made okay to take, equipment refitted.
- **Leaving** (`LeaveParty`): alignment neutral, Wander schedule, and **okay-to-take cleared on the
  whole inventory**, so taking anything back from an ex-companion is theft [map].
- **Dying:** the body is made and the companion goes on the dead list (up to 12) (11.6).
- Companions join and leave by conversation ("join", "leave"); Spark's "hook" topic force-joins him
  (`Spark.use`, see 10.1); theft can make Dupre, Shamino or Iolo quit (9.6).

### 10.2 Companions' AI

Out of combat companions follow (schedule 31); "wait" sets the Wait schedule, which also exempts them
from teleports and combat mode (`party.c:PlacePartyAround`, `combat.c:BeginCombat`). In combat they
use their attack mode (4.9) and the shared AI; they flee at HP ≤ Str/4 (4.11). They cannot cast
(5.2).

### 10.3 Moving together

Formation is a fixed table of slots in pairs behind the Avatar that turns in 90°/180° steps
(`BG:U7/main/partymov.c`) [map]; unconscious members drop out each step. A lost member paths to the
Avatar; if that fails and it is off screen it is placed at a random spot 22–26 tiles away just past
the screen edge on its own side (`party.c:FindArrivalSpot`). Teleports place the party in the 8 tiles
around the destination, skipping members on Wait (`party.c:PlacePartyAround`).

### 10.4 Feeding

There is no automatic eating and no feed command in the Black Gate: each member is fed by using food
on it (6.5). Hunger damage is in 11.2.

---

## 11. Survival: food, HP, healing, status, death & resurrection

### 11.1 Hit points

Maximum HP is Strength (healing everywhere caps at Str). HP ≤ 0 is unconscious; HP < −Str/3 is death
(4.5).

### 11.2 The hourly update and hunger

On the hour, for every NPC (`BG:U7/main/itable.c:UpdateNPCStatus`):

- **HP:** if HP ≤ 0, or the NPC is not in the party, or its food ≥ 10: `HP += max(1, Str >> 4)`,
  capped at Str; one who rises above 0 wakes. **A hungry party member does not regenerate.**
- **Mana:** 5.5.
- **Food:** party members −1 (6.5).

Every step, for party members in the window:

| State | Effect per step |
|---|---|
| in combat with food 0, HP > 0 | 15/1000: 1 damage (type 3) |
| hungry (5–9), out of combat | 4/1000: a hungry bark |
| very hungry (1–4) | 8/1000: a bark |
| famished (0) | 15/1000: 1 damage (if HP > 0); 15/1000: a bark |

Starvation damage is type 3 and **can kill** (it goes through `ReduceHealth`).

### 11.3 Status effects

Every step, for each NPC in the window (`UpdateNPCStatus`), each effect ends by its own chance:

| Status | Ends with chance per step | Mean (game minutes) | What it does |
|---|---|---|---|
| Asleep (not on the Sleep schedule, HP > 0) | 10/1000 | 4 | Dex 0, Combat 1, Int −1; easy to hit; minimum damage when hit (4.4) |
| Paralysed | 10/1000 | 4 | Dex 0, Combat 1; a paralysed flyer falls (1..5) |
| Charmed | 5/1000 | 8 | fights for the charmer's side; Int −1 |
| Cursed | 5/1000 | 8 | −3 Str, Dex, Int, Combat |
| Protected | 5/1000 | 8 | +3 defence; immune to weapon and spell status effects |
| Might | 5/1000 | 8 | doubles Str, Dex, Int, Combat (2.3) |
| Invisible | 5/1000; with the ring worn 5/10000 and then **the ring breaks** | 8 / 80 | not chosen as a target by those who cannot see invisible; witnesses cannot see the Avatar steal |
| Poisoned | cure 5/10000; meanwhile 5/1000 a step 1 damage (type 3) | 80 | about 1 HP per 8 minutes, can kill |
| Unconscious (HP ≤ 0) | 15/1000: +1 HP; wakes at ≥ 1 | ~2.7 per HP | helpless |

These run only for NPCs inside the active window (`CanVisit`); off-screen NPCs keep their status
frozen. There is no fixed duration anywhere. A knocked-out NPC also gets its hourly regeneration.
Cures: Cure, Mass Cure, Restoration, the red and orange potions, healers, sleeping in a bed
(11.4), the Help spell. (Ultima VI wore sleep off at 1/16 a minute; Ultima VII's per-tick rolls are
far more frequent.)

### 11.4 Healing and rest

| Means | Effect | Citation |
|---|---|---|
| Hourly regeneration | max(1, Str/16) HP, mana halfway to max | 11.2 |
| Bandage | 1..4 | 6.6 |
| Healing potion | 3..12 | 5.4 |
| Heal / Great Heal / Restoration | half the deficit / full / full + cure (party) | 5.3 |
| Ring of regeneration | +1 per 101 ticks | 5.4 |
| Healers | full heal, cure, resurrection for gold (below) | 11.5 |
| Sleeping in a bed | below | |

**Sleeping** (`BG:usecode/PutTheAvatarToBed_i.use`, `RestInBed_i.use`, `UTIL.use:RestParty_i`):
refused in combat ("This is no time to sleep!"). A companion asks how long (0..12, default 8; 0
cancels); with no companion able to talk, the sleep lasts 6..15 hours at random. Then, for each
member **including downed ones** (`GetParty_i` 0x8D, `BG:U7/inter/uccomm8.c:UC_GetPartyList2`) **with
food ≥ 10**: wake (not the Avatar), clear poison, paralysis, curse, charm, invisibility and
protection, **+2 HP and +2 mana an hour** (to the maximum), **−1 food an hour**. **Members below 10
food get nothing and lose nothing.** Lit lights within 30 tiles lose 30 fuel an hour. Then time jumps
in one go (1.9): no monster interrupts. **Any reachable bed works**: inn rooms only sell a key
(quality 255, "good only until thou dost leave"), and the bed routines check nothing about payment.

### 11.5 Healers and inns

**Shared routines** (`BG:usecode/UTIL.use`): `SellHealing_i` sets Hits = Str and charges only if
Hits < Str; `SellCure_i` clears poison and charges only if poisoned (it says "The wounds have been
healed."); `SellResurrection_i` raises **the nearest body (shape 400, else 414) within 25 tiles of
the Avatar**, which must be on the ground, and charges only on success. The healer checks gold ≥
price first.

| Healer | Town | Heal | Cure | Resurrect | Conditions | Citation |
|---|---|---|---|---|---|---|
| Chantu | Trinsic | 30 | 50 | 400 | | `Chantu.use:ChantuHeals_i` |
| Csil | Britain | 40 | 30 | 450 | | `Csil.use:CsilHeals_i` |
| Elad | Moonglow | 25 | 10 | 425 | 06:00–14:59 and 18:00–20:59 (skips 15–17) | `Elad.use:Elad` |
| Inmanilem | Terfin | 25 | 10 | 430 | 06:00–17:59 | `Inmanilem.use:InmanilemHeals_i` |
| Leigh | Serpent's Hold | 25 | 8 | 385 | at work | `Leigh.use:Leigh` |
| Reyna | Empath Abbey | 30 (15) | 10 (5) | 400 (200) | half price after the flowers (flag 313) | `Reyna.use:Reyna` |
| Jaana | Cove | 30 | 15 | 400 | **free while in your party**, once every 4 hours | `Jaana.use:JaanaHeals_i` |
| Lord British | Britain | 0 | 0 | 0 | always free | `LordBritish.use:LordBritishHeals_i` |
| Mordra | Skara Brae | free | free | free | **on greeting she raises every body within 25 tiles** and heals and cures the party | `Mordra.use:Mordra` |

**Inns** charge **per standing party member**, even those advertising a flat price: Apollonia
(Trinsic) 6, Boris (New Magincia) 3, James 10, Mandy 10, Ophelia (Jhelom) 5, Pamela (Cove) 8, Polly
(Paws) 5, Rutherford (Minoc) 8 (`BG:usecode/<name>.use`). Boris first makes you pay Dupre's tab of 74.

### 11.6 Death and resurrection

**An NPC dies** (`BG:U7/main/death.c:KillNpc`): spell items in its inventory are deleted; a body of
the matching shape is placed nearby with the NPC number in its quality and quantity (+4 if temporary);
**its belongings go into the body** (made okay to take); **the Avatar keeps its inventory**. A dying
companion goes on the dead list (max 12) and leaves the party; 1 in 4, a death speech plays. Killing
Hook (shape 506) runs his usecode (13.4).

**Where dead NPCs go ("lunch").** The body left on the ground is a separate item; the NPC itself
lies down, and its death script ends in `SCRIPT_REMOVE`, which calls `Item_removeFromPlay`. For
anyone but the Avatar that calls `SendNPCToLunch` (`BG:U7/main/action.c`,
`BG:U7/main/itemcmd.c:Item_removeFromPlay`, `BG:U7/main/lunch.c:SendNPCToLunch`): a temporary NPC is
deleted; a permanent one is detached from combat and **moved to a random tile in x 1440–1455, y
1280–1295**, a holding box off the playable map (no item or egg of the initial map lies there [data:
STATIC/INITGAME.DAT]). The usecode intrinsic 0x3F `RemoveNpc` sends a living NPC there too, after
setting it to Wait (`BG:U7/inter/uccomm2.c:UC_RemoveNpc`), and Batlin's "Kal Ort Por" escape after
Hook's death moves him to (1450, 1280, 0), into the same box (`TeleportBatlin_i.use`). Resurrection
brings the NPC back from there to its body (`death.c:ResurrectBody`). **Bodies themselves are never
relocated**: no engine or usecode routine moves shapes 400/414/778; temporary bodies (of summoned or
spawned creatures) are deleted when their chunk leaves the active window
(`BG:U7/main/vitem.c:UnloadChunk`), permanent ones stay where they fell. A player report places
"where bodies go" at a haunted complex in the far north-east; the code shows the holding box above
instead, and nothing in the code or data links that complex to dead NPCs.

**The Avatar dies** when its HP falls below −Str/3; the death animation ends in a script that calls
usecode 0x60E (`ReviveAtShelter_i`) with event 4 (`BG:U7/main/special.c:LayDown`,
`BG:U7/main/itemcmd.c:Item_removeFromPlay`). While unconscious, the Avatar can only save, load, quit
or view stats (`BG:U7/main/mainctrl.c:ProcessKey`).

`BG:usecode/ReviveAtShelter_i.use:ReviveAtShelter_i`:

1. Fade, music; **dead companions whose bodies are within 40 tiles are resurrected**
   (`GetDeadParty_i`, `BG:U7/inter/uccomm4.c`).
2. **Before the Trinsic gate is open (flag 87 clear): `RestartGame_i`** — the engine saves the name
   and sex, **deletes GAMEDAT** and restarts u7.exe, which **starts a new game from the intro**
   (saved game slots survive) (`BG:U7/inter/uccomm4.c:UC_RestartGame`, `BG:U7/main/main.c`).
3. After that: if the Avatar died near the Paws shelter (x 753–899, y 1595–1791), nearby hostiles are
   sent away or deleted; every member is cured, **Hits = Str, mana = max**; the party is moved to the
   Paws shelter (836, 1733, 1); the Avatar wakes in bed and Feridwyn or Brita says Elizabeth and
   Abraham brought you in (flag 38: "mysterious how this continues to happen").
4. **Nothing is lost**: no gold, item, attribute or experience penalty exists. Companions whose
   bodies were more than 40 tiles away stay dead until a healer or the spell raises them.

There is no party-wipe ending: only the Avatar's death triggers anything.

---

## 12. Random number generation

### 12.1 The generator

A 32-bit linear congruential generator (`BG:U7/common/random.asm`):

    seed = seed × 65539 + 1   (mod 2^32)          ; _NextRandom
    rand(n) = (high 16 bits of the new seed) mod n, unsigned; 0 if n = 0

- `_GenerateRandomIntegerInRange(n)` is `rand(n)`. `_RandomFromRange(lo, hi)` swaps reversed bounds
  and returns `lo + high mod (hi − lo + 1)`.
- `SetRandomSeed` forces the low bit to 1; the initial seed is **0x0BAD0BAD**.
- The multiplier 65539 = 2^16 + 3 is RANDU's; its low bits are poor, but only the high word is used
  **(inferred)**.
- The modulo is not exact when n does not divide 65536, but with a 16-bit source the bias is at most
  n/65536 (negligible for the n ≤ 10000 used) **(inferred)**.
- Separately, a few cosmetic routines (bark placement, lightning fades, weather particles, alchemist
  potion frames) use Borland's library `random()` through `RollRandom` (`BG:U7/common/randseed.c`).

### 12.2 Seeding

- **The seed is saved.** `RANDSEED.DAT` in the save holds it; loading a game restores it
  (`BG:U7/common/randseed.c:RandSeed::load`, `save`).
- **A new game always starts from the same seed.** `InitEnvironment` draws 100 numbers
  (`for i in 0..99: rand(i+1)`) before any game data is loaded (`BG:U7/main/init.c`), and
  `INITGAME.DAT` contains no RANDSEED.DAT, so every new game starts from the fixed seed reached
  after 100 steps from 0x0BAD0BAD (0x64866925 per the findings map) **[map]**. Nothing seeds from
  the clock.
- Because draws also happen per drawn frame (animation) and on wall-clock-limited sounds, replays
  diverge unless timing matches **[map]**.

### 12.3 Where it is used

| Use | Form | Section |
|---|---|---|
| to-hit, resistance | `RollToWin`: 1..30 | 4.3, 4.6 |
| damage, armour | `RandomBetween(1, x)` | 4.4 |
| status wear-off, poison, hunger, KO recovery, contact checks | `rand(1000) < k`, `rand(10000) < 5` | 11.3 |
| AI choices | `RollChance(n)`, `rand(45) < Int` etc. | 4.10 |
| attack-mode assignment | category odds | 4.9 |
| monster attributes and equipment | `rand(v)+rand(v)+1`, `rand(100) < chance` | 2.6 |
| egg probability | `rand(100) < probability`, once at chunk load | 13.6 |
| swamp poisoning | `rand(100) < 3` | 8.2 |
| usecode | `UC_DieRoll` (`rndRange`), `UC_Random` | 5, 6 |

---

## 13. Quest structure & endgame

### 13.1 Flags

The plot is held in usecode global flags (named in `BG:usecode/usecode.uh`). No usecode initialises
them; their starting values are `FLAGINIT`, one byte per flag, inside INITGAME.DAT
(`BG:U7/inter/flags.c:GameFlagSet::load`). In the Black Gate it holds 837 flags, all 0 except **flag
741**, so the three-winch lever selector of 8.3 starts with its second winch chosen [data:
STATIC/INITGAME.DAT, FLAGINIT]. (The same INITGAME.DAT carries an `IDENTITY` entry reading "FORGE": the
GOG files are the Forge of Virtue edition.) The engine adds a few saved switches: `ArmageddonDone`, Oink mode
(item flag 25), and `AvatarDontMove` (the Avatar cannot move at the start).

### 13.2 The opening (Trinsic)

| Step | Rule | Citation |
|---|---|---|
| Arrival | the Avatar starts unable to move; Iolo's usecode notices (flags 59 and 92 clear), Iolo and Petre bark, a red moongate opens beside the Avatar, who steps out | `BG:usecode/Iolo.use:Iolo`, `ArriveByMoongate_i.use`, `StepFromMoongate_i.use` |
| Iolo joins | `JoinParty(_Iolo)`; flag 59 = intro done | `Iolo.use` |
| The investigation | Finnigan's report questions (flags 94–99); the bucket key (`$FOUND_BUCKET_KEY`, flag 60); refusing sets flag 89 | `Finnigan.use:AskInvestigationReport_i` |
| Reward | 100 gold on the last question; the promised second half is never paid | `Finnigan.use` |
| **The password** | a copy-protection quiz: three of eight latitude/longitude questions about the cloth map, chosen once (flags 42–49); all three right gives the password "Blackbird", flag 61 (`$SEARCHED_STABLES`, really "knows password") and 100 experience | `Finnigan.use:~AskMapQuiz_i` |
| The gate | telling the guard the password sets **flag 87**: the gate opens, the murder scene is cleaned up, the Orb works in Trinsic, and death no longer restarts the game (11.6) | `LaunchShip_i.use:~OpenTrinsicGate_i`, `TrinsicCleanupEgg_i.use` |

The `-s` cheat start clears `AvatarDontMove` and so skips the intro (`BG:U7/main/u7.c:main`).

### 13.3 The main plot

| Flags | Meaning | Set in |
|---|---|---|
| 150 | Batlin's exam taken (any answers) | `Batlin.use:BatlinGivesExam_i` |
| 143 / 214 / 215 | the package received / refused / no room | `Batlin.use:BatlinGivesPackage_i` |
| 265 / 258 / 286 | package delivered sealed / opened intact / contents missing | `Elynor.use` |
| 141, 145, `$JoinFellow` (6), 144 | membership accepted, inducted, medallion given | `Batlin.use` |
| 50–55, 56 | Book of Fellowship quiz questions; quiz failed (Oink) | `Batlin.use` |
| 468 / 467 / 466 | the Time Lord met / mission accepted / moongate asked | `TheTimeLord.use` |
| 308 | the Orb fixed (NW destination enabled) **(inferred from use)** | `TheTimeLord.use` |
| 3 / 4 / 5 | Tetrahedron / Sphere / Cube destroyed | `EnclosedPrism.use` |
| 221 | Lord British gave the Orb | `LordBritish.use` |
| 766 | Lord British gave a ship | `LordBritish.use` |
| 9 | the Black Gate seen: **set and never read** | `SeenBlackGateEgg_i.use` |
| 30 | Armageddon cast | the spell, the cheater egg |

The structure is: the Trinsic murder, the Fellowship trail across the towns (Elizabeth and Abraham,
flags 65, 135, 136, 261, 363, 535, 644), the three generators reached via the Time Lord (Sphere and
Cube send you to him), and the Isle of the Avatar.

### 13.4 The Black Gate and the endings

| Step | Rule | Citation |
|---|---|---|
| Ambush | the Guardian speaks; Batlin, Hook and the Fellowship clones within 30 turn hostile; **+10000 party experience** (5000 each) | `BatlinAmbushEgg_i.use` |
| Hook dies | the engine's `KillNpc` queues usecode 0x1FA for shape 506; Batlin teleports away to (1450, 1280), which is the engine's holding box for removed NPCs (11.6) | `BG:U7/main/death.c:KillNpc`, `Hook.use`, `TeleportBatlin_i.use` |
| The barrier | the three generator prisms on their matching pedestals (577): at three, the beams are destroyed and the Guardian speaks again | `Prism.use`, `DirFrom_i.use:~CheckPrisms_i` |
| **Win** | **Rudyom's wand used on the Black Gate (305) with no Batlin within 80 tiles of the Avatar and no energy beam within 12 of the wand** → `playEndgame(true)`. With Batlin near: "Not yet, Avatar."; with a beam left: lightning only. Nothing else (generators, Talisman, Black Sword) is checked directly | `RudyomsWand.use`, `BG:U7/inter/uccomm4.c:UC_RunEndgame` |
| **Lose** | **The Black Gate object (shape 305, at (2601, 2594, z 2)) is an egg**: type class 7 in TFA.DAT, with an egg record of kind usecode, **criteria 4 (the Avatar steps on it)**, probability 100, function 1756 = `EndgameEgg_i` [data: STATIC/TFA.DAT, INITGAME.DAT region 0x82]. When the Avatar walks into the gate, the engine's contact check activates it (`BG:U7/common/sortitem.c:TripContactItem`, `CRITERIA_AVATAR_FOOTPAD`) and `EndgameEgg_i` calls `playEndgame(false)` | `EndgameEgg_i.use` |
| **Cheater's end** | one egg (distance 8) in a sealed chamber of mirrors, lit sconces and fire fields at (513–526, 1025–1038, 10 N 41 W). The only way in found is a teleport egg in **Trinsic** at (1065, 2315), standing at height 3 (on top of a structure), which sends the party to (520, 1032) [data: same]. The egg needs the Avatar standing on that tile at exactly height 3 (teleport eggs compare z, `BG:U7/main/itemcmd.c:Item_isAvatarNear`). Players report reaching it by **stacking crates and climbing them**, which the engine allows: a walking step may rise or fall one height level (`BG:U7/main/legalmov.c:CheckMove` tries z + 1 and z − 1), a tile is standable at height z if any solid object occupies height z − 1 under the footprint (`BG:U7/main/collide.c:IsTypeSupportedAt`), and boxes, chests, crates and baskets are solid and 1 high (barrels 2) [data: STATIC/TFA.DAT]; a box weighs only 15 [data: STATIC/WGTVOL.DAT]. Three stacks of one, two and three boxes make a staircase to z 3. It is not anything at the Gate. Triggered: Lord British appears ("Busted, you thieving scoundrel …"), the party is paralysed, Armageddon runs, Lord British turns evil and attacks, Oink mode is set | `CheaterVerdictEgg_i.use` |

**After `playEndgame`** (`BG:U7/main/init.c`, `BG:endgame/endgame.c:main`, `BG:mainmenu/`):

- *True:* the date is written to `static\ENDSTATS.DAT`; `endgame.exe` plays the ending (the
  Fellowship outlawed; the Avatar stranded; "Serpent Isle"), prints "Congratulations! You have
  completed Ultima VII in N years, M months & D days", creates `endgame.flg` (unlocking the menu's
  Endgame button) and runs the credits; watching them to the end creates `quotes.flg` (Quotes button).
- *False:* `mainmenu l` shows "The End" and a thank-you; no movie.

### 13.5 Losing

The ways to end the game badly are stepping into the Black Gate (13.4), the cheater verdict, death
before the Trinsic gate (a restart, 11.6) and the crash of a ninth party member (10.1). The Avatar's
later deaths are free.

The three `PrismPedestalEgg_i` eggs by the Black Gate are themselves the "quality-50 eggs" their
routine deletes (their data1 is 50), so once the three prisms are placed they remove each other;
they have nothing to do with the cheater egg [data: STATIC/INITGAME.DAT].

### 13.6 Eggs

Eggs are invisible trigger objects (`BG:U7/main/trigger.h:EggRecord`: kind, criteria, nocturnal,
once, hatched, distance 0–31, repeat, probability, two data words).

| Kind | Effect | Citation |
|---|---|---|
| 1 monster | spawns 1..count (count = data1 >> 2, max 63) of a shape, each a cumulative random walk of up to ±7 tiles with line of fire from the egg, up to 100 failed placements; alignment data1 & 3 (0 = the monster's own); schedule from data1; combat spawns roll an attack mode (4.9) | `BG:U7/main/eggspawn.c:SpawnFromEgg`, `SpawnMonster` |
| 2 music, 3 sound, 4 speech, 5 usecode | scripts | `trigger.c` |
| 6 missile | 8.2 | `trigger.c:Egg_fireMissile` |
| 7 teleport | 7.4 | `itemcmd.c:Item_teleport` |
| 8 weather | 1.8 | `trigger.c:Egg_addWeather` |
| 10 button | activates every button-criteria egg within data1 tiles (10 if 0) | `trigger.c:Egg_pressButton` |

| Criteria | Trigger |
|---|---|
| 0 | when its chunk loads |
| 1, 2 | **the Avatar** within `distance` (Chebyshev); there is no separate "party near" test |
| 3 | emits script opcodes the action interpreter does not implement (no Black Gate egg uses it [data: STATIC/INITGAME.DAT]) |
| 4 | the Avatar steps on it |
| 5 | any party member steps on it |
| 6 | an item dropped within `distance` |
| 7 | a button egg |

- **The probability is rolled once, when the egg's chunk is loaded** (`rand(100) < probability`);
  a failed egg is inert until the chunk is unloaded and reloaded; a passed repeating egg fires on
  every approach without rolling again (`BG:U7/main/vitem.c:LoadChunkItems`,
  `BG:U7/common/egg.c:Egg_rollChance`). Step-on, drop and button eggs never roll.
- Nocturnal eggs arm only 21:00–04:59; "once" eggs are deleted after hatching; roofed eggs fire only
  when `InDungeon` matches (8.1); **after Armageddon nothing hatches** (`itemcmd.c:Item_hatch`).

**The eggs in the initial map** [data: STATIC/INITGAME.DAT, U7IREG00–8F; TFA.DAT]. Every object of
type class 7 is an egg: 2633 invisible eggs (shape 275), 94 traps (shape 200), 33 moongates (776/777)
and the Black Gate (305), 2761 in all.

| Kind | Count | | Criteria | Count |
|---|---|---|---|---|
| monster | 1403 | | 0 chunk load | 1264 |
| usecode | 553 | | 1, 2 Avatar near | 96 + 1131 |
| weather | 317 | | 3 | 0 |
| music | 204 | | 4 Avatar steps on it | 34 (the 33 moongates and the Black Gate) |
| teleport | 84 | | 5 party member steps on it | 0 |
| path | 67 | | 6 item dropped | 54 |
| missile | 52 | | 7 button | 182 |
| button | 48 | | | |
| speech | 25 | | | |
| kind 0 (none) | 8 | | | |

1611 have probability 100; the common lower values are 45, 20, 35, 50 and 33 %. 60 eggs are
nocturnal. The trap shape (200) is the visible face of the dungeon traps: 48 missile traps (24 arrow,
13 fireball, 10 lightning, 1 ether), 18 pressure buttons, 21 field spawners (fire, poison, sleep
fields) and 3 `DamageParty` eggs, most triggered by proximity or by a dropped item. The most common
usecode eggs are Isle of Fire tremors (84), party remarks (73), "GetMad" (51), chair hauntings (31),
sleep (26) and portcullis sliders. Weather eggs: clear 33, snow 47, rain 83, sparkle 14, fog 12,
overcast 38, type 6 90.

---

## 14. Commands

The Black Gate is driven mostly by the mouse; the keyboard handler is
`BG:U7/main/mainctrl.c:ProcessKey`.

| Input | Effect |
|---|---|
| Right button held | walk toward the pointer: 1, 2 or 3 steps per step by distance (2 at most in combat); on a vehicle, steer it (1.4, 7.3) |
| Right double-click | autoroute: pathfind the Avatar to the spot (`StartAutoroute`); drops the combat target |
| Left click | look: name the item under the pointer (`LookAtItem`) |
| Left double-click | use: open a container, talk to an NPC, use an item (usecode event 1), or in combat attack / cast (4.1, 5.7) (`BG:U7/main/use.c:Use`) |
| Drag and drop | move items between the world, containers and paperdolls; reach and weight checks; theft (6.1, 9.6) (`BG:U7/main/gamegump.c`) |
| Keypad Home..PgDn | one step in that direction |
| Number keys 1–9 | three steps |
| C (Alt-C) | combat mode on/off |
| I | the Avatar's inventory (paperdoll) |
| Z (Alt-Z) | the stats gump |
| S (Alt-S) | save / load dialog |
| A (Alt-A) | sound and music on/off |
| V (Alt-V) | version |
| H (Alt-H) | left- or right-handed mouse |
| Alt-X | quit (with a yes/no) |
| Alt-5 | dump the shape-frame table (a leftover debug key, not cheat-gated) |

**While the Avatar is unconscious** only S, Z, Alt-S, Alt-X, F1, F2, Alt-1..3 and double-click (which
on the Avatar opens the save dialog) are accepted.

**Inside gumps:** the paperdoll's halo marks the protected member (4.10) and the combat-mode button
cycles the attack mode (4.9); the spellbook's clicks set and cast the bookmark (5.2); conversations
are clicks on keywords (9.1). Time is stopped (1.3).

**Cheats** need the first command-line argument to equal a password containing a 0xFF byte that
cannot easily be typed (`BG:U7/main/preload.c:ParseCommandLine`):

| Key | Function |
|---|---|
| F1 / F2 | cheat key list / debug menu (`BG:U7/main/cheat.c:ShowDebugMenu`) |
| F3 | teleport by map |
| F4 | single-step mode |
| F5 | cast spell 0..79 on a target, free (`BG:U7/main/bogus.c:CheatCastSpell`) |
| F7, F8, F9 | debug output; read every sign/book text; inspect an object or path egg |
| Alt-1..4 | play a sound; frame rate; play a sprite; empty a container |
| F, O, W, D | render toggles |

The F2 menu offers: toggle followers (NPCs 1–8 except 6); HackMover (take anything, cast without
reagents, mana or level, no theft); game speed 1..25; create an item; set the time; **PowerAvatar**
(no damage, no knock-out, no death, immune to statuses); NPC info, teleport, flags, schedules and an
NPC editor (`ModifyNpc`).

---

## 15. Notable bugs, quirks & dead code

**Engine (Black Gate)**

1. **A ninth party member crashes the game** (`AddToParty` → `ReportError(0x6A01)`); Spark's "hook"
   topic joins without a size check (10.1).
2. **Pack-store theft test inverted:** putting someone else's item into a pack is reported only after
   a map-move theft in the same gump session (`if (!HackMover && TheftReported != 0)`,
   `BG:U7/main/bogus.c:MarkItemOkayToTake`); Serpent Isle fixed it (16.9) [map].
3. **Drain-health weapons do nothing**: they change the NPC record's unused `hitPoints` byte, not the
   live HP (`combwpn.c:ApplyHit`).
4. **Armageddon loops `i <= NPC_COUNT`** (1..356), one past the last record (0..355); the out-of-range
   lookup returns item 0 **(inferred)** (`BG:U7/inter/uccomm2.c:UC_Armageddon`).
5. **Equipment slot 12 off-by-one:** `EquipItem` (and `GetItemInSlot`) accept `slot <= 12` with 12
   slots per NPC, so "slot 12" is the *next* NPC's slot 0 (`BG:U7/main/equip.c:EquipItem`,
   `BG:U7/main/wihh.c:GetItemInSlot`); Serpent Isle added bounds checks.
6. **Hourly regeneration can repeat under Time Stop:** the hour test `ticks % 1500 == 0` stays true
   while the clock is held on an hour tick, so regeneration and hunger would run every step for up to
   100 steps **(inferred)**.
7. **Sleeping skips the hourly update** (1.9): the long jump never lands an hour tick inside
   `UpdateNPCStatus`.
8. **NPCs freeze while the Avatar runs** (1.4): a design shortcut that makes multi-step moves free.
9. **The spellbook gump checks the book holder, then casts as the Avatar**: a book in a companion's
   pack is pre-checked against the companion's mana, level and reagents (`spellbk.c`, `gumpmgr.c`).
   The bookmark check accepts 0..72 (`> 72`), one past the last spell.
10. **Contact-hazard search uses `i` for both axes**, checking 2 chunk cells instead of 4
    (`BG:U7/main/collide.c:CheckContactEffects`, marked "as shipped").
11. **Mana regeneration casts before dividing** — `(unsigned char)(mana + max + 1) / 2` — which
    would wrap above 255, reachable only after Arcadion overfills mana (5.5).
12. **The debug menu's 'G' leaves the pointer hidden; `ModifyNpc` 'F' has an impossible loop
    condition; 'C' places items on a skewed diagonal** (`cheat.c`).
13. **Criteria-3 eggs emit unimplemented opcodes** (13.6).
14. **`MeasureFrameRate` computes rates and never shows them** (`speed.c`).
15. `Party::Party` clears 16 entries of the 8-entry `PartyMembers` [map].

**Usecode (Black Gate)**

16. **Exact-gold training** skips the training-point and cap checks and wraps training points to
    ~255 (3.4). Trainers otherwise need gold **> fee**.
17. Chad's caps are swapped; Jillian's time gate is always true; Elad skips 15:00–17:59; Markus
    trains when you say "No"; training can push Str/Dex/Int to 31; `IntTrain_i` reads Int and drops it.
18. **Mariah prices spells by list position** (40/60/80/100), so Resurrect costs 40
    (`Mariah.use:MariahSellsSpells_i`).
19. **Combat casting spends mana and reagents on spells that ignore the combat event** (5.7).
20. **Death Bolt's hit routine kills high-Int targets more often** (5.3).
21. **Resurrect revives in sparkle weather** before the fizzle (5.3).
22. Great Heal has no NPC check; Destroy Trap disarms chests around the caster; Reveal's box is
    lopsided; Flame Strike places fields at z 0; Poison and Sleep Fields never expire; the Energy
    Field fizzle tests a constant (`if (1542 = true)`) and never plays; Delayed Blast fizzles on its
    marker; Restoration barks "Vas Mani", Invisible All "Vas Sact Lor".
23. **Seance clears flag 439**, which Mordra uses as "met Mordra", so her first greeting repeats
    **(inferred)**.
24. **`NPCLevel_i` overflows above 32767 experience** (16-bit read), so Conjure and Detect Trap treat a
    high-level Avatar as level 1 (`UTIL.use:NPCLevel_i`).
25. **`EnemyList_i` returns the party** when the caster is not flagged in the party — harmless for the
    Avatar, which gets the in-party flag when the first save of a new game calls `AddToParty(AvatarRef)`
    on the empty party (`BG:U7/main/party.c:PartySaver::save`).
26. **Feeding a full companion adds the food without using it up** (6.5); two dead message stores in
    `FeedMember_i`.
27. **Silverleaf gives 0 nourishment**; frame 28 gives 31.
28. Jehanne sells oil flasks singly at the dozen price; Richter's gorget costs 175 (others 30–40);
    Budo's lockpick drops to 1 gold after his ship sale; Grayson's and Kliftin's arrow branches are
    dead code.
29. Willy's flour purchase requires both sack frames; he keeps unpaid leftover loaves.
30. **Wis-Sur's haggle has one round** (unreachable loop) and its "sold too cheaply" path charges the
    asking price.
31. `SellCure_i` says "The wounds have been healed."; healers resurrect the nearest body, not a chosen
    one; inns advertising a flat price charge per person.
32. **The pocketwatch shows noon as 12 am.** A bandage on an over-full NPC lowers its HP.
33. Lever quality 0 turns every lamp off, then every lamp on (`Lever.use:PullLever_i`).
34. Finnigan never pays the second half; flags 61 and 68 are misnamed (`$SEARCHED_STABLES` = knows
    the password, `$GotPassword` = got the reward).
35. Zorn takes the caddellite before checking that the helmets fit; the Shrine of Truth sets
    Mag to 30 − Mag (a high Mag can drop).
36. **`CheckPrisms_i` never returns a value**, so the pedestal eggs may never delete themselves (the
    "quality-50 eggs" are the three pedestal eggs, 13.5) **(inferred)**.
36a. **Eggs hide in visible shapes**: the Black Gate, the moongates and the traps are egg-class
    objects, so the losing end and the moongate travel run from step-on egg records attached to them,
    not from shape usecode (13.4, 7.2) [data: STATIC/TFA.DAT, INITGAME.DAT].
37. **The cheater verdict "zeroes" the Avatar with `ChangeNPCStat_i(0, ...)`, which adds 0**; only Str
    and Hits change (+15).
38. `$SeenBlackGate` (flag 9) is set and never read; Help writes flag 39, which nothing reads.
39. BatlinAmbush swaps Elizabeth's and Abraham's speaker labels; TurnWinch gives Johnson Raymundo's
    line; Dupre's "leave" topic has unreachable toggles after `terminate`.
40. `ReviveAtShelter_i` contains `(v11 = 0) or 1`, always true.
41. The endgame's completion sentence lacks a full stop when the day count is 0; the stats file stays
    in `static\`, so replaying the Endgame from the menu shows the old time (`BG:endgame/endgame.c`).

---

## 16. Serpent Isle: what changes

Serpent Isle runs on the same engine, reworked. Files were compared one for one (`SI:si/main/...`
against `BG:U7/main/...`); **unchanged** apart from headers, sound and music numbers are the random
generator (`random.asm`, `randseed.c`), the combat data readers (`weapons/ammo/armor/monsters`),
`daze.c` (status application), party formation (`partymov.c`), weather (`weather.c`) and the clock
(`gtimer.c`, which only adds `getTotalDays`). Section numbers below match sections 1–15.

### 16.1 Loop and clock (section 1)

- **A frame limiter.** `WaitForFrame` busy-waits until 6 ticks of the 60 Hz timer have passed, so
  at most **10 steps a second**: a game minute takes at least 2.5 s, an hour 150 s, a day an hour of
  real time. It applies only when no Avatar steps are queued and time is not being advanced; **Alt-8
  toggles it** (`SI:si/main/speed.c`, `SI:si/main/main.c:RunGameStep`, `SI:si/main/mainctrl.c`).
- The usecode clock 0x7A uses total days × 24 + hour; Black Gate's used `days % 7`, so its elapsed
  hours wrapped every week (`SI:si/inter/uccomm4.c:UC_GetClock` vs `BG:U7/inter/uccomm4.c:UC_GetClock`).
- **`UpdateNPCStatus` is skipped entirely while `AvatarDontMove` is set** (cutscenes), and the
  15-minute schedule update is deferred during cutscenes (`SI:si/main/itable.c`,
  `SI:si/main/combat/attack.c:UpdateNPCs`).
- `InDungeon` takes several values (1 mountain roof incl. shape 941, 2 ice/cave shapes above the
  Avatar, 3 shape 394); palette tests use `!= 0` (`SI:si/main/collide.c`, `palette/worldpal.c`).
- **Infravision** (Helm of Light): +750 to the raw light total, giving the Many-lights palette at
  night or underground (`SI:si/common/mapview.c`, intrinsic 0xC5).
- The second hand for held light is slot 0; types 549, 551, 553, 926, 1013 give strength 5
  (`SI:si/main/wihh.c:GetLightStrength`).
- No new weather types; snow is the old type 1.

### 16.2 Creation and attributes (section 2)

- The Avatar has a sex and a **skin colour** (0..2; 3 is a fatal "Not supported yet!"); the shape is
  remapped by colour (`SI:si/main/u7npc.c:FindAvatarNpc`).
- **Str, Int and Combat are read `& 0x1f` (5 bits, max 31)** everywhere: effective stats, death and
  KO thresholds, flee threshold, regeneration, the stats gump (`SI:si/common/npcref.c`). Bits 5–7
  hold flags: Str 0x80 = freeze, Str 0x60 = skin colour, Int 0x40 = tournament, Int 0x80 = polymorph,
  Int 0x20 = "read" (Avatar), Combat 0x40 = tattooed, Combat 0x80 = Petra (Avatar). Dexterity is not
  masked.
- **For everyone but the Avatar, the mana and magic bytes are no longer stats**: mana holds flags
  (met, no-cast, zombie) and the low bits of the temperature; magic holds a 5-bit NPC ID and the
  high temperature bits. Mana and MaxMagic can be set only on the Avatar
  (`SI:si/inter/uccomm1.c:UC_SetNpcProp`, `SI:si/main/combat/randstat.c`).
- **Bug:** the stat-add intrinsic masks the old value but not the result, so raising Str or Int past
  31 spills into the flag bits (skin colour, freeze; read, tournament, polymorph)
  (`SI:si/inter/uccomm1.c:UC_SetNpcProp`).
- **The starting party** [data: SI STATIC/INITGAME.DAT, NPC.DAT; the same record layout]. For anyone
  but the Avatar the mana and magic bytes are flags and IDs, so only the Avatar has a MaxMagic:

| # | NPC | Str | Dex | Int | Cbt | HP | Exp | Starts with |
|---|---|---|---|---|---|---|---|---|
| 0 | Avatar | 18 | 18 | 25 | 14 | 16 | 200 (TP 3; MaxMagic 29, mana 15) | magic armour, helm, leggings, gauntlets and shield, boots, amulet; backpack: a blackrock serpent, a scroll, 2 food, bottle, 70 gold; the hidden usecode container (slot 6) |
| 1 | Dupre | 22 | 20 | 13 | 18 | 22 | 200 | magebane sword, Dupre's shield, gauntlets, kidney belt, helm, leather leggings, boots; backpack: food, gold, bottle |
| 2 | Shamino | 19 | 23 | 12 | 18 | 19 | 200 | magic bow, burst arrows, two-handed hammer, chain coif, leather leggings, boots; backpack: dagger, food |
| 3 | Iolo | 15 | 24 | 24 | 16 | 15 | 100 | crossbow, magic bolts, chain and leather leggings, helm, boots, lute; backpack: 6 torches, a gold nugget, 4 food |
| 28 | Petra (automaton) | 20 | 15 | 20 | 7 | 20 | 0 | |
| 34 | Boydon | 30 | 12 | 12 | 8 | 30 | 0 | |
| 44 | Selina | 12 | 12 | 14 | 6 | 12 | 0 | |
| 45 | Wilfred | 20 | 15 | 10 | 25 | 20 | 0 | |
| 149 | Gwenno | 24 | 20 | 24 | 16 | 24 | 0 | |
| 152 | Sethys | 16 | 13 | 18 | 8 | 16 | 0 | |
| 168 | Stefano | 17 | 12 | 19 | 2 | 17 | 1 | |

  The Avatar carries most of its Black Gate gear in; the opening teleport storm then swaps it
  (16.7). The SI INITGAME.DAT identity reads "SILVER SEED" (the expanded edition).

### 16.3 Progression (section 3)

- Experience, levels and +3 training points per level are unchanged.
- The shared training code is the same except: `~CanTrain` takes a currency and uses **≥** for the
  fee (the exact-gold exploit is gone); `MagicTrain_i` raises MaxMagic **only for the Avatar** (a
  companion still pays) (`SI:si/usecode/&UTIL.use`).
- **Seven trainers instead of eighteen:**

| Trainer | Place | Cost | TP | Gains | Citation |
|---|---|---|---|---|---|
| SubCommander Tsandar | Serpent's Fang | 200 gold | 2 | Combat, Str | `SI:si/usecode/Man.use:TsandarTrains_i` |
| Wilfred | (Sleeping Bull) | 30 monetari, free in the party | 2 | Combat, Str | `WILFRED.use:WilfredTrains_i` |
| Elissa | Serpent's Fang | 150 gold | 2 | MaxMagic, Int (Avatar only) | `ElissaSellsSpells_i.use:ElissaTrains_i` |
| Caladin (list field) | Monitor | 50 monetari | 3 | Str ×2, Combat | `&TOURNAM.use:TrainAtListField_i` |
| Shazzana (list field) | Monitor | 50 monetari | 3 | Dex ×2, Combat | same |
| Brendann (list field) | Monitor | 50 monetari | 3 | Dex, Combat ×2 | same |
| Luther (list field) | Monitor | 50 monetari | 3 | Str ×3 | same |

At the list field you pay first and fight a bout; the gains, 1..50 experience and an HP restore are
applied whether you win or lose **(inferred)**.

- Permanent boosts: the Belt of Strength and Gauntlets of Quickness add min(10, 30 − stat) to Str or
  Dex and 1000 experience on first wear (at stat 31 the bonus is −1).

### 16.4 Combat (section 4)

- **To-hit, damage, armour, knock-out and death formulas are byte-identical** except the 5-bit stat
  masks and the armour exclusion moving to the new belt slot 11 (`SI:si/main/combat/damage.c`).
- **Tournament flag** (Int 0x40): a blow that would take an NPC to HP ≤ 0 instead triggers usecode
  event 7 and leaves its HP alone; such NPCs never flee, drop nothing, never bark "flee"
  (`damage.c:ReduceHealth`, `combatai.c:RespondToAttack`).
- **Drain mana** now zeroes the Avatar's mana, or for anyone else sets the no-cast flag and **deletes
  every spell and wand item** of 19 listed shapes (`SI:si/main/combat/combwpn.c:ApplyHit`).
- The "no damage" weapon bit, unused in BG, now skips damage and runs usecode 2013 or 2017 for two
  missile shapes.
- **Removed:** the triple crossbow's three-bolt rule, the cannon's Avatar credit, the sea serpent's
  stride, the flaming-oil reserve rule.
- **Monster magic AI is gone:** the teleport and summon lists are empty, and only shapes 981 and 511
  can turn invisible (and only without the no-cast flag) (`SI:si/main/combat/combatai.c`). The
  summoning table survives but is unreachable.
- Fleeing NPCs drop items only if not in the party (BG made party members drop weapons).
- Weapon choice tries the belt, then the new back slot (17) (`SI:si/main/selweap.c`).
- Explosion radii: shape 32 added (7); 769, 565, 78 and 702 removed from the table (default 7)
  (`SI:si/main/explode.c`).
- A new **combat-status gump** (`L`) shows each member's face, mode and protect toggle, with room
  for 6 members (`SI:si/main/combg_ov.c:CombatStatsGump`).
- Goblins have their own barks; monsters with extra flag 0x20 are mute.

### 16.5 Magic (section 5)

**Engine** (`SI:si/main/cast.c`, `spell.c`, `spellbk.c`):

- 72 spells in **nine circles of eight, with no linear circle**: every page shows a circle name and
  reagent counts.
- **Mana cost = circle + 1** with circle = spell / 8, and the level check is still
  `level < spell / 8`: so the Kth circle (1..9) **costs K mana and needs only level K − 1**.
- **Eleven reagents** (16-bit masks): the eight old ones plus **bloodspawn (8), serpent scale (9) and
  worm heart (10)**; the game's frame names confirm the bits [data: SI STATIC/TEXT.FLX entries
  1280–1295]. Frames 11–15 are agnium, serpentinium, zerine, phosphor and ruddy rock, which no spell
  uses: phosphor (14) is the frame the usecode uses to light lamp posts and kill slimes, and the
  ruddy rock (15) is what the usecode turns into bloodspawn (the rock is called "Stoneheart" in
  dialogue **(inferred)**).
- **Ring of Reagents:** ring 296 frame 3 on the Avatar's slot 7 or 8 skips every reagent check and
  consumption, and the book shows " #" (`cast.c:HasReagentRing`) — always tested on the Avatar.
- **Spell scrolls (715)** cast their spell (scroll quality = spell number) with no reagents or mana
  and vanish (`SI:si/main/gumpmgr.c`, GUMP_READ_SCROLL); **Transcribe** copies one into the book.
- Magic is still blocked only by sparkle weather (`SI:si/usecode/&UTIL.use:~IsMagicOK_i`), now set by
  the Banes' release, time travel, Xenka and other scenes; Stop Storm refuses to clear it.

**Acquisition:** Fedabiblio conjures a spellbook (3 mandrake roots and a copy-protection quiz) holding
Cure, Awaken, Heal, Translate and Transcribe (`SI:si/usecode/FEDABIBL.use`); spells are bought
(Columna, Ensorcio, Melino, Mortegro, Torrissio, Elissa), taught by Gustacio, or transcribed from
scrolls.

**The SI spells** (`SI:si/usecode/&CIRCLE1.use` … `&CIRCLE9.use`; mana = circle, level = circle − 1):

| C | Spells (reagents) |
|---|---|
| 1 | Create Food (MR Ga Gi), Cure (Ga Gi; also ends the mushroom delusion), Detect Trap (NS SS), Great Douse (Ga SS), Great Ignite (SS SA), Light (SA; counter **666**), **Locate (NS; barks the region's name)**, Telekinesis (BP BM MR) |
| 2 | Awaken (Ga Gi), Destroy Trap (BM SA; radius 5 + level), **False Coin** (NS SA; 5 temporary copies of a coin stack), **Cold Blast** (BP SA WH; the old fire bolt), Great Light (MR SA), Heal (Ga Gi SS; as BG), Mass Cure (MR Ga Gi), Protection (Ga Gi SA) |
| 3 | **Chill** (Ga Gi WH; negates the Furnace's heat for 2000 + 200·level ticks), Curse, Enchant Missiles (BP MR), **Columna's Intuition** (BP Ga; reveals traps and eggs within 15), Mass Protect, Paralyze, Sleep, **Translate** (reads Ophidian for 10000 ticks) |
| 4 | **Blink (always fizzles)**, **Deter**, **Flash**, **Create Soul Prism**, Mass Curse, Reveal, **Transcribe**, Unlock Magic |
| 5 | Conjure (bear replaces snake), Dispel Field (also blue flames 561), Explosion, Great Heal, Invisibility, Mass Sleep, **Summon Shade** (quest spots only), **Erstam's Surprise** (each enemy within 30: flee, sleep or poison, 1/3 each) |
| 6 | **Betray** (the old Charm), **Dispel Illusion**, Cause Fear, Fire Field (blue flame, 100 ticks), Fire Ring, **Cold Strike** (blue flames under enemies), **Create Ammunition** (8L..8L+20 temporary arrows or bolts), **Create Automata** |
| 7 | Energy Field, Energy Mist, Mass Awaken, Mass Might, Poison Mist (the old Poison Field), Restoration (also wakes), **Vibrate** (makes an NPC drop an item, destroying it if it cannot land), Lightning |
| 8 | **Create Ice**, **Mind Blast** (damage = Avatar Int − target Int; if the target's Int is not lower, **the Avatar takes the difference**), Delayed Blast, **Fetch**, **Invoke Serpent** (a friendly ice worm), **Serpent Bond** (the Avatar becomes a snake for 300 ticks), **Firesnake**, Swordstrike |
| 9 | Death Vortex, Mass Death (as BG, without the Lord British/Batlin exception), Invisible All, **Spiral Missiles** (level + 1..4 lightning bolts), **Stop Storm**, Summon (smaller list: no dragon, mage, drake, gargoyles or liche), **Time Stop (always fizzles)**, **Imbalance** (self-propagating flames) |

**Removed:** the linear circle, Enchant, Wizard Eye, Swarm, Peer, Poison, Mark, Recall, Seance,
Dance, Clone, Flame Strike, Magic Storm, Sleep Field, Tremor, Create Gold, Mass Charm, Armageddon and
**Resurrect** — there is no player resurrection spell.

**Magic items:** potion frame 6 gives light 200; **frame 8 = mana** (Avatar only, +Random(10), capped
at an absolute 31, so it can exceed the maximum); **frame 9 = warmth** (temperature 0); a potion
thrown at a non-NPC breaks (`SI:si/usecode/&POTION.use`). Rings merge into one routine: invisibility,
regeneration (as BG), Selina's ring, reagents (+1000 experience once) (`&RINGS.use`). Rudyom's wand is a
gag. The Amulet of Balance carries the party to the Silver Seed and back, recharging in 168 hours.

### 16.6 Inventory, equipment and economy (section 6)

**Eighteen slots** (`NUM_EQUIP_SLOTS 18`, `SI:si/main/equip.c`; bounds now checked, fixing BG's
slot-12 overrun); slot types from SI READY.DAT [data: SI STATIC/READY.DAT, 142 records] and
use:

| SI slot | Use | BG |
|---|---|---|
| 0 | off hand | 2 |
| 1 | weapon hand | 1 |
| 2 | cloak (warmth +30/+70) | — |
| 3 | neck: the amulet (955) | 4 |
| 4 | head (helms, hats) | ? |
| 5 | gloves; hide slots 7 and 8 | 6+7 |
| 6 | hidden: the "Usecode Container" (486), which the Avatar wears to hold usecode's private items (path eggs) | — |
| 7, 8 | rings | 6, 7 |
| 9 | ears: the Serpent Earrings (635), which speech playback also requires | — |
| 10 | quiver | 8 |
| 11 | belt (a whitelist of 41 shapes; excluded from armour) | 3 |
| 12 | torso armour | ? |
| 13 | feet (swamp boots = any feet item frame 6) | 11 |
| 14 | legs | ? |
| 15 | backpack (583, 801 only) | 0 |
| 16 | **shield on the back** | — |
| 17 | **weapon on the back** (staves, bows) | — |

Two-handed items fill 0 and 1; separate male and female paperdolls. Unequipped items go to the
backpack, then the belt or back. **The intrinsic for the Fellowship medallion still tests slot 4,
which is now the head** (`SI:si/inter/uccomm7.c:UC_WearingFellowship`).

- Weight and capacity are unchanged, but **shapes 948, 951 and 952 weigh a
  tenth** like gold (`SI:si/common/weight.c`); the data names them filari, monetari and guilders
  [data: SI STATIC/TEXT.FLX]. Locked chests, corpses and others refuse items; the
  jawbone (555) takes only serpent teeth (559).
- **Currencies:** gold (644), **guilders** (952, Moonshade), **monetari** (951, Monitor), **filari**
  (948, Fawn); nuggets, bars, gems and jewellery are traded in. Changers imply 1 monetari = 3
  guilders = 4 filari = 2 gold, with fees: Bucia 2.5 %, Devra 2 % (none on 26–49 guilders, a bug),
  Spektor 4 %, Zulith ~3 %, at most 500 a deal (`SI:si/usecode/BUCIA.use`, `DEVRA.use`).
- **Haggling everywhere:** shops wrap a shared `~Haggle_i` (opening offer 2/3 of the minimum;
  patience 15 − annoyance/2, annoyance kept in the NPC-ID field 0..31, +10 for reneging, −2 for a
  deal) (`SI:si/usecode/&UTILSI.use`).
- **Food values changed** in five frames: 4 and 5: 3 → 6; 15: 6 → 10; 28: 31 → 20; **31: 0 → 31**
  (`&FOOD.use`). Frame names change too [data: SI STATIC/TEXT.FLX 1296–1327]: frame 9 is plain
  "meat" (BG beef), 22 an onion (BG leeks), and **31 is "dried fish"** instead of the silverleaf meal,
  which is why it now fills (31). New mage food (404). Automatons do not eat.
- New engine key **F** feeds the party (usecode 1557); **P** uses a lockpick; **K** the keyring
  (16.13).

### 16.7 World and travel (section 7)

- **No moongates, no Orb, no flying carpet** routines (the red moongate shape appears only in one
  test scene).
- **Serpent gates:** using one needs the jawbone in the Avatar's inventory with at least one tooth;
  the destination is the quality of the egg beside the gate; each gate's slider opens only for the
  matching tooth; most destinations set or clear the freeze flag (16.11)
  (`SI:si/usecode/&SERPGAT.use`, `&FAWN.use:TravelSerpentGate_i`, `&JOHNEGG.use:ToothSliderEgg_i`).
- **Mark/Recall's virtue stones are gone**; one saved coordinate (`SaveCoord`/`RecallCoord`,
  intrinsics 0x74/0x75) replaces them.
- Ships need a deed or a plot flag; the ice raft has no owner; **square barges cannot turn**
  (`SI:si/common/barge.c:Barge_turn`); cart and horse animation on barges is removed.
- The opening **teleport storm swaps 18 kinds of the party's Black Gate equipment** for junk (the
  spellbook becomes pumice, the Black Sword a Stoneheart, food filari, magic armour plain armour)
  (`&TELEVAL.use:ScatterPartyEgg_i`); later storms only scatter debris and temporary items
  (`&TSTORM.use`).
- The engine's multi-map support is used (time travel; the Dream realm) **(inferred)**.

### 16.8 Dungeons (section 8)

- Monster, missile and button eggs also need `|Avatar z − egg z| ≤ 4` (`SI:si/main/trigger.c`).
- Poison fields work from frame 4 (BG 6); blue flame 561 burns like fire; swamp tile 334 no longer
  poisons (`SI:si/main/collide.c:ApplyContactEffect`).
- **The Furnace's heat**: 1 damage per pulse to every member, the interval halving to 15 ticks;
  Chill prevents it (`&FURNACE.use:FurnaceHeatEgg_i`).
- Illusory walls (Dispel Illusion) and Columna's Intuition for hidden traps are new.

### 16.9 NPCs, schedules and crime (section 9)

- **Schedules are editable** by usecode (intrinsics 0xB4–0xB7) and saved per game in SCHEDULE.DAT
  (`SI:si/main/chngsche.c`); type 24 is a usecode pathfinding walker (`schedule/schepath.c`); the
  **miner schedule is empty** (`schemine.c`); NPCs moved off screen land at z 0.
- **Goblin village** (x 576–832, y 1200–1536): goblins attack the Avatar within 19 tiles in light or
  **4 in the dark** — the only mechanical use of darkness in either game
  (`SI:si/main/u7npc2.c:Npc_runSchedule`).
- **The pack-store theft test is fixed** (the first one is reported) (`SI:si/main/bogus.c`).
- **Guards are local people.** `callGuards` recruits existing NPCs inside town boxes (Monitor, Fawn,
  Moonshade, the Sleeping Bull, the Furnace's skeletons) instead of spawning shape 946; it **wakes
  every sleeping NPC within 30 tiles**; some boxes force 10 or 4 guards or send the townsfolk into
  combat and then Flee; nothing happens if NPC 44 is dead; missing town guards are spawned by an
  engine hook (special numbers 30000+, `SpawnRegionalGuards`); intrinsic 0x93 `StopArrest` dismisses
  them (`SI:si/main/combat/crimeov1.c`, `SI:si/main/itemcmd.c:Item_runUsecode`).
- Arrest: a 50 % bribe offer in local money; a certificate (scroll 187) cancels; jails in Monitor,
  Fawn and Moonshade confiscate everything but the serpent bracers (`&ARREST.use:ArrestAvatar_i`).
- **The party's scolding and walking out are dead code**: `PunishTheft_i` calls guards only if flag 14
  is set and then returns before BG's "I am leaving!" code; `PartyDoubts_i` begins with `return;`
  (`SI:si/usecode/&UTIL.use:PunishTheft_i`, `PartyDoubts_i`).
- Usecode crime reactions are queued instead of run at once.

### 16.10 Party (section 10)

- The engine maximum stays **8**, but **every SI join topic tests `ListSize(GetParty) < 5`**: at most
  5 including the Avatar (Wilfred's re-join allows 6; Stefano has no check)
  (`SI:si/usecode/IOLO.use`, `BOYDON.use`).
- Joining clears the temporary flag on carried items; `BringNpcNearAvatar` (0xBF) walks an NPC in
  from the screen edge (`SI:si/main/party.c`).
- **The Banes:** at the Spinebreaker release each companion is replaced by a creature (Anarchy,
  Wantonness, Insanity); a near-death blow with the Black Sword captures a Bane and the companion
  returns as a zombie, cured by the matching temple water (`&SPINEBR.use:ReleaseBanesEgg_i`,
  `&BUCKET.use:PourBucket_i`).

### 16.11 Survival (section 11)

| Rule | Black Gate | Serpent Isle |
|---|---|---|
| hourly mana regeneration | every human-class NPC | **the Avatar only** |
| food | −1/hour for party | same; **automatons (658, 747) exempt** |
| poison | 1 damage at 5/1000 | only if in the party **or HP > 1**: non-party NPCs never die of poison; automatons cured at once |
| invisibility ring | ring 296 any frame | frame 0 only (frame 3 is the reagent ring) |
| other wear-off rates | | identical |

(`SI:si/main/itable.c:UpdateNPCStatus`.)

**Cold** (new; only while **the Avatar** has the freeze flag, set and cleared by eggs and gates; only
party members are affected; the male automaton is always exempt, the female one and the Avatar while
in Petra's body):

- temperature 0..63 is stored in the top bits of mana and magic (`SI:si/common/npcref.c:Npc_getTemperature`);
  bands Low 15–24, Middle 25–39, Upper 40–49, High **51–63** (50 is in no band, a gap);
- warmth `w` is the sum of worn clothing (`SI:si/main/warmth.c:GetClothingWarmth`): e.g. bare feet
  −75, a fur cloak +70, fur boots +20, gloves +20, hats +10..+35, some armour negative;
- each step, with chance `(100 − w)/1000`, temperature +1 (to 63); in the High band each such rise
  **does 1 damage (type 3)**; with w ≥ 100 the temperature stops at 49; with w > 115 it also falls at
  `(w/2 + 25)/1000`;
- out of the cold it falls at `(w + 125)/1000` a step;
- the warmth potion, resurrection and some rescues reset it to 0.

**How cold damage is dealt.** The High-band rise calls `ReduceHealth(ref, 1, 3, 0)`
(`SI:si/main/itable.c:UpdateNPCStatus`): one point of **damage type 3**, the same "lightning" type as
poison ticks and starvation. SI adds no damage type. Because it goes straight to `ReduceHealth`, not
`DealDamage`, **no armour protects** (armour and its immunities are consulted only in `DealDamage`,
`SI:si/main/combat/damage.c`), and SI's ARMOR.DAT has no immunities at all [data: SI STATIC/ARMOR.DAT].
What does stop it is in `ReduceHealth`: a shape whose MONSTERS.DAT record is immune to type 3 takes
nothing, a vulnerable one takes 2, `cantDie` shapes and the PowerAvatar cheat are immune, and a
**tournament-flagged** NPC (Wilfred) is never brought to 0 by it (the blow runs his usecode instead).
None of the companions' shapes (Iolo, Shamino, Dupre, Gwenno, Boydon, Petra, Selina's woman shape) has a
type-3 immunity or vulnerability, and the Avatar shape has no MONSTERS record at all [data: SI
STATIC/MONSTERS.DAT]; but **Serpent Bond turns the Avatar into a snake (530), which is immune to type
3**, so a snake-shaped Avatar cannot freeze (or be poisoned) **(inferred from the two rules)**. Apart
from clothing warmth, nothing in SI's data protects against cold.

**Death and resurrection** (`SI:si/usecode/AVATAR.use:Avatar`):

- The Avatar near death is carried to **Monk Isle** (2407, 1148) with full HP, food 31 and no cold;
  **inventory is kept**; Karnax later sends you back to the death spot if safe, else to a town. The
  Dream realm destroys your items and restores your gear; tournaments and some scenes do not rescue.
- **Companions are not raised automatically.** Resurrection is **free** (`ResurrectBodies_i`, offered
  by the monks, Thoxa and others) and can fail ("lost forever"); the Hourglass of Fate summons Thoxa.
  BG's paid healing routines survive in SI's library with no callers.
- Healers: Delphynia (50 filari, half the missing HP plus cure), Harnna (30 monetari, full), Surok
  (free).
- Engine: NPC 1's body must be shape 414 frame 20 to be raised; `ResurrectBody` sets HP = Str & 31;
  BG's Hook death trigger and death speech are removed (`SI:si/main/death.c`).
- Inns: Argus/Devra 8 gold, Jendon 12 filari (**checks filari but takes gold**), Rocco/Petra 12
  guilders, Simon 5 monetari, per member.
- **New flags:** mushroom delusion (flag 36: the eater becomes a "Lizard King" cretin for 100..175
  ticks; Cure ends it); "Slurp" mode (flag 25) for a failed copy-protection quiz (`RemoveFromList_i.use`).

### 16.12 Random numbers (section 12)

The generator, its seed and RANDSEED.DAT are byte-identical (`SI:si/common/random.asm`, `randseed.c`);
a new game again starts from the same fixed seed (`SI:si/main/init.c`) [map].

### 16.13 Quest and endgame (section 13)

- Main flags: the opening inventory (`$tookinventory`, 6), **`BANES_RELEASED` (4)**, Bane capture
  (206–213), Dupre's sacrifice (96/97), the Dream realm (731), the Silver Seed (763, 764, 787)
  (`SI:si/usecode/usecode.uh`). `StartMidgame_i` moves about 80 NPCs, kills Renfry, removes
  Fedabiblio and ravages Moonshade when the Banes are released (`&MIDGAME.use`).
- **The win** (`&SUNRISE.use`): carry the Serpent Staff, Serpent Armour, crown and the three
  blackrock serpents into the shrine; set the regalia, the serpents (a wrong slot calls lightning on
  the party) and the two Eyes; strike the Living Serpent with the Serpent Sword; `playEndgame(true)`.
  **That is the only endgame call: Serpent Isle has no losing ending** and no restart on death.
- New engine pieces: the **keyring** absorbs dropped keys into a 256-bit set by key quality, saved
  (XOR-encoded) in PHILBERT.DAT (`SI:si/main/keyring.c`); the **jawbone** gump with 18 tooth places
  (`jawg_ov.c`); **polymorph** remaps a shape (`polymorp.c`).
- The usecode intrinsic table grows from 151 to 198 entries and is renumbered; added: second speaker,
  temperature, warmth, NPC IDs, polymorph, schedule editing, keyring, infravision, pathfinding
  (`SI:si/inter/ucintrin.c`).

### 16.14 Commands (section 14)

New keys (`SI:si/main/mainctrl.c`; all blocked during cutscenes): **L** combat-status gump; **B**
spellbook; **J** jawbone; **T** target and use; **M** map (if anyone carries the cloth map); **K**
keyring; **F** feed the party; **P** lockpick; **A** audio (now with a bark); **Alt-8** frame limiter;
Alt-9 keyring dump. The cheat keys change (F, W, F4 gone; Alt-6, Alt-7, Alt-P and the backquote new).

### 16.15 Bugs and quirks (section 15)

1. The no-damage bit leaves `result` uninitialised in `ApplyHit` when the weapon has damage
   (`SI:si/main/combat/combwpn.c`).
2. `SpellCastCounts[spell−1]` writes before the array for spell 0 (`SI:si/main/spell.c`).
3. Stat adds spill into flag bits (16.2); temperature 50 falls in no band (16.11).
4. The combat-status gump holds 6 members but the engine allows 8.
5. `UC_WearingFellowship` still tests slot 4 (now the head).
6. The hound schedule's `if (i = 356)` assignment (`schedule/schehoun.c`).
7. In the town box 672–1136 × 2432–2800 **every** NPC but one shape counts as a regional guard.
8. Blink and Time Stop always fizzle; Firesnake has no magic check and launches once per stray path
   egg nearby **(inferred)**; Imbalance's scroll names blood moss but the mask needs Bloodspawn;
   Create Ice reuses Energy Field's words; Locate knows region 30 "Isle of Programmers".
9. Jendon takes gold for a filari price; Devra's fee gap; Harnna's free cures after one paid heal.
10. Party mood and leaving are dead code; `$gotmoonsilkstockings` is never set (the pinecone flag is
    set instead). (`$GWENNO_IS_DEAD` is never *set* by usecode, but it **starts true**: SI's FLAGINIT
    sets flags 207 `$daemoninsword`, 335 `$firsttimefawn` and 618 `$GWENNO_IS_DEAD` [data: STATIC/INITGAME.DAT,
    FLAGINIT], and resurrecting her clears it, `BrendannBedDistance_i.use`.)
11. **`&RABBIT.use:Rabbit` is a developer quick-start**: it moves the Avatar to (398, 2483) and gives a
    spellbook of 53 spells, the Black Sword, the Glass Sword and Rudyom's wand.
12. Leftover debug texts ("Save game, and report to Brendann NOW!", "WARNING: remove this egg",
    "Cannot lower Plank's constant").

### 16.16 Serpent Isle data tables

[data: SI STATIC/WEAPONS.DAT (104 records), AMMO.DAT (14), ARMOR.DAT (39), MONSTERS.DAT (146),
READY.DAT, EQUIP.DAT (33), WGTVOL.DAT, TEXT.FLX]. The record layouts are unchanged (16.4). Changes
that matter, against 4.15:

- **Ammunition does damage**: arrows 1, bolts 5, magic bolts 6, serpent arrows 6 (BG arrows and bolts
  0), while the bow drops from 8 to 6.
- **Status missiles do damage**: Curse 5, Paralyze 3, Poison 5, Ignite 2 and the death bolt 30 (all 0
  in BG). A damaging missile resists with R = 16 instead of the caster's Intelligence (4.6), so in
  SI the caster's Int no longer helps these spells land.
- **The Black Sword** is 9 normal damage, lucky, not auto-hit (BG 25 magic, auto-hit); weapons are
  generally weaker (two-handed sword 11 → 8, two-handed axe 10 → 7).
- **Humans have natural damage**: almost every person shape now has a 3–8 natural attack, and many
  have real armour (pikeman 12, pirate 12, Dupre 15, Lord British 15).
- **Armour**: the belt slot is excluded from armour, so the Belt of Strength (2) and kidney belt (1)
  protect nothing; the Serpent Armour is 6, the Helm of Light 4, cloaks 1.
- New sleep arrows (sleep), serpent arrows; the triple crossbow is gone.

**Player weapons:**

| Shape | Weapon | Dmg | Type | Use | Range | Hands | Ammo | Flags, powers | Wgt |
|---|---|---|---|---|---|---|---|---|---|
| 563 | blowgun | 2 | normal | missile | 12 | 1 | – | sleep, poison | 1 |
| 605 | boomerang | 3 | normal | missile | 16 | 1 | itself | returns | 5 |
| 597 | bow | 6 | normal | missile | 20 | 2 | arrow | – | 25 |
| 590 | club | 3 | normal | melee | 3 | 1 | itself | – | 15 |
| 598 | crossbow | 10 | normal | missile | 25 | 2 | bolt | – | 30 |
| 594 | dagger | 1 | normal | thrown (poor) | 3 | 1 | itself | – | 5 |
| 608 | decorative sword | 4 | normal | melee | 3 | 1 | – | – | 20 |
| 535 | dragonslayer sword | 7 | normal | melee | 4 | 1 | – | lucky | 10 |
| 990 | Erinons Axe | 20 | magic | melee | 4 | 1 | – | – | 7 |
| 551 | fire sword | 8 | fire | melee | 3 | 1 | – | – | 25 |
| 630 | fire wand | 10 | fire | missile | 16 | 1 | charges | – | 1 |
| 553 | firedoom staff | 20 | fire | missile | 20 | 2 | charges | explodes, homing | 25 |
| 662 | fishing rod | 7 | normal | melee | 6 | 2 | – | lucky | 10 |
| 604 | glass sword | 127 | lightning | melee | 3 | 1 | charges | consumed, auto-hit | 5 |
| 603 | halberd | 10 | normal | melee | 5 | 2 | – | – | 45 |
| 623 | hammer | 4 | normal | thrown (poor) | 3 | 1 | itself | – | 10 |
| 508 | hammer | 6 | normal | melee | 3 | 1 | – | usecode 0x7f5 | 5 |
| 942 | hammer of dedication | 6 | normal | melee | 3 | 2 | – | – | 8 |
| 626 | hoe | 2 | normal | melee | 5 | 2 | – | – | 15 |
| 711 | infinity bow | 3 | normal | missile | 18 | 2 | – | lucky, explodes | 20 |
| 557 | juggernaut hammer | 18 | magic | missile | 31 | 2 | itself | lucky, returns | 50 |
| 704 | keg | 40 | fire | melee | 31 | 1 | – | explodes | 120 |
| 629 | lightning wand | 8 | lightning | missile | 16 | 1 | charges | paralyse | 1 |
| 549 | lightning whip | 10 | magic | melee | 5 | 1 | – | – | 5 |
| 701 | lit torch | 6 | fire | melee | 3 | 1 | – | – | 5 |
| 659 | mace | 5 | normal | melee | 3 | 1 | – | – | 15 |
| 231 | magebane sword | 9 | magic | melee | 3 | 1 | – | drain-mana | 20 |
| 552 | magic axe | 8 | magic | missile | 16 | 1 | itself | lucky, returns | 10 |
| 606 | magic bow | 12 | normal | missile | 31 | 2 | arrow | lucky | 8 |
| 474 | magic sling | 4 | normal | missile | 16 | 1 | – | lucky, passes blockers | 2 |
| 547 | magic sword | 7 | magic | melee | 4 | 1 | – | lucky | 10 |
| 792 | magicians wand | 3 | magic | missile | 20 | 1 | – | lucky | 1 |
| 596 | morning star | 5 | normal | melee | 4 | 1 | – | – | 20 |
| 710 | ophidian sword | 12 | normal | melee | 4 | 1 | – | – | 10 |
| 624 | pick | 4 | normal | melee | 4 | 2 | – | – | 10 |
| 589 | pitchfork | 2 | normal | melee | 4 | 2 | – | – | 15 |
| 564 | poison dagger | 1 | normal | melee | 3 | 1 | – | consumed, poison | 2 |
| 620 | rake | 2 | normal | melee | 4 | 2 | – | – | 20 |
| 618 | scythe | 7 | normal | melee | 4 | 2 | – | – | 20 |
| 636 | serpent dagger | 2 | normal | melee | 3 | 1 | – | – | 5 |
| 926 | serpent sceptre | 5 | normal | melee | 3 | 1 | – | poison | 2 |
| 640 | Serpent Staff | 8 | normal | melee | 4 | 2 | – | – | 5 |
| 637 | serpent sword | 6 | normal | melee | 3 | 1 | – | – | 20 |
| 698 | shears | 1 | normal | melee | 3 | 1 | – | – | 2 |
| 625 | shovel | 6 | normal | melee | 4 | 2 | – | – | 18 |
| 592 | spear | 6 | normal | thrown (good) | 9 | 1 | itself | – | 15 |
| 578 | spiked shield | 2 | normal | melee | 3 | 1 | – | – | 20 |
| 241 | staff | 6 | normal | melee | 5 | 2 | – | lucky | 1 |
| 599 | sword | 6 | normal | melee | 3 | 1 | itself | – | 20 |
| 567 | sword of defense | 7 | magic | melee | 3 | 1 | – | – | 20 |
| 806 | The Black Sword | 9 | normal | melee | 4 | 2 | – | lucky | 5 |
| 593 | throwing axe | 4 | normal | thrown (good) | 3 | 1 | itself | returns | 15 |
| 994 | tongs | 6 | normal | melee | 3 | 1 | – | – | 3 |
| 595 | torch | 3 | normal | melee | 3 | 1 | itself | – | 5 |
| 601 | two handed axe | 7 | normal | melee | 4 | 2 | – | – | 40 |
| 600 | two-handed hammer | 9 | normal | melee | 5 | 2 | – | – | 40 |
| 602 | two-handed sword | 8 | normal | melee | 4 | 2 | – | – | 40 |
| 622 | whip | 6 | normal | melee | 6 | 1 | – | – | 5 |
| 520 | wooden sword | 2 | normal | melee | 3 | 1 | – | – | 4 |

**Natural attacks and spell missiles:**

| Shape | Name | Dmg | Type | Use | Range | Projectile | Flags, powers |
|---|---|---|---|---|---|---|---|
| 31 | snow | 0 | normal | missile | 31 | douse | passes blockers, auto-hit, charm |
| 32 | snow | 16 | fire | missile | 16 | fire bolt | explodes |
| 179 | monk | 6 | normal | missile | 12 | (unnamed 397) | charm, curse |
| 234 | ice | 0 | magic | missile | 24 | douse | auto-hit, sleep |
| 247 | jester | 6 | normal | missile | 9 | curse | curse |
| 280 | ignite | 2 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x646 |
| 281 | curse | 5 | normal | missile | 31 | – | curse |
| 287 | swordstrike | 35 | normal | missile | 30 | – | lucky, explodes |
| 332 | (unnamed 332) | 0 | normal | missile | 20 | – | passes blockers, auto-hit, curse, drain-mana, usecode 0x7e8 |
| 337 | ghost | 4 | magic | melee | 3 | – | paralyse, drain-mana |
| 339 | dispel magic | 0 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x64a |
| 363 | magic gremlin | 6 | magic | melee | 3 | – | – |
| 397 | (unnamed 397) | 0 | magic | missile | 15 | death bolt | consumed, auto-hit, usecode 0x689, ammo: charges |
| 398 | (unnamed 398) | 1 | lightning | missile | 16 | – | consumed, auto-hit, sleep, curse, poison, paralyse, ammo: charges |
| 399 | energy mist | 10 | magic | missile | 30 | – | explodes, auto-hit, homing |
| 408 | paralyze | 3 | normal | missile | 30 | – | lucky, passes blockers, paralyse |
| 424 | poison | 5 | normal | missile | 30 | – | passes blockers, auto-hit, poison |
| 443 | telekinesis | 0 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x647 |
| 460 | skeletal dragon | 8 | normal | missile | 20 | dispel magic | returns |
| 499 | corpser | 7 | normal | melee | 5 | – | lucky, paralyse |
| 511 | gazer | 0 | magic | missile | 8 | paralyze | lucky, paralyse |
| 517 | insects | 0 | normal | melee | 3 | – | passes blockers, drain-health |
| 521 | dream creature | 1 | normal | missile | 10 | (unnamed 397) | – |
| 524 | reaper | 8 | normal | missile | 12 | lightning | lucky |
| 527 | death bolt | 30 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x679 |
| 529 | slime | 6 | normal | missile | 8 | slime attack | passes blockers, poison |
| 530 | snake | 2 | lightning | melee | 3 | – | lucky, poison |
| 540 | douse | 0 | normal | missile | 30 | – | passes blockers, auto-hit, usecode 0x642 |
| 566 | glimmer | 0 | magic | missile | 6 | – | – |
| 621 | delayed explosion | 10 | fire | melee | 31 | – | explodes, passes blockers |
| 639 | death vortex | 12 | lightning | missile | 30 | – | explodes, homing |
| 665 | dark female monk | 6 | normal | missile | 12 | douse | returns, curse, drain-mana |
| 676 | (unnamed 676) | 8 | fire | missile | 15 | fire bolt | lucky, explodes, consumed, ammo: charges |
| 702 | phoenix | 10 | fire | missile | 12 | ignite | lucky, passes blockers, auto-hit |
| 706 | scorpion | 6 | normal | melee | 3 | – | poison |
| 731 | (unnamed 731) | 7 | lightning | missile | 12 | lightning | lucky, consumed, ammo: charges |
| 763 | ice worm | 2 | lightning | melee | 2 | – | lucky, poison |
| 807 | lightning | 8 | lightning | missile | 30 | – | lucky, explodes |
| 832 | frost serpent | 4 | normal | missile | 12 | slime attack | – |
| 853 | ghost | 6 | magic | melee | 3 | – | – |
| 856 | fire bolt | 10 | fire | missile | 24 | – | – |
| 857 | dragon breath | 14 | fire | missile | 12 | – | auto-hit |
| 861 | Fire Elemental | 2 | normal | missile | 15 | fire bolt | explodes |
| 865 | spider | 3 | normal | melee | 3 | – | poison |
| 877 | ice dragon | 4 | normal | missile | 12 | telekinesis | – |

**Ammunition:**

| Shape | Ammunition | Family | Dmg | Type | Flags, powers |
|---|---|---|---|---|---|
| 722 | arrow | arrow | 1 | normal | – |
| 591 | serpent arrow | arrow | 6 | normal | lucky, removed on stop |
| 552 | magic axe | magic axe | 0 | normal | kept on stop |
| 723 | bolt | bolt | 5 | normal | lucky, removed on stop |
| 417 | magic bolt | bolt | 6 | magic | lucky, removed on stop |
| 605 | boomerang | boomerang | 0 | normal | kept on stop |
| 554 | burst arrow | arrow | 2 | normal | lucky, removed on stop, explodes |
| 557 | juggernaut hammer | juggernaut hammer | 0 | normal | kept on stop |
| 558 | lucky arrow | arrow | 1 | normal | auto-hit, removed on stop |
| 639 | death vortex | death vortex | 0 | normal | removed on stop, kept on stop |
| 399 | energy mist | energy mist | 0 | normal | removed on stop, kept on stop |
| 566 | glimmer | glimmer | 0 | normal | removed on stop, kept on stop |
| 556 | magic arrow | arrow | 4 | normal | lucky |
| 568 | sleep arrow | arrow | 1 | normal | auto-hit, removed on stop, sleep, no-damage |

**Armour** (SI slot numbers, 16.6):

| Shape | Armour | Protection | Slot | Immune to | Wgt |
|---|---|---|---|---|---|
| 490 | Dupre's shield | 4 | 1 | – | 5 |
| 663 | magic shield | 4 | 1 | – | 5 |
| 586 | brass shield | 3 | 1 | – | 10 |
| 609 | kite shield | 3 | 1 | – | 25 |
| 585 | door shield | 3 | 1 | – | 5 |
| 578 | spiked shield | 3 | 1 | – | 20 |
| 567 | sword of defense | 3 | 1 | – | 20 |
| 545 | curved heater | 2 | 1 | – | 30 |
| 729 | shield of Monitor | 2 | 1 | – | 4 |
| 572 | wooden shield | 2 | 1 | – | 15 |
| 543 | buckler | 1 | 1 | – | 7 |
| 227 | cloak | 1 | 2 | – | 15 |
| 1013 | Helm of Light | 4 | 4 | – | 1 |
| 383 | magic helm | 4 | 4 | – | 1 |
| 541 | great helm | 3 | 4 | – | 20 |
| 539 | chain coif | 2 | 4 | – | 10 |
| 542 | crested helm | 2 | 4 | – | 15 |
| 1004 | helm | 1 | 4 | – | 5 |
| 1001 | Gauntlets of Quickness | 3 | 5 | – | 1 |
| 835 | magic gauntlets | 3 | 5 | – | 1 |
| 580 | gauntlets | 2 | 5 | – | 7 |
| 579 | gloves | 1 | 5 | – | 3 |
| 635 | Serpent Earrings | 1 | 9 | – | 1 |
| 996 | Belt of Strength | 2 | 11 | – | 2 |
| 584 | kidney belt | 1 | 11 | – | 2 |
| 638 | Serpent Armour | 6 | 12 | – | 10 |
| 666 | magic armor | 5 | 12 | – | 15 |
| 573 | plate armour | 4 | 12 | – | 100 |
| 419 | breast plate | 4 | 12 | – | 20 |
| 571 | chain armour | 3 | 12 | – | 70 |
| 836 | antique armor | 2 | 12 | – | 100 |
| 570 | scale armour | 2 | 12 | – | 60 |
| 569 | leather armour | 1 | 12 | – | 20 |
| 587 | boots | 1 | 13 | – | 5 |
| 686 | magic leggings | 4 | 14 | – | 5 |
| 576 | plate leggings | 3 | 14 | – | 30 |
| 575 | chain leggings | 2 | 14 | – | 30 |
| 574 | leather leggings | 1 | 14 | – | 8 |
| 677 | stockings | 1 | 14 | – | 1 |

**Monsters:**

| Shape | Monster | Str | Dex | Int | Cbt | Align | Arm | Natural dmg / range | Cat | Immune / safe | Vulnerable | Moves, other | Equip |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 945 | (unnamed 945) | 30 | 30 | 20 | 30 | neutral | 15 | 15 / 4 | 3 | safe: sleep,poison,death | – | walk, no blood | 31 |
| 491 | acid slug | 15 | 6 | 1 | 12 | chaotic | 3 | 5 / 3 | 1 | safe: sleep,poison | fire | walk, mute, no blood | – |
| 492 | alligator | 16 | 9 | 2 | 13 | evil | 4 | 12 / 3 | 3 | safe: poison | – | swim, walk, mute | – |
| 906 | Anti-Dupre | 23 | 12 | 20 | 10 | evil | 12 | 8 / 3 | 4 | safe: charm,death | – | walk, sees invisible | – |
| 317 | Anti-Shamino | 15 | 15 | 15 | 15 | evil | 9 | 10 / 3 | 3 | – | – | walk, sees invisible | – |
| 981 | Aram Dol | 15 | 25 | 30 | 15 | evil | 12 | 12 / 3 | 3 | dmg: fire; safe: sleep,charm,curse,paralysis,poison,death | – | walk, sees invisible, mute, no blood | 9 |
| 734 | automaton | 20 | 20 | 8 | 20 | neutral | 15 | 8 / 3 | 3 | safe: sleep,charm,curse,paralysis,poison | – | walk, sees invisible, no blood | – |
| 658 | automaton | 15 | 15 | 15 | 15 | neutral | 9 | 7 / 3 | 3 | safe: sleep,charm,curse,paralysis,poison | – | walk, sees invisible | – |
| 747 | automaton | 20 | 20 | 8 | 20 | neutral | 15 | 8 / 3 | 3 | safe: sleep,charm,curse,paralysis,poison | – | walk, sees invisible, no blood | – |
| 798 | baby ice dragon | 15 | 15 | 2 | 15 | evil | 7 | 4 / 3 | 3 | safe: sleep,charm,curse,death | fire | walk, sees invisible, mute | – |
| 493 | bat | 2 | 18 | 3 | 10 | chaotic | 1 | 3 / 3 | 3 | – | normal | fly, no body, mute | – |
| 318 | Batlin | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 3 | – | – | walk | – |
| 302 | bear | 18 | 16 | 2 | 12 | chaotic | 10 | 6 / 5 | 2 | – | lightning | walk, mute | – |
| 449 | bear | 23 | 9 | 3 | 15 | evil | 8 | 6 / 3 | 4 | – | fire | walk, mute | – |
| 716 | bird | 3 | 12 | 2 | 5 | neutral | 0 | 2 / 3 | 1 | – | – | fly, no body, mute | – |
| 329 | boar | 9 | 9 | 2 | 5 | evil | 4 | 5 / 3 | 2 | – | – | walk, mute | 23 |
| 299 | Cantra | 15 | 15 | 5 | 5 | neutral | 5 | 4 / 3 | 3 | – | – | walk | – |
| 855 | captain | 10 | 7 | 9 | 15 | chaotic | 7 | 7 / 3 | 4 | – | – | walk | – |
| 495 | cat | 3 | 10 | 2 | 5 | neutral | 1 | 1 / 3 | 2 | – | – | walk, mute | – |
| 957 | catman | 17 | 30 | 8 | 20 | neutral | 5 | 10 / 3 | 3 | – | – | walk | – |
| 498 | chicken | 3 | 4 | 1 | 3 | neutral | 0 | 2 / 3 | 1 | – | – | walk, mute | 15 |
| 472 | child | 6 | 6 | 6 | 3 | neutral | 3 | 2 / 3 | 3 | – | – | walk | – |
| 499 | corpser | 13 | 2 | 2 | 10 | evil | 4 | 4 / 4 | 3 | safe: sleep | fire | walk, no body, mute | – |
| 818 | counselor | 15 | 15 | 15 | 15 | evil | 3 | 1 / 3 | 3 | – | – | walk | – |
| 500 | cow | 16 | 3 | 1 | 2 | neutral | 2 | 1 / 3 | 1 | – | – | walk, mute | 16 |
| 501 | cyclops | 25 | 10 | 4 | 15 | chaotic | 6 | 7 / 5 | 3 | – | fire,lightning | walk, mute | 4 |
| 665 | dark female monk | 15 | 12 | 21 | 7 | neutral | 6 | 9 / 3 | 4 | safe: poison,death,all powers | – | walk | – |
| 502 | deer | 9 | 20 | 1 | 5 | neutral | 2 | 3 / 3 | 1 | – | – | walk, mute | 16 |
| 496 | dog | 8 | 12 | 5 | 10 | neutral | 6 | 1 / 3 | 2 | safe: death | – | walk, mute | – |
| 978 | dragon | 30 | 20 | 30 | 30 | neutral | 15 | 15 / 6 | 3 | dmg: lightning; safe: sleep,charm,poison,death | – | walk, sees invisible | – |
| 521 | dream creature | 5 | 9 | 3 | 3 | chaotic | 2 | 3 / 3 | 5 | dmg: magic,lightning; safe: sleep | – | fly, no body, sees invisible, mute | – |
| 488 | Dupre | 15 | 15 | 15 | 15 | evil | 15 | weapon / 3 | 3 | – | – | walk | – |
| 381 | Fawn guard | 15 | 8 | 6 | 9 | neutral | 9 | 5 / 3 | 3 | – | lightning | walk | – |
| 647 | female pikeman | 10 | 15 | 15 | 12 | neutral | 8 | 6 / 3 | 4 | – | magic | walk | 8 |
| 805 | fighter | 15 | 8 | 15 | 15 | evil | 7 | 5 / 3 | 4 | – | – | walk | – |
| 816 | fighter | 18 | 21 | 15 | 15 | neutral | 8 | 5 / 3 | 2 | – | fire | walk | – |
| 462 | fighter | 15 | 15 | 15 | 18 | evil | 1 | 8 / 3 | 3 | safe: sleep | – | walk | – |
| 565 | fighter | 20 | 15 | 15 | 12 | evil | 12 | 6 / 3 | 5 | – | – | walk | – |
| 861 | Fire Elemental | 8 | 17 | 3 | 15 | evil | 5 | 7 / 3 | 3 | dmg: fire,lightning | – | swim, walk, mute, no blood | – |
| 509 | fish | 2 | 13 | 1 | 3 | neutral | 1 | weapon / 3 | 1 | – | – | swim, mute, no blood | – |
| 510 | fox | 7 | 12 | 2 | 6 | neutral | 3 | 2 / 3 | 2 | – | – | walk, mute | – |
| 832 | frost serpent | 20 | 7 | 7 | 15 | evil | 15 | 7 / 5 | 2 | – | fire | swim, no body, mute, no blood | 18 |
| 480 | gargoyle | 15 | 15 | 15 | 9 | evil | 9 | 4 / 3 | 3 | – | – | walk | – |
| 511 | gazer | 7 | 20 | 13 | 8 | evil | 3 | weapon / 3 | 3 | safe: sleep | – | walk, gazer, mute, no blood | 19 |
| 337 | ghost | 11 | 14 | 13 | 11 | evil | 3 | weapon / 3 | 5 | dmg: normal; safe: sleep,charm,curse,paralysis,poison,death | magic | ethereal, no body, sees invisible, mute, no blood | – |
| 853 | ghost | 6 | 7 | 6 | 8 | evil | 5 | 5 / 3 | 3 | dmg: fire; safe: sleep,poison,death | – | fly, ethereal, no body, sees invisible, no blood | – |
| 312 | ghoul | 12 | 6 | 4 | 6 | evil | 9 | 5 / 3 | 5 | safe: curse | – | walk, mute, no blood | – |
| 744 | goblin | 8 | 8 | 4 | 6 | evil | 6 | 5 / 3 | 3 | – | – | walk | – |
| 691 | goblin | 19 | 12 | 6 | 6 | evil | 5 | 4 / 3 | 3 | – | magic | walk, mute | 21 |
| 478 | goblin | 18 | 8 | 6 | 7 | evil | 6 | 6 / 3 | 2 | dmg: lightning | – | walk | 21 |
| 725 | goblin | 15 | 15 | 8 | 4 | neutral | 6 | 6 / 3 | 3 | – | lightning | walk | – |
| 354 | Goblin King | 15 | 10 | 15 | 15 | evil | 10 | 6 / 3 | 4 | safe: charm | – | walk | – |
| 214 | gwani | 15 | 15 | 15 | 15 | evil | 6 | 5 / 3 | 3 | safe: paralysis,poison | fire | walk, mute | – |
| 862 | gwani | 10 | 10 | 18 | 9 | neutral | 6 | 5 / 3 | 1 | – | fire | walk | – |
| 867 | gwani child | 6 | 6 | 3 | 3 | good | 3 | 1 / 3 | 4 | – | – | walk | – |
| 669 | Gwenno | 15 | 15 | 15 | 10 | good | 8 | 6 / 3 | 3 | – | – | walk | – |
| 457 | gypsy | 9 | 15 | 15 | 7 | evil | 5 | 5 / 3 | 3 | dmg: lightning | – | walk | – |
| 532 | harpie | 15 | 15 | 7 | 15 | evil | 1 | 4 / 3 | 2 | safe: paralysis | – | fly | 6 |
| 514 | headless | 16 | 12 | 3 | 9 | evil | 3 | 2 / 3 | 5 | – | fire | walk, mute | 4 |
| 946 | healer | 8 | 12 | 28 | 11 | neutral | 0 | weapon / 3 | 3 | – | – | walk | 29 |
| 874 | hound | 15 | 15 | 15 | 8 | evil | 10 | 6 / 3 | 3 | – | – | walk, sees invisible, mute | – |
| 703 | ice corpser | 10 | 8 | 1 | 9 | evil | 8 | 7 / 3 | 2 | – | fire | walk, no body, mute | – |
| 877 | ice dragon | 22 | 14 | 16 | 12 | evil | 12 | 8 / 7 | 4 | safe: sleep,charm,curse,paralysis,death | fire | walk, sees invisible, mute | – |
| 372 | ice troll | 23 | 8 | 2 | 15 | evil | 12 | 5 / 5 | 3 | – | fire | walk, mute | 7 |
| 763 | ice worm | 9 | 6 | 1 | 4 | evil | 4 | 4 / 1 | 4 | dmg: lightning | – | walk, mute | – |
| 517 | insects | 2 | 16 | 2 | 2 | neutral | 0 | weapon / 3 | 3 | safe: sleep | – | fly, no body, mute, no blood | – |
| 465 | Iolo | 15 | 15 | 15 | 15 | good | 0 | 3 / 3 | 3 | – | – | walk | – |
| 247 | jester | 6 | 23 | 14 | 7 | evil | 4 | 5 / 3 | 4 | – | lightning | walk | – |
| 754 | leopard | 10 | 15 | 3 | 6 | evil | 6 | 5 / 3 | 4 | safe: charm | fire | walk, mute | – |
| 793 | Lord British | 15 | 15 | 15 | 15 | chaotic | 15 | 9 / 5 | 3 | safe: sleep,charm,curse,paralysis,poison,death | – | walk | – |
| 880 | Mad Iolo | 15 | 15 | 15 | 15 | evil | 15 | 9 / 4 | 3 | safe: charm,curse | – | walk | – |
| 975 | madman | 30 | 28 | 20 | 15 | neutral | 15 | 4 / 3 | 3 | – | – | walk | 27 |
| 809 | mage | 9 | 7 | 15 | 15 | evil | 8 | 5 / 3 | 3 | dmg: magic | – | walk | – |
| 814 | mage | 10 | 10 | 10 | 15 | evil | 8 | 7 / 3 | 5 | – | lightning | walk | – |
| 226 | mage | 15 | 15 | 15 | 15 | evil | 8 | 2 / 3 | 3 | safe: sleep | – | walk | – |
| 888 | mage | 8 | 10 | 18 | 15 | chaotic | 7 | 4 / 3 | 4 | safe: charm | – | walk | – |
| 401 | mage | 15 | 12 | 20 | 9 | evil | 8 | weapon / 3 | 3 | – | – | walk | – |
| 916 | mageling | 6 | 6 | 6 | 6 | evil | 0 | 2 / 3 | 3 | – | normal | walk | – |
| 363 | magic gremlin | 6 | 14 | 3 | 10 | evil | 7 | 6 / 3 | 2 | dmg: magic | – | walk, sees invisible, mute | 5 |
| 968 | magical ice creature | 17 | 4 | 3 | 15 | evil | 13 | 7 / 3 | 2 | – | – | walk, mute, no blood | – |
| 304 | man | 15 | 15 | 6 | 5 | evil | 5 | 5 / 3 | 3 | – | – | walk | – |
| 817 | man | 9 | 12 | 12 | 7 | chaotic | 12 | 7 / 3 | 4 | dmg: fire | – | walk | – |
| 830 | man | 6 | 6 | 6 | 7 | evil | 7 | 4 / 3 | 3 | – | – | walk | – |
| 229 | man | 8 | 7 | 15 | 9 | evil | 6 | 4 / 3 | 1 | safe: paralysis | – | walk | – |
| 947 | man | 24 | 16 | 10 | 20 | neutral | 0 | weapon / 3 | 3 | – | – | walk | 30 |
| 979 | manspider | 25 | 30 | 15 | 15 | evil | 10 | 8 / 4 | 3 | dmg: lightning; safe: poison | fire | walk, sees invisible, mute | 26 |
| 661 | mongbat | 11 | 13 | 2 | 12 | chaotic | 2 | 3 / 3 | 5 | safe: sleep | magic | fly, no body, mute | – |
| 179 | monk | 12 | 12 | 15 | 9 | evil | 10 | 4 / 3 | 5 | – | lightning | walk | – |
| 250 | monk | 7 | 7 | 17 | 9 | chaotic | 5 | 7 / 3 | 4 | – | lightning | walk, sees invisible | – |
| 815 | monster | 15 | 15 | 6 | 15 | evil | 15 | 5 / 3 | 3 | – | – | walk | – |
| 373 | mummy | 15 | 6 | 5 | 12 | evil | 8 | 5 / 3 | 5 | safe: death | fire | walk, mute, no blood | – |
| 846 | naga | 15 | 15 | 6 | 7 | evil | 9 | 4 / 3 | 1 | safe: poison | – | swim, walk, mute | 25 |
| 885 | nightmare | 17 | 9 | 1 | 7 | evil | 8 | 6 / 5 | 3 | safe: curse,paralysis,poison | – | walk, mute | – |
| 451 | noble | 7 | 15 | 15 | 7 | evil | 7 | 5 / 3 | 3 | – | – | walk | – |
| 581 | old man | 9 | 9 | 9 | 6 | neutral | 7 | 3 / 6 | 3 | safe: paralysis | fire | walk | – |
| 464 | paladin | 15 | 10 | 6 | 15 | neutral | 6 | 5 / 3 | 3 | – | – | walk | – |
| 772 | parrot | 4 | 4 | 1 | 3 | good | 2 | 1 / 2 | 1 | – | – | fly, mute | – |
| 319 | peasant | 15 | 15 | 15 | 15 | evil | 7 | 6 / 3 | 3 | – | – | walk | – |
| 298 | penguin | 6 | 6 | 2 | 6 | neutral | 6 | 4 / 3 | 1 | – | – | walk, sees invisible, mute | – |
| 702 | phoenix | 15 | 15 | 2 | 15 | chaotic | 15 | 7 / 2 | 2 | dmg: fire | – | swim, walk, sees invisible, mute, no blood | – |
| 228 | pikeman | 18 | 19 | 10 | 15 | neutral | 12 | 6 / 3 | 4 | – | magic,lightning | walk | 8 |
| 458 | pirate | 15 | 10 | 15 | 10 | evil | 12 | 7 / 3 | 3 | – | – | walk | – |
| 560 | priestess | 15 | 15 | 15 | 11 | evil | 8 | 3 / 3 | 3 | – | – | walk | – |
| 811 | rabbit | 2 | 12 | 2 | 4 | neutral | 1 | 1 / 3 | 1 | – | – | walk, mute | 15 |
| 461 | ranger | 6 | 7 | 9 | 6 | evil | 0 | weapon / 3 | 3 | – | – | walk | – |
| 259 | ranger | 9 | 8 | 12 | 11 | neutral | 7 | 5 / 3 | 3 | safe: curse | normal | walk | 22 |
| 523 | rat | 4 | 10 | 1 | 3 | chaotic | 1 | 2 / 2 | 2 | dmg: 6; safe: poison | – | walk, mute | – |
| 382 | ratman | 7 | 7 | 1 | 5 | evil | 5 | 6 / 3 | 3 | safe: paralysis | magic,lightning | walk, mute | – |
| 524 | reaper | 18 | 15 | 1 | 15 | evil | 3 | 6 / 3 | 5 | safe: sleep | fire | mute | – |
| 706 | scorpion | 12 | 12 | 1 | 14 | evil | 1 | weapon / 3 | 2 | safe: poison | – | walk, mute | – |
| 305 | serpent statue | 5 | 5 | 1 | 5 | evil | 5 | 5 / 2 | 4 | – | – | swim, walk, mute, no blood | – |
| 487 | Shamino | 15 | 15 | 15 | 15 | good | 6 | 7 / 3 | 3 | – | – | walk | – |
| 970 | sheep | 1 | 3 | 1 | 1 | neutral | 0 | 1 / 3 | 1 | – | – | walk, mute | 15 |
| 454 | shopkeeper | 7 | 7 | 8 | 6 | evil | 6 | 3 / 3 | 3 | – | – | walk | – |
| 455 | shopkeeper | 7 | 7 | 8 | 9 | evil | 2 | 3 / 3 | 3 | – | – | walk | – |
| 460 | skeletal dragon | 30 | 12 | 3 | 15 | evil | 15 | 12 / 6 | 4 | dmg: lightning; safe: sleep,death | – | walk, mute, no blood | 20 |
| 528 | skeleton | 14 | 13 | 3 | 10 | evil | 2 | 2 / 3 | 5 | dmg: fire; safe: sleep,charm,curse,paralysis,poison,death | magic | walk, mute, no blood | – |
| 660 | skinless woman | 6 | 8 | 5 | 4 | evil | 3 | 3 / 3 | 4 | – | fire,lightning | walk | – |
| 529 | slime | 7 | 2 | 2 | 10 | chaotic | 2 | weapon / 3 | 5 | safe: sleep,charm,curse,poison | fire | swim, walk, no body, splits, mute, no blood | – |
| 288 | slime attack | 15 | 15 | 15 | 15 | evil | 0 | weapon / 3 | 3 | – | – | walk | – |
| 530 | snake | 6 | 14 | 2 | 6 | neutral | 2 | 2 / 3 | 3 | dmg: lightning | – | walk, mute | – |
| 865 | spider | 9 | 11 | 2 | 10 | evil | 3 | 3 / 2 | 2 | dmg: lightning | – | walk, mute | – |
| 753 | stone harpy | 23 | 21 | 12 | 17 | evil | 10 | 15 / 3 | 5 | dmg: fire,magic; safe: sleep,charm,paralysis,poison,death,all powers | – | fly, mute, no blood | 6 |
| 468 | stranger | 8 | 8 | 9 | 10 | neutral | 6 | 5 / 3 | 3 | – | – | walk | – |
| 550 | suit of armour | 12 | 4 | 3 | 6 | evil | 14 | 6 / 3 | 4 | dmg: fire,lightning | – | walk, mute, no blood | – |
| 915 | tentacle | 15 | 15 | 7 | 15 | evil | 7 | 6 / 6 | 2 | safe: poison | – | swim, mute | – |
| 536 | tentacles | 20 | 15 | 2 | 15 | evil | 3 | 5 / 8 | 4 | dmg: lightning | – | swim, no body, mute, no blood | – |
| 447 | timberwolf | 12 | 15 | 3 | 8 | chaotic | 4 | 5 / 3 | 4 | dmg: lightning | – | walk, mute | – |
| 265 | townsman | 8 | 8 | 15 | 9 | neutral | 5 | 5 / 3 | 3 | – | – | walk | – |
| 917 | Trapper | 18 | 8 | 6 | 6 | evil | 5 | 4 / 3 | 3 | – | – | walk | – |
| 533 | troll | 16 | 10 | 1 | 13 | evil | 5 | 6 / 3 | 3 | – | magic | walk, mute | 7 |
| 446 | ugly old woman | 15 | 15 | 15 | 15 | evil | 8 | 4 / 3 | 3 | – | – | walk | – |
| 494 | undead | 9 | 8 | 3 | 6 | evil | 2 | 5 / 4 | 3 | safe: poison,death | fire | walk, sees invisible, mute, no blood | – |
| 375 | unicorn | 15 | 19 | 2 | 5 | good | 4 | 5 / 6 | 3 | safe: death | – | walk, mute | – |
| 588 | vampire | 15 | 15 | 15 | 15 | evil | 10 | 7 / 3 | 5 | safe: curse,death | – | walk, sees invisible | – |
| 742 | wench | 6 | 8 | 15 | 7 | good | 4 | 3 / 3 | 3 | – | – | walk | – |
| 334 | wildman | 10 | 7 | 1 | 5 | evil | 12 | 5 / 4 | 2 | – | magic,lightning | walk, mute | – |
| 882 | winged viper | 5 | 9 | 3 | 6 | evil | 5 | 4 / 5 | 3 | – | – | fly, mute | – |
| 883 | wingless Gargoyle | 22 | 15 | 6 | 15 | chaotic | 3 | 6 / 4 | 3 | dmg: fire | – | walk, mute | – |
| 537 | wolf | 13 | 15 | 5 | 10 | evil | 2 | 3 / 3 | 2 | – | fire | walk, mute | – |
| 652 | woman | 6 | 6 | 3 | 5 | chaotic | 4 | 5 / 3 | 1 | – | – | walk | – |
| 1015 | woman | 12 | 15 | 25 | 13 | neutral | 0 | weapon / 3 | 3 | – | – | walk | 28 |
| 469 | woman | 6 | 12 | 6 | 8 | good | 5 | 1 / 3 | 3 | safe: all powers | – | walk | – |
| 230 | woman | 7 | 15 | 9 | 9 | neutral | 9 | 5 / 3 | 4 | safe: charm | – | walk | – |
| 766 | woman | 7 | 7 | 7 | 7 | neutral | 4 | 4 / 3 | 3 | safe: paralysis | – | walk | – |
| 392 | Xenka | 15 | 15 | 15 | 15 | evil | 15 | 5 / 3 | 3 | – | – | walk | – |

**EQUIP.DAT lists:**

| List | Contents |
|---|---|
| 1 | dragon breath 100%; gem 50% ×4; gem 50% ×4 |
| 2 | crossbow 35%; two-handed sword 50%; sword 100%; chain armour 75%; chain coif 50%; chain leggings 50%; gold bar 5%; gold bar 5%; gold bar 5%; gold bar 5% |
| 3 | decorative sword 50%; gold nugget 50% ×3; decorative sword 50%; decorative sword 25% |
| 4 | wooden shield 50%; club 70%; gold nugget 25%; gold nugget 50% |
| 5 | reagent 50%; reagent 100%; food item 50% |
| 6 | gold coin 50% ×10; gold nugget 10% |
| 7 | whip 75%; hammer 50%; boots 50%; gloves 50%; leather leggings 50%; gem 50% ×4; gold coin 50% ×10 |
| 8 | monetari 50% ×23; shield of Monitor 100%; halberd 100%; food item 50% ×2; chain coif 100%; chain leggings 50%; chain armour 20%; sword 50% |
| 9 | (unnamed 397) 100% ×2; (unnamed 676) 100% ×99; (unnamed 731) 100% ×99; (unnamed 398) 100% ×99; gold coin 25% ×25; (unnamed 731) 75% ×3; (unnamed 731) 75% ×3 |
| 10 | (unnamed 676) 75% ×7; (unnamed 398) 50% ×99; (unnamed 397) 50% ×2; (unnamed 731) 90% ×3; (unnamed 731) 50%; curse 50%; fire bolt 75% ×4; paralyze 100%; gold coin 80% ×75; gold nugget 40% ×2 |
| 11 | plate armour 50%; chain armour 50%; plate leggings 50%; chain leggings 50%; chain coif 100%; crossbow 40%; curved heater 50%; sword 90%; two-handed sword 50%; gold coin 50% ×36 |
| 12 | chain armour 90%; chain coif 90%; chain leggings 90%; blowgun 10%; gold coin 90% ×36; boomerang 25%; crossbow 50%; bolt 50% ×12; sword 50%; sword 90% |
| 13 | leather armour 100%; boots 100%; gloves 100%; helm 100%; leather leggings 100%; gold coin 100% ×40; gold nugget 25% ×2; sword 100%; poison dagger 20%; dagger 100% ×10 |
| 14 | (unnamed 676) 50% ×12; (unnamed 398) 50% ×15; (unnamed 397) 50%; (unnamed 731) 50% ×10; dragon breath 100% |
| 15 | food item 100% |
| 16 | food item 100% ×5 |
| 17 | food item 100% |
| 18 | dragon breath 100% ×10 |
| 19 | paralyze 100% ×6; (unnamed 676) 100% ×6 |
| 20 | (unnamed 731) 100% ×12 |
| 21 | helm 100%; leather armour 50%; boots 50%; food item 50% ×4; spear 90% ×6; boomerang 50%; blowgun 25% |
| 22 | bow 50%; arrow 50% ×15; whistle 10%; light source 50% |
| 23 | food item 100% ×2 |
| 24 | blowgun 50%; bow 50%; arrow 50% ×6 |
| 25 | bow 100%; arrow 100% ×12; blowgun 50%; food item 50% ×2; gold coin 50% ×10 |
| 26 | magic arrow 100% ×50; bow 100% |
| 27 | (unnamed 676) 100% ×50; (unnamed 398) 100% ×10; fire bolt 100% ×20; leather armour 100%; boots 100%; leather leggings 100%; serpent sword 100%; swordstrike 100% ×5; poison 100% ×10 |
| 28 | (unnamed 397) 100% ×20; (unnamed 397) 100% ×10; lightning 100% ×10; lightning 100% ×30; gem 100% ×12; gold coin 100% ×85; poison dagger 100% |
| 29 | dagger 100%; gold coin 100% ×90; jewelry 50% ×2; bandage 100% ×12 |
| 30 | chain armour 100%; chain leggings 100%; chain coif 100%; boots 100%; serpent sword 100%; brass shield 100% |
| 31 | plate armour 100%; serpent sword 100%; magic leggings 100% |
| 32 | dragon breath 100% ×80 |
| 33 | curse 100% ×10; energy mist 25% ×3; (unnamed 731) 80% ×10; (unnamed 676) 75% ×5; lightning 50% ×10; paralyze 50% ×10; food item 50% ×2; gem 50% ×8 |

**Eggs** [data: SI STATIC/INITGAME.DAT, TFA.DAT]: 3052 egg-class objects (2800 eggs and 252 traps):
1218 usecode, 1004 monster, 322 teleport, 138 missile, 122 music, 90 weather, 84 path, 26 button, 19
sound, 29 kind 0. Criteria: 879 chunk load, 51 + 1839 Avatar near, 97 drop, 183 button, two of
criteria 3 (one a one-shot sound egg at (685, 1507)) and one of criteria 5 (a step-on monster egg at
(2115, 975)). SI's moongates are not eggs (the Serpent gates are usecode, 16.7).

SI sends dead and removed NPCs "to lunch" at a random tile in x 130–173, y 35–61, z 0
(`SI:si/main/lunch.c:SendNPCToLunch`), instead of BG's box at (1440–1455, 1280–1295). **Only one weather egg sets sparkle**, at
(2964, 1463), for 2 minutes; snow (type 1) eggs number 15.

---

## 17. Changes since Martian Dreams

*Martian Dreams* (Origin, 1991; "MD" below) is the game Origin released before Ultima VII. It runs
on the Ultima VI engine, by way of *The Savage Empire*, while Ultima VII is a new engine
([ENGINE.md section 19](ENGINE.md)). So most of what changes here is a change from that whole
engine family; where Ultima VI ("U6") had a rule that MD dropped and Ultima VII brings back, the
line says so. This document already makes a few one-line comparisons with Ultima VI (the calendar
1.3, light 1.7, levels 3.5, move points 4.2, typed keywords 9.1, karma 9.6, sleep 11.3); they stay
where they are, and this section adds the comparison with MD.

**Citations.** `MD: SRC/combat.c:MaxHP` is a function of the Martian Dreams decompilation (the
`u6md-decompiled` repository); "MD MECHANICS *Combat*" is a section of its `docs/MECHANICS.md`, and
MD ENGINE likewise. `U6: SRC/spell.c:...` is the Ultima VI decompilation (`u6-decompiled`). Section
numbers and `BG:` citations are this document's. **(inferred)** is used as elsewhere; "(from MD
MECHANICS)" marks a point taken from that document and not checked in MD's code here.

### 17.1 At a glance

- **Real time replaces turns.** MD waits for a command, then lets every other actor spend its
  movement points, one game minute per round (MD: `SRC/gameloop.c:GameLoop`,
  `SRC/npctrack.c:RunNPCTurns`); Ultima VII has no turns and ticks the clock every pass of one loop
  (1.2, `BG:U7/main/main.c:RunGameStep`).
- **Magic is back.** MD has none; only the dead command name "CAST" is left (MD:
  `SRC/gameloop.c` `CommandNames`). Ultima VII has 72 spells in a spellbook, with reagents and mana
  (5.1).
- **Britannia instead of Mars, with vehicles again.** MD's party cannot steer anything (MD MECHANICS
  *How the rules differ*, "Vehicles"); Ultima VII has moongates, ships, a flying carpet and carts
  (7.2, 7.3).
- **The mouse instead of command letters.** MD's Attack, Talk, Look, Get, Drop, Move and Use icons
  and keys (MD MECHANICS *The command bar and the keys*) give way to click, double-click and drag
  and drop (14).
- **Conversations are clicked, not typed** (9.1; MD: `SRC/talkdr.c:TALK_MatchKeywords`).
- **Hunger is new and death is free.** MD has no hunger and costs a quarter of the experience on
  defeat (MD: `SRC/map.c:ResurrectParty`); Ultima VII starves an unfed party and wakes the Avatar
  at Paws with nothing lost (6.5, 11.6).

### 17.2 World and travel

- **Changed: the map.** MD is a 1024 x 1024 surface plus five separate underground levels
  (MD: `SRC/map.c:MAP_LoadChunkIndexes`; MD MECHANICS *Levels (MapZ)*); Ultima VII is one 3072 x
  3072 map with heights 0..15, dungeons included (7.1, 8.1). Both maps wrap at the edges (MD:
  `SRC/map.c:WrapDelta`; 7.1).
- **New (back from U6): moongates.** The Orb of the Moons and nine permanent gates (7.2,
  `BG:usecode/OrbOfTheMoons.use`). U6 opened its gates by the moons and moonstones (U6 MECHANICS
  *The moons and moongates*); a search of MD's `SRC/` finds no moongate code.
- **New (back from U6): steered vehicles.** Ships, the carpet and carts move 4 tiles a step
  (7.3, `BG:U7/main/mainctrl.c:SteerVehicle`). MD has no `Board` command (from MD MECHANICS *How the
  rules differ*); its only moving craft are canal barges that drift on their own while the pumps run
  (MD: `SRC/barge.c:BargeMoveAll`).
- **Removed: riding.** U6 had horses to ride; in Ultima VII horses only pull carts (7.5), and MD
  had none.

### 17.3 Character creation and stats

- **Changed: creation.** Freud's four questions in MD set Str, Dex and Int and start the
  Avatar at level 4 with 600 experience (MD: `SRC_M/main.c:CreateCharacter`); Ultima VII asks only a
  name and a sex, and the stats come from the data (2.1, `BG:mainmenu/mainmenu.c:RunMainMenu`).
- **New: Combat and Magic attributes.** Beside Str, Dex and Int each NPC has Combat (to-hit and
  defence) and MaxMagic (2.2); MD has only the three (MD MECHANICS *Character attributes*).
- **Changed: hit points.** MD's maximum is 2 x Str + 24 x level for the party (MD:
  `SRC/combat.c:MaxHP`); Ultima VII's is Strength alone (2.2, 11.1).
- **Kept, extended: the level table.** Both double from 100 experience (MD:
  `SRC/rest.c:REST_LevelUp`; 3.1), but MD stops at level 8 and experience 9999 (MD:
  `SRC/combat.c:AddXP`), Ultima VII at level 15 and 999999.
- **Changed: what a level gives.** MD raises one of Str, Dex or Int in the obelisk dream while
  resting (MD: `SRC/rest.c:REST_LevelUp`); Ultima VII gives 3 training points, spent with paid
  trainers (3.1, 3.4).
- **Removed: talents.** MD's three berry talents (MD: `SRC/gamestat.c` `Talents`) have no
  counterpart in the NPC record (2.2).
- **Changed: party size.** 5 in MD (MD: `SRC/talk.c:JoinParty`), 8 in Ultima VII, where a ninth
  join crashes the game (10.1, `BG:U7/main/party.c:AddToParty`).

### 17.4 Combat

- **Changed: real-time combat.** MD's player aims each blow with the Attack command, and an
  attack costs 10 of the DEX movement points a round gives (MD MECHANICS *Turn cost*). In Ultima VII
  everyone earns Dex points every tick (cap 56) and spends 24 an attack, the party's blows chosen by
  their attack modes (4.2, 4.9, `BG:U7/main/combat/combstat.c:Combat::addMovePoints`).
- **Kept, changed: the 1..30 roll.** MD hits when 1d30 >= (defender's Dex + 30 - attacker's Dex) /
  2 (MD: `SRC/combat.c:__AttackTest`); Ultima VII rolls 1..30 on Combat against Combat, with
  automatic ends (4.3, `BG:U7/main/combat/damage.c:RollToWin`).
- **Changed: damage.** MD deals 1d(weapon) less 1d(armour) with no strength bonus (MD:
  `SRC/combat.c:__DoHit`); Ultima VII adds 1..Str/3 and subtracts 1..the armour of everything
  worn but the belt (4.4, `BG:U7/main/combat/damage.c:DealDamage`).
- **New: knock-outs.** MD's actors die at 0 hit points (MD MECHANICS *Death and bodies*); in Ultima
  VII 0 is unconscious and death comes below -Str/3 (4.5).
- **Changed: experience.** MD pays every kill by a class formula (MD: `SRC/combat.c:COMBAT_Kill`);
  Ultima VII pays only for a knock-out or a kill in one blow, halved (4.13).
- **Changed: modes.** MD's members cycle through command (the player aims every blow), range, flee
  and attack (MD MECHANICS *The party's combat modes*); Ultima VII has ten attack modes, and only the
  Avatar's Manual mode leaves the blows to the player's double-clicks (4.1, 4.9).
- **Kept: no automatic end.** Combat mode stays on until toggled off in both (MD MECHANICS
  *Entering and leaving combat mode*; 4.1).

### 17.5 Magic

- **New (back from U6): spells.** 72 spells, cast only by the Avatar (5.2). MD has no spellbook
  and no magic points (MD MECHANICS *How the rules differ*, "Magic").
- **Kept from U6: the casting gate.** Level and mana must both reach the circle, and the cost is the
  circle, exactly as U6 (U6: `SRC/spell.c:SPELL_CastFromBook`; 5.2,
  `BG:U7/main/cast.c:CanCastSpell`). U6's companions could also cast; Ultima VII's cannot (5.2).

### 17.6 Items and economy

- **New: bulk.** Containers have a capacity besides weight (6.1, `BG:U7/main/bogus.c:CanHoldBulk`);
  MD limits a pack to 16 objects (MD MECHANICS *Carrying capacity and weight*).
- **Kept: carrying capacity.** 2 x Str stones in both (MD: `SRC/objcmd.c:CmdGet`; 6.1,
  `BG:U7/main/bogus.c:CanCarryWeight`); MD's separate limit of Str stones readied (MD MECHANICS
  *Carrying capacity and weight*) is not in 6.1.
- **Changed: slots.** MD has nine slot kinds, reusing U6's ring slots for gloves and trousers (MD
  MECHANICS *Ready, Unready and the equipment slots*); Ultima VII has twelve, with rings back (6.2).
- **Changed: money.** MD carries dollars and rubles (MD MECHANICS *Carrying capacity and weight*);
  Ultima VII pays only in gold coins, with nuggets, bars and gems to exchange (6.3).
- **Changed: where item rules live.** MD's Use is two C tables by object type (MD:
  `SRC/use.c:BestAction`); Ultima VII runs each type's usecode on a double-click (`BG:U7/main/use.c:Use`).

### 17.7 NPCs and conversation

- **Changed: talking.** MD prints "You say:" and matches typed words against keywords (MD:
  `SRC/talkdr.c:TALK_MatchKeywords`); Ultima VII offers a list of keywords to click
  (9.1, `BG:U7/inter/keywords.c:AnswerList`).
- **Changed: schedules.** MD changes an NPC's activity on the hour, by hour and weekday (MD:
  `SRC/npctrack.c:UpdateSchedules`); Ultima VII uses eight 3-hour periods, checked every 15 game
  minutes (9.3).
- **New: crime and guards.** Witnessed theft, hounding and guards (9.6); MD's only rule of the kind
  is a neutral turning on its attacker (MD MECHANICS *Provoking neutrals*).
- **Removed, as in MD: karma.** U6's karma is gone from both (9.6; MD: `SRC/gamestat.c` header).

### 17.8 Dungeons

- **Changed: what a dungeon is.** MD's underground levels are separate maps, dark by ambient light
  0 (MD MECHANICS *Levels (MapZ)*); Ultima VII's dungeons are roofed parts of the same map, shown
  with the night palette (8.1, `BG:U7/main/collide.c:IsUnderMountain`).
- **Changed: hazards.** MD's hazards are map objects and its powered machinery (MD MECHANICS
  *Hazards*, *Power*); Ultima VII's are trap eggs, fields, swamps and damage eggs (8.2). Levers that
  open walls are in both (MD MECHANICS *Levers*; 8.3).
- **Kept, extended: eggs.** Both hatch creatures with a percentage chance as an area loads (MD:
  `SRC/egg.c`; 6.3 of ENGINE.md), but Ultima VII's eggs also play music, fire missiles, teleport,
  set weather or run usecode (13.6).

### 17.9 Time, light and food

- **Changed: the calendar.** MD has 12 months of 28 days, 336 days (MD:
  `SRC/gameloop.c:PassTime`); Ultima VII has 13 months of 28 days, 364 days (1.3,
  `BG:U7/main/gtimer.c:GameTimer::getDate`).
- **Changed: light.** MD floods sight from the party and its lights, hiding unseen squares (MD:
  `SRC/visible.c:VIS_FloodFill`); Ultima VII only swaps the palette (1.7).
- **New: weather.** Rain, snow, fog and "sparkle" that stops magic (1.8, `BG:U7/main/weather.c`);
  MD's clock routine has no weather among its work (MD ENGINE section 3, "The clock").
- **New: hunger.** Food 0..31 drops an hour; a hungry member stops healing and a famished one takes
  damage (6.5, 11.2, `BG:U7/main/itable.c:UpdateNPCStatus`). MD has no hunger (from MD MECHANICS
  *What happens in each `PassTime` call*).
- **Changed: healing and rest.** MD heals no hit points with time, only by resting over 4 hours,
  started by using a tent (MD: `SRC/rest.c:REST_Command`, `SRC/useact1.c:UseBed`); Ultima VII
  regenerates every hour and sleeps in any bed (11.2, 11.4, `BG:usecode/PutTheAvatarToBed_i.use`).
- **Removed: Martian survival.** Air and oxium, the night cold, radium burns and drunkenness (MD:
  `SRC/gameloop.c:PassTime`) have no counterpart; Ultima VII has no drunkenness (6.5).

### 17.10 Quest and ending

- **Changed: defeat.** MD's party wakes a week later at the capsule or the mine with a quarter of
  its experience lost (MD: `SRC/map.c:ResurrectParty`); Ultima VII wakes the Avatar at the Paws
  shelter with nothing lost (11.6, `BG:usecode/ReviveAtShelter_i.use`).
- **Kept: an early death ends the game.** MD ends if the party falls before the capsule door is
  open (MD: `SRC/sound.c:PartyUnconscious`); Ultima VII restarts from the intro before the Trinsic
  gate opens (11.6).
- **Changed: the end.** MD ends when the ruby slippers' Grand Finale is accepted (MD:
  `SRC/cutscene.c:GameEnd`); Ultima VII ends with Rudyom's wand on the Black Gate, and stepping
  into the Gate loses (13.4).
- **New: copy protection in play.** The map quiz in Trinsic and the Fellowship quiz, failed into
  Oink mode (13.2, 9.5); MD's sources have no copy protection check (MD ENGINE section 16).
- **Changed: story state.** MD keeps the plot in 16 talk flags per NPC (MD MECHANICS *How quest
  state is kept*); Ultima VII uses global usecode flags (13.1).

### 17.11 Interface and commands

- **Changed: the view.** MD shows an 11 x 11 tile window beside a portrait and status panel (MD:
  `SRC/gameloop.c:DrawMapWindow`); Ultima VII fills the screen with the world and opens windows
  (gumps) over it (ENGINE.md section 7).
- **Changed: commands.** Look is a left click, Use, Talk and opening a container a double-click,
  Get, Drop and Move a drag (14, `BG:U7/main/gamegump.c`).
- **Removed: solo mode.** MD's number keys pick one member to play alone (MD MECHANICS *The command
  bar and the keys*); in Ultima VII they walk three steps (14).
- **Removed: view rotation.** MD turns the direction keys with the view (MD ENGINE section 7); a
  search of this repository's engine finds no such rotation **(inferred)**.
- **Changed: saving.** MD has one saved game, written by Ctrl-S and reloaded by Ctrl-R (MD MECHANICS
  *The command bar and the keys*); Ultima VII has a save and load window with several slots (S, 14;
  ENGINE.md section 10.3).

---

## 18. Open questions / unverified

### 18.1 Still unresolved after reading the data

The game data closed most of the earlier gaps: the weapon, ammunition, armour, monster, READY, EQUIP and
weight tables (4.15, 6.1, 6.2, 16.16), the starting party (2.1, 16.2), the sparkle, endgame,
cheater and moongate egg placements (5.6, 7.2, 13.4, 13.6), which Death Bolt routine runs (5.3), the
unnamed slots (6.2, 16.6) and the food frame names (6.5). What remains:

1. **What the haunted north-east complex is** (x 2759–2911, y 219–385, ten sparkle eggs, "Fear",
   "GetMad" and haunting eggs). A player reports it as the place NPC bodies are moved to; the code
   does not show that: dead NPCs go to the "lunch" box at (1440–1455, 1280–1295) and bodies are never
   moved (11.6). The place name is not in code or data [data].
2. The names of the unnamed monster spell items 397, 398, 676 and 731 (TEXT.FLX has none).
3. The meaning of the unused bytes in the records (MONSTERS.DAT byte 7, ARMOR.DAT byte 3, which is 1 for
   the antique armour and kite shield only).

Closed since the previous revision: the cheater teleporter is reached by stacking crates, which the
engine's climbing rules allow (13.4); damage types 4 and 5 keep the Exult names, confirmed by a
player; the Black Gate clock's hardware-dependent speed is confirmed (1.3); the losing ending is the
Black Gate's own step-on egg (13.4).

### 18.2 Not fully traced

1. What the engine's "temporary" flag does to goods bought in shops, room keys and mint coins once
   carried (only chunk-unload deletion of temporary *map* items was traced).
2. The exact geometry of Flank, the Protect bookkeeping and missile speed classes were taken from the
   findings map's citations and only spot-checked.
3. Whether water counts as "solid" for cart terrain and carpet landing.
4. Continuous missiles (Death Vortex, Energy Mist) step by step (`missile.c`).
5. Serpent Isle: the effect of `UC_IsReadied` returning two values; the `RevertSchedule` file layout;
   SI bodies (`bodies.c`); whether list-field training gains apply on a loss; what Flash and Deter look
   like in play; the in-game names of unsold SI spells (Chill, Summon Shade, Cold Strike, Create Ice,
   Firesnake, Invisible All, Summon, Time Stop).
6. Shop towns for Denby, Zella, Dell, Coop, Jordan, Mandy, Fred, Forbrak, Carlyn, Richter and Menion
   (the usecode does not say).

### 18.3 Where the findings file disagrees with the decompilation

1. **Armageddon** — the findings say NPC records 1 to 355; the loop is `i <= NPC_COUNT`, 1 to 356
   (`BG:U7/inter/uccomm2.c:UC_Armageddon`).
2. **Training-point wrap** (its D14: "trainer usecode checks first, so there is little effect") — the
   exact-gold path of `~CanTrain` skips the training-point check, so the wrap is reachable
   (`BG:usecode/UTIL.use:~CanTrain`).
3. **SI regional guards** — described as spawned "via usecode 30000+n"; 30000+ numbers are caught by
   the engine itself (`SI:si/main/itemcmd.c:Item_runUsecode` → `SpawnRegionalGuards`), and "all NPCs
   fight or flee" is "set to combat on the Avatar, then most switched to Flee".
4. **SI patrol and dance** — the "magic 31" and "Iolo's magic == 13" tests read the NPC-ID field
   (`Npc_getMagic`), and NPC 1 is Dupre in SI.
5. **SI freezing** — the findings omit the extra cooling roll `(w/2 + 25)/1000` when warmth > 115,
   and that damage happens only on successful rises in the High band, party members only.
6. **SI Light** — the findings use 500; Serpent Isle's Light spell sets 666
   (`SI:si/usecode/&CIRCLE1.use:LightSpell_i`).

Everything else taken from the findings file (combat formulas, attack-mode odds, status rates,
crime, eggs, light, the clock, the RNG seed, barges) matched the decompilation where it was checked.

### 18.4 Claims the game data changed

Reading the data corrected these statements of the decompilation-only draft:

1. **Fire Blast does not explode**; its fire bolt has no explodes flag (5.3, 4.8). Lightning,
   Explosion, Swordstrike, Delayed Blast, Death Vortex and Energy Mist do.
2. **The losing ending is triggered by stepping onto the Black Gate**, as the first draft guessed,
   but not by an invisible egg: the gate object (shape 305) is itself egg-class and carries a step-on
   egg record calling `EndgameEgg_i` (13.4). (The previous revision wrongly called the ending
   unreachable, having searched only the invisible egg shape 275; the same oversight hid that the
   permanent moongates are step-on eggs running `MoongateEgg_i`, 7.2.)
3. **The cheater egg is not at the Black Gate** but in a sealed room reached from a teleporter in
   Trinsic; the "quality-50 eggs" are the prism pedestal eggs themselves (13.4, 13.5).
4. **Death Bolt**: the player's spell runs `DeathBoltSpell_i` (Int comparison); the inverted
   `DeathBoltHit_i` belongs to the liches' and mages' death-bolt item (5.3).
5. **Food frame 5 is a pie** (sold as "cake"), frame 31 is the "silverleaf meal"; frames 3, 7, 22, 23,
   25, 28–30 are fruitcake, sausage, leeks, ribs, butter, green cheese, potatoes and fish and chips
   (6.5).
6. **Flags do not all start false**: FLAGINIT sets BG flag 741 and SI flags 207, 335 and 618
   (`$GWENNO_IS_DEAD` starts true) (13.1, 16.15).
7. **Starting food is 18**, set by the new game's first save, though the NPC records hold 0 (2.1).
8. **SI reagent frames 14–15** are named phosphor and ruddy rock in the data (16.5).
9. **Serpent Isle status missiles deal damage**, so they resist with R = 16 rather than the caster's
   Int (16.16).

The decomp-derived trainer fees, prices and experience grants were cross-checked as far as data
allows: they come from usecode, and the decompiled usecode hashes to the shipped `USECODE` of both
installs (introduction), so no value there needed changing.
