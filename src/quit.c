/*
 * quit.c
 * nobody leaves the game by mistake: the key Escape and the cross of the
 * window ask first
 */

#include "game.h"
#include "language.h"
#include <ctype.h>

#define BOXX	3.6
#define BOXTOP	1.4
#define BOXLOW	-1.4
#define ANSWERX	1.7	/* Yes on the left, No on the right */
#define ANSWERY	-0.85

int quitAsked;		    /* the question is on the screen, nothing moves */
static int yes;

void askQuit(void)
{
    if (!quitAsked)
	yes = 0;
    quitAsked = 1;
}

/* the cross of the window, see xclose.c */

void updateQuit(void)
{
    if (closeClicked())
	askQuit();
}

static void answer(int leave)
{
    quitAsked = 0;
    if (!leave)
	return;
    goto1d();
    clearAll();
#ifdef SOUND
    exitSound();
    alutExit();
#endif
    exit(0);
}

void quitKey(int key)
{
    key = tolower(key);
    if ((key == 27) || (key == 'n'))
	answer(0);
    else if ((key == 'y') || (key == 'o') || (key == 's'))	/* yes, oui, si */
	answer(1);
    else if ((key == 13) || (key == ' '))
	answer(yes);
}

void quitArrow(int key)
{
    if ((key == GLUT_KEY_LEFT) || (key == GLUT_KEY_RIGHT))
	yes = !yes;
}

/* the mouse shows an answer, and a click takes it */

void quitPointer(float x, float y, int click)
{
    if ((fabs(y - ANSWERY - 0.13) > 0.45) || (fabs(fabs(x) - ANSWERX) > 1.1))
	return;
    yes = x < 0;
    if (click)
	answer(yes);
}

static void centered(float x, float y, float size, char * line)
{
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(size, size, 1);
    showTitle(0, line);
    glPopMatrix();
}

void showQuit(void)
{
    float x;
    int i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    showPanel(-BOXX, BOXX, BOXLOW, BOXTOP, lod);
    glColor3f(1, 1, 1);
    showTitle(0.75, T(quitask));
    if (mode == PLAYMODE)
	centered(0, 0.1, 0.7, T(quitlose));
    for (i = 0; i < 2; i++)
	{
	x = i ? ANSWERX : -ANSWERX;
	if (yes != i)
	    glColor3f(0.45, 0.17, 0);
	else
	    glColor3f(0.7, 0.33, 0.05);
	glRectf(x - 1.1, ANSWERY - 0.25, x + 1.1, ANSWERY + 0.5);
	if (yes != i)
	    glColor3f(1, 0.9, 0.1);
	else
	    glColor3f(1, 1, 1);
	centered(x, ANSWERY, 1, i ? T(quitno) : T(quityes));
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}
