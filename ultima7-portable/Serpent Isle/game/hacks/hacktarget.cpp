/* UltimaHacks: the targeting keys (target-keys), from UltimaHacks' eop-target, eop-targetKeys
 * and selectByKey.
 *
 * t picks something with the crosshairs and uses it, as Serpent Isle's t does (Black Gate had
 * no such key; here it works with the dialogs open too). Whenever the game waits for the player to pick something - after t, or for a
 * spell or for food - these keys pick by keyboard:
 *
 *   t r g a     cycle through the people, the usable things, the things to take, or all
 *               near the Avatar, nearest first (with Shift, backwards); the name shows on it
 *   Enter       picks it; after t: talks to it, uses it, takes it (after g) or, in combat,
 *               has the party attack it
 *   F1-F8       (party-keys) picks that party member, or after t g, has them take it, or in
 *               combat has them attack it
 *   Esc         cancels
 */
#include "u7port.h"
#include "plat.h"
#include "objref.h"
#include "iteminfo.h"
#include "item.h"
#include "coord.h"
#include "npcref.h"
#include "type.h"
#include "partymov.h"
#include "search.h"
#include "mapview.h"
#include "camera.h"
#include "gumps.h"
#include "gumpmgr.h"
#include "itable.h"
#include "itemcmd.h"
#include "look.h"
#include "use.h"
#include "cast.h"
#include "weight.h"
#include "routine.h"
#include "bogus.h"
#include "cheat.h"
#include "combat.h"
#include "combatai.h"
#include "trigger.h"
#include "collide.h"
#include "text.h"
#include "u7map.h"
#include "u7ibuf.h"
#include "u7event.h"
#include "hackgame.h"
#include "hackparty.h"

extern View Viewport;
int8_t HavePlayerSelect(objref *picked, Coord *px, Coord *py, int16_t *pz);

#define RESULT_CAPACITY 256
#define TYPE_COUNT 1024
#define FONT_RED 7
#define SOUND_CAN_NOT 43
#define SOUND_GOT 134

enum {
	MODE_NONE = 0,
	MODE_CLASSIFIED = 1,     /* in TypeModes: worked out */
	MODE_USE = 2,
	MODE_TALK = 4,
	MODE_GET = 8,
	MODE_ANY = 0xFF
};

uint8_t HackSelectingForTarget;
uint8_t HackPicking;

/* a key the keyboard mouse took while picking, kept for HackSelectByKey */
static uint16_t PendingKey;

static uint8_t Mode;
static int16_t ResultCount, Selected;
static objref Results[RESULT_CAPACITY];
static int16_t Distances[RESULT_CAPACITY];
static uint8_t TypeModes[TYPE_COUNT];
static uint8_t LabelShown;

/* ---- What a type is good for ---- */

static uint8_t Classify(objref item)
{
	uint16_t type = item.type();
	uint8_t modes = 0;
	uint16_t first, count, offset;

	if (type >= TYPE_COUNT)
		return 0;
	if (TypeModes[type] & MODE_CLASSIFIED)
		return TypeModes[type];
	if (ItemTypeClassFlags[gItemTypeInfo[type].typeClass] & CLASS_NPC) {
		modes = MODE_TALK;
	} else {
		LookupLinkdep1(type, &first, &count, &offset);
		if (Item_canBeOpened(item) || offset != 0xFFFF)
			modes |= MODE_USE;
		/* the things that can be moved are the things that weigh something */
		if (GetItemTypeWeight(type) != 0)
			modes |= MODE_GET;
	}
	TypeModes[type] = modes | MODE_CLASSIFIED;
	return TypeModes[type];
}

/* ---- The list of things near the Avatar ---- */

static void FindTargets(uint8_t mode)
{
	objref avatar = AvatarRef;
	Coord ax = Item_getX(avatar), ay = Item_getY(avatar);
	uint16_t az = Item_getZ(&avatar);
	AreaSearch found;
	int16_t i, j;

	ResultCount = 0;
	if (FindItemInArea(&found, Loc(ax - 48), Loc(ay - 48), Loc(ax + 48), Loc(ay + 48), 0, -1,
		(int8_t) 255, 255)) {
		do {
			objref item = objref(found.current.off);
			Coord x, y;

			if (item == AvatarRef)
				continue;
			/* the Avatar's invisible body */
			if (item.type() == 400 && item.frame() == 0)
				continue;
			if (mode != MODE_ANY && !(Classify(item) & mode))
				continue;
			if (Item_getZ(&item) > (uint16_t) CeilingZ)
				continue;
			x = Item_getX(item);
			y = Item_getY(item);
			if (GetMagnitude(x - MainWorldView.centerX) > 21 || GetMagnitude(y - MainWorldView.centerY) > 13)
				continue;
			Results[ResultCount] = item;
			Distances[ResultCount] = Item_greatestDeltaToCoords(item, ax, ay, az);
			ResultCount++;
		} while (ResultCount < RESULT_CAPACITY && FindItem(&found));
	}
	/* nearest first */
	for (i = 0; i < ResultCount; i++) {
		int16_t nearest = i;

		for (j = i + 1; j < ResultCount; j++)
			if (Distances[j] < Distances[nearest])
				nearest = j;
		if (nearest != i) {
			objref item = Results[i];
			int16_t distance = Distances[i];

			Results[i] = Results[nearest];
			Distances[i] = Distances[nearest];
			Results[nearest] = item;
			Distances[nearest] = distance;
		}
	}
	Selected = 0;
	Mode = mode;
}

/* ---- The name over the chosen thing ---- */

static void EraseLabel(void)
{
	if (!LabelShown)
		return;
	LabelShown = 0;
	if (GameInput.isGumpMode())
		RedrawDialogs();
	else {
		DrawWorld(&gCamera);
		CopyFrameBuffer();
	}
}

static void ShowLabel(objref item)
{
	char name[80], text[100];
	const char *verb;
	int16_t x, y, z;
	uint8_t quantity = 0;
	ProportionalTextPrinter printer;

	if (gItemTypeInfo[item.type()].typeClass == TYPE_CLASS_QUANTITY)
		quantity = Item_getQuantity(&item);
	ProduceItemDisplayName(name, &item, quantity);
	if (!HackSelectingForTarget)
		verb = "select";
	else if (Mode == MODE_GET)
		verb = "get";
	else if (IsAvatarInCombat())
		verb = "attack";
	else if (Mode == MODE_ANY || Mode == MODE_USE)
		verb = "use";
	else
		verb = "talk";
	snprintf(text, sizeof text, "%s: %s", verb, name);

	WorldCoordsToScreen(Item_getX(item), Item_getY(item), &x, &y);
	z = (int16_t) Item_getZ(&item) * 4;
	x -= z + 8;
	y -= z + 8;
	printer.target = &Viewport;
	printer.setFont(FONT_RED);
	x -= printer.textWidth(text) / 2;
	y -= printer.charHeight('A') / 2;
	if (x < 0)
		x = 0;
	if (x + printer.textWidth(text) > 319)
		x = 319 - printer.textWidth(text);
	if (y < 0)
		y = 0;
	if (y > 190)
		y = 190;
	printer.print(x, y, text);
	CopyFrameBuffer();
	LabelShown = 1;
}

/* ---- Acting on the choice ---- */

static void CanNot(void)
{
	PlaySoundSimple(SOUND_CAN_NOT);
}

/* Moves a thing from the world into subject's inventory, as dragging it onto them would. */
static void GetWithSubject(objref item, objref subject)
{
	Coord x = Item_getX(item), y = Item_getY(item);
	int16_t z = (int16_t) Item_getZ(&item);
	uint8_t done;

	if (!Item_detach(&item))
		return;
	switch (TryToPlaceItem(subject, 1, 1)) {
	case 0:
		done = TriggerEggsUnderItem(item, x, y);
		SettleChunkItems(x, y);
		if (done && DialogState)
			DialogState = DIALOG_DONE;
		PlaySoundSimple(SOUND_GOT);
		if (GameInput.isGumpMode())
			UpdateOpenInventoryDialogs(1);
		return;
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
	PlaceItem(&item, Loc(x), Loc(y), z);
}

static void AttackWithSubject(objref target, objref subject)
{
	NPCRef attacker;

	attacker.off = subject.off;
	Npc_setTarget(&attacker, Item_getNpcNumber(&target), 1);
}

/* set when a key ended the picking, so the t key does not then use the spot at the pointer */
static uint8_t KeyFinished;

/* Ends the picking: picked is what was chosen, or 0. */
static uint8_t Finish(objref *picked, objref item)
{
	EraseLabel();
	Mode = MODE_NONE;
	*picked = item;
	KeyFinished = 1;
	return 1;
}

uint8_t HackTargetSelectKey(uint16_t key, objref keyItem, objref *picked, uint8_t continuing)
{
	objref selected = 0;
	uint8_t mode, backwards;
	int16_t i;

	if (!continuing)
		Mode = MODE_NONE;
	if (Mode != MODE_NONE && ResultCount != 0)
		selected = Results[Selected];

	if (!keyItem.valid()) {
		if (!plat_hack(HACK_TARGET_KEYS))
			return 0;
		if (key == 27) {
			/* the game's own picks (a spell's target) can't be called off: it would use the
			 * spot under the pointer; Esc only clears the choice there */
			if (!HackSelectingForTarget) {
				EraseLabel();
				Mode = MODE_NONE;
				return 0;
			}
			return Finish(picked, objref(0));
		}
		if (key != 13) {
			switch (key) {
			case 'a': case 'A': mode = MODE_ANY; break;
			case 'g': case 'G': mode = MODE_GET; break;
			case 'r': case 'R': mode = MODE_USE; break;
			case 't': case 'T': mode = MODE_TALK; break;
			default: return 0;
			}
			backwards = key < 'a';
			EraseLabel();
			if (Mode != mode)
				FindTargets(mode);
			else if (ResultCount != 0)
				Selected = (Selected + (backwards ? -1 : 1) + ResultCount) % ResultCount;
			if (ResultCount != 0)
				ShowLabel(Results[Selected]);
			return 0;
		}
	}

	/* Enter or a party member's key: act on the choice */
	if (!HackSelectingForTarget) {
		/* the game asked for something (a spell's target, someone to feed): hand it over */
		if (keyItem.valid())
			selected = keyItem;
		if (selected.valid())
			return Finish(picked, selected);
	}
	if (Mode == MODE_GET) {
		if (!selected.valid())
			return 0;
		if (!CanAvatarReach(selected, HackMoverEnabled)) {
			CanNot();
			return 0;
		}
		GetWithSubject(selected, keyItem.valid() ? keyItem : AvatarRef);
		return Finish(picked, objref(0));
	}
	if (Mode == MODE_TALK && IsAvatarInCombat()) {
		if (!selected.valid())
			return 0;
		if (!Item_isPartyMember(selected)) {
			if (keyItem.valid())
				AttackWithSubject(selected, keyItem);
			else
				for (i = 0; i < PartySize; i++)
					AttackWithSubject(selected, PartyMembers[i]);
			return Finish(picked, objref(0));
		}
		/* one member can't be told to attack another; the party's key opens them instead */
		if (keyItem.valid()) {
			CanNot();
			return 0;
		}
	}
	if (keyItem.valid())
		selected = keyItem;
	if (!selected.valid())
		return 0;
	if (Mode != MODE_TALK && !CanAvatarReach(selected, HackMoverEnabled)) {
		CanNot();
		return 0;
	}
	return Finish(picked, selected);
}

/* The keys HackSelectByKey answers. */
static uint8_t IsPickingKey(uint16_t key)
{
	objref item;
	uint8_t stats;

	if (HackItemForKey(key, &item, &stats))
		return !stats && key != 'b' && key != 'B' && key != 'j' && key != 'J';
	if (!plat_hack(HACK_TARGET_KEYS))
		return 0;
	switch (key) {
	case 'a': case 'A': case 'g': case 'G': case 'r': case 'R': case 't': case 'T':
	case 13: case 27:
		return 1;
	}
	return 0;
}

uint8_t HackTakePickingKey(uint16_t key)
{
	if (!HackPicking || key == 0 || !IsPickingKey(key))
		return 0;
	PendingKey = key;
	return 1;
}

uint8_t HackSelectByKey(objref *picked, uint8_t continuing)
{
	uint16_t key;
	objref item = 0;
	uint8_t stats;

	if (!plat_hack(HACK_TARGET_KEYS) && !plat_hack(HACK_PARTY_KEYS))
		return 0;
	if (!continuing) {
		Mode = MODE_NONE;
		LabelShown = 0;
		PendingKey = 0;
	}
	HackPicking = 1;
	if (PendingKey != 0) {
		key = PendingKey;
		PendingKey = 0;
	} else if (!KeyMouseEnabled && KeyPressed()) {
		/* with the keyboard mouse on, the keys move the pointer; it hands over the picking
		 * keys (HackTakePickingKey) */
		key = PollKey(1);
	} else
		return 0;
	/* a member or their pack; their stats mean nothing here */
	if (HackItemForKey(key, &item, &stats)
		&& (stats || key == 'b' || key == 'B' || key == 'j' || key == 'J'))
		return 0;
	return HackTargetSelectKey(key, item, picked, continuing);
}

/* ---- The t key ---- */

void HackTarget(void)
{
	objref picked;
	Coord x, y;
	int16_t z;

	HackSelectingForTarget = 1;
	KeyFinished = 0;
	HavePlayerSelect(&picked, &x, &y, &z);
	HackSelectingForTarget = 0;
	/* as Serpent Isle's own t: a click on a spot uses the spot (a readied spell in combat);
	 * a key that ended the picking chose what to do itself */
	if (!picked.valid() && KeyFinished) {
		/* nothing to use */
	} else if (!GameInput.isGumpMode()) {
		Use(&picked, x, y, z);
	} else if (picked.valid() && Item_canBeOpened(picked)) {
		/* in the dialogs already: open it among them, as a click there would */
		DisplayItemDialog(picked, 0);
	} else {
		/* as the dialog loop uses an item, so that using it starts no second dialog loop */
		uint8_t savedState = DialogState;

		DialogState = DIALOG_USING;
		Use(&picked, x, y, z);
		if (DialogState != DIALOG_DONE)
			DialogState = savedState;
	}
	if (GameInput.isGumpMode()) {
		UpdateOpenInventoryDialogs(1);
		RedrawDialogs();
	}
}

uint8_t HackTargetKey(uint16_t key, uint8_t inDialogs)
{
	(void) inDialogs;
	if (!plat_hack(HACK_TARGET_KEYS) || (key != 't' && key != 'T'))
		return 0;
	if (AvatarDontMove || IsNpcUnconscious(&AvatarRef))
		return 0;
	HackTarget();
	return 1;
}

extern "C" void ResetHacktargetGlobals(void)
{
	HackSelectingForTarget = 0;
	HackPicking = 0;
	PendingKey = 0;
	KeyFinished = 0;
	Mode = MODE_NONE;
	ResultCount = 0;
	Selected = 0;
	memset(TypeModes, 0, sizeof TypeModes);
	LabelShown = 0;
}
