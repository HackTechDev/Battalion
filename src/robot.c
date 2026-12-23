/*
 * robot.c
 * the army builds its own giant while the monster razes the city: razing the
 * yard, a building of shape SITESHAPE, is the only way to prevent it. The
 * robot is a MechaG whose field kind is ROBOT, with a pilot and its own arms
 */

#include "game.h"
#include "language.h"

#define FIRSTSITE   2	    /* the first city which has a yard */
#define WORKTOTAL   6000    /* 2 for each step, and one more for each star */
#define TELLTIME    300	    /* steps before the general speaks about it */
#define SITEBONUS   200
#define ROBOTSCORE  250
#define ROBOTFORCE  16
#define FISTRANGE   1.35
#define FIRETIME    225	    /* the count of a MechaG loses 5 at each step */
#define FISTTIME    110

static struct tree * site;
static int work, steps, told;
static float punch;	    /* drawn only: from 1 to 0 */

void placeRobot(int city)
{
    float r, a;
    int i, before = buildingsToDestroy;

    site = NULL;
    work = steps = told = 0;
    punch = 0;
    if (!generalHere() || (city < FIRSTSITE))
	return;
    for (r = 8; r < 19; r += 0.5)
	for (i = 0; i < 24; i++)
	    {
	    a = (i * 11 + 5) * TWOPI / 24;
	    if (freePlace(r * sin(a), r * cos(a), 1.1))
		{
		addScenery(r * sin(a), r * cos(a), 1, SITESHAPE);
		buildingsToDestroy = before;	/* nobody has to raze it */
		site = treelist->next;
		return;
		}
	    }
}

/* its tree is about to be freed */

void siteFalls(struct tree * t)
{
    if (t != site)
	return;
    site = NULL;
    if (work < WORKTOTAL)
	{
	Googelon.monsterScore += SITEBONUS;
	announce(T(sitedown));
	}
}

/* from 0 to 1; -1 = no yard */

float robotWork(void)
{
    return((site == NULL) ? -1 : (float) work / WORKTOTAL);
}

int sitePlace(float * x, float * z)
{
    if (site == NULL)
	return(0);
    *x = site->x;
    *z = site->z;
    return(1);
}

void addWork(int percent)
{
    work += percent * (WORKTOTAL / 100);
    if (work >= WORKTOTAL)
	work = WORKTOTAL - 1;
}

static void robotLeaves(void)
{
    struct tank * before = tanklist->next;
    float d = hypot(site->x, site->z);

    if (d < 0.1)
	d = 0.1;
    addNewTank(targets, site->x * (1 - 0.9 / d), site->z * (1 - 0.9 / d), MECHAG, tanklist, treelist, mainCounter, firingDelay, &Googelon);
    if (tanklist->next == before)
	return;
    makeSpecial(tanklist->next, ROBOT);
    generalSays(TEXT_robotready);
#ifdef SOUND
    doSoundAt(getFreeSource(), SIREN, AL_FALSE, site->x, 0, site->z);
#endif
}

/* one step */

void updateRobot(void)
{
    int stars = alertLevel();

    if (punch > 0)
	punch = (punch > 0.12) ? punch - 0.12 : 0;
    if ((site == NULL) || !site->intact || (work >= WORKTOTAL) || Googelon.monsterIsDead || (buildingsToDestroy <= 0))
	return;
    steps += 1;
    /* without electricity, or without a base, almost nobody works there */
    work += (!hasPower(site->x, site->z) || inRespite()) ? 1 : 2 + stars;
    if ((told == 0) && (steps >= TELLTIME))
	{
	told = 1;
	generalSays(TEXT_robotstart);
	}
    else if ((told == 1) && (work >= WORKTOTAL * 3 / 4))
	{
	told = 2;
	announce(T(robotsoon));
	}
    if (work >= WORKTOTAL)
	{
	work = WORKTOTAL;
	robotLeaves();
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void startRobot(struct tank * t)
{
    t->damage = ROBOTFORCE;
    t->finalR = 0.95;
    t->range = 5;
    t->minrange = 0;
    t->speed *= 1.1;
    t->count = FIRETIME;
}

/* its fists from near, two rockets from the shoulders otherwise */

void robotFires(struct tank * t, struct monsterInfo * m)
{
    float a = t->theta, side;
    int i;

    if (t->rad < FISTRANGE)
	{
	t->count = FISTTIME;
	punch = 1;
	takeRay(m, t, 6);
	addShake(t->x, t->z, 0.5);
#ifdef SOUND
	doSoundAt(getFreeSource(), SWIPE, AL_FALSE, t->x, 0, t->z);
#endif
	return;
	}
    t->count = FIRETIME;
    for (i = -1; i <= 1; i += 2)
	{
	side = 0.25 * i;
	addProjectile(t->x + side * cos(a), t->y + 0.45, t->z - side * sin(a), PROJROCKET, sin(a) * t->rad / 14,
		      ((m->height + m->bottom) * 0.5 - t->y - 0.45) / 14, cos(a) * t->rad / 14, accuracy * 0.5, NULL);
	projectFlight->next->strong = 1;
	}
#ifdef SOUND
    doSoundAt(getFreeSource(), HELOROCKET, AL_FALSE, t->x, 0, t->z);
#endif
}

void robotLost(void)
{
    Googelon.monsterScore += ROBOTSCORE;
    announce(T(robotdown));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing: the feet are at the height 0                            */

static float khaki[4] = {0.42, 0.46, 0.28, 1}, yellow[4] = {0.95, 0.72, 0.12, 1}, dark[4] = {0.17, 0.18, 0.2, 1};
static float glass[4] = {0.35, 0.85, 0.95, 1}, steel[4] = {0.55, 0.57, 0.6, 1}, skin[4] = {0.9, 0.7, 0.55, 1};

/* pieces: 0 to 7, those which are already there; it loses its arms */

static void robotPieces(int pieces, int damage, float walk, float fist)
{
    float leg = 0.09 * sin(walk);
    int i;

    for (i = -1; i <= 1; i += 2)
	{
	if (pieces < ((i < 0) ? 1 : 2))
	    break;
	makercube(0.14 * i, 0.04, 0.03 + i * leg, 0.09, 0.04, 0.14, dark);
	makercube(0.14 * i, 0.2, i * leg * 0.7, 0.06, 0.13, 0.07, khaki);
	makercube(0.14 * i, 0.3, i * leg * 0.5 + 0.03, 0.065, 0.04, 0.07, yellow);
	makercube(0.12 * i, 0.4, i * leg * 0.3, 0.06, 0.09, 0.07, khaki);
	}
    if (pieces >= 3)
	{
	makercube(0, 0.51, 0, 0.2, 0.05, 0.1, dark);
	makercube(0, 0.72, 0, 0.24, 0.18, 0.14, khaki);
	makercube(0, 0.6, 0.145, 0.16, 0.02, 0.01, yellow);
	makercube(0, 0.68, -0.18, 0.15, 0.13, 0.06, dark);
	}
    /* the pilot behind the glass */
    if (pieces >= 4)
	{
	makercube(0, 0.77, 0.15, 0.1, 0.09, 0.02, dark);
	makercube(0, 0.78, 0.165, 0.032, 0.035, 0.012, skin);
	makercube(0, 0.82, 0.165, 0.035, 0.014, 0.014, yellow);
	makercube(-0.07, 0.77, 0.172, 0.022, 0.075, 0.008, glass);
	makercube(0.07, 0.77, 0.172, 0.022, 0.075, 0.008, glass);
	}
    for (i = -1; i <= 1; i += 2)
	{
	float out = (i > 0) ? fist : 0;

	if ((pieces < ((i < 0) ? 5 : 6)) || (damage < ((i < 0) ? 5 : 10)))
	    continue;
	makercube(0.31 * i, 0.83, 0, 0.08, 0.08, 0.1, yellow);
	makercube(0.33 * i, 0.68, 0.02 + 0.1 * out, 0.045, 0.1, 0.05, dark);
	makercube(0.33 * i, 0.58 + 0.14 * out, 0.16 + 0.24 * out, 0.06, 0.06, 0.16, khaki);
	makercube(0.33 * i, 0.58 + 0.14 * out, 0.36 + 0.24 * out, 0.075, 0.075, 0.06, steel);
	makercube(0.27 * i, 0.97, -0.03, 0.05, 0.05, 0.12, dark);
	makercube(0.27 * i, 0.97, 0.1, 0.03, 0.03, 0.01, yellow);
	}
    if (pieces >= 7)
	{
	makercube(0, 0.95, 0, 0.08, 0.05, 0.08, steel);
	makercube(0, 0.96, 0.08, 0.06, 0.016, 0.01, glass);
	makercube(0.05, 1.07, -0.05, 0.006, 0.08, 0.006, dark);
	}
}

/* c: age of the wreck */

void drawRobot(struct tank * t, int c)
{
    glPushMatrix();
    glTranslatef(0, PLANEY, 0);
    if (c > 0)
	{
	glRotatef((c * 3 > 85) ? 85 : c * 3, -1, 0, 0.2);
	robotPieces(7, 1, 0, 0);
	}
    else
	robotPieces(7, t->damage, t->walking * 0.25, punch);
    glPopMatrix();
}

/* the gantry stays when the robot has gone */

void drawSite(int counter)
{
    static float ground[4] = {0.5, 0.48, 0.44, 1}, lamp[4] = {1, 0.35, 0.1, 1};
    int pieces = 1 + 6 * work / WORKTOTAL, i, busy = (site != NULL) && (work < WORKTOTAL);
    float hook = 0.4 * sin(counter * 0.04);

    makercube(0, 0.015, 0, 0.62, 0.015, 0.62, ground);
    for (i = 0; i < 6; i++)
	makercube(-0.5 + 0.2 * i, 0.033, 0.57, 0.05, 0.004, 0.03, (i % 2) ? dark : yellow);
    for (i = 0; i < 4; i++)
	makercube((i & 1) ? 0.55 : -0.55, 0.65, (i & 2) ? 0.3 : -0.45, 0.035, 0.65, 0.035, yellow);
    for (i = -1; i <= 1; i += 2)
	{
	makercube(0.55 * i, 1.3, -0.08, 0.04, 0.04, 0.42, yellow);
	makercube(0.55 * i, 0.65, -0.08, 0.02, 0.02, 0.38, steel);
	}
    makercube(0, 1.3, -0.45, 0.55, 0.03, 0.03, yellow);
    makercube(0, 1.36, -0.05, 0.6, 0.035, 0.05, steel);
    if (counter / 12 % 2)
	makercube(0.55, 1.42, 0.3, 0.035, 0.035, 0.035, lamp);
    if (!busy)
	return;
    makercube(hook, 1.27, -0.05, 0.05, 0.05, 0.06, dark);
    makercube(hook, 1.15, -0.05, 0.006, 0.1, 0.006, dark);
    glPushMatrix();
    glTranslatef(0, 0.03, -0.08);
    robotPieces(pieces, 99, 0, 0);
    glPopMatrix();
    /* sparks of the welders */
    if (counter % 9 < 4)
	{
	static float spark[4] = {1, 1, 0.75, 1};
	int n = counter / 9;

	makercube((n % 2) ? 0.27 : -0.25, 0.25 + 0.12 * (n % 5), 0.1, 0.02, 0.02, 0.02, spark);
	}
}
