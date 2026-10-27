/* UltimaHacks: the Dark Path map names the destinations of the serpent teeth the party holds
 * (printDestinationsOnDarkPathMap, eop-printDarkPathDestinations). See hackgame.h.
 *
 * Each tooth's frame says which path stone it opens; its name is printed, centred in the tiny
 * black font, over that stone's spot on the map.
 */
#include "u7port.h"
#include "plat.h"
#include "objref.h"
#include "itemrec.h"
#include "view.h"
#include "itable.h"
#include "search.h"
#include "partymov.h"
#include "hackmaps.h"

#define SERPENT_TOOTH 559
#define FONT_TINY_BLACK 4

static const struct {
	int16_t x, y;
	const char *name;
} ToothDestinations[18] = {
	{160, 49, "Balance"},
	{73, 67, "Emotion"},
	{118, 49, "Skullcrusher"},
	{203, 49, "Spinebreaker"},
	{248, 67, "Discipline"},
	{236, 94, "Monk Isle"},
	{285, 94, "Isle of Crypts"},
	{236, 116, "Fawn"},
	{285, 116, "Great N. Forest"},
	{36, 94, "Sleeping Bull"},
	{85, 94, "Furnace"},
	{36, 116, "Mad Mage"},
	{85, 116, "Moonshade"},
	{73, 145, "Enthusiasm"},
	{118, 163, "Tolerance"},
	{160, 164, "Monitor"},
	{203, 163, "Ethicality"},
	{248, 145, "Logic"},
};

void HackLabelDarkPathMap(void)
{
	ProportionalTextPrinter printer;
	char name[32];
	int16_t i;

	if (!plat_hack(HACK_DARK_PATH_LABELS))
		return;
	printer.target = &Viewport;
	printer.setFont(FONT_TINY_BLACK);
	for (i = 0; i < PartySize; i++) {
		AreaSearch teeth;

		FindItemInContainer(&teeth, PartyMembers[i], 0, SERPENT_TOOTH, -1, 255);
		while (teeth.found()) {
			uint16_t frame = objref(teeth.current.off).frame();

			if (frame < 18) {
				snprintf(name, sizeof name, "%s", ToothDestinations[frame].name);
				printer.x = ToothDestinations[frame].x - printer.textWidth(name) / 2;
				printer.y = ToothDestinations[frame].y + printer.charHeight(0) / 2;
				printer.printString(name);
			}
			FindItem(&teeth);
		}
	}
}
