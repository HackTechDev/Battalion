/*
 * missions.c
 * once in each city, a surprise: a small mission which gives points and
 * energy, and costs nothing when it is missed
 */

#include "game.h"
#include "language.h"

#define EARLIEST    500	    /* steps before it is given */
#define LATEST	    1500
#define REWARD	    1000
#define REWARDENERGY 30
#define PREYS	    6
#define COWS	    3
#define COMBO	    3

enum { NOMISSION, TRAINMISSION, SPAREMISSION, HUNTMISSION, COWMISSION, COMBOMISSION, NUMMISSIONS };

/* in seconds; 0 without any limit */

static const int seconds[NUMMISSIONS] = {0, 90, 0, 60, 75, 60};

static int mission;	    /* the current one */
static int left;	    /* steps before it is too late */
static int next;	    /* steps before it is given */
static int start;	    /* the counter at its beginning */
static int spared;	    /* number of the building */
static int done;	    /* -1 = missed, 1 = won: for the tests */
static unsigned int randomState = 1, seed;

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

/* when the program starts */

void seedMissions(unsigned int value)
{
    seed = value;
}

unsigned int missionSeed(void)
{
    return(seed);
}

/* at the beginning of a city */

void planMission(int city)
{
    randomState = 999 + 23 * city + (dailyGame ? 0 : seed++);
    dice(2);
    mission = NOMISSION;
    done = 0;
    next = EARLIEST + dice(LATEST - EARLIEST);
}

int currentMission(void)
{
    return(mission);
}

int missionDone(void)
{
    return(done);
}

static int preys(void)
{
    return(killtanks + killmtanks + killlaunchers + killhelos + killfighters +
	   killplanes + killCHHs + killheros + killmechags);
}

static struct tree * sparedTree(void)
{
    struct tree * t;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->number == spared) && (t->type == 1) && t->intact)
	    return(t);
    return(NULL);
}

/* one of the strong buildings, or else any of them */

static int chooseSpared(void)
{
    struct tree * t, * best = NULL;
    int most = -1, value;

    for (t = treelist->next; t != NULL; t = t->next)
	{
	if ((t->type != 1) || !t->intact || (t->wounds > 0) || (t->treeshape == BASESHAPE) || isDefense(t) || isBridge(t))
	    continue;
	value = 10 * buildingStrength(t->treeshape) + dice(10) + ((t->treeshape == TEMPLESHAPE) ? 100 : 0);
	if (value > most)
	    {
	    most = value;
	    best = t;
	    }
	}
    if (best == NULL)
	return(0);
    spared = best->number;
    return(1);
}

void giveMission(int which)
{
    if ((which == TRAINMISSION) && (railwayPlace() > 1e5))
	which = HUNTMISSION;
    if ((which == COWMISSION) && (countCows() < COWS))
	which = COMBOMISSION;
    if ((which == SPAREMISSION) && ((buildingsToDestroy < 10) || !chooseSpared()))
	which = HUNTMISSION;

    mission = which;
    next = 0;		    /* only one in each city */
    left = seconds[which] * 1000 / STEPTIME;
    start = (which == TRAINMISSION) ? cityStat(STATTRAINS) : (which == HUNTMISSION) ? preys() :
	    (which == COWMISSION) ? cowsEaten() : 0;
    announce(T(mission));
#ifdef SOUND
    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
}

static void end(int won)
{
    mission = NOMISSION;
    done = won ? 1 : -1;
    announce(won ? T(missionwon) : T(missionlost));
    if (!won)
	return;
    Googelon.monsterScore += REWARD;
    Googelon.energyRemaining += REWARDENERGY;
    if (Googelon.energyRemaining > maxEnergy())
	Googelon.energyRemaining = maxEnergy();
}

/* how much is done, and how much must be done */

static int progress(int * goal)
{
    switch (mission)
	{
	case TRAINMISSION:  *goal = 1;
			    return(cityStat(STATTRAINS) - start);
	case HUNTMISSION:   *goal = PREYS;
			    return(preys() - start);
	case COWMISSION:    *goal = COWS;
			    return(cowsEaten() - start);
	case COMBOMISSION:  *goal = COMBO;
			    return(comboFactor());
	}
    /* the building must be the last one */
    *goal = 1;
    return((sparedTree() != NULL) && (buildingsToDestroy <= 1));
}

void updateMission(void)
{
    int goal;

    if ((mode != PLAYMODE) || challengeGame || defendGame || arenaGame || ownGame || specialGame || (duoGame == DUEL) || Googelon.monsterIsDead)
	{
	mission = NOMISSION;
	return;
	}

    if ((next > 0) && (levelStartCount == 0) && (--next == 0) && (buildingsToDestroy > 5))
	giveMission(1 + dice(NUMMISSIONS - 1));
    if (mission == NOMISSION)
	return;

    if (progress(&goal) >= goal)
	end(1);
    else if ((mission == SPAREMISSION) && (sparedTree() == NULL))
	end(0);
    else if ((seconds[mission] > 0) && (--left <= 0))
	end(0);
}

/* what is written on the screen, or NULL */

char * missionText(void)
{
    static char line[80];
    char part[40];
    int goal, now;

    if (mission == NOMISSION)
	return(NULL);
    now = progress(&goal);
    snprintf(line, sizeof(line), "%s", texts[TEXT_mission_train + mission - 1][language]);
    if (goal > 1)
	{
	snprintf(part, sizeof(part), " %d/%d", now, goal);
	strcat(line, part);
	}
    if (seconds[mission] > 0)
	{
	snprintf(part, sizeof(part), " %d:%02d", left / 25 / 60, left / 25 % 60);
	strcat(line, part);
	}
    return(line);
}

/* an arrow above the building to spare */

void drawMission(float still)
{
    static float gold[4] = {1, 0.8, 0.1, 1};
    struct tree * t;
    float y;
    int i;

    if ((mission != SPAREMISSION) || ((t = sparedTree()) == NULL) || (fabs(t->x) > PLANESIZE) || (fabs(t->z) > PLANESIZE))
	return;
    y = t->height + 0.35 + 0.1 * sin((mainCounter + still) * 0.2);
    glPushMatrix();
    glTranslatef(t->x + scrollX, y, t->z + scrollZ);
    glRotatef((mainCounter + still) * 4, 0, 1, 0);
    makercube(0, 0.4, 0, 0.05, 0.15, 0.05, gold);
    for (i = 0; i < 4; i++)
	makercube(0, 0.06 + 0.05 * i, 0, 0.03 + 0.035 * i, 0.025, 0.03 + 0.035 * i, gold);
    glPopMatrix();
}
