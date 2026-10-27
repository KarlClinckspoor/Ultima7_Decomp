/* UltimaHacks: the key dispatcher (see hackgame.h), after Glassmyer's eop-keyActions and
 * processKeyWithoutDialogs, with the features that hang off it: keep-moving (eop-keepMoving),
 * item keys (eop-usePartyItem, eop-selectAndUseKey), the game's keys with dialogs
 * open (keys-in-dialogs), the dialog keys, key-mouse by Space, the controls list (Alt+K) and
 * the cheat toggle (Alt+\).
 *
 * The world and the dialog loop both offer each key here first. The order is UltimaHacks':
 * casting by runes, then the dialog keys (i, z, Esc), party members and their packs, items by
 * key, Space for key-mouse, then the single-key actions. While the cheat keys are on, a key
 * they use keeps its cheat meaning in the world.
 */
#include "u7port.h"
#include "plat.h"
#include "objref.h"
#include "item.h"
#include "u7npc.h"
#include "u7ibuf.h"
#include "u7event.h"
#include "gumpmgr.h"
#include "mainctrl.h"
#include "search.h"
#include "use.h"
#include "target.h"
#include "itemcmd.h"
#include "combat.h"
#include "sprite.h"
#include "cheat.h"
#include "debug.h"
#include "lsgump.h"
#include "movepath.h"
#include "partymov.h"
#include "mouse.h"
#include "u7point.h"
#include "npcref.h"
#include "itable.h"
#include "preload.h"
#include "usehook.h"
#include "text.h"
#include "hackgame.h"

extern int8_t CheatsEnabled;
extern int16_t MouseHand;
extern uint8_t ShouldExitMainGameLoop;

#define KEY_ESCAPE 27
#define KEY_TAB 9
#define KEY_SHIFT_TAB 0x10F

#define SHAPE_KEY 641
#define SHAPE_KEY_RING 485
#define FN_FEED_MEMBER 1557      /* usecode: pick a member to feed */
#define SOUND_USE_KEY 94
#define SOUND_NO_KEY 43

/* keep-moving: the direction (0-7) and the speed, 0 stopped to 3 sprinting */
static int8_t KeepMovingDirection = -1;
static uint8_t KeepMovingSpeed = 0;
#define KEEP_MOVING_TOP_SPEED 3

uint8_t HackKeysOn(void)
{
	return plat_hack(HACK_KEEP_MOVING) || plat_hack(HACK_TARGET_KEYS) || plat_hack(HACK_PARTY_KEYS)
		|| plat_hack(HACK_CAST_BY_KEY) || plat_hack(HACK_ITEM_KEYS) || plat_hack(HACK_KEYS_IN_DIALOGS)
		|| plat_hack(HACK_DIALOG_KEYS) || plat_hack(HACK_KEY_MOUSE_KEYS) || plat_hack(HACK_CONTROLS_HELP)
		|| plat_hack(HACK_CHEAT_TOGGLE);
}

static uint8_t InDialogMode(void)
{
	return DialogState != 0 && DialogState != DIALOG_DONE;
}

/* ---- Party members and their items ---- */

objref HackPartyMember(int16_t n)
{
	objref npc;
	int16_t number, found = 0;

	for (number = 0; number < NPC_COUNT; number++) {
		GetNpcIbo(&npc, number);
		if (!npc.valid())
			continue;
		if (!IsInParty(&npc) || IsDead(&npc))
			continue;
		if (found++ == n)
			return npc;
	}
	return objref(0);
}

objref HackFindPartyItem(int16_t type, int16_t quality, int16_t frame)
{
	AreaSearch search;

	for (int16_t i = 0; i < PartySize; i++) {
		if (FindItemInContainer(&search, PartyMembers[i], 0, type, (int8_t) quality, frame))
			return objref(search.current.off);
	}
	return objref(0);
}

/* Uses the item as a double-click would, though it may be out of reach in a pack. */
static void UseCarriedItem(objref item)
{
	uint8_t hackMover = HackMoverEnabled;

	HackMoverEnabled = 1;
	Use(&item, 0, 0, 0);
	HackMoverEnabled = hackMover;
}

uint8_t HackUsePartyItem(int16_t type, int16_t quality, int16_t frame)
{
	objref item = HackFindPartyItem(type, quality, frame);

	if (!item.valid())
		return 0;
	UseCarriedItem(item);
	return 1;
}

/* k: the key for a door or chest the player picks, from any party member's pack. */
static void SelectAndUseKey(void)
{
	objref selected, key;
	Coord x, y;
	int16_t z;
	uint8_t quality;

	/* the key ring, when the party has one, opens what it can */
	key = HackFindPartyItem(SHAPE_KEY_RING, 0xFF, 0xFF);
	if (key.valid()) {
		UseCarriedItem(key);
		return;
	}
	HavePlayerSelect(&selected, &x, &y, &z);
	if (selected.valid() && (quality = Item_getQuality(&selected)) != 0) {
		key = HackFindPartyItem(SHAPE_KEY, quality, 0xFF);
		if (key.valid()) {
			PlaySoundSimple(SOUND_USE_KEY);
			UseCarriedItem(key);
			return;
		}
	}
	PlaySoundSimple(SOUND_NO_KEY);
}

/* ---- Dialogs ---- */

void HackOpenItemDialog(objref obj, uint8_t stats)
{
	uint8_t wasOpen = InDialogMode();

	/* only stats while the Avatar is out cold */
	if (!stats && IsNpcUnconscious(&AvatarRef))
		return;
	if (!wasOpen)
		StartNumberedDialog(DIALOG_ITEM);
	if (!DisplayItemDialog(obj, stats) && !wasOpen) {
		DialogState = DIALOG_DONE;
		EndNumberedDialog();
		return;
	}
	RedrawDialogs();
	if (!wasOpen)
		ItemDialogInputLoop();
}

/* i and z: the first party member whose inventory (or stats) is not yet open. */
static uint8_t OpenNextMember(uint8_t stats)
{
	objref npc;

	for (int16_t n = 0; n < 8; n++) {
		npc = HackPartyMember(n);
		if (!npc.valid())
			break;
		if (!GetOpenItemDialogListNode(npc, stats)) {
			HackOpenItemDialog(npc, stats);
			return 1;
		}
	}
	return 0;
}

/* Something the key did may have used up an item in an open inventory. */
static void RefreshInventories(void)
{
	if (InDialogMode()) {
		UpdateOpenInventoryDialogs(1);
		RedrawDialogs();
	}
}

/* ---- Items by key ---- */

static const struct {
	uint16_t key;
	int16_t type, frame;
} KeyItems[] = {
	{'g', 675, 11},          /* abacus: counts the party's gold */
	{'m', 178, 0},           /* cloth map */
	{'p', 627, 0xFF},        /* lockpicks */
	{'x', 650, 0xFF},        /* sextant */
	{'w', 675, 21},          /* pocketwatch */
};

static uint8_t ItemKey(uint16_t key)
{
	if (IsNpcUnconscious(&AvatarRef))
		return 0;
	if (key == 'k') {
		SelectAndUseKey();
		return 1;
	}
	if (key == 'f') {
		RunUsable(0, 0, FN_FEED_MEMBER);
		return 1;
	}
	/* in combat a use would be an attack on the item */
	if (IsAvatarInCombat())
		return 0;
	for (uint16_t i = 0; i < sizeof KeyItems / sizeof KeyItems[0]; i++) {
		if (KeyItems[i].key == key) {
			HackUsePartyItem(KeyItems[i].type, 0xFF, KeyItems[i].frame);
			return 1;
		}
	}
	return 0;
}

/* ---- The game's keys, with dialogs open ---- */

static uint8_t DialogGameKey(uint16_t key)
{
	switch (key) {
	case 'a': case 'A':
		ClearAllBarks(AvatarRef.off);
		SpriteManager_barkOnItem(&gSpriteManager, AvatarRef.off, GetGameText(3, AudioDisabled ? 247 : 248),
			5, 15, 0);
		if (AudioDisabled)
			SetAudioState(2, 2, 2);
		else
			SetAudioState(1, 1, 1);
		AudioDisabled = !AudioDisabled;
		return 1;
	case 'h': case 'H':
		ClearAllBarks(AvatarRef.off);
		MouseHand = !MouseHand;
		SpriteManager_barkOnItem(&gSpriteManager, AvatarRef.off, GetGameText(3, MouseHand ? 172 : 171),
			5, 15, 0);
		return 1;
	case 's': case 'S':
		/* the save dialog takes the screen: close the inventories first */
		DialogState = DIALOG_DONE;
		EndNumberedDialog();
		StartAndLoopNumberedDialog(DIALOG_SAVE);
		return 1;
	case 'v': case 'V':
		ShowVersion();
		RedrawDialogs();
		return 1;
	case HACK_KEY_ALT_X:
		ShouldExitMainGameLoop = DoYesNoDialog(0);
		if (ShouldExitMainGameLoop)
			DialogState = DIALOG_DONE;
		else
			RedrawDialogs();
		return 1;
	}
	return 0;
}

/* ---- Alt+K: the controls ---- */

/* One screen of the list in the BIOS text the cheat keys use, 40 by 25. */
static void ShowControlsPage(const char *const *lines, int16_t count, uint8_t last)
{
	static const char blank[] = "                                       ";   /* 39: the 40th would scroll */
	int16_t row;

	for (row = 1; row <= 25; row++) {
		plat_console_goto(1, row);
		plat_console_write(row <= count && row <= 23 ? lines[row - 1] : "");
		plat_console_write(blank + (row <= count && row <= 23 ? strlen(lines[row - 1]) : 0));
	}
	plat_console_goto(1, 25);
	plat_console_write(last ? "Press a key." : "Press a key for more.");
	while (KeyPressed())
		ReadKey();
	while (!KeyPressed() && !UpdateAndGetMouseState()->pressed(1))
		plat_yield();
	while (KeyPressed())
		ReadKey();
}

static void ShowControls(void)
{
	static const char *const game[] = {
		"ULTIMA VII PART TWO - CONTROLS",
		"",
		"Left click     look at",
		"Left double    use, talk, open",
		"Left drag      move an item",
		"Right hold     walk toward the pointer",
		"Right double   walk to the spot",
		"Keypad, 1-9    step",
		"i, z, l        inventory, stats, combat",
		"b, j, m        spellbook, jawbone, map",
		"k, p, w, f     key ring, picks, watch,",
		"               feed",
		"t              target",
		"c              combat on or off",
		"s              save and load",
		"a              audio on or off",
		"h              left or right hand mouse",
		"v              version",
		"Space          pointer by keys",
		"Alt+X          quit",
		"F11            UltimaHacks menu",
	};
	const char *hacks[48];
	int16_t n = 0;

	hacks[n++] = "ULTIMAHACKS SWITCHES THAT ARE ON";
	hacks[n++] = "";
	if (plat_hack(HACK_KEEP_MOVING)) {
		hacks[n++] = "q, Q    keep moving; again: faster or";
		hacks[n++] = "        slower, any other key stops";
	}
	if (plat_hack(HACK_TARGET_KEYS))
		hacks[n++] = "t, then t r g a: cycle targets, Enter";
	if (plat_hack(HACK_PARTY_KEYS)) {
		hacks[n++] = "F1-F8   a party member; Shift: pack,";
		hacks[n++] = "        Alt: stats";
	}
	if (plat_hack(HACK_CAST_BY_KEY))
		hacks[n++] = "/       cast: runes' letters, Enter";
	if (plat_hack(HACK_ITEM_KEYS)) {
		hacks[n++] = "k f m b key, food, map, spellbook";
		hacks[n++] = "p w x g lockpicks, watch, sextant,";
		hacks[n++] = "j       abacus, Serpent Jawbone";
	}
	if (plat_hack(HACK_KEYS_IN_DIALOGS))
		hacks[n++] = "a h s v Alt+X  also in inventories";
	if (plat_hack(HACK_DIALOG_KEYS)) {
		hacks[n++] = "Tab     next inventory; Esc closes";
		hacks[n++] = "Save:   1-0 or arrows pick a slot,";
		hacks[n++] = "        Enter saves, Alt+L loads";
		hacks[n++] = "Amount: arrows, Shift x5, Enter";
	}
	if (plat_hack(HACK_KEY_MOUSE_KEYS))
		hacks[n++] = "Space   key-mouse; Space, Esc end it";
	if (plat_hack(HACK_ITEM_INFO))
		hacks[n++] = "Shift/Ctrl/Alt+click weight/volume";
	if (plat_hack(HACK_RIGHT_CLICK_CLOSE))
		hacks[n++] = "Right click  closes a dialog";
	if (plat_hack(HACK_CONVERSATION_KEYS))
		hacks[n++] = "Talk:   arrows, Tab, Enter, Space";
	if (plat_hack(HACK_CHEAT_TOGGLE))
		hacks[n++] = "Alt+\\   cheat keys on or off";
	hacks[n++] = "Alt+K   this list";

	HidePointer();
	ShowControlsPage(game, (int16_t) (sizeof game / sizeof game[0]), 0);
	ShowControlsPage(hacks, n, 1);
	ShowPointer();
	if (InDialogMode())
		RedrawDialogs();
}

/* ---- Alt+\: the cheat keys ---- */

static void ToggleCheats(void)
{
	CheatsEnabled = !CheatsEnabled;
	SpriteManager_barkOnItem(&gSpriteManager, AvatarRef.off,
		CheatsEnabled ? (char *) "Cheats enabled" : (char *) "Cheats disabled", 5, 15, 0);
}

/* The keys the world gives cheat meanings while the cheat keys are on. */
static uint8_t IsCheatKey(uint16_t key)
{
	switch (key) {
	case 0x13B: case 0x13C: case 0x13D: case 0x13F:                 /* F1-F3, F5 */
	case 0x141: case 0x142: case 0x143:                             /* F7-F9 */
	case 0x119: case '`':                                           /* Alt-P, ` */
	case 0x178: case 0x179: case 0x17A: case 0x17B:                 /* Alt-1 to Alt-7 */
	case 0x17C: case 0x17D: case 0x17E:
	case 'o': case 'O': case 'd': case 'D':
		return 1;
	}
	return 0;
}

uint8_t HackKeyActions(uint16_t key, uint8_t inDialogs)
{
	uint8_t unconscious;

	if (HackCastByKey(key, inDialogs))
		return 1;
	if (key == 0 || AvatarDontMove)
		return 0;
	if (!inDialogs && CheatsEnabled && IsCheatKey(key))
		return 0;
	unconscious = IsNpcUnconscious(&AvatarRef);

	if (plat_hack(HACK_DIALOG_KEYS)) {
		switch (key) {
		case 'i':
			if (unconscious)
				return 0;
			OpenNextMember(0);
			return 1;
		case 'z':
			OpenNextMember(1);
			return 1;
		case KEY_ESCAPE:
			if (!InDialogMode())
				return 0;
			DialogState = DIALOG_DONE;
			return 1;
		case KEY_TAB:
		case KEY_SHIFT_TAB:
			if (!inDialogs)
				return 0;
			HackCycleItemDialogs(key == KEY_TAB ? -1 : 1);
			return 1;
		}
	}
	if (HackPartyKey(key, inDialogs))
		return 1;
	if (plat_hack(HACK_ITEM_KEYS) && ItemKey(key)) {
		RefreshInventories();
		return 1;
	}
	/* Space starts key-mouse in the dialogs, which no longer start in it */
	if (inDialogs && key == ' ' && !KeyMouseEnabled) {
		KeyMouseX = MouseX;
		KeyMouseY = MouseY;
		KeyMouseEnabled = 1;
		SelectMouseCursor(0);
		return 1;
	}
	if (!unconscious && HackTargetKey(key, inDialogs))
		return 1;
	if (inDialogs && plat_hack(HACK_KEYS_IN_DIALOGS) && DialogGameKey(key)) {
		RefreshInventories();
		return 1;
	}
	if (plat_hack(HACK_CONTROLS_HELP) && key == HACK_KEY_ALT_K) {
		ShowControls();
		return 1;
	}
	if (plat_hack(HACK_CHEAT_TOGGLE) && key == HACK_KEY_ALT_BACKSLASH) {
		ToggleCheats();
		return 1;
	}
	return 0;
}

/* ---- keep-moving ---- */

/* Before the game sees the key: q and Q change the speed, a direction key turns, the right
 * button steers, any other key stops. Nonzero when the key was used up. */
static uint8_t KeepMovingKey(uint16_t key)
{
	int8_t step;

	if (AvatarDontMove || Autoroute) {
		KeepMovingSpeed = 0;
		if (AvatarDontMove)
			return 0;
	}
	if (key == 'q' || key == 'Q') {
		step = key == 'q' ? 1 : -1;
		/* from a standstill, set off the way the Avatar faces */
		if (KeepMovingSpeed == 0)
			KeepMovingDirection = (int8_t) GetNpcBufferForIbo(&AvatarRef)->facing();
		KeepMovingSpeed = (uint8_t) ((KeepMovingSpeed + step + KEEP_MOVING_TOP_SPEED + 1)
			% (KEEP_MOVING_TOP_SPEED + 1));
		return 1;
	}
	if (key >= KEY_HOME && key <= KEY_PAGE_DOWN && DirectionForDirectionKey[key - KEY_HOME] != 255) {
		KeepMovingDirection = (int8_t) DirectionForDirectionKey[key - KEY_HOME];
		if (KeepMovingSpeed != 0)
			return 1;
	}
	switch (key) {
	case KEY_MOUSE_CLICK + 1:       /* left press and release leave it going */
	case KEY_MOUSE_RELEASE + 1:
	case 0:
		return 0;
	case KEY_MOUSE_CLICK + 2:       /* the right button steers */
	case KEY_MOUSE_HELD + 2:
	case KEY_MOUSE_RELEASE + 2:
		KeepMovingDirection = (int8_t) ((CursorFrame - CursorBase) & 7);
		if (KeepMovingSpeed != 0)
			KeepMovingSpeed = (uint8_t) GetCursorLength();
		return 0;
	}
	KeepMovingSpeed = 0;
	return 0;
}

void HackKeepMovingStep(uint8_t *steps)
{
	if (!plat_hack(HACK_KEEP_MOVING)) {
		KeepMovingSpeed = 0;
		return;
	}
	if (*steps == 0 && KeepMovingSpeed != 0 && !Autoroute && KeepMovingDirection >= 0) {
		MovementDirection = (uint8_t) KeepMovingDirection;
		*steps = KeepMovingSpeed;
	}
}

void HackPollAndTranslateKey(uint16_t *key, int16_t *mouseX, int16_t *mouseY, uint8_t *steps)
{
	uint16_t raw;
	uint8_t used;

	*key = 0;
	*mouseX = *mouseY = 0;
	/* as UltimaHacks: keys wait while the Avatar is still taking steps */
	if (*steps != 0)
		return;
	raw = PollKey(1);
	used = HackKeyActions(raw, 0);
	TranslateKeyWithMouse(&raw, mouseX, mouseY);
	if (plat_hack(HACK_KEEP_MOVING))
		used |= KeepMovingKey(raw);
	*key = used ? 0 : raw;
}

extern "C" void ResetHackkeysGlobals(void)
{
	KeepMovingDirection = -1;
	KeepMovingSpeed = 0;
}
