/* The UltimaHacks switches this game has, for the menu, hacks.cfg and --hack (hackstab.c). */
#ifndef HACKSTAB_H
#define HACKSTAB_H

#include "hacks.h"

enum {
	HACK_KIND_CONTROLS,      /* new keys and clicks; the game's rules are unchanged */
	HACK_KIND_PRESENTATION,  /* how the game looks or sounds */
	HACK_KIND_GAMEPLAY,      /* changes the rules */
	HACK_KIND_FIX,           /* a bug of the original fixed */
	HACK_KIND_CHEAT          /* for the cheat keys */
};

typedef struct {
	int16_t hack;
	const char *name;        /* in hacks.cfg and on the command line */
	const char *label;       /* in the menu, up to 22 characters */
	const char *summary;     /* in the menu, up to 48 characters */
	const char *help;        /* under the menu, up to three lines of 76 */
	int kind;
} hack_info;

extern const hack_info hack_table[];
extern const int hack_table_count;
extern const char hack_game_title[];

#endif
