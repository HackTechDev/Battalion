/*
 * trek.c
 * one of the modes of modes.c, the expedition: cities drawn at random, one
 * life, and after each of them two roads which do not give the same things
 */

#include "game.h"
#include "language.h"

#define LEGS	    7	    /* cities to raze */
#define LEGPLACE    55	    /* the record, see modes.c */
#define SCOREPLACE  56

static int done, visited, record;
static struct { int city, gift, mod; } offers[2];

int trekking(void)
{
    return((specialGame == GAMETREK) && (mode == PLAYMODE));
}

/* a city where the player has not been yet, different from this one */

static int drawCity(int except)
{
    int city, i;

    city = rand() % maxLevels;
    for (i = 0; (i < maxLevels) && (((visited >> city) & 1) || (city == except)); i++)
	city = (city + 1) % maxLevels;
    return(city);
}

/* a new game: the city where it begins */

int startTrek(void)
{
    int city;

    done = visited = record = 0;
    startGene();
    city = drawCity(-1);
    visited = 1 << city;
    return(city);
}

int trekDone(void)
{
    return(done);
}

int trekLegs(void)
{
    return(LEGS);
}

/* the city is razed; returns 0 when it was the last one */

int trekGoesOn(void)
{
    int i, j;

    done += 1;
    if (done >= LEGS)
	{
	endTrek();
	return(0);
	}
    for (i = 0; i < 2; i++)
	{
	offers[i].city = drawCity(i ? offers[0].city : -1);
	offers[i].gift = rand() % NUMUPGRADES;
	for (j = 0; (j < NUMUPGRADES) && (upgrades[offers[i].gift] >= MAXUPGRADE); j++)
	    offers[i].gift = (offers[i].gift + 1) % NUMUPGRADES;
	/* the strange rules are on the guarded road only */
	offers[i].mod = !i ? 0 : (rand() % 3 == 0) ? 0 : (rand() % 2) ? 1 << LOWGRAVITY : 1 << GIANTARMY;
	}
    return(1);
}

int trekCity(int which)
{
    return(offers[which != 0].city);
}

/* what a road gives, on the map */

char * trekReward(int which)
{
    static char line[80];

    snprintf(line, sizeof(line), "+%d %s%s%s", (which ? 2 : 1) + geneGift(), texts[TEXT_upgrade_energy + offers[which].gift][language],
	     offers[which].mod ? ", " : "", offers[which].mod ? modNames(offers[which].mod) : "");
    return(line);
}

/* the player has chosen; before the city is loaded */

void trekLeaves(int which)
{
    int i;

    for (i = 0; i < (which ? 2 : 1) + geneGift(); i++)
	if (upgrades[offers[which].gift] < MAXUPGRADE)
	    {
	    upgrades[offers[which].gift] += 1;
	    if (offers[which].gift == UPENERGY)
		Googelon.energyRemaining += UPGRADEENERGY;
	    }
    modGame = offers[which].mod;
    visited |= 1 << offers[which].city;
    /* there is no other improvement */
    choicesLeft = 0;
}

int trekBest(void)
{
    return(bestTime(LEGPLACE));
}

int trekBestScore(void)
{
    return(bestTime(SCOREPLACE));
}

int trekRecord(void)
{
    return(record);
}

/* the player is dead, or has razed the last city */

void endTrek(void)
{
    int best = trekBest(), score = Googelon.monsterScore;

    record = (done > best) || ((done == best) && (score > trekBestScore()));
    if (record && !replaying())
	{
	writeTime(LEGPLACE, done);
	writeTime(SCOREPLACE, score);
	}
    bringGene(done);
}
