/*
 * terrain.c
 * the ground can be destroyed: the explosions dig craters, which cut the
 * roads and slow the vehicles down, and the bridges fall into the water
 */

#include "game.h"

#define MAXCRATERS  60	    /* the oldest one is then filled in */
#define CRATERSPEED 0.35    /* of the vehicles on the ground */
#define BRIDGEHALF  1.05    /* half of the length of a piece of bridge */
#define BRIDGEFALL  5	    /* energy lost by who was on it */
#define NOWHERE	    1e6

/* relative to the ground */

static struct
    {
    float x, z, radius;
    } craters[MAXCRATERS];

static int nextCrater;

/* the bridges which fall during this step: the scenery is being updated */

static struct
    {
    float x, z;
    } fallen[8];

static int fallenCount;

void forgetCraters(void)
{
    memset(craters, 0, sizeof(craters));
    nextCrater = fallenCount = 0;
}

int craterCount(void)
{
    int i, n = 0;

    for (i = 0; i < MAXCRATERS; i++)
	n += (craters[i].radius > 0);
    return(n);
}

/* the pieces of road around a place, in local coordinates */

void cutRoads(float x, float z, float halfX, float halfZ)
{
    int i;

    x -= globalxshift;
    z -= globalzshift;
    for (i = 0; (roadSystem != NULL) && (roadSystem[i].type != NULLROAD); i++)
	if ((fabs(roadSystem[i].x - x) < halfX) && (fabs(roadSystem[i].y - z) < halfZ))
	    {
	    roadSystem[i].x = roadSystem[i].y = NOWHERE;
	    roadSystem[i].type = 3;	/* no car starts from it */
	    }
}

/* pieces of road which are still there */

int roadsLeft(void)
{
    int i, n = 0;

    for (i = 0; (roadSystem != NULL) && (roadSystem[i].type != NULLROAD); i++)
	n += (roadSystem[i].x < NOWHERE / 2);
    return(n);
}

void addCrater(float x, float z, float radius)
{
    struct tree * t;
    int i;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type >= 2) && (hypot(t->x - x, t->z - z) < radius))
	    return;		/* water or hill */

    /* another explosion in the same place makes it bigger */
    for (i = 0; i < MAXCRATERS; i++)
	if ((craters[i].radius > 0) &&
	    (hypot(craters[i].x + globalxshift - x, craters[i].z + globalzshift - z) < 0.4))
	    {
	    if (radius > craters[i].radius)
		craters[i].radius = radius;
	    cutRoads(x, z, 0.7 * craters[i].radius, 0.7 * craters[i].radius);
	    return;
	    }

    craters[nextCrater].x = x - globalxshift;
    craters[nextCrater].z = z - globalzshift;
    craters[nextCrater].radius = radius;
    nextCrater = (nextCrater + 1) % MAXCRATERS;
    cutRoads(x, z, 0.7 * radius, 0.7 * radius);
}

/* a hole which touches this place, relative to the ground */

int craterNear(float x, float z, float room)
{
    int i;

    for (i = 0; i < MAXCRATERS; i++)
	if ((craters[i].radius > 0) && (hypot(craters[i].x - x, craters[i].z - z) < room + 0.6 * craters[i].radius))
	    return(1);
    return(0);
}

float terrainSpeed(struct tank * t)
{
    int i;

    if ((t->type != TANK) && (t->type != LAUNCHER) && (t->type != MASERTANK))
	return(1);
    for (i = 0; i < MAXCRATERS; i++)
	if ((craters[i].radius > 0) &&
	    (hypot(craters[i].x + globalxshift - t->x, craters[i].z + globalzshift - t->z) < craters[i].radius))
	    return(CRATERSPEED);
    return(1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* bridges, along the z axis: buildings on which everybody walks    */

int isBridge(struct tree * t)
{
    return((t->type == 1) && (t->treeshape == BRIDGESHAPE));
}

void bridgeFalls(float x, float z)
{
    if (fallenCount < 8)
	{
	fallen[fallenCount].x = x - globalxshift;
	fallen[fallenCount].z = z - globalzshift;
	fallenCount += 1;
	}
}

/* the water takes its place */

static void sinkBridge(float x, float z)
{
    struct tank * t;
    int i;

    cutRoads(x, z, 0.4, BRIDGEHALF + 0.1);
    for (i = 0; i < 4; i++)
	addScenery(x, z - 0.9 + i * 0.6, 2, 0);
    for (i = 0; i < 30; i++)
	addProjectile(x + randy(0.3), PLANEY + 0.15, z + randy(0.9), PROJWATER,
		      randy(0.02), 0.03 + randy(0.03), randy(0.02), 0, NULL);

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((fabs(t->x - x) < 0.4) && (fabs(t->z - z) < BRIDGEHALF) && (t->y < PLANEY + 0.3) && !t->boat)
	    hitTank(t, 1, &Googelon);

    if ((fabs(x) < 0.4) && (fabs(z) < BRIDGEHALF) && (Googelon.bottom < PLANEY + 0.5) &&
	!goesThrough(&Googelon) && !Googelon.monsterIsDead)
	Googelon.energyRemaining -= BRIDGEFALL;
}

void updateTerrain(void)
{
    int i;

    for (i = 0; i < fallenCount; i++)
	sinkBridge(fallen[i].x + globalxshift, fallen[i].z + globalzshift);
    fallenCount = 0;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

/* flat, right above the roads */

void drawCraters(void)
{
    float x, z, a, r, y;
    int i, j, k;

    if (lod < 0)
	return;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);

    for (i = 0; i < MAXCRATERS; i++)
	{
	x = craters[i].x + globalxshift + scrollX;
	z = craters[i].z + globalzshift + scrollZ;
	if ((craters[i].radius <= 0) || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;

	/* scorched earth, then the hole, darker on one side */
	for (k = 0; k < 2; k++)
	    {
	    y = PLANEY + 0.0035 + 0.0015 * k;
	    glBegin(GL_TRIANGLE_FAN);
	    if (k == 0)
		glColor3f(0.3, 0.22, 0.13);
	    else
		glColor3f(0.05, 0.04, 0.03);
	    glVertex3f(x, y, z);
	    for (j = 0; j <= 14; j++)
		{
		a = (j % 14) * TWOPI / 14;
		r = craters[i].radius * (k ? 0.62 : 1) * (0.85 + 0.15 * sin((j % 14) * 2.7 + i));
		if (k == 0)
		    glColor3f(0.36, 0.28, 0.17);
		else
		    glColor3f(0.16 + 0.07 * sin(a), 0.12 + 0.05 * sin(a), 0.08 + 0.03 * sin(a));
		glVertex3f(x + r * sin(a), y, z + r * cos(a));
		}
	    glEnd();
	    }
	}

    glPopAttrib();
    glColor3f(1, 1, 1);
}

void drawBridge(void)
{
    static float deck[4] = {0.45, 0.45, 0.47, 1}, steel[4] = {0.72, 0.25, 0.15, 1};
    static float stone[4] = {0.6, 0.58, 0.52, 1};
    int i, s;

    makercube(0, 0.035, 0, 0.3, 0.02, BRIDGEHALF, deck);
    for (s = -1; s < 2; s += 2)
	{
	makercube(s * 0.29, 0.17, 0, 0.012, 0.012, BRIDGEHALF, steel);
	for (i = 0; i < 6; i++)
	    makercube(s * 0.29, 0.1, -BRIDGEHALF * 0.96 + i * BRIDGEHALF * 0.384, 0.012, 0.07, 0.012, steel);
	makercube(s * 0.3, 0.16, -BRIDGEHALF * 0.97, 0.04, 0.16, 0.04, stone);
	makercube(s * 0.3, 0.16, BRIDGEHALF * 0.97, 0.04, 0.16, 0.04, stone);
	}
}
