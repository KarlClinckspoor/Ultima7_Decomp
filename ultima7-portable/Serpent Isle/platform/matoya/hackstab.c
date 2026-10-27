/* Serpent Isle's UltimaHacks switches, in menu order. What each does is in the game code behind
 * plat_hack(HACK_...); README.md lists them with their keys. */
#include "hackstab.h"

const char hack_game_title[] = "Ultima VII Part Two: Serpent Isle";

const hack_info hack_table[] = {
	{HACK_KEEP_MOVING, "keep-moving", "Keep moving", "q keeps the Avatar walking",
		"q sets the Avatar walking the way it faces; q again runs, sprints, stops (Q goes "
		"back). The arrows or the right button steer; any other key stops it.",
		HACK_KIND_CONTROLS},
	{HACK_TARGET_KEYS, "target-keys", "Target keys", "while targeting: t r g a cycle",
		"Picking with the crosshairs (t, a spell's target): t r g a cycle people, "
		"usable things, things to take, all (Shift: back); Enter talks, uses, takes, "
		"attacks; Fn: that member does it; Esc cancels (a spell's pick: clears).",
		HACK_KIND_CONTROLS},
	{HACK_PARTY_KEYS, "party-keys", "Party keys", "F1-F8 pick a party member",
		"F1-F8 open the Nth party member, Shift+Fn their backpack, Alt+Fn their stats; when "
		"a target is asked for, Fn picks them, and while dragging, gives them the item. "
		"With the cheat keys on, F1-F8 alone stay cheats in the world.",
		HACK_KIND_CONTROLS},
	{HACK_CAST_BY_KEY, "cast-by-key", "Cast by key", "/ then rune letters and Enter",
		"/ starts a spell: type its runes' letters (F: Frio), Backspace takes one off, Enter (or a "
		"pause) casts it from a party spellbook, Esc gives up. Hold Shift over a spellbook "
		"to see each spell's runes.",
		HACK_KIND_CONTROLS},
	{HACK_ITEM_KEYS, "item-keys", "Item keys", "k f m b p w x g j use items",
		"k unlocks with the right key, f feeds, m the map, b spellbook, p lockpicks, w watch, "
		"x sextant, g abacus (counts gold), j the Serpent Jawbone; also with dialogs open.",
		HACK_KIND_CONTROLS},
	{HACK_KEYS_IN_DIALOGS, "keys-in-dialogs", "Keys in dialogs", "a h s v Alt+X with inventories open",
		"The game's keys a (audio), h (mouse hand), s (save), v (version) and Alt+X (quit) "
		"also work while inventories or stats are open, not only in the world.",
		HACK_KIND_CONTROLS},
	{HACK_DIALOG_KEYS, "dialog-keys", "Dialog keys", "Tab, Esc, i, z and number keys",
		"Tab cycles open inventories, Esc closes them, i and z open the next member's "
		"inventory or stats; save slots by number keys or arrows; quantities by arrow keys.",
		HACK_KIND_CONTROLS},
	{HACK_RIGHT_CLICK_CLOSE, "right-click-close", "Right click closes", "right click closes dialogs",
		"A right click on an open inventory, container, stats, spellbook or other item dialog "
		"closes it, as its close button would.",
		HACK_KIND_CONTROLS},
	{HACK_KEY_MOUSE_KEYS, "key-mouse-keys", "Key-mouse keys", "Space or Esc leave key-mouse",
		"In key-mouse mode (Space in a dialog), Space stops it again and Esc stops it and "
		"closes the inventories.",
		HACK_KIND_CONTROLS},
	{HACK_ITEM_INFO, "item-info", "Item info clicks", "Shift/Ctrl/Alt+click: weight, bulk, inside",
		"Shift+click an item for its weight, Ctrl+click for its bulk and the room it has, both "
		"with its contents'. Alt+click shows the first thing inside (a magic scroll: its spell).",
		HACK_KIND_CONTROLS},
	{HACK_FLEXIBLE_BAGS, "flexible-bags", "Flexible bags", "bags take the room of their contents",
		"A bag or backpack takes up only as much room as what is in it (plus an eighth of its "
		"own size), so an empty one fits in a pack and bags fit inside one another.",
		HACK_KIND_GAMEPLAY},
	{HACK_CONVERSATION_KEYS, "conversation-keys", "Conversation keys", "Tab, arrows and Enter in talk",
		"Tab or Right moves the pointer to the next answer, Shift+Tab or Left to the one before. "
		"Enter, Space or Ctrl choose it, and turn the pages of talk, books, scrolls and signs.",
		HACK_KIND_CONTROLS},
	{HACK_DARK_CONVERSATION, "dark-conversation", "Dark conversation", "darken the world when talking",
		"The world is darkened behind conversations, so their text is easier to read.",
		HACK_KIND_PRESENTATION},
	{HACK_DARK_PATH_LABELS, "dark-path-labels", "Dark Path labels", "the Dark Path map names places",
		"The Dark Path's map names the destination of each serpent tooth the party holds.",
		HACK_KIND_PRESENTATION},
	{HACK_QUIET_SOUNDS, "quiet-sounds", "Quiet sounds", "no crackle of fire swords and the like",
		"Softens fire, energy fields, surf and sleep or poison fields, and silences the fire "
		"sword and firedoom staff, as --quiet-weapons does.",
		HACK_KIND_PRESENTATION},
	{HACK_CONTROLS_HELP, "controls-help", "Controls help", "Alt+K lists the keys",
		"Alt+K shows the keys and clicks of the game and of the switches that are on. Alt+K no "
		"longer opens the key ring; k still does.",
		HACK_KIND_CONTROLS},
	{HACK_PARTY_OVER_SIX, "party-over-six", "Party over six", "no crash on combat status with 7+",
		"Opening combat status with more than six in the party ended the game with an error. "
		"Now the Avatar says so instead.",
		HACK_KIND_FIX},
	{HACK_CHEAT_TOGGLE, "cheat-toggle", "Cheat toggle", "Alt+\\ turns the cheat keys on and off",
		"Alt+\\ turns the cheat keys on or off during play.",
		HACK_KIND_CHEAT},
	{HACK_FLAGS_CHEAT, "flags-cheat", "Game flags cheat", "the cheat menu sets game flags",
		"The cheat menu's Game Flags work again: I shows a flag and S sets it, asked for by "
		"number (the shipped game never asked, so neither did anything).",
		HACK_KIND_CHEAT},
};

const int hack_table_count = (int) (sizeof hack_table / sizeof hack_table[0]);
