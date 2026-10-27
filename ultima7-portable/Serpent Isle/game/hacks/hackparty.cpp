/* UltimaHacks: party members by key (party-keys), from UltimaHacks' eop-openableItemForKey,
 * eop-getPartyMemberIbo, dropToKeySelectedItem and eop-dropToPresetDestination.
 *
 * UltimaHacks used the number keys; here they keep walking, and F1-F8 pick the party members
 * instead: Fn the nth member (the Avatar first), Shift+Fn their backpack, Alt+Fn their stats.
 * While the cheat keys are on, F1-F8 alone keep their cheat meanings.
 *
 * Also b, the spellbook, and j, the Serpent Jawbone, which eop-openableItemForKey had too,
 * under item-keys.
 */
#include "u7port.h"
#include "plat.h"
#include "objref.h"
#include "iteminfo.h"
#include "item.h"
#include "npcref.h"
#include "partymov.h"
#include "search.h"
#include "gumps.h"
#include "gumpmgr.h"
#include "bogus.h"
#include "use.h"
#include "wihh.h"
#include "text.h"
#include "cheat.h"
#include "u7event.h"
#include "u7ibuf.h"
#include "hackgame.h"
#include "hackparty.h"

#define SPELLBOOK 761
#define JAWBONE 555
#define BACKPACK_SLOT 15

static objref DropDestination;

objref HackPartyMember(int16_t n)
{
	int16_t i;

	for (i = 0; i < PartySize; i++) {
		objref member = PartyMembers[i];

		if (!member.valid() || (GetNpcBufferForIbo(&member)->status & 0x8000))  /* dead */
			continue;
		if (n-- == 0)
			return member;
	}
	return objref(0);
}

/* A party member's item of this type, preferring one with no dialog open. */
static objref FindPartyItemToOpen(int16_t type)
{
	objref chosen = 0;
	AreaSearch found;
	int16_t i;

	for (i = 0; i < PartySize; i++) {
		if (!FindItemInContainer(&found, PartyMembers[i], 0, type, (int8_t) 255, 255))
			continue;
		do {
			chosen = objref(found.current.off);
			if (!GetOpenItemDialogListNode(chosen, 0))
				return chosen;
		} while (FindItem(&found));
	}
	return chosen;
}

/* F1-F8 with no modifier, Shift or Alt: the member's index, or -1. */
static int16_t MemberForKey(uint16_t key, uint8_t *shift, uint8_t *alt)
{
	*shift = *alt = 0;
	/* (in the world, while the cheat keys are on, HackKeyActions leaves F1-F8 to them) */
	if (key >= HACK_KEY_F1 && key < HACK_KEY_F1 + 8)
		return (int16_t) (key - HACK_KEY_F1);
	if (key >= HACK_KEY_SHIFT_F1 && key < HACK_KEY_SHIFT_F1 + 8) {
		*shift = 1;
		return (int16_t) (key - HACK_KEY_SHIFT_F1);
	}
	if (key >= HACK_KEY_ALT_F1 && key < HACK_KEY_ALT_F1 + 8) {
		*alt = 1;
		return (int16_t) (key - HACK_KEY_ALT_F1);
	}
	return -1;
}

uint8_t HackItemForKey(uint16_t key, objref *item, uint8_t *stats)
{
	uint8_t shift, alt;
	int16_t n;

	*item = 0;
	*stats = 0;
	if (plat_hack(HACK_PARTY_KEYS) && (n = MemberForKey(key, &shift, &alt)) >= 0) {
		objref member = HackPartyMember(n);

		if (!member.valid())
			return 0;
		if (shift) {
			objref pack = objref(GetItemInSlot(member, BACKPACK_SLOT));

			/* the back slot can hold anything; only something that opens */
			if (!pack.valid() || !Item_canBeOpened(pack))
				return 0;
			*item = pack;
		} else {
			*item = member;
			*stats = alt;
		}
		return 1;
	}
	if (plat_hack(HACK_ITEM_KEYS) && (key == 'b' || key == 'B')) {
		*item = FindPartyItemToOpen(SPELLBOOK);
		return item->valid();
	}
	if (plat_hack(HACK_ITEM_KEYS) && (key == 'j' || key == 'J')) {
		*item = FindPartyItemToOpen(JAWBONE);
		return item->valid();
	}
	return 0;
}

void HackOpenItemDialog(objref item, uint8_t stats)
{
	uint8_t inDialogs = DialogState != 0 && DialogState != DIALOG_DONE;

	/* the unconscious Avatar can only see the stats */
	if (!item.valid() || (IsNpcUnconscious(&AvatarRef) && !stats))
		return;
	if (!inDialogs)
		StartNumberedDialog(DIALOG_ITEM);
	if (!DisplayItemDialog(item, stats) && !inDialogs) {
		DialogState = DIALOG_DONE;
		EndNumberedDialog();
		return;
	}
	RedrawDialogs();
	if (!inDialogs)
		ItemDialogInputLoop();
}

uint8_t HackPartyKey(uint16_t key, uint8_t inDialogs)
{
	objref item;
	uint8_t stats;

	(void) inDialogs;
	if (key == 0 || AvatarDontMove || !HackItemForKey(key, &item, &stats))
		return 0;
	HackOpenItemDialog(item, stats);
	return 1;
}

/* ---- Giving a dragged item by key ---- */

/* Stands in for an open inventory as the place a dragged item is dropped: the member or the
 * backpack a key chose, whether its dialog is open or not. */
struct KeyDropPanel : Panel {
	objref destination;
	int16_t offsetX, offsetY;
	KeyDropPanel(objref to) { destination = to; offsetX = offsetY = 0; dirty = 0; }
	void moveTo(int16_t, int16_t) {}
	uint8_t handle(MouseState *) { return 0; }
	void draw(View *) {}
	objref object() { return destination; }
	objref selected() { return objref(0); }
	int16_t mouseX() { return 0; }
	int16_t mouseY() { return 0; }
	int16_t dragX() { return offsetX; }
	int16_t dragY() { return offsetY; }
	void setDragX(int16_t x) { offsetX = x; }
	void setDragY(int16_t y) { offsetY = y; }
	void refresh(int8_t) {}
	/* as an open container takes an item: stacked, in a slot, or in what it carries */
	uint8_t accepts(objref, int16_t, int16_t)
	{
		switch (TryToPlaceItem(destination, 1, 1)) {
		case 0:
			return 1;
		case 1:
			ReportNoCanDo(4);
			break;
		case 2:
		case 3:
			ReportNoCanDo(0);
			break;
		case 4:
			ReportNoCanDo(5);
			break;
		}
		return 0;
	}
};

uint8_t HackDragKey(void)
{
	uint8_t shift, alt;
	uint16_t key;
	int16_t first;
	objref item;
	uint8_t stats;

	/* key-mouse moves the pointer with the keys */
	if (!plat_hack(HACK_PARTY_KEYS) || KeyMouseEnabled || !KeyPressed())
		return 0;
	/* one key, the rest left typed as they were; a key that is not a party key goes back
	 * (only an extended one, an arrow or the like, is lost) */
	first = ReadKey();
	key = first != 0 ? (uint16_t) first : (uint16_t) (ReadKey() + 0x100);
	if (MemberForKey(key, &shift, &alt) < 0 || alt || !HackItemForKey(key, &item, &stats)) {
		if (first != 0)
			UnreadKey(first);
		return 0;
	}
	DropDestination = item;
	return 1;
}

uint8_t HackDropByKey(objref item, Panel *from, uint8_t quantity)
{
	objref destination = DropDestination;

	if (!destination.valid())
		return 0;
	DropDestination = 0;
	KeyDropPanel to(destination);
	DropDraggedItem(item, from, &to, quantity, 1);
	return 1;
}

extern "C" void ResetHackpartyGlobals(void)
{
	DropDestination = 0;
}
