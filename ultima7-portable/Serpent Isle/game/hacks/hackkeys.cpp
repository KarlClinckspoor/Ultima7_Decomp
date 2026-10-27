/* UltimaHacks: the key dispatcher (see hackgame.h). */
#include "u7port.h"
#include "hackgame.h"

uint8_t HackKeyActions(uint16_t key, uint8_t inDialogs)
{
	if (HackCastByKey(key, inDialogs))
		return 1;
	if (key == 0)
		return 0;
	if (HackPartyKey(key, inDialogs) || HackTargetKey(key, inDialogs))
		return 1;
	return 0;
}
