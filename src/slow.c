/*
 * slow.c
 * slow motion when a boss dies or when the player brings a big tower down,
 * while the camera comes nearer. Only the time between two steps changes
 */

#include "game.h"

#define SLOWNESS    2.2	    /* a step lasts so many times longer */
#define BOSSSTEPS   46	    /* length, in steps: its wreck explodes after 40 */
#define TOWERSTEPS  18
#define TOWERREST   1500    /* steps between two towers: it must stay rare */
#define FADE	    8
#define ZOOM	    3.2

int slowMotion = 1;	    /* a setting */

static int left, length, rest;
static float placeX, placeZ;	/* relative to the ground */
static int bossThere;
static float bossX, bossZ;

void resetSlow(void)
{
    left = bossThere = 0;
    rest = 250;
}

int slowLeft(void)
{
    return(left);
}

static void start(float x, float z, int steps)
{
    if (!slowMotion || (mode != PLAYMODE) || editing)
	return;
    left = length = steps;
    placeX = x;
    placeZ = z;
}

/* what happens there is worth a look */

void slowScene(float x, float z, int steps)
{
    if (!twoHumans())
	start(x - globalxshift, z - globalzshift, steps);
}

/* a tower falls: relative to the monster */

void slowTower(float x, float z)
{
    if ((rest > 0) || (left > 0) || twoHumans() || (hypot(x, z) > 5))
	return;
    rest = TOWERREST;
    start(x - globalxshift, z - globalzshift, TOWERSTEPS);
}

void updateSlow(void)
{
    struct tank * t;
    int found = 0;

    if (left > 0)
	left -= 1;
    if (rest > 0)
	rest -= 1;
    for (t = tanklist->next; t != NULL; t = t->next)
	if (t->strength > 0)
	    {
	    found = 1;
	    bossX = t->x - globalxshift;
	    bossZ = t->z - globalzshift;
	    }
    if (bossThere && !found && !Googelon.monsterIsDead)
	start(bossX, bossZ, BOSSSTEPS);
    bossThere = found;
}

/* from 0 to 1: it comes and goes smoothly */

static float strength(float still)
{
    float now = left - still, after = (length - now) / FADE, before = now / FADE;

    if ((left == 0) || (mode != PLAYMODE))
	return(0);
    if (before < after)
	after = before;
    after = (after < 0) ? 0 : (after > 1) ? 1 : after;
    return(after * after * (3 - 2 * after));
}

/* how many times longer the current step is */

float slowness(void)
{
    return(((left > 0) && (mode == PLAYMODE) && !paused) ? 1 + (SLOWNESS - 1) * strength(0) : 1);
}

/* the camera, before and after its rotation */

float slowZoom(float still)
{
    return(ZOOM * strength(still));
}

void centerSlow(float still)
{
    float part = 0.6 * strength(still), x = placeX + globalxshift + scrollX, z = placeZ + globalzshift + scrollZ, d = hypot(x, z);

    if (part == 0)
	return;
    if (d > 4)	    /* the player must stay on the screen */
	part *= 4 / d;
    glTranslatef(-x * part, 0, -z * part);
}
