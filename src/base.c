/*
 * base.c
 * the military base of each city: most of the reinforcements come out of it.
 * It does not have to be destroyed, but its fall gives some respite, then
 * fewer enemies until the end of the city
 */

#include "game.h"
#include "language.h"

#define NEARBASE    7	    /* distance from the center of the city */
#define FARBASE	    19
#define BASEROOM    1.5	    /* around it */
#define RESPITE	    750	    /* steps without any arrival */
#define LONGER	    1.5	    /* then time between two of them */
#define BASEBONUS   250	    /* points, with those of a building */
#define BASESHARE   70	    /* percentage of the vehicles which come from it */

static struct tree * base;  /* NULL = razed, or none */
static int fallen, respite;

/* is nothing built here? */

int freePlace(float x, float z, float room)
{
    struct tree * t;
    int i;

    if ((fabs(z - globalzshift - railwayPlace()) < room) || onRunway(x, z, room - 0.4))
	return(0);
    for (t = treelist->next; t != NULL; t = t->next)
	if ((fabs(t->x - x) < room) && (fabs(t->z - z) < room))
	    return(0);
    for (i = 0; (roadSystem != NULL) && (roadSystem[i].type != NULLROAD); i++)
	if ((fabs(roadSystem[i].x + globalxshift - x) < room - 0.4) && (fabs(roadSystem[i].y + globalzshift - z) < room - 0.4))
	    return(0);
    return(1);
}

/* at the beginning of a city, on the first free place found in circles */
/* around its center: always the same for a city                          */

void placeBase(void)
{
    float r, a;
    int i, before = buildingsToDestroy;

    base = NULL;
    fallen = respite = 0;
    if (editing || arenaGame || (specialGame && withoutArmy()))
	return;

    for (r = NEARBASE; r < FARBASE; r += 0.5)
	for (i = 0; i < 24; i++)
	    {
	    a = (i * 7 + 3) * TWOPI / 24;
	    if (freePlace(r * sin(a), r * cos(a), BASEROOM))
		{
		addScenery(r * sin(a), r * cos(a), 1, BASESHAPE);
		/* the city can be won without it */
		buildingsToDestroy = before;
		base = treelist->next;
		return;
		}
	    }
}

/* its tree is about to be freed */

void baseFalls(struct tree * t)
{
    if (t != base)
	return;

    base = NULL;
    fallen = 1;
    respite = RESPITE;
    if (mode == PLAYMODE)
	{
	Googelon.monsterScore += BASEBONUS;
	announce(T(basefallen));
	}
}

/* returns 0 if there is none any more */

int basePlace(float * x, float * z)
{
    if (base == NULL)
	return(0);
    *x = base->x;
    *z = base->z;
    return(1);
}

void updateBase(void)
{
    if (respite > 0)
	respite -= 1;
}

int inRespite(void)
{
    return(respite > 0);
}

float baseArrival(void)
{
    return(fallen ? LONGER : 1);
}

/* a new vehicle: most of them leave the base, towards the player */

void leaveBase(struct tank * t)
{
    float d;

    if ((base == NULL) || ((rand() % 100) >= BASESHARE) ||
	((t->type != TANK) && (t->type != LAUNCHER) && (t->type != MASERTANK) && (t->type != HELO)))
	return;

    d = hypot(base->x, base->z);
    if ((d < 4) || (d > 2.5 * PLANESIZE))
	return;
    t->x = base->x * (1 - 1.1 / d) + randy(0.3);
    t->z = base->z * (1 - 1.1 / d) + randy(0.3);
    t->rad = hypot(t->x, t->z);
    t->theta = computeAngle(t->z, 0, t->x, 0);
}

/* a bunker, two hangars, a watchtower, and a radar which turns */

void drawBase(int counter, int detail)
{
    static float khaki[4] = {0.36, 0.4, 0.24, 1}, dark[4] = {0.22, 0.25, 0.16, 1};
    static float concrete[4] = {0.6, 0.6, 0.56, 1}, red[4] = {0.85, 0.15, 0.1, 1};
    static float black[4] = {0.05, 0.05, 0.05, 1};
    int i;

    makercube(0, 0.012, 0, 0.72, 0.01, 0.72, concrete);
    makercube(-0.3, 0.17, -0.25, 0.3, 0.16, 0.34, khaki);
    makercube(-0.3, 0.35, -0.25, 0.22, 0.03, 0.34, dark);
    makercube(-0.3, 0.13, 0.095, 0.17, 0.12, 0.01, black);
    makercube(0.38, 0.13, -0.32, 0.24, 0.12, 0.26, dark);
    makercube(0.38, 0.09, -0.05, 0.14, 0.08, 0.01, black);

    /* watchtower */
    makercube(0.5, 0.35, 0.5, 0.05, 0.35, 0.05, dark);
    makercube(0.5, 0.75, 0.5, 0.12, 0.08, 0.12, khaki);
    makercube(0.5, 0.86, 0.5, 0.15, 0.02, 0.15, dark);

    /* flag */
    makercube(-0.55, 0.35, 0.5, 0.012, 0.35, 0.012, concrete);
    makercube(-0.45, 0.62, 0.5, 0.1, 0.06, 0.006, red);

    if (detail > 0)
	for (i = 0; i < 9; i++)
	    {
	    makercube(-0.7 + i * 0.175, 0.07, -0.7, 0.012, 0.07, 0.012, dark);
	    makercube(-0.7, 0.07, -0.7 + i * 0.175, 0.012, 0.07, 0.012, dark);
	    makercube(0.7, 0.07, -0.7 + i * 0.175, 0.012, 0.07, 0.012, dark);
	    }

    /* radar on the bunker */
    glPushMatrix();
    glTranslatef(-0.3, 0.38, -0.3);
    glRotatef(counter * 4, 0, 1, 0);
    makercube(0, 0.07, 0, 0.02, 0.07, 0.02, dark);
    makercube(0, 0.18, 0.03, 0.16, 0.06, 0.015, concrete);
    glPopMatrix();
}
