/*
 * dam.c
 * In some cities, a dam holds a lake above a valley. Once one of its parts is
 * broken, all of it goes, and a wave sweeps the valley: the vehicles, the trees
 * and those who stand in it. The water leaves a river there.
 */

#include "game.h"
#include "language.h"

#define PARTS	    5
#define PARTWIDTH   0.8
#define VALLEY	    2.4	    /* half of the width of the wave */
#define LENGTH	    13
#define WAVESPEED   0.09
#define DRYING	    70	    /* steps before the water is gone */
#define WAVEHURT    8
#define PUSH	    0.05    /* at each step, while it is in the wave */
#define NEARDAM	    7
#define FARDAM	    19
#define RIVER	    3	    /* pieces of water in its width */

static int there, dir;		/* dir: where the wave goes, along z */
static float midX, midZ;	/* relative to the ground */
static float front;		/* covered by the wave, 0 = no wave */
static int drying, struck;

int damThere(float * x, float * z)
{
    *x = midX + globalxshift;
    *z = midZ + globalzshift;
    return(there);
}

float floodFront(void)
{
    return(front);
}

static int damCity(int city)
{
    return((city == 1) || (city == 4) || (city == 9) || (city == 10) || (city == MEGACITY));
}

/* a place seen from the dam: across the valley, and downstream */

static int roomFor(float x, float z, int d)
{
    struct tree * t;
    float down;
    int i;

    if (fabs(z - railwayPlace()) < 4)
	return(0);
    for (t = treelist->next; t != NULL; t = t->next)
	{
	down = (t->z - z) * d;
	if ((t->type != 0) && (fabs(t->x - x) < 2.9) && (down > -3.6) && (down < 1.2))
	    return(0);
	}
    for (i = 0; (roadSystem != NULL) && (roadSystem[i].type != NULLROAD); i++)
	{
	down = (roadSystem[i].y - z) * d;
	if ((fabs(roadSystem[i].x - x) < 2.4) && (down > -3) && (down < 0.7))
	    return(0);
	}
    return(1);
}

static void build(float x, float z, int d)
{
    struct tree * t, * next;
    int i, j, before = buildingsToDestroy;
    float down;

    for (t = treelist; t->next != NULL; )
	{
	down = (t->next->z - z) * d;
	if ((t->next->type == 0) && (fabs(t->next->x - x) < 2.6) && (down > -3.4) && (down < 0.8))
	    {
	    next = t->next->next;
	    free(t->next);
	    t->next = next;
	    }
	else
	    t = t->next;
	}
    for (i = -3; i <= 3; i++)
	for (j = 0; j < 4; j++)
	    addScenery(x + 0.6 * i, z - d * (0.7 + 0.6 * j), 2, 0);
    for (i = 0; i < PARTS; i++)
	addScenery(x + PARTWIDTH * (i - PARTS / 2), z, 1, DAMSHAPE);
    buildingsToDestroy = before;
    there = 1;
    dir = d;
    midX = x;
    midZ = z;
}

/* a city has just been read */

void placeDam(int city)
{
    float r, x, z;
    int i;

    there = drying = struck = 0;
    front = 0;
    if (ownGame || dailyGame || arenaGame || challengeGame || editing || !damCity(city))
	return;
    for (r = NEARDAM; (r < FARDAM) && !there; r += 1)
	for (i = 0; (i < 24) && !there; i++)
	    {
	    x = r * sin(i * TWOPI / 24);
	    z = r * cos(i * TWOPI / 24);
	    /* the wave goes towards the middle of the city */
	    if ((fabs(z) > 4) && roomFor(x, z, (z > 0) ? -1 : 1))
		build(x, z, (z > 0) ? -1 : 1);
	    }
}

/* one of its parts has just been destroyed */

void damBreaks(void)
{
    struct tree * t;

    if (!there)
	return;
    there = 0;
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && (t->treeshape == DAMSHAPE))
	    t->intact = 0;
    front = WAVESPEED;
    struck = 0;
    announce(T(damnews));
    shakeGround(0, 0, 1);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, midX + globalxshift, 0, midZ + globalzshift);
#endif
}

/* does the wave reach this place during this step? */

static int reaches(float x, float z, float before)
{
    float down = (z - midZ - globalzshift) * dir;

    return((fabs(x - midX - globalxshift) < VALLEY) && (down > before) && (down <= front));
}

/* does nothing hold it above the water? */

static int wet(struct monsterInfo * m)
{
    return(!m->monsterIsDead && !goesThrough(m) && !canSwim(m) && (m->hill < 0.3) && !((m == &Googelon) && climbing()));
}

/* the river stays where nothing is built */

static void leaveRiver(void)
{
    struct tree * t;
    float x, z;
    int i, j, k, taken;

    for (j = 1; j * 0.6 < LENGTH; j++)
	for (i = 0; i < RIVER; i++)
	    {
	    x = midX + 0.6 * (i - RIVER / 2) + ((j / 4) % 2) * 0.6;
	    z = midZ + dir * 0.6 * j;
	    taken = (fabs(z - railwayPlace()) < 0.7);
	    for (t = treelist->next; (t != NULL) && !taken; t = t->next)
		taken = (fabs(t->x - globalxshift - x) < 0.59) && (fabs(t->z - globalzshift - z) < 0.59);
	    for (k = 0; (roadSystem != NULL) && (roadSystem[k].type != NULLROAD) && !taken; k++)
		taken = (fabs(roadSystem[k].x - x) < 0.6) && (fabs(roadSystem[k].y - z) < 0.6);
	    if (!taken)
		addScenery(x + globalxshift, z + globalzshift, 2, 0);
	    }
}

/* one step */

void updateDam(void)
{
    struct tree * b;
    struct tank * t;
    struct targetInfo * r;
    float before = front, down;

    if (drying > 0)
	{
	drying -= 1;
	return;
	}
    if (front <= 0)
	return;
    front += WAVESPEED;
    if (front >= LENGTH)
	{
	front = 0;
	drying = DRYING;
	leaveRiver();
	return;
	}

    for (b = treelist->next; b != NULL; b = b->next)
	if ((b->type <= 1) && b->intact && (b->treeshape != 33) && !isBridge(b) && reaches(b->x, b->z, before))
	    hitTree(b, &Googelon, 1);
    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && (t->y < PLANEY + 0.5) && !t->boat && reaches(t->x, t->z, before - 0.3))
	    hitTank(t, (t->strength > 0) ? 4 : 20, &Googelon);
    for (r = targets->next; r != NULL; r = r->next)
	if (wet(&r->monster) && !isHidden(&r->monster) && reaches(r->x, r->z, before))
	    hurtRival(r, WAVEHURT, &Googelon);

    /* the player is carried away with it */
    down = -(midZ + globalzshift) * dir;
    if (wet(&Googelon) && !isHidden(&Googelon) && (fabs(midX + globalxshift) < VALLEY) && (down > 0) && (down <= front + 0.2) && (down > front - 1.2))
	{
	if (!struck)
	    {
	    Googelon.energyRemaining -= WAVEHURT;
	    shakeGround(0, 0, 0.8);
	    }
	struck = 1;
	scrollWorld(0, PUSH * dir);
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

/* one part of the wall, thicker at the bottom */

void drawDamPart(void)
{
    static float wall[4] = {0.68, 0.67, 0.63, 1}, dark[4] = {0.5, 0.49, 0.46, 1}, rail[4] = {0.8, 0.78, 0.72, 1}, gate[4] = {0.25, 0.32, 0.4, 1};
    int i;

    for (i = 0; i < 4; i++)
	makercubenobtm(0, 0.12 + 0.24 * i, 0, 0.4, 0.12, 0.34 - 0.055 * i, (i % 2) ? wall : dark);
    makercube(0, 1, 0, 0.4, 0.04, 0.24, rail);
    for (i = -1; i < 2; i += 2)
	{
	makercube(0, 1.09, 0.21 * i, 0.4, 0.05, 0.015, rail);
	makercube(0.38, 0.55, 0.2 * i, 0.035, 0.5, 0.14, wall);
	makercube(0, 0.3, 0.3 * i, 0.12, 0.16, 0.06, gate);
	}
}

/* the wave, and the water behind it which goes down in the end */

void drawFlood(float still)
{
    static const float crest[5][2] = {{0.35, 0}, {0.22, 0.4}, {0, 0.62}, {-0.35, 0.42}, {-1, 0.16}};
    float x = midX + globalxshift + scrollX, z = midZ + globalzshift + scrollZ, end, y, a;
    int i, j;

    if ((front <= 0) && (drying == 0))
	return;
    end = (front > 0) ? front + (still - 1) * WAVESPEED : LENGTH;
    y = PLANEY + ((front > 0) ? 0.16 : 0.16 * (drying - still) / DRYING);

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glShadeModel(GL_SMOOTH);
    glBegin(GL_QUADS);
    glColor4f(0.2, 0.42, 0.72, 0.7);
    glVertex3f(x - VALLEY, y, z);
    glVertex3f(x + VALLEY, y, z);
    glColor4f(0.35, 0.55, 0.8, 0.7);
    glVertex3f(x + VALLEY, y, z + dir * (end - ((front > 0) ? 1 : 0)));
    glVertex3f(x - VALLEY, y, z + dir * (end - ((front > 0) ? 1 : 0)));
    glEnd();
    if (front > 0)
	for (j = 0; j < 12; j++)
	    {
	    glBegin(GL_QUAD_STRIP);
	    for (i = 0; i < 5; i++)
		{
		a = 0.12 * sin(j * 1.7 + front * 5);
		glColor4f(0.3 + 0.32 * i * (i < 3), 0.5 + 0.23 * i * (i < 3), 0.8 + 0.1 * (i == 2), 0.9);
		glVertex3f(x + VALLEY * (j / 6.0 - 1), PLANEY + crest[i][1] * (1 + a), z + dir * (end + crest[i][0]));
		a = 0.12 * sin((j + 1) * 1.7 + front * 5);
		glVertex3f(x + VALLEY * ((j + 1) / 6.0 - 1), PLANEY + crest[i][1] * (1 + a), z + dir * (end + crest[i][0]));
		}
	    glEnd();
	    }
    glPopAttrib();
    glColor3f(1, 1, 1);
}
