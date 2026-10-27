/* UltimaHacks: party members by key, the targeting keys and casting by key (hackparty.cpp,
 * hacktarget.cpp, hackcast.cpp) - what the rest of the game calls. */
#ifndef HACKPARTY_H
#define HACKPARTY_H

#include "objref.h"

struct Panel;

/* The nth live member of the party, in the party's order (the Avatar first), or 0. */
objref HackPartyMember(int16_t n);

/* The item a key stands for: F1-F8 a party member, Shift+F1-F8 their backpack, Alt+F1-F8 a
 * member's stats (party-keys); b a spellbook (item-keys; in SI also j, the jawbone). Nonzero
 * when the key means one; *stats tells a stats sheet from an inventory. A spellbook or jawbone
 * already open gives way to another of its kind, as UltimaHacks chose. */
uint8_t HackItemForKey(uint16_t key, objref *item, uint8_t *stats);

/* Opens the item's inventory (or its stats sheet), going into the dialogs if the game was not
 * there, and staying in them until they are closed, as the game's 'i' does. */
void HackOpenItemDialog(objref item, uint8_t stats);

/* getpick.cpp, while the game waits for the player to pick something: keys that pick it
 * instead (party-keys, target-keys). Nonzero when the picking is over: *picked is the item, or
 * 0 when it was cancelled. continuing is zero on the first call of each picking. */
uint8_t HackSelectByKey(objref *picked, uint8_t continuing);
/* Set while HackSelectByKey has been picking; getpick.cpp clears it when the picking ends. */
extern uint8_t HackPicking;
/* u7event.cpp: the keyboard mouse polls keys while the player picks; nonzero when the key is
 * one of the picking keys, which HackSelectByKey then gets instead. */
uint8_t HackTakePickingKey(uint16_t key);

/* itemdrag.cpp, while an item is dragged: F1-F8 or Shift+F1-F8 drops it on that member or
 * into their backpack (party-keys). Nonzero, with the destination kept for HackDropByKey,
 * when the drag should end. */
uint8_t HackDragKey(void);
/* gumpmgr.cpp, after a drag: when HackDragKey chose a destination, puts the item there (the
 * game's usual drop, with its quantity slider) and returns nonzero; the game's own drop is
 * then skipped. */
uint8_t HackDropByKey(objref item, Panel *from, uint8_t quantity);

/* hackcast.cpp: barks are not shown while set (the runes a spell's usecode barks, made
 * redundant by casting by key). */
extern uint8_t HackBarksSuppressed;
/* The rune letters of a spell, for the spellbook with Shift held ("" for none). */
const char *HackSpellRunes(int16_t spell);

/* hacktarget.cpp: nonzero while the 't' key's picking runs, which HackSelectByKey treats as
 * acting (talk, use, get, attack) rather than handing back what was chosen. */
extern uint8_t HackSelectingForTarget;
/* The 't' key: pick something, then use it (target-keys). */
void HackTarget(void);
/* For HackSelectByKey: the targeting keys t r g a, Enter and Esc, and their state. */
uint8_t HackTargetSelectKey(uint16_t key, objref keyItem, objref *picked, uint8_t continuing);

#endif
