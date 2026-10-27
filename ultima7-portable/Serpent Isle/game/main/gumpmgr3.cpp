/* Serpent Isle SI.EXE, overlay segment 328 (file offsets 0x094c30 to 0x094ede, 686 bytes).
 * Borland C++ 2.0 -mm -O -P -Y rebuilds it byte for byte as C++.
 */

#include "u7port.h"
#include <new>
#include "plat.h"
#include "u7manage.h"
#include "item.h"
#include "npcref.h"
#include "coord.h"
#include "colbuf.h"
#include "gumps.h"
#include "spellbk.h"
#include "dosio.h"
#include "easyfile.h"
#include "gumpmgr.h"
#include "worldgmp.h"
#include "itable.h"
#include "datanode.h"
#include "camera.h"
#include "cheat.h"
#include "oops.h"
#include "mouse.h"
#include "bogus.h"
#include "combat.h"
#include "crime.h"
#include "palctrl.h"
#include "u7point.h"
#include "use.h"
#include "u7npc.h"
#include "u7event.h"
#include "debug.h"
#include "cast.h"
#include "itemcmd.h"
#include "itemovr1.h"
#include "look.h"
#include "text.h"
#include "palfade.h"
#include "partymov.h"
#include "sortitem.h"
#include "sounds.h"
#include "spell.h"
#include "trigger.h"
#include "usehook.h"
#include "voice.h"
#include "type.h"
#include "preload.h"
#include "systimer.h"
#include "iteminfo.h"
#include "collide.h"
#include "u7map.h"
#include "slider.h"
#include "hackgame.h"

/* the save, load and options dialog */
struct SaveGump : Control {
	SaveGump();
	~SaveGump();
	void moveTo(int16_t, int16_t);
	uint8_t handle(MouseState *);
	void draw(View *);
};

struct GumpFile : DataNode {
	char *name();
	void load(char *dir);
	void save(char *dir);
};

extern View Viewport;

/* Built in lsgump.cpp, the only file that sees the whole class. */
SaveGump *NewSaveGump();

char *const GumpMgrFileName = "GUMPMGR.DAT";
GumpFile GumpMgrFile;

char *GumpFile::name()
{
	return GumpMgrFileName;
}

void GumpFile::save(char *path)
{
	int16_t fd;
	int16_t i;

	fd = CreateFileOrFail(BuildPath(path, GumpMgrFileName, 0));
	for (i = 0; i < 8; i++)
		DosWrite(fd, -INT32_C(1), (int32_t) sizeof(Point), PaperdollPositions[i]);
	DosClose(fd);
}

void GumpFile::load(char *path)
{
	int16_t fd;
	int16_t i;

	fd = DosOpen(BuildPath(path, GumpMgrFileName, 0));
	if (fd != -1)
		for (i = 0; i < 8; i++)
			DosRead(fd, -INT32_C(1), (int32_t) sizeof(Point), PaperdollPositions[i]);
	DosClose(fd);
}

int8_t RunSaveDialog(uint8_t *quit)
{
	MouseState state;
	uint8_t handled = 0;
	uint8_t result = 0;

	OpenSaveDialog = NewSaveGump();
	if (!OpenSaveDialog) {
		ReportOutOfNearMemory();
		return 0;
	}
	SetFixedPalette(0);
	RedrawDialogs();
	while (!handled) {
		plat_yield();
		UpdateAndCopyMouseState(&state);
		result = OpenSaveDialog->handle(&state);
		handled = 1;
		if (result == GUMP_RESTORED)
			DialogState = DIALOG_DONE;
		else if (result == GUMP_QUIT) {
			DialogState = DIALOG_DONE;
			*quit = 1;
		} else if (result != GUMP_CLOSE)
			handled = 0;
	}
	delete OpenSaveDialog;
	OpenSaveDialog = 0;
	return 1;
}

/* UltimaHacks' processSliderInput: Up the most, Down the least, Left and Right a step (five
 * with Shift), Enter accepts. GUMP_REDRAW, GUMP_CLOSE, or 0 for no key. */
static uint8_t HackSliderKey(SliderGump *box)
{
	int16_t steps = GetLeftAndRightShiftStatus() ? 5 : 1;

	if (!PollKeyToGlobalDiscarding())
		return 0;
	switch (GetPolledKey()) {
	case 0x148:
		box->value = box->maximum;
		return GUMP_REDRAW;
	case 0x150:
		box->value = box->minimum;
		return GUMP_REDRAW;
	case 0x14B:
		while (steps--)
			box->stepDown();
		return GUMP_REDRAW;
	case 0x14D:
		while (steps--)
			box->stepUp();
		return GUMP_REDRAW;
	case 13:
		return GUMP_CLOSE;
	}
	return 0;
}

int16_t RunSliderGump(int16_t low, int16_t high, int16_t increment, int16_t initial, int16_t x, int16_t y)
{
	uint8_t result = 0;
	int16_t value;
	MouseState state;
	SliderGump box(low, high, increment, initial, x, y);

	box.show();
	box.paint(&Viewport);
	SetFixedPalette(0);
	CopyFrameBuffer();
	/* UltimaHacks: with the dialog keys the slider takes keys, not key-mouse */
	if (!plat_hack(HACK_DIALOG_KEYS))
		GameInput.enableKeyboardMouse();
	while (result != GUMP_CLOSE) {
		plat_yield();
		UpdateAndCopyMouseState(&state);
		if (state.clicked()) {
			result = box.handle(&state);
			if (result == GUMP_REDRAW) {
				box.paint(&Viewport);
				CopyFrameBuffer();
			}
		} else if (plat_hack(HACK_RIGHT_CLICK_CLOSE) && state.pressed(2)) {
			result = GUMP_CLOSE;
		} else if (plat_hack(HACK_DIALOG_KEYS) && !KeyMouseEnabled && (result = HackSliderKey(&box)) != 0) {
			if (result == GUMP_REDRAW) {
				box.paint(&Viewport);
				CopyFrameBuffer();
			}
		}
		CyclePalette();
	}
	value = box.value;
	RedrawDialogs();
	return value;
}

extern "C" void ResetGumpmgr3Globals(void)
{
	memset((void *)&GumpMgrFile, 0, sizeof(GumpMgrFile));
}

extern "C" void ConstructGumpmgr3Globals(void)
{
	new (&GumpMgrFile) GumpFile();
}
