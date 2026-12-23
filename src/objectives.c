/*
 * objectives.c
 * secondary objectives of each city of a campaign, and medals
 */

#include "game.h"

#define MINTIME	    120	    /* seconds */
#define BUILDINGTIME 2	    /* seconds for each building of a big city */

int medals[MAXMEDALS];	    /* the best one of each city, see enum medal */
int cityMedal;		    /* the one of the city just destroyed */

static int limit;	    /* steps to raze the city */
static int spent;	    /* steps since its beginning */
static int unhurt;	    /* the energy never fell below the half */

/* called when a city is loaded */

void startObjectives(int buildings)
{
    int seconds = BUILDINGTIME * buildings;

    if (seconds < MINTIME)
	seconds = MINTIME;

    limit = seconds * 1000 / STEPTIME;
    spent = 0;
    unhurt = 1;
    cityMedal = NOMEDAL;
}

static int watched(void)
{
    return((mode == PLAYMODE) && !survivalGame && !challengeGame && !defendGame && !ownGame && !duoGame && !modGame && !specialGame);
}

/* one step; the boss does not count */

void updateObjectives(void)
{
    if (!watched() || (buildingsToDestroy <= 0))
	return;

    spent += 1;
    if (Googelon.energyRemaining < maxEnergy() / 2)
	unhurt = 0;
}

/* seconds left, 0 if it is too late or does not matter */

int timeLeft(void)
{
    if (challengeGame)
	return(challengeTime());
    if (hiding())
	return(0);
    if (defendGame && (mode == PLAYMODE))
	return(defendTime());
    if (scenarioTime() > 0)
	return(scenarioTime());
    if (!watched() || (spent >= limit) || (buildingsToDestroy <= 0))
	return(0);
    return((limit - spent) * STEPTIME / 1000 + 1);
}

int stillUnhurt(void)
{
    return(watched() && unhurt);
}

/* the city is destroyed */

void winMedal(void)
{
    if (!watched())
	return;

    cityMedal = BRONZE + (spent < limit) + unhurt;
    if (helping && (cityMedal == GOLD))
	cityMedal = SILVER;

    if (!dailyGame && !ownGame && (currentLevel < MAXMEDALS) && (cityMedal > medals[currentLevel]))
	{
	medals[currentLevel] = cityMedal;
	saveSettings();
	}
}

int medalPoints(void)
{
    return((cityMedal == GOLD) ? 1000 : (cityMedal == SILVER) ? 500 : 0);
}
