/*
 * pause.c
 * the menu of the pause: go on, begin the city again, the options, the keys,
 * or the main menu
 */

#include "game.h"
#include "language.h"

#define MENUTOP	    0.95	/* the first line */
#define MENUSTEP    0.75

enum choice { GOON, AGAIN, OPTIONS, KEYS, LEAVE, NUMCHOICES };

static int line, sure;	    /* sure: the next one begins the city again */

int pauseMenu(void)
{
    int open = (mode == PLAYMODE) && paused && !quitAsked && !photoMode && !editing && !replaying() && !onHold() &&
	!showSettings && !showControls;

    if (!paused)
	line = sure = 0;
    return(open);
}

/* does the campaign know the beginning of this city? */

static int onlyCity(void)
{
    return(isSaved() || (!survivalGame && !specialGame && !warGame && (currentLevel == startCity)));
}

/* the end of the game is recorded first, as when the player leaves it */

static void beginAgain(void)
{
    int whole = !isSaved(), monster = warGame ? warFirst() : Googelon.monster;

    if (whole)
	saveScoreAtExit();
    keycontrol = paused = 0;
    forgetKeys();
    mode = DEMOMODE;
    runStep();
    if (!whole)
	{
	continueAgain();
	return;
	}
    mode = PLAYMODE;
    Googelon.monster = monster;
    setPlayConditions();
}

static void take(int which)
{
    if ((which == AGAIN) && !sure)
	{
	sure = 1;
	return;
	}
    sure = 0;
    switch (which)
	{
	case GOON:	paused = 0;
			break;
	case AGAIN:	beginAgain();
			break;
	case OPTIONS:	showSettings = 1;
			break;
	case KEYS:	showControls = 1;
			controlsWaiting = 0;
			break;
	case LEAVE:	askQuit();
			break;
	}
}

/* returns 0 if the key is not for the menu */

int pauseKey(int key)
{
    if (!pauseMenu() || ((key != 13) && (key != ' ')))
	return(0);
    take(line);
    return(1);
}

int pauseArrow(int key)
{
    if (!pauseMenu())
	return(0);
    if ((key == GLUT_KEY_UP) || (key == GLUT_KEY_DOWN))
	{
	line = (line + ((key == GLUT_KEY_UP) ? NUMCHOICES - 1 : 1)) % NUMCHOICES;
	sure = 0;
	}
    return(1);
}

/* the mouse shows a line, and a click takes it */

int pausePointer(float x, float y, int click)
{
    int i = floor((MENUTOP + 0.5 - y) / MENUSTEP);

    if (!pauseMenu())
	return(0);
    if ((fabs(x) > 3.6) || (i < 0) || (i >= NUMCHOICES))
	return(1);
    if (i != line)
	sure = 0;
    line = i;
    if (click)
	take(i);
    return(1);
}

void showPause(void)
{
    char * text;
    int i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    showPanel(-3.8, 3.8, MENUTOP - MENUSTEP * NUMCHOICES + 0.2, 2.5, lod);
    glColor3f(1, 1, 1);
    showTitle(1.8, T(pausetitle));
    for (i = 0; i < NUMCHOICES; i++)
	{
	if (i == line)
	    {
	    glColor3f(0.45, 0.17, 0);
	    glRectf(-3.6, MENUTOP - MENUSTEP * i - 0.2, 3.6, MENUTOP - MENUSTEP * i + 0.46);
	    glColor3f(1, 0.9, 0.1);
	    }
	else
	    glColor3f(1, 1, 1);
	text = texts[TEXT_pause_goon + i][language];
	if (i == AGAIN)
	    text = sure ? T(pausesure) : onlyCity() ? text : T(pausewhole);
	showTitle(MENUTOP - MENUSTEP * i, text);
	}
    glColor3f(1, 1, 1);
    glPopAttrib();
}
