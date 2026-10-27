/* UltimaHacks: optional changes to the game, each one off unless the player turns it on.
 *
 * They are the features of John Glassmyer's UltimaHacks (github.com/JohnGlassmyer/UltimaHacks,
 * MIT), which patched them into the DOS executables in assembly; here each is C in the module
 * the patch changed, behind a test of its switch. With every switch off the game is as before.
 *
 * The player turns them on and off in the hacks menu (F11, at any time), which saves them to
 * HACKS.CFG in the game folder, or for one run with --hack NAME and --no-hack NAME. The
 * switches live in the backend, so they outlast the reset between programs; the game reads
 * them with plat_hack each time it needs one, and a change in the menu takes effect at once.
 *
 * The same list serves both games; a switch the game doesn't have reads as off.
 */
#ifndef HACKS_H
#define HACKS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum Hack {
	/* moving and fighting */
	HACK_KEEP_MOVING,        /* q: keep walking; again for run, sprint, stop */
	HACK_TARGET_KEYS,        /* t to target (BG); t r g a cycle targets, Enter acts */
	HACK_PARTY_KEYS,         /* F1-F8 pick a party member wherever one is asked for */
	HACK_CAST_BY_KEY,        /* /, rune letters, Enter: cast without the spellbook */
	/* items and dialogs */
	HACK_ITEM_KEYS,          /* k f m b p w x g o j use the matching item */
	HACK_KEYS_IN_DIALOGS,    /* the game's own keys also work with inventories open */
	HACK_DIALOG_KEYS,        /* Tab, Esc, i, z, save-slot and quantity keys in dialogs */
	HACK_RIGHT_CLICK_CLOSE,  /* a right click closes most dialogs */
	HACK_KEY_MOUSE_KEYS,     /* Space and Esc leave key-mouse mode */
	HACK_ITEM_INFO,          /* Shift, Ctrl, Alt with a click: weight, volume, contents */
	HACK_FLEXIBLE_BAGS,      /* bags and backpacks hold as much as they contain */
	/* conversations and text */
	HACK_CONVERSATION_KEYS,  /* arrows, Tab and Enter pick answers and turn pages */
	HACK_DARK_CONVERSATION,  /* the world darkens behind a conversation */
	HACK_DARK_PATH_LABELS,   /* SI: the Dark Path map names where each tooth leads */
	/* sound */
	HACK_QUIET_SOUNDS,       /* softer or silent loud background sounds */
	/* help */
	HACK_CONTROLS_HELP,      /* Alt+K lists the keys and clicks */
	/* fixes */
	HACK_TIMER_FIX,          /* BG: usecode timers count whole days (Jaana's healing) */
	HACK_PARTY_OVER_SIX,     /* SI: no crash opening combat status with more than six */
	/* cheats */
	HACK_CHEAT_TOGGLE,       /* Alt+\ turns the cheat keys on and off */
	HACK_FLAGS_CHEAT,        /* the cheat menu can set and show game flags again */
	HACK_MUSIC_CHEAT,        /* BG: Alt+6 asks for a music track to play, as in SI */
	HACK_COUNT
};

/* Nonzero when the switch is on (and the game has it). */
int16_t plat_hack(int16_t hack);

#ifdef __cplusplus
}
#endif

#endif
