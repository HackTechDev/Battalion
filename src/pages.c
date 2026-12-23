/*
 * pages.c
 * the screens which stop the game until the player has read them, or has
 * answered: those of the story and of the tournament
 */

#include "game.h"

int pageWaits(void)
{
    return(storyWaits() || tourneyWaits());
}

/* a player, or a replay: which is the answer, from 0 */

void takePage(int which)
{
    recordCall(CALLPAGE, which, 0, 0);
    if (storyWaits())
	storyAnswer(which);
    else if (tourneyWaits())
	leaveBracket();
}

void pageArrow(void)
{
    if (storyChooses())
	pageLine = !pageLine;
}

/* returns 0 if the key is for somebody else */

int pageKey(int key)
{
    if (key == 27)
	return(0);
    if ((key == 13) || (key == ' ') || (translateKey(key, 0) == 'x'))
	takePage(pageLine);
    else if (storyChooses() && ((key == '1') || (key == '2')))
	takePage(key - '1');
    return(1);
}

void clickPage(float y)
{
    if (storyChooses())
	{
	if ((y > -2.75) && (y < -1.75))
	    takePage(y < -2.25);
	}
    else
	takePage(0);
}

void showPage(void)
{
    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    if (storyWaits())
	showStoryPage();
    else if (tourneyWaits())
	showBracket();
    glPopAttrib();
}
