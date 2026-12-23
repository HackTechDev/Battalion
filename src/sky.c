/*
 * sky.c
 * the vertical city: skyscrapers linked by footbridges, on which a monster
 * which has climbed goes from one roof to the next one (see climb.c). When a
 * skyscraper falls, its footbridges shake those around it
 */

#include "game.h"

#define NEARLINK    1.5	    /* between two linked towers */
#define FARLINK	    3.6
#define AHEAD	    0.6	    /* angle, on each side */

static int isSky(struct tree * t)
{
    return((t->type == 1) && (t->treeshape == SKYSHAPE) && t->intact);
}

/* side by side, on the same line */

static int linked(struct tree * a, struct tree * b)
{
    float dx = fabs(a->x - b->x), dz = fabs(a->z - b->z);

    return((a != b) && isSky(a) && isSky(b) && (((dx < 0.1) && (dz > NEARLINK) && (dz < FARLINK)) ||
						((dz < 0.1) && (dx > NEARLINK) && (dx < FARLINK))));
}

/* the roof to which the footbridge in front of the monster goes */

struct tree * nextRoof(struct tree * from, int horz)
{
    struct tree * t, * best = NULL;
    float a, near = AHEAD;

    for (t = treelist->next; t != NULL; t = t->next)
	{
	if (!linked(from, t))
	    continue;
	a = fabs(fmod(atan2(t->x - from->x, t->z - from->z) - horz * BIG_DEG_TO_RAD, TWOPI));
	a = (a > PI) ? TWOPI - a : a;
	if (a < near)
	    {
	    near = a;
	    best = t;
	    }
	}
    return(best);
}

int countLinks(void)
{
    struct tree * a, * b;
    int n = 0;

    for (a = treelist->next; a != NULL; a = a->next)
	if (isSky(a))
	    for (b = a->next; b != NULL; b = b->next)
		n += linked(a, b);
    return(n);
}

/* t has just fallen: it is no longer intact */

void linksBreak(struct tree * t)
{
    struct tree * b;

    t->intact = 1;
    for (b = treelist->next; b != NULL; b = b->next)
	if (linked(t, b) && (b->wounds + 1 < buildingStrength(SKYSHAPE)))
	    {
	    b->wounds += 1;
	    smokeTank(b->x, PLANEY + 1.8, b->z, 0);
	    }
    t->intact = 0;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

void drawSkyscraper(int number, int lit)
{
    static float bodies[3][4] = {{0.42, 0.5, 0.58, 1}, {0.62, 0.58, 0.5, 1}, {0.34, 0.4, 0.5, 1}};
    static float bands[3][4] = {{0.2, 0.32, 0.45, 1}, {0.3, 0.26, 0.22, 1}, {0.55, 0.66, 0.76, 1}};
    static float roof[4] = {0.3, 0.31, 0.34, 1}, pad[4] = {0.75, 0.75, 0.72, 1}, green[4] = {0.2, 0.5, 0.2, 1}, red[4] = {0.9, 0.1, 0.1, 1};
    int style = number % 3, i;

    makercube(0, 1.18, 0, 0.36, 1.18, 0.36, bodies[style]);
    if (lod >= 0)
	for (i = 0; i < 5; i++)
	    makercube(0, 0.3 + 0.42 * i, 0, 0.364, 0.12, 0.364, bands[style]);
    makercube(0, 0.06, 0, 0.42, 0.06, 0.42, roof);
    makercube(0, 2.38, 0, 0.38, 0.02, 0.38, roof);
    if (lod < 1)
	return;
    if (number % 4 == 0)
	makercube(0, 2.405, 0, 0.2, 0.006, 0.2, pad);
    else if (number % 4 == 1)
	{
	makercube(0.22, 2.44, 0.22, 0.12, 0.04, 0.12, green);
	makercube(-0.22, 2.44, -0.22, 0.12, 0.04, 0.12, green);
	}
    else
	makercube(-0.24, 2.47, 0.24, 0.1, 0.07, 0.1, bands[style]);
    if (lit && (number % 2))
	makercube(0.3, 2.55, -0.3, 0.012, 0.15, 0.012, red);
}

void drawLinks(void)
{
    static float deck[4] = {0.66, 0.68, 0.7, 1}, rail[4] = {0.85, 0.87, 0.9, 1};
    struct tree * a, * b;
    float x, z, half;
    int i, j, along, s;

    if (view == MAPVIEW)
	return;
    for (i = 0; i < seenCount; i++)
	{
	a = &seenTrees[i];
	if (!isSky(a))
	    continue;
	for (j = i + 1; j < seenCount; j++)
	    {
	    b = &seenTrees[j];
	    if (!linked(a, b))
		continue;
	    along = (fabs(a->x - b->x) > NEARLINK);
	    x = (a->x + b->x) / 2 + scrollX;
	    z = (a->z + b->z) / 2 + scrollZ;
	    half = (along ? fabs(a->x - b->x) : fabs(a->z - b->z)) / 2 - 0.34;
	    glPushMatrix();
	    glTranslatef(x, PLANEY, z);
	    if (along)
		glRotatef(90, 0, 1, 0);
	    makercube(0, 2.33, 0, 0.13, 0.025, half, deck);
	    for (s = -1; (s < 2) && (lod > 0); s += 2)
		makercube(0.13 * s, 2.42, 0, 0.008, 0.01, half, rail);
	    glPopMatrix();
	    }
	}
}
