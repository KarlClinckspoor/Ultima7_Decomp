/* UltimaHacks: what a click on an item tells (itemLabels, eop-produceItemLabelText,
 * eop-shapeBarkForContent, eop-shapeBark). See hackgame.h.
 *
 * With HACK_ITEM_INFO on, a click that names an item says instead, while
 *   Shift is held: its weight, with its contents' ("weight: 1.5 (contents: 0.8)");
 *   Ctrl is held:  its bulk, with its contents' and the room it has
 *                  ("bulk: 2.0 (contents: 1.2 of 2.0)");
 *   Alt is held:   nothing, but the first thing inside it appears over it for a moment, or
 *                  for a magic scroll, the spell it holds.
 * Weights and bulks are in the tenths the game counts in. A locked chest keeps
 * its contents to itself (unless the cheats' move-anything is on), and a person's are not shown.
 */
#include "u7port.h"
#include "plat.h"
#include "objref.h"
#include "item.h"
#include "type.h"
#include "weight.h"
#include "sprite.h"
#include "itemcmd.h"
#include "cheat.h"
#include "gumps.h"
#include "gumpmgr.h"
#include "systimer.h"
#include "bltshape.h"
#include "u7manage.h"
#include "vstring.h"
#include "hackinfo.h"

#define BACKPACK 801
#define BAG 802
#define LOCKED_CHEST 522
#define MAGIC_SCROLL 715
#define SPELL_SHAPES 1489        /* the spellbook's pages: 8 spells to a shape */
#define SOUND_CAN_NOT 43

/* a picture shown over an item in the dialogs, as BarkTexts' captions are */
struct Caption : Control {
	int16_t x, y;
	String message;
	Timer delay;
	Caption();
	uint8_t showing() { return x != -1 && !Timer_hasFinished(&delay); }
	void draw(View *);
	void moveTo(int16_t, int16_t);
	uint8_t handle(MouseState *);
};

struct ShapeCaption : Caption {
	int16_t shape, frame;
	void draw(View *target)
	{
		if (!Timer_hasFinished(&delay))
			ShapeManager_draw(&gShapeManager, target, x, y, shape, frame, 0, 0);
	}
};

/* A bulk as the game counts it for a container's room: with flexible-bags on, a bag or
 * backpack takes an eighth of its own (at least 1) plus what is in it. */
static int16_t ItemBulk(objref item)
{
	int16_t type = item.type();
	int16_t bulk = GetItemTypeBulk(type);

	if (plat_hack(HACK_FLEXIBLE_BAGS) && (type == BAG || type == BACKPACK)) {
		bulk >>= 3;
		if (bulk == 0)
			bulk = 1;
		bulk += DetermineBulkOfContents(item);
	}
	return bulk;
}

/* "name: 1.2", "name: 1.2 (contents: 3.4)", "name: 1.2 (contents: 3.4 of 5.6)", or
 * "name of contents: 3.4"; "" when there is nothing to say. */
static void FormatAmounts(char *out, const char *name, int16_t value, int16_t contents,
	int16_t capacity)
{
	out[0] = 0;
	if (value == 0) {
		if (contents != 0)
			snprintf(out, 80, "%s of contents: %d.%d", name, contents / 10, contents % 10);
	} else if (contents == 0) {
		snprintf(out, 80, "%s: %d.%d", name, value / 10, value % 10);
	} else if (capacity == 0) {
		snprintf(out, 80, "%s: %d.%d (contents: %d.%d)", name, value / 10, value % 10,
			contents / 10, contents % 10);
	} else {
		snprintf(out, 80, "%s: %d.%d (contents: %d.%d of %d.%d)", name, value / 10, value % 10,
			contents / 10, contents % 10, capacity / 10, capacity % 10);
	}
}

/* Shows the item's first content (or a scroll's spell) over it: as a sprite in the world, or
 * as a caption at x, y in the dialogs. */
static void ShowContent(objref item, uint8_t inDialogs, int16_t x, int16_t y)
{
	int16_t type = item.type();
	objref content;
	int16_t shape, frame;
	int16_t i;

	if (!HackMoverEnabled) {
		if (type == LOCKED_CHEST) {
			PlaySoundSimple(SOUND_CAN_NOT);
			return;
		}
		if (item.isNpc())
			return;
	}
	content = GetContainedItem(&item);
	if (content.valid()) {
		shape = content.type();
		frame = content.frame();
	} else if (type == MAGIC_SCROLL) {
		/* the quality is the spell */
		int16_t spell = Item_getQuality(&item);

		shape = SPELL_SHAPES + spell / 8;
		frame = spell % 8;
	} else {
		return;
	}
	if (!inDialogs) {
		/* shown a third as long as a name: pictures are quick to read */
		SpriteManager_playSpriteForItem(&gSpriteManager, item, 0, 0, 0, 0, shape, (uint8_t) frame, 5, 5);
		return;
	}
	for (i = 0; i < 10; i++) {
		if (!BarkTexts[i]) {
			ShapeCaption *caption = new ShapeCaption;

			if (!caption)
				return;
			caption->x = x;
			caption->y = y;
			caption->shape = shape;
			caption->frame = frame;
			Timer_set(&caption->delay, INT32_C(40));
			BarkTexts[i] = caption;
			return;
		}
	}
}

uint8_t HackItemLabel(objref item, char *out, uint8_t inDialogs, int16_t x, int16_t y)
{
	uint16_t keys;

	if (!plat_hack(HACK_ITEM_INFO) || !item.valid())
		return HACK_LABEL_NAME;
	keys = plat_key_modifiers();
	if (keys & 3) {
		int16_t weight = Item_getWeight(item);
		int16_t contents = DetermineWeightOfContents(item);

		if (weight != 0)
			weight += contents;
		FormatAmounts(out, "weight", weight, contents, 0);
	} else if (keys & 4) {
		FormatAmounts(out, "bulk", ItemBulk(item), DetermineBulkOfContents(item),
			GetItemTypeBulk(item.type()));
	} else if (keys & 8) {
		ShowContent(item, inDialogs, x, y);
		return HACK_LABEL_NONE;
	} else {
		return HACK_LABEL_NAME;
	}
	return out[0] != 0 ? HACK_LABEL_TEXT : HACK_LABEL_NONE;
}
