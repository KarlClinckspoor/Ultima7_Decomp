# UltimaHacks in the portable ports

John Glassmyer's [UltimaHacks](https://github.com/JohnGlassmyer/UltimaHacks) patched usability
features into the DOS executables of both games, as x86 assembly written over the original code.
These ports are built from source, so the patches cannot be applied as they are: each feature is
written again in C, in the module the patch changed (or in `game/hacks/`), behind a switch. Every
switch is off until the player turns it on, and with all of them off the games run exactly as
before.

## Turning them on

- **F11** (Cmd+, on macOS) opens the hacks menu at any time, over the main menu or the game,
  which waits while it is open. Up and Down choose, Space or Enter (or a click) turns one on or
  off, A turns them all on, N all off, Esc or F11 closes it. The selected switch's help shows
  below the list.
- The menu saves its choices to `hacks.cfg` in the game folder (lines of `name=1` or `name=0`),
  and a change takes effect at once.
- On the command line, for one run: `--hack NAME[,NAME...]` turns switches on, `--no-hack NAME`
  off (`all` names every one), `--hack list` lists them. A run with any on logs `u7: hacks: ...`.

## The switches

Keys are as the game reads them; "Fn" is F1-F8. While the game's cheat keys are on (`--cheat`,
or Alt+\ with `cheat-toggle`), a key the cheats use keeps its cheat meaning. With any of the key
switches on but `controls-help` and `cheat-toggle`, as in UltimaHacks, keys typed while the
Avatar takes a step are kept rather than dropped, and opening a dialog no longer starts key-mouse
mode.

| Switch | Games | What it does |
| --- | --- | --- |
| `keep-moving` | both | `q` sets the Avatar walking the way it faces; `q` again runs, sprints, then stops (`Q` goes back a speed). The arrows or the right button steer; any other key stops it. |
| `target-keys` | both | BG: `t` targets with crosshairs, as Serpent Isle does. While picking a target: `t` cycles people, `r` usable things, `g` things to take, `a` everything (Shift goes back), with the choice named over it; Enter talks, uses, takes or attacks; Fn has that party member do it; Esc cancels `t` (when the game itself asked for a target, as a spell does, Esc only clears the choice: the game would otherwise use the spot under the pointer). A click on open ground after `t` uses that spot, as Serpent Isle's own `t` does (a readied spell in combat). |
| `party-keys` | both | Fn opens the Nth party member's inventory, Shift+Fn their backpack, Alt+Fn their stats. Where the game asks for a target, Fn picks that member (talk, feed, a spell's target, `t` then `g` then Fn). Fn while dragging an item gives it to them. UltimaHacks used the number keys; here those keep walking. While the cheat keys are on, F1-F8 alone stay cheats in the world. |
| `cast-by-key` | both | `/` starts a spell; type its runes' letters (SI: `F` for Frio), Backspace removes one, Enter or a short pause casts it from a spellbook the party carries, Esc gives up. Hold Shift over a spellbook to see each spell's runes. |
| `item-keys` | both | `k` the key for a door or chest you pick (SI: the key ring first), `f` food, `m` the map, `b` a spellbook, `p` lockpicks, `w` the watch, `x` the sextant, `g` the abacus (counts the party's gold); BG `o` the Orb of the Moons, SI `j` the Serpent Jawbone. Items are used from any member's pack, also with dialogs open, but not in combat. What such an item says shows over its owner. |
| `keys-in-dialogs` | both | `a` (audio), `h` (mouse hand), `s` (save), `v` (version) and Alt+X (quit) also work while inventories or stats are open. |
| `dialog-keys` | both | `i` and `z` open the next member's inventory or stats, Esc closes them, Tab and Shift+Tab cycle them. Save dialog: Up and Down move between slots, number keys pick one, Enter or Alt+S saves, Alt+L loads, Esc closes. Quantity slider: Up all, Down none, Left and Right by 1 (by 5 with Shift), Enter takes it. |
| `right-click-close` | both | A right click on an inventory, container, stats, spellbook or other item dialog (or the quantity slider) closes it. |
| `key-mouse-keys` | both | In key-mouse mode (Space in a dialog), Space ends it, Esc ends it and closes the dialogs, Tab cycles the inventories. |
| `item-info` | both | Shift+click an item for its weight, Ctrl+click for its bulk and the room it has (both with its contents'), Alt+click a container for the first thing in it (SI: a magic scroll for its spell). |
| `flexible-bags` | both | A bag or backpack takes up the room of its contents plus an eighth of its own, so an empty one fits in a pack and bags fit inside one another. Changes play. |
| `conversation-keys` | both | Tab or Right moves the pointer to the next answer, Shift+Tab or Left to the one before; Enter, Space or Ctrl choose it and turn the pages of conversations, books, scrolls and signs. |
| `dark-conversation` | both | The world is darkened behind conversations. |
| `dark-path-labels` | SI | The Dark Path's map names the destination of each serpent tooth the party holds. |
| `quiet-sounds` | both | BG: fires and magic weapons' hum silent, surf and night chirping rarer and softer, nearby sounds quieter. SI: fire, energy fields, surf and sleep or poison fields softer. Both silence the fire sword and firedoom staff, as `--quiet-weapons` does. |
| `controls-help` | both | Alt+K lists the game's keys and clicks, then those of the switches that are on. In Serpent Isle Alt+K no longer opens the key ring (`k` still does). |
| `timer-fix` | BG | Usecode timers counted only the day of the week, so a wait begun in an earlier week (Jaana's healing) could last forever; they count whole days, as Serpent Isle's do. |
| `party-over-six` | SI | Combat status with more than six in the party ended the game with an error; the Avatar says so instead. |
| `cheat-toggle` | both | Alt+\ turns the cheat keys on and off. |
| `flags-cheat` | both | The cheat menu's game flags work again: it asks for a flag's number to show or set. BG's cheat clock also reads 3:05 PM, not 3.5 PM. |
| `music-cheat` | BG | With the cheats on, Alt+6 asks for a music track to play, as in Serpent Isle. |

Left out from UltimaHacks, as they only concern DOS: the memory statistics key (Alt+M), the
divide-by-zero address report and the segment register fix.

## In the code

- `<game>/platform/hacks.h`: the switch list; `plat_hack(HACK_...)` reads one.
- `<game>/platform/matoya/hacks.c`, `hackstab.c`: `hacks.cfg`, the command line, the menu and
  the names and help shown in it.
- `<game>/game/hacks/`: the larger features (the key dispatcher both the world and the dialog
  loop offer each key to, party, target and cast keys, conversation keys, item info, the Dark
  Path labels). Smaller ones are in the module they change, each behind its `plat_hack` test.

The original patches are MIT licensed; `ULTIMAHACKS-LICENSE.txt` holds their notice.
