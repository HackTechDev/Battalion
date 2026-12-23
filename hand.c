/*
 * hand.c
 * a helping hand: after several defeats in the same city of the campaign,
 * the game offers to make it easier. The player may refuse
 */

#include "game.h"
#include "language.h"

#define PATIENCE    3	    /* defeats in a row before the offer */
#define HANDWOUND   0.65    /* part of the damage which is left */
#define HANDARRIVAL 1.35    /* more time between two vehicles */

int failedCity, defeats;   /* settings: the last defeats, all in this city */
int offering;		    /* the question is on the screen */
int helping;		    /* the player has accepted, for this city */

static int answer;	    /* the selected line: 0 = yes */

static int counted(void)
{
    return((mode == PLAYMODE) && (gameMode == GAMECAMPAIGN) && (duoGame != DUEL) && !editing);
}

/* the monster is dead */

void noteFailure(void)
{
    if (!counted())
	return;
    defeats = (failedCity == currentLevel) ? defeats + 1 : 1;
    if (defeats > 99)
	defeats = 99;
    failedCity = currentLevel;
    saveSettings();
}

void noteSuccess(void)
{
    if (!counted() || (failedCity != currentLevel) || (defeats == 0))
	return;
    defeats = 0;
    saveSettings();
}

/* at the beginning of a city */

void planHand(int city)
{
    helping = 0;
    answer = 0;
    offering = counted() && (city == failedCity) && (defeats >= PATIENCE);
}

void moveHand(void)
{
    answer = !answer;
}

/* 0 = yes, 1 = no: then it is not asked again before other defeats */

void takeHand(int which)
{
    recordCall(CALLHAND, which, 0, 0);
    if ((which != 0) && (which != 1))
	return;
    offering = 0;
    helping = (which == 0);
    if (helping)
	announce(T(handgiven));
    else
	{
	defeats = 0;
	saveSettings();
	}
}

void takeSelectedHand(void)
{
    takeHand(answer);
}

float handWound(struct monsterInfo * m)
{
    return((helping && ((m == &Googelon) || m->human)) ? HANDWOUND : 1);
}

float handArrival(void)
{
    return((helping && (mode == PLAYMODE)) ? HANDARRIVAL : 1);
}

void showHand(void)
{
    char line[80];
    int i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    showPanel(-5, 5, -2.6, 2.6, lod);
    glColor3f(1, 1, 1);
    snprintf(line, sizeof(line), T(handtitle), defeats);
    showTitle(1.8, line);
    showTitle(1.1, T(handquestion));
    for (i = 0; i < 2; i++)
	{
	if (i == answer)
	    glColor3f(1, 0.9, 0.1);
	else
	    glColor3f(1, 1, 1);
	snprintf(line, sizeof(line), "%d %s", i + 1, i ? T(handno) : T(handyes));
	showTitle(0.1 - 0.7 * i, line);
	}
    glColor3f(1, 1, 1);
    showSmall(-4.2, -1.5, T(handrule));
    showSmall(-4.2, -2, T(handmedal));
    glPopAttrib();
}
