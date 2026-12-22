/*
 * tutorial.c
 * advice on the screen during the first games: each one stays until the
 * player follows it, or long enough to be read
 */

#include "game.h"

int tutorial = 1;	    /* a setting: 0 when everything has been learnt */

#define HINTTIME    300	    /* steps before giving up an advice */
#define HINTREST    30	    /* steps between two of them */
#define HINTREAD    50	    /* steps to read those which ask for nothing */

static int hint;	    /* see enum hint */
static int hintTime;	    /* steps since it is shown; < 0: before it is */
static int startMoves, startHeading, startVehicles;

static void nextHint(int next)
{
    hint = next;
    hintTime = -HINTREST;
}

void startTutorial(void)
{
    nextHint(HINTMOVE);
}

static int vehiclesDestroyed(void)
{
    return(killtanks + killmtanks + killhelos + killlaunchers + killplanes + killfighters);
}

/* has the player done what the current advice says? */

static int followed(void)
{
    switch (hint)
	{
	case HINTMOVE:	    return(Googelon.moveCount > startMoves + 8);
	case HINTTURN:	    return(abs((int) Googelon.headHorzRotate - startHeading) > 250);
	case HINTFIRE:	    return(Googelon.beamOn && (hintTime > 15));
	case HINTSTRIKE:    return(strikeAngle(0, 1) > 0);
	case HINTGRAB:	    return(holding());
	case HINTVEHICLES:  return((hintTime > HINTREAD) && (vehiclesDestroyed() > startVehicles));
	case HINTPOWER:	    return(powerGauge() < FULLPOWER);
	}
    return(hintTime > 3 * HINTREAD);
}

/* one step of the simulation */

void updateTutorial(void)
{
    if (!tutorial || defendGame || (duoGame != ONEPLAYER) || (mode != PLAYMODE) || Googelon.monsterIsDead ||
	(levelStartCount > 0) || (levelEndCount > 0) || (bossCount > 0))
	return;

    hintTime += 1;
    if (hintTime < 0)
	return;

    if (hintTime == 0)
	{
	/* this one waits for its time */
	if ((hint == HINTPOWER) && (powerGauge() < FULLPOWER))
	    {
	    hintTime = -1;
	    return;
	    }
	startMoves = Googelon.moveCount;
	startHeading = (int) Googelon.headHorzRotate;
	startVehicles = vehiclesDestroyed();
	return;
	}

    if (!followed() && (hintTime < HINTTIME))
	return;

    if (hint + 1 < NUMHINTS)
	nextHint(hint + 1);
    else
	{
	tutorial = 0;
	saveSettings();
	}
}

/* the advice to show, or -1 */

int currentHint(void)
{
    if (!tutorial || defendGame || (duoGame != ONEPLAYER) || (mode != PLAYMODE) || (hintTime < 0) || Googelon.monsterIsDead ||
	(levelStartCount > 0) || (levelEndCount > 0) || (bossCount > 0) || (choicesLeft > 0))
	return(-1);
    return(hint);
}
