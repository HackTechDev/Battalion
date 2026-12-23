/*
 * quit.c
 * nobody leaves the game by mistake: the key Escape and the cross of the
 * window ask first. From a game, they also lead back to the menu
 */

#include "game.h"
#include "language.h"
#include <ctype.h>

#define BOXTOP	1.4
#define BOXLOW	-1.4
#define ANSWERY	-0.85	    /* line of the answers, side by side */
#define HALFWIDTH   1.45    /* of an answer, */
#define ANSWERSTEP  3.1	    /* and from one to the next */

enum answer { TOMENU, LEAVE, STAY };

int quitAsked;		    /* the question is on the screen, nothing moves */
static int chosen;
static int answers[3], count;	/* those which are offered now */

void askQuit(void)
{
    if (quitAsked)
	return;
    count = 0;
    if ((mode == PLAYMODE) && !editing)
	answers[count++] = TOMENU;
#ifndef __EMSCRIPTEN__
    /* a page cannot close itself */
    answers[count++] = LEAVE;
#endif
    if (count == 0)
	return;
    chosen = count;
    answers[count++] = STAY;
    quitAsked = 1;
}

/* the cross of the window, see xclose.c */

void updateQuit(void)
{
    if (closeClicked())
	askQuit();
}

/* the game stops, and the menu comes back */

static void backToMenu(void)
{
    if (replaying())
	{
	endReplay();
	return;
	}
    endPhoto();
    saveScoreAtExit();
    keycontrol = paused = 0;
    forgetKeys();
    forgetChoice();
    mode = DEMOMODE;
    view = OMNISCIENTVIEW;
    showOptions = 1;
    runStep();		/* the end of what is recorded, before anything changes */
    setPlayConditions();
}

static void answer(int which)
{
    int i;

    for (i = 0; (i < count) && (answers[i] != which); i++)
	;
    if (i == count)
	return;
    quitAsked = 0;
    if (which == TOMENU)
	backToMenu();
    if (which != LEAVE)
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
    if ((key == 27) || (key == 'n') || (key == 'c'))
	answer(STAY);
    else if (key == 'm')
	answer(TOMENU);
    else if ((key == 'y') || (key == 'o') || (key == 's') || (key == 'q'))	/* yes, oui, si */
	answer(LEAVE);
    else if ((key == 13) || (key == ' '))
	answer(answers[chosen]);
}

void quitArrow(int key)
{
    if (key == GLUT_KEY_LEFT)
	chosen = (chosen + count - 1) % count;
    else if (key == GLUT_KEY_RIGHT)
	chosen = (chosen + 1) % count;
}

static float answerPlace(int i)
{
    return(ANSWERSTEP * (i - 0.5 * (count - 1)));
}

/* the mouse shows an answer, and a click takes it */

void quitPointer(float x, float y, int click)
{
    int i;

    for (i = 0; i < count; i++)
	if ((fabs(y - ANSWERY - 0.13) < 0.45) && (fabs(x - answerPlace(i)) < HALFWIDTH))
	    {
	    chosen = i;
	    if (click)
		answer(answers[i]);
	    return;
	    }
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
    static const int names[3] = {TEXT_quitmenu, TEXT_quitleave, TEXT_quitstay};
    float x, half = answerPlace(count - 1) + HALFWIDTH + 0.25;
    int i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    if (half < 3.6)
	half = 3.6;
    showPanel(-half, half, BOXLOW, BOXTOP, lod);
    glColor3f(1, 1, 1);
    centered(0, 0.75, 1, (answers[0] == TOMENU) ? T(quitgame) : T(quitask));
    if (answers[0] == TOMENU)
	centered(0, 0.1, 0.7, replaying() ? T(quitfilm) : isSaved() ? T(quitkeep) : T(quitlose));
    for (i = 0; i < count; i++)
	{
	x = answerPlace(i);
	if (i == chosen)
	    glColor3f(0.45, 0.17, 0);
	else
	    glColor3f(0.7, 0.33, 0.05);
	glRectf(x - HALFWIDTH, ANSWERY - 0.25, x + HALFWIDTH, ANSWERY + 0.5);
	if (i == chosen)
	    glColor3f(1, 0.9, 0.1);
	else
	    glColor3f(1, 1, 1);
	centered(x, ANSWERY, 0.95, texts[names[answers[i]]][language]);
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}
