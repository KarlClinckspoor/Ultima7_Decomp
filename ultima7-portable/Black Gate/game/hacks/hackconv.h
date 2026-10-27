/* UltimaHacks in conversations (hackconv.cpp). */
#ifndef HACKCONV_H
#define HACKCONV_H

struct AnswerGump;
struct MouseState;

void HackWaitForTextClick(void);
void HackWaitForSign(void);
void HackStartAnswers(AnswerGump *answers);
void HackAnswerKeys(AnswerGump *answers, MouseState *m);
void HackDrawWorldForConversation(void);

#endif
