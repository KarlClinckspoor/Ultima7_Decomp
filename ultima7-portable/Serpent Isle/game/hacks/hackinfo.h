/* UltimaHacks item-info: what a click on an item tells (hackinfo.cpp). */
#ifndef HACKINFO_H
#define HACKINFO_H

struct objref;

enum { HACK_LABEL_NAME, HACK_LABEL_TEXT, HACK_LABEL_NONE };

/* Before a click names an item: HACK_LABEL_NAME when the game names it as usual, _TEXT when
 * out (80 characters) holds what to show instead, _NONE when nothing more is to be shown.
 * inDialogs with x, y: the click was in dialog mode, at that screen point. */
uint8_t HackItemLabel(objref item, char *out, uint8_t inDialogs, int16_t x, int16_t y);

#endif
