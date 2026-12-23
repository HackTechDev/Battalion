/*
 * evolution.c
 * the player's monster becomes stronger between two cities
 */

#include "game.h"

int upgrades[NUMUPGRADES];  /* level of each improvement, from 0 to MAXUPGRADE */
int choicesLeft;	    /* improvements to choose before going on */
int upgradeLine;	    /* the selected one */

static int allMaxed(void)
{
    int i;

    for (i = 0; i < NUMUPGRADES; i++)
	if (upgrades[i] < MAXUPGRADE)
	    return(0);
    return(1);
}

/* a new game; who starts in a later city chooses what would have been */
/* earned in the previous ones                                         */

void resetUpgrades(int choices)
{
    memset(upgrades, 0, sizeof(upgrades));
    choicesLeft = choices;
    upgradeLine = 0;
}

void earnUpgrade(void)
{
    if (!allMaxed())
	choicesLeft += 1;
}

void moveUpgrade(int change)
{
    upgradeLine = (upgradeLine + change + NUMUPGRADES) % NUMUPGRADES;
}

void chooseUpgrade(int which)
{
    recordCall(CALLUPGRADE, which, 0, 0);
    if (warGame)
	{
	if ((which >= 0) && (which < NUMUPGRADES) && (research[which] < MAXUPGRADE))
	    {
	    research[which] += 1;
	    choicesLeft = 0;
#ifdef SOUND
	    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
	    }
	return;
	}
    if ((which < 0) || (which >= NUMUPGRADES) || (upgrades[which] >= MAXUPGRADE))
	return;

    upgrades[which] += 1;
    if (which == UPENERGY)
	Googelon.energyRemaining += UPGRADEENERGY;

    choicesLeft -= 1;
    if (allMaxed())
	choicesLeft = 0;

#ifdef SOUND
    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* what the improvements change                                     */

float maxEnergy(void)
{
    if (isWeak())
	return(weakEnergy());
    return(MAXLIFE + UPGRADEENERGY * upgrades[UPENERGY]);
}

float upgradeSpeed(void)
{
    return(1 + 0.12 * upgrades[UPSPEED]);
}

float upgradeRange(void)
{
    return(1 + 0.2 * upgrades[UPRANGE]);
}

float upgradeGauge(void)
{
    return(1 + 0.35 * upgrades[UPGAUGE]);
}

/* length of a beam: it stops on the ground, or at the end of its range */

float beamLength(int vert, struct monsterInfo * m)
{
    float range = monsterTuning(m->monster)->beam * ((m == &Googelon) ? upgradeRange() : 1) * mutantRange(m);
    float slope = sin(vert * BIG_DEG_TO_RAD);

    if (slope * range > 1.2)
	return(1.2 / slope);
    return(range);
}
