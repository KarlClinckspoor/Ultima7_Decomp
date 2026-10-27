/* UltimaHacks: casting by key (cast-by-key), from UltimaHacks' eop-castByKey and
 * printRuneTextOnSpellbook, after Ultima VI's typed spells.
 *
 *   /           starts a spell, with a spellbook somewhere in the party
 *   a-z         adds the rune of that letter (up to eight), F Frio; the Avatar shows them
 *   Backspace   takes the last rune off
 *   Enter       casts the spell with those runes, if a party spellbook holds it and the
 *               Avatar has the reagents and mana; a pause of two seconds casts too
 *   Esc         gives up
 *
 * Holding Shift over a spellbook shows each spell's rune letters in place of its count.
 * HackCastByKey must be offered every frame, with key 0 when there is none, for the pause.
 */
#include "u7port.h"
#include "plat.h"
#include "objref.h"
#include "item.h"
#include "npcref.h"
#include "partymov.h"
#include "search.h"
#include "gumpmgr.h"
#include "itemcmd.h"
#include "spell.h"
#include "cast.h"
#include "sprite.h"
#include "systimer.h"
#include "u7ibuf.h"
#include "hackgame.h"
#include "hackparty.h"

#define SPELLBOOK 761
#define RUNE_LIMIT 8
#define TIME_FOR_CASTING 130
#define SOUND_OPEN 94
#define SOUND_ADD_RUNE 56
#define SOUND_REMOVE_RUNE 61
#define SOUND_FIZZLE 48
#define SOUND_CAN_NOT 43

static const char *const RuneNames[27] = {
	"An", "Bet", "Corp", "Des", "Ex", "Flam", "Grav", "Hur", "In", "Jux", "Kal", "Lor", "Mani",
	"Nox", "Ort", "Por", "Quas", "Rel", "Sanct", "Tym", "Uus", "Vas", "Wis", "Xen", "Ylem", "Zu",
	"Frio",
};

/* Each spell's runes, by spell number: circles one to nine; F is Frio. */
static const char *const SpellRunes[72] = {
	"imy", "an", "wj", "vaf", "vif", "il", "iw", "opy",
	"az", "aj", "ry", "vF", "vl", "m", "van", "us",
	"rFm", "ds", "oy", "wjy", "vus", "ap", "iz", "rw",
	"rp", "axj", "ivl", "ame", "vds", "wq", "row", "ep",
	"kx", "ag", "vFh", "vm", "sl", "vz", "kwc", "uvg",
	"axe", "aq", "qw", "iFg", "kFg", "viFg", "ijy", "iox",
	"isg", "ihgy", "vaz", "ivp", "ihn", "vkm", "age", "og",
	"iF", "cp", "tvf", "py", "kFx", "kFxe", "kvFg", "ijpy",
	"vch", "vc", "vsl", "uvjy", "ah", "kvx", "at", "kvag",
};

uint8_t HackBarksSuppressed;

static uint8_t Casting;
static char Runes[RUNE_LIMIT + 1];
static int16_t RuneCount;
static Timer Deadline;

const char *HackSpellRunes(int16_t spell)
{
	return spell >= 0 && spell < 72 ? SpellRunes[spell] : "";
}

static objref FindPartyItem(int16_t type)
{
	AreaSearch found;
	int16_t i;

	for (i = 0; i < PartySize; i++)
		if (FindItemInContainer(&found, PartyMembers[i], 0, type, (int8_t) 255, 255))
			return objref(found.current.off);
	return objref(0);
}

static uint8_t PartySpellbookHas(int16_t spell)
{
	AreaSearch found;
	int16_t i;

	for (i = 0; i < PartySize; i++) {
		if (!FindItemInContainer(&found, PartyMembers[i], 0, SPELLBOOK, (int8_t) 255, 255))
			continue;
		do {
			objref book = objref(found.current.off);

			if (DoesSpellbookHaveSpell(&book, (uint8_t) spell))
				return 1;
		} while (FindItem(&found));
	}
	return 0;
}

static void Stop(uint8_t sound)
{
	Casting = 0;
	PlaySoundSimple(sound);
}

static void Cast(void)
{
	int16_t spell;

	for (spell = 0; spell < 72; spell++)
		if (RuneCount != 0 && strcmp(Runes, SpellRunes[spell]) == 0)
			break;
	if (spell == 72 || !PartySpellbookHas(spell)) {
		Stop(SOUND_FIZZLE);
		return;
	}
	if (!CanCastSpell(AvatarRef, spell, 1, 1)) {
		Stop(SOUND_CAN_NOT);
		return;
	}
	/* the dialogs close for the casting */
	if (DialogState != 0)
		DialogState = DIALOG_DONE;
	Casting = 0;
	/* the spell's usecode barks its runes, which the Avatar has just shown */
	HackBarksSuppressed = 1;
	TryToCastSpell(AvatarRef, spell, 1, 1, 1);
	HackBarksSuppressed = 0;
}

/* "An Bet Corp..." over the Avatar, or "(casting)" before the first rune. */
static void ShowRunes(void)
{
	char text[80];
	int16_t i;

	if (RuneCount == 0)
		strcpy(text, "(casting)");
	else {
		strcpy(text, "\"");
		for (i = 0; i < RuneCount; i++) {
			strcat(text, RuneNames[Runes[i] == 'F' ? 26 : Runes[i] - 'a']);
			strcat(text, " ");
		}
		strcat(text, "...\"");
	}
	SpriteManager_barkOnItem(&gSpriteManager, AvatarRef.off, text, 5, 1, 0);
}

uint8_t HackCastByKey(uint16_t key, uint8_t inDialogs)
{
	uint8_t used = 0;

	(void) inDialogs;
	if (!plat_hack(HACK_CAST_BY_KEY) || AvatarDontMove) {
		Casting = 0;
		return 0;
	}
	if (!Casting) {
		if (key != '/')
			return 0;
		used = 1;
		if (IsNpcUnconscious(&AvatarRef) || !FindPartyItem(SPELLBOOK).valid())
			Stop(SOUND_CAN_NOT);
		else {
			Casting = 1;
			RuneCount = 0;
			memset(Runes, 0, sizeof Runes);
			PlaySoundSimple(SOUND_OPEN);
		}
	} else if (IsNpcUnconscious(&AvatarRef)) {
		Stop(SOUND_FIZZLE);
	} else if (Timer_hasFinished(&Deadline) || key == 13) {
		used = key != 0;
		Cast();
	} else if (key == 27) {
		used = 1;
		Stop(SOUND_FIZZLE);
	} else if (key == 8) {
		used = 1;
		if (RuneCount != 0) {
			Runes[--RuneCount] = 0;
			PlaySoundSimple(SOUND_REMOVE_RUNE);
		}
	} else if ((key >= 'a' && key <= 'z') || key == 'F') {
		used = 1;
		if (RuneCount == RUNE_LIMIT)
			Stop(SOUND_FIZZLE);
		else {
			Runes[RuneCount++] = (char) key;
			PlaySoundSimple(SOUND_ADD_RUNE);
		}
	}
	if (Casting) {
		ShowRunes();
		if (used)
			Timer_set(&Deadline, TIME_FOR_CASTING);
	}
	return used;
}

extern "C" void ResetHackcastGlobals(void)
{
	HackBarksSuppressed = 0;
	Casting = 0;
	RuneCount = 0;
	memset(Runes, 0, sizeof Runes);
	memset((void *)&Deadline, 0, sizeof Deadline);
}
