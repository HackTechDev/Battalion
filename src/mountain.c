/*
 * mountain.c
 * A real mountain in some cities: three terraces, one above the other, with
 * cliffs between them and a slope from each one to the next. The railway goes
 * through it. Those who walk up the hills take the slopes; Arachna and Kongar
 * climb on the cliffs too. The invisible rocks (CRAGSHAPE) stop the others.
 */

#include "game.h"

#define TERRACES    3
#define STAGE	    0.8	    /* height of each one */
#define CLIFF	    0.15    /* a cliff is not quite vertical */
#define HALFSLOPE   0.55    /* half of the width of a slope */
#define LEDGE	    0.45    /* higher in front, it is a cliff */
#define AHEAD	    0.4
#define CLIMBAHEAD  0.55
#define CRAG	    0.6	    /* between two of the rocks which stop */
#define ROOM	    5	    /* free places around the middle */
#define NEARMOUNTAIN 8
#define SIDES	    60

/* outside radius of each terrace, then the slope which goes up to it */
static const float radius[TERRACES] = {3.4, 2.3, 1.15};
static const float heading[TERRACES] = {0, 140, 280};
static const float slope[TERRACES] = {1.5, 1, 1.05};

static int there, tunnel;
static float midX, midZ;	    /* relative to the ground */
static int list, listSnow;

static int inCity(int city)
{
    return((city == 2) || (city == 3) || (city == 6) || (city == 8) || (city == MEGACITY));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* where                                                            */

static int roomFor(float x, float z)
{
    struct tree * t;
    int i;

    if (hypot(x, z) < NEARMOUNTAIN)
	return(0);
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type != 0) && (hypot(t->x - x, t->z - z) < ROOM))
	    return(0);
    for (i = 0; (roadSystem != NULL) && (roadSystem[i].type != NULLROAD); i++)
	if (hypot(roadSystem[i].x - x, roadSystem[i].y - z) < ROOM - 0.8)
	    return(0);
    return(1);
}

static void lift(float x, float z)
{
    struct tree * t, * next;
    int i, j, before = buildingsToDestroy;

    /* the trees which were there */
    for (t = treelist; t->next != NULL; )
	if ((t->next->type == 0) && (hypot(t->next->x - x, t->next->z - z) < ROOM))
	    {
	    next = t->next->next;
	    free(t->next);
	    t->next = next;
	    }
	else
	    t = t->next;

    there = 1;
    midX = x;
    midZ = z;
    for (i = -7; i <= 7; i++)
	for (j = -7; j <= 7; j++)
	    if ((i || j) && (mountainHeight(x + CRAG * i, z + CRAG * j) > 0.2))
		addScenery(x + CRAG * i, z + CRAG * j, 3, CRAGSHAPE);
    addScenery(x, z, 3, MOUNTAINSHAPE);
    buildingsToDestroy = before;
}

/* a city has just been read, and its railway laid */

void placeMountain(int city)
{
    float r, z = railwayPlace();
    int i;

    there = tunnel = 0;
    if (ownGame || dailyGame || arenaGame || challengeGame || editing || !inCity(city))
	return;

    /* over the railway, if there is enough room */
    for (i = 0; (i <= 40) && (fabs(z) < 100) && !there; i++)
	{
	r = ((i % 2) ? -0.5 : 0.5) * i;
	if (roomFor(r, z))
	    {
	    lift(r, z);
	    tunnel = 1;
	    }
	}
    for (r = NEARMOUNTAIN; (r < 22) && !there; r += 1)
	for (i = 0; (i < 24) && !there; i++)
	    if (roomFor(r * sin(i * TWOPI / 24), r * cos(i * TWOPI / 24)) &&
		(fabs(r * cos(i * TWOPI / 24) - z) > ROOM))
		lift(r * sin(i * TWOPI / 24), r * cos(i * TWOPI / 24));
}

/* the middle, or 0 if there is no mountain */

int mountainPlace(float * x, float * z)
{
    *x = midX + globalxshift;
    *z = midZ + globalzshift;
    return(there);
}

int hasTunnel(void)
{
    return(there && tunnel);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* its ground                                                       */

/* the edges are not round: a is in radians */

static float edge(int k, float a)
{
    return(radius[k] * (1 + 0.035 * sin(3 * a + k) + 0.02 * sin(7 * a + 2 * k)));
}

/* x and z from its middle */

static float heightAt(float x, float z)
{
    float r = hypot(x, z), a = atan2(x, z), h = 0, along, side, e;
    int k;

    if (r > radius[0] + slope[0] + 0.2)
	return(0);
    for (k = 0; k < TERRACES; k++)
	{
	e = edge(k, a);
	if (r < e - CLIFF)
	    h = STAGE * (k + 1);
	else if (r < e)
	    h = STAGE * (k + (e - r) / CLIFF);
	}
    for (k = 0; k < TERRACES; k++)
	{
	a = heading[k] * PI / 180;
	along = x * sin(a) + z * cos(a) - radius[k] + CLIFF;
	side = x * cos(a) - z * sin(a);
	if ((fabs(side) < HALFSLOPE) && (along > -0.3) && (along < slope[k]))
	    {
	    e = STAGE * (k + ((along < 0) ? 1 : 1 - along / slope[k]));
	    if (e > h)
		h = e;
	    }
	}
    return(h);
}

float mountainHeight(float x, float z)
{
    return(there ? heightAt(x - midX - globalxshift, z - midZ - globalzshift) : 0);
}

/* a vehicle which it stops goes round it, by the shortest side */

void goAround(struct tank * t, float speed)
{
    float x = t->x - midX - globalxshift, z = t->z - midZ - globalzshift, d = hypot(x, z), side;

    if (!there || (d > radius[0] + slope[0] + 1.5) || (d < 0.1) || (sin(t->theta) * x + cos(t->theta) * z > 0))
	return;
    side = (sin(t->theta) * z - cos(t->theta) * x > 0) ? 1 : -1;
    /* and a little outwards */
    t->x += 1.5 * speed * (side * z + 0.1 * x) / d;
    t->z += 1.5 * speed * (-side * x + 0.1 * z) / d;
    t->walking += 1;
}

static int climbsCliffs(struct monsterInfo * m)
{
    return((m->monster == ARACHNA) || (m->monster == KONGAR));
}

/* is the monster m, in x and z, in front of a cliff? (angle: where it goes) */

int cliffStops(struct monsterInfo * m, float x, float z, float angle)
{
    if (!there || goesThrough(m) || !climbsHills(m) || (hypot(x - midX - globalxshift, z - midZ - globalzshift) > 6))
	return(0);
    return(mountainHeight(x + AHEAD * sin(angle), z + AHEAD * cos(angle)) > m->hill + LEDGE);
}

/* the ground under it; those who climb look for what is in front of them */

float mountainUnder(struct monsterInfo * m, float x, float z)
{
    float h = mountainHeight(x, z), front, a = m->headHorzRotate * BIG_DEG_TO_RAD;

    if (!there || !climbsCliffs(m) || !m->monsterGo)
	return(h);
    front = mountainHeight(x + CLIMBAHEAD * sin(a), z + CLIMBAHEAD * cos(a));
    return((front > h) ? front : h);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static void rock(float shade, float h, float a, int snow)
{
    static const float stone[3] = {0.46, 0.41, 0.36}, grass[3] = {0.27, 0.46, 0.13}, white[3] = {0.9, 0.93, 1};
    const float * c = (h < 0) ? stone : (snow || (h > 2 * STAGE + 0.1)) ? white : grass;

    shade *= 0.82 + 0.13 * sin(a + 0.6);
    glColor3f(c[0] * shade, c[1] * shade, c[2] * shade);
}

static void terrace(int k, int snow)
{
    float a, b, e, f, low = STAGE * k, high = low + STAGE;
    int i;

    for (i = 0; i < SIDES; i++)
	{
	a = i * TWOPI / SIDES;
	b = (i + 1) * TWOPI / SIDES;
	e = edge(k, a);
	f = edge(k, b);

	/* the cliff, with darker rocks */
	rock((i % 3) ? 1 : 0.85, -1, a, snow);
	glBegin(GL_QUADS);
	glVertex3f(e * sin(a), low, e * cos(a));
	glVertex3f(f * sin(b), low, f * cos(b));
	glVertex3f((f - CLIFF) * sin(b), high, (f - CLIFF) * cos(b));
	glVertex3f((e - CLIFF) * sin(a), high, (e - CLIFF) * cos(a));
	glEnd();

	/* the ground above */
	glBegin(GL_TRIANGLES);
	rock((i % 2) ? 1.05 : 1.12, high, 0, snow);
	glVertex3f((e - CLIFF) * sin(a), high, (e - CLIFF) * cos(a));
	glVertex3f((f - CLIFF) * sin(b), high, (f - CLIFF) * cos(b));
	glVertex3f(0, high, 0);
	glEnd();
	}
}

/* a slope: its ground, and its two sides */

static void drawSlope(int k, int snow)
{
    static const float path[3] = {0.55, 0.47, 0.33}, pathSnow[3] = {0.78, 0.82, 0.9};
    const float * c = snow ? pathSnow : path;
    float low = STAGE * k, high = low + STAGE + 0.005, inside = radius[k] - CLIFF - 0.3, top = radius[k] - CLIFF, outside = top + slope[k];
    int i;

    glPushMatrix();
    glRotatef(heading[k], 0, 1, 0);
    glBegin(GL_QUADS);
    glColor3fv(c);
    glVertex3f(-HALFSLOPE, high, inside);
    glVertex3f(-HALFSLOPE, high, top);
    glVertex3f(HALFSLOPE, high, top);
    glVertex3f(HALFSLOPE, high, inside);
    for (i = 0; i < 4; i++)
	{
	float y1 = high - STAGE * i / 4, y2 = high - STAGE * (i + 1) / 4, z1 = top + slope[k] * i / 4, z2 = top + slope[k] * (i + 1) / 4;

	glColor3f(c[0] * (0.9 + 0.08 * (i % 2)), c[1] * (0.9 + 0.08 * (i % 2)), c[2] * (0.9 + 0.08 * (i % 2)));
	glVertex3f(-HALFSLOPE, y1, z1);
	glVertex3f(-HALFSLOPE, y2, z2);
	glVertex3f(HALFSLOPE, y2, z2);
	glVertex3f(HALFSLOPE, y1, z1);
	}
    glEnd();
    glBegin(GL_TRIANGLES);
    for (i = -1; i < 2; i += 2)
	{
	rock(0.9 + 0.12 * i, -1, 0, snow);
	glVertex3f(i * HALFSLOPE, low, inside);
	glVertex3f(i * HALFSLOPE, low, outside);
	glVertex3f(i * HALFSLOPE, high, top);
	}
    glEnd();
    glPopMatrix();
}

/* the entrance of the tunnel, on each side */

static void portal(int side)
{
    static float stone[4] = {0.62, 0.6, 0.56, 1};
    int i;

    glPushMatrix();
    glRotatef(90 * side, 0, 1, 0);
    glTranslatef(0, 0, edge(0, side * PI / 2) + 0.03);
    glColor3f(0.03, 0.03, 0.04);
    glBegin(GL_POLYGON);
    glVertex3f(-0.3, 0, 0);
    glVertex3f(0.3, 0, 0);
    for (i = 0; i <= 8; i++)
	glVertex3f(0.3 * cos(i * PI / 8), 0.36 + 0.24 * sin(i * PI / 8), 0);
    glEnd();
    for (i = -1; i < 2; i += 2)
	makercube(i * 0.35, 0.2, -0.05, 0.05, 0.2, 0.08, stone);
    for (i = 0; i <= 6; i++)
	makercube(0.35 * cos(i * PI / 6), 0.4 + 0.27 * sin(i * PI / 6), -0.05, 0.07, 0.07, 0.08, stone);
    glPopMatrix();
}

static void build(int snow)
{
    int k;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    for (k = 0; k < TERRACES; k++)
	terrace(k, snow);
    for (k = 0; k < TERRACES; k++)
	drawSlope(k, snow);
    glPopAttrib();
}

void drawMountain(void)
{
    int snow = (currentSky() == SKYSNOW), * which = snow ? &listSnow : &list;

    if (*which == 0)
	{
	*which = glGenLists(1);
	glNewList(*which, GL_COMPILE);
	build(snow);
	glEndList();
	}
    glCallList(*which);
    if (tunnel)
	{
	glPushAttrib(GL_ENABLE_BIT);
	glDisable(GL_CULL_FACE);
	portal(1);
	portal(-1);
	glPopAttrib();
	}
}
