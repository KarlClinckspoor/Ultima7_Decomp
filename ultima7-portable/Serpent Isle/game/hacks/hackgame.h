/* The game's side of the UltimaHacks switches (platform/hacks.h): the C versions of John
 * Glassmyer's patches (github.com/JohnGlassmyer/UltimaHacks, MIT). Each feature lives here,
 * in game/hacks/, or in the module the original patch changed, always behind
 * plat_hack(HACK_...) so that with the switch off the game runs exactly as before.
 *
 *   hackkeys.cpp    the key dispatcher (UltimaHacks' eop-keyActions): one place that both
 *                   the world (mainctrl) and the dialog loop (gumpmgr) offer each key to
 *   hackparty.cpp   party members by F1-F8 (eop-openableItemForKey, selectByKey, drop keys)
 *   hacktarget.cpp  targeting keys (eop-target, eop-targetKeys)
 *   hackcast.cpp    casting by rune letters (eop-castByKey)
 */
#ifndef HACKGAME_H
#define HACKGAME_H

#include "plat.h"

/* Key codes as PollKey returns them: ASCII, or 0x100 plus the BIOS scan code. */
#define HACK_KEY_F1 0x13B          /* F1-F8: 0x13B-0x142 */
#define HACK_KEY_SHIFT_F1 0x154    /* Shift+F1-F8: 0x154-0x15B */
#define HACK_KEY_CTRL_F1 0x15E     /* Ctrl+F1-F8: 0x15E-0x165 */
#define HACK_KEY_ALT_F1 0x168      /* Alt+F1-F8: 0x168-0x16F */
#define HACK_KEY_ALT_K 0x125
#define HACK_KEY_ALT_X 0x12D
#define HACK_KEY_ALT_BACKSLASH 0x12B

/* Offers a key to the switches that are on, before the game's own handling. inDialogs is
 * nonzero in the dialog loop (inventories, stats open), zero in the world. Nonzero when a
 * hack used the key, which the game must then ignore. (hackkeys.cpp) */
uint8_t HackKeyActions(uint16_t key, uint8_t inDialogs);

/* Each nonzero when it used the key. HackKeyActions calls them; they test their own switch. */
uint8_t HackPartyKey(uint16_t key, uint8_t inDialogs);    /* hackparty.cpp */
uint8_t HackTargetKey(uint16_t key, uint8_t inDialogs);   /* hacktarget.cpp */
uint8_t HackCastByKey(uint16_t key, uint8_t inDialogs);   /* hackcast.cpp */

#endif
