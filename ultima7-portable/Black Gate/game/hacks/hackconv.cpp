/* UltimaHacks: keys in conversations, books, scrolls and signs (conversationKeys), and the
 * darkened world behind them (drawDarkenedWorldForConversation). See hackgame.h.
 *
 * With HACK_CONVERSATION_KEYS on:
 *   - Enter, Space or a press of Ctrl turns the page of a conversation, book, scroll or sign,
 *     as a click does;
 *   - among the answers, Tab and Right move the pointer to the next answer, Shift+Tab, Left and
 *     ` to the one before, and Enter, Space or Ctrl choose the one under the pointer;
 *   - when the text before the answers was turned by key, the pointer starts just left of the
 *     answers, so that a key pressed once too often chooses nothing.
 * Key-mouse, which the game turns on in conversations, stays off: it would take those keys.
 */
#include "u7port.h"
#include "plat.h"
#include "u7event.h"
#include "mevent.h"
#include "sounds.h"
#include "voice.h"
#include "palfade.h"
#include "camera.h"
#include "convmgr.h"
#include "hackgame.h"

#define KEY_ENTER 13
#define KEY_TAB 9
#define KEY_SHIFT_TAB 0x10F

/* convgump.cpp */
uint8_t AnswerCursorSpot(AnswerGump *answers, int16_t index, int16_t *x, int16_t *y);
int16_t AnswerCount(void);
extern uint8_t AnswerKeyClick;

/* The last text was turned by key rather than by a click. */
static uint8_t TurnedByKey = 0;
/* The answer the pointer was last moved to by key, from 0; -1 before the first move. */
static int16_t AnswerIndex = -1;

/* Nonzero when Enter or Space was pressed, or Ctrl was pressed down. */
static uint8_t AdvanceKeyPressed(uint16_t key)
{
	uint8_t ctrlDown;

	GetCtrlStatus();
	ctrlDown = CtrlStatus != 0 && PreviousCtrlStatus == 0;
	return ctrlDown || key == KEY_ENTER || key == ' ';
}

static void IdleInConversation(void)
{
	PlayAmbientSounds();
	CyclePalette();
	ContinuePlayingSpeech();
	plat_yield();
}

/* WaitForTextClick with keys: a click, Enter, Space or Ctrl. */
void HackWaitForTextClick(void)
{
	TurnedByKey = 0;
	KeyMouseEnabled = 0;
	RepaintConversation();
	SkipToMouseRelease();
	GetCtrlStatus();
	for (;;) {
		IdleInConversation();
		if (AdvanceKeyPressed(PollKey(1))) {
			TurnedByKey = 1;
			return;
		}
		if (UpdateAndGetMouseState()->clicked())
			return;
	}
}

/* ShowSignGump's wait with keys. */
void HackWaitForSign(void)
{
	TurnedByKey = 0;
	KeyMouseEnabled = 0;
	GetCtrlStatus();
	for (;;) {
		plat_yield();
		if (AdvanceKeyPressed(PollKey(1))) {
			TurnedByKey = 1;
			return;
		}
		if (GameInput.isButtonPressed(1))
			return;
	}
}

static void PointAt(int16_t x, int16_t y)
{
	SetMouseCursorPosition(x, y);
	CopyFrameBuffer();
}

/* Before WaitForAnswer's loop. */
void HackStartAnswers(AnswerGump *answers)
{
	int16_t x, y;

	KeyMouseEnabled = 0;
	AnswerIndex = -1;
	AnswerKeyClick = 0;
	GetCtrlStatus();
	if (TurnedByKey && AnswerCursorSpot(answers, -1, &x, &y))
		PointAt(x, y);
}

/* In WaitForAnswer's loop, after the mouse is read into m: a key that chooses makes m a
 * click where the pointer is; a key that moves puts the pointer on another answer. */
void HackAnswerKeys(AnswerGump *answers, MouseState *m)
{
	uint16_t key = PollKey(1);
	int16_t count, direction, x, y;
	uint16_t buttons;

	AnswerKeyClick = 0;
	if (AdvanceKeyPressed(key)) {
		plat_mouse_state(&x, &y, &buttons);
		m->type = 0;
		m->action = MOUSE_CLICK;
		m->button = 1;
		m->x = x;
		m->y = y;
		/* AnswerPane::handle must not wait for the button to come up */
		AnswerKeyClick = 1;
		TurnedByKey = 1;
		return;
	}
	if (key == KEY_TAB || key == KEY_RIGHT)
		direction = 1;
	else if (key == KEY_SHIFT_TAB || key == KEY_LEFT || key == '`')
		direction = -1;
	else
		return;
	count = AnswerCount();
	if (count == 0)
		return;
	if (AnswerIndex < 0)
		AnswerIndex = direction > 0 ? 0 : count - 1;
	else
		AnswerIndex = (AnswerIndex + direction + count) % count;
	if (AnswerCursorSpot(answers, AnswerIndex, &x, &y))
		PointAt(x, y);
}

/* OpenConversationGumps' drawing of the world, darkened when the switch is on. */
void HackDrawWorldForConversation(void)
{
	uint8_t overlay = gCamera.drawOverlay;

	if (plat_hack(HACK_DARK_CONVERSATION))
		gCamera.drawOverlay = 1;
	gCamera.beginFrame();
	gCamera.drawOverlay = overlay;
}

extern "C" void ResetHackconvGlobals(void)
{
	TurnedByKey = 0;
	AnswerIndex = -1;
}
