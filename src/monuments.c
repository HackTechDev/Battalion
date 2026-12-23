/*
 * monuments.c
 * One monument in each city, which nobody has to destroy. Its fall does
 * something: the clock stops the army, the crowd of the stadium fills the
 * gauge of the special attack, and the last note of the opera cracks the
 * buildings around.
 */

#include "game.h"
#include "language.h"

#define ROOM	    1.15
#define NEAREST	    4
#define FARTHEST    16
#define STOPPED	    200	    /* steps without the army */
#define NOTESPEED   0.12
#define NOTERANGE   7
#define MONUMENTSCORE 100

static int stopTime;		/* left to the clock */
static float note, noteX, noteZ;    /* radius of the last note, 0 = none; relative to the ground */

static int monumentOf(int city)
{
    static const int kinds[3] = {STADIUMSHAPE, CLOCKSHAPE, OPERASHAPE};

    return(kinds[city % 3]);
}

static void erect(int shape)
{
    float r, a;
    int i, before = buildingsToDestroy;

    for (r = NEAREST; r < FARTHEST; r += 0.5)
	for (i = 0; i < 24; i++)
	    {
	    a = (i * 5 + 2) * TWOPI / 24;
	    if (freePlace(r * sin(a), r * cos(a), ROOM))
		{
		addScenery(r * sin(a), r * cos(a), 1, shape);
		buildingsToDestroy = before;
		return;
		}
	    }
}

/* always the same place for a city; the big one has the three of them */

void placeMonument(int city)
{
    int i;

    stopTime = 0;
    note = 0;
    if (ownGame || dailyGame || arenaGame || challengeGame || editing || (city < 1) || (specialGame && withoutArmy()))
	return;
    for (i = 0; i < ((city == MEGACITY) ? 3 : 1); i++)
	erect(monumentOf(city + i));
}

int isMonument(struct tree * t)
{
    return((t->type == 1) && ((t->treeshape == CLOCKSHAPE) || (t->treeshape == STADIUMSHAPE) || (t->treeshape == OPERASHAPE)));
}

float lastNote(void)
{
    return(note);
}

/* it has just been destroyed */

void monumentFalls(struct tree * t)
{
    int i;

    if (mode != PLAYMODE)
	return;
    Googelon.monsterScore += MONUMENTSCORE;
    noteMoment(MOMENTMONUMENT, Googelon.monsterScore);
    switch (t->treeshape)
	{
	case CLOCKSHAPE:    stopTime = STOPPED;
			    announce(T(clocknews));
			    break;
	case STADIUMSHAPE:  for (i = 0; i < 13; i++)
				fillPower(1);
			    for (i = 0; i < 8; i++)
				leaveBuilding(t->x + 0.6 * sin(i), t->z + 0.6 * cos(i));
			    announce(T(stadiumnews));
			    break;
	case OPERASHAPE:    note = 0.5;
			    noteX = t->x - globalxshift;
			    noteZ = t->z - globalzshift;
			    announce(T(operanews));
			    break;
	}
#ifdef SOUND
    doSoundAt(getFreeSource(), (t->treeshape == CLOCKSHAPE) ? SIREN : CRASH, AL_FALSE, t->x, 0, t->z);
#endif
}

/* one step */

void updateMonuments(void)
{
    struct tank * v;
    struct tree * t;
    float before = note, d;

    if (stopTime > 0)
	{
	stopTime -= 1;
	/* a boss has its own watch */
	for (v = tanklist->next; v != NULL; v = v->next)
	    if ((v->strength == 0) && (v->dazed < 2))
		v->dazed = 2;
	}
    if (note <= 0)
	return;
    note += NOTESPEED;
    for (t = treelist->next; t != NULL; t = t->next)
	{
	d = hypot(t->x - noteX - globalxshift, t->z - noteZ - globalzshift);
	if ((d > before) && (d <= note) && (t->type == 1) && t->intact && !isBridge(t) && (t->treeshape != 33))
	    hitTree(t, &Googelon, 1);
	}
    if (note > NOTERANGE)
	note = 0;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static float stone[4] = {0.78, 0.72, 0.6, 1}, darkStone[4] = {0.58, 0.52, 0.43, 1}, slate[4] = {0.25, 0.3, 0.4, 1};
static float white[4] = {0.96, 0.96, 0.92, 1}, black[4] = {0.08, 0.08, 0.1, 1}, gold[4] = {0.95, 0.75, 0.2, 1};

static void hand(float angle, float length)
{
    glPushMatrix();
    glRotatef(-angle, 0, 0, 1);
    makercube(0, length / 2, 0, 0.012, length / 2, 0.004, black);
    glPopMatrix();
}

static void drawClock(int counter)
{
    int i;

    makercubenobtm(0, 0.12, 0, 0.4, 0.12, 0.4, darkStone);
    makercubenobtm(0, 0.75, 0, 0.24, 0.6, 0.24, stone);
    for (i = 0; i < 4; i++)
	makercubenobtm((i & 1) ? 0.24 : -0.24, 0.8, (i & 2) ? 0.24 : -0.24, 0.045, 0.72, 0.045, darkStone);
    makercube(0, 1.6, 0, 0.29, 0.27, 0.29, stone);
    makercube(0, 1.89, 0, 0.33, 0.03, 0.33, darkStone);
    for (i = 0; i < 4; i++)
	makercube(0, 2 + 0.13 * i, 0, 0.27 - 0.065 * i, 0.07, 0.27 - 0.065 * i, slate);
    makercube(0, 2.6, 0, 0.015, 0.16, 0.015, gold);
    /* its four faces; it stops without any current */
    for (i = 0; i < 4; i++)
	{
	glPushMatrix();
	glRotatef(90 * i, 0, 1, 0);
	glTranslatef(0, 1.6, 0.295);
	makercube(0, 0, 0, 0.21, 0.21, 0.004, gold);
	makercube(0, 0, 0.004, 0.19, 0.19, 0.004, white);
	glTranslatef(0, 0, 0.012);
	hand(counter * 1.2, 0.16);
	hand(counter * 0.1 + 40, 0.1);
	glPopMatrix();
	}
}

static void drawStadium(void)
{
    static float grass[4] = {0.3, 0.7, 0.2, 1}, seats[3][4] = {{0.8, 0.15, 0.12, 1}, {0.95, 0.95, 0.95, 1}, {0.15, 0.3, 0.75, 1}};
    int i, j;

    makercube(0, 0.02, 0, 0.42, 0.02, 0.62, grass);
    makercube(0, 0.042, 0, 0.4, 0.002, 0.01, white);
    makercube(0, 0.06, 0.58, 0.1, 0.04, 0.01, white);
    makercube(0, 0.06, -0.58, 0.1, 0.04, 0.01, white);
    /* three rows of seats on each side */
    for (i = 0; i < 3; i++)
	for (j = -1; j < 2; j += 2)
	    {
	    makercubenobtm(j * (0.52 + 0.13 * i), 0.09 + 0.09 * i, 0, 0.065, 0.09 + 0.09 * i, 0.62 + 0.1 * i, seats[i]);
	    makercubenobtm(0, 0.09 + 0.09 * i, j * (0.72 + 0.1 * i), 0.46 + 0.13 * i, 0.09 + 0.09 * i, 0.05, seats[i]);
	    }
    for (i = 0; i < 4; i++)
	{
	makercube((i & 1) ? 0.92 : -0.92, 0.55, (i & 2) ? 1 : -1, 0.025, 0.55, 0.025, slate);
	makercube((i & 1) ? 0.89 : -0.89, 1.12, (i & 2) ? 0.97 : -0.97, 0.12, 0.07, 0.12, white);
	}
}

static void drawOpera(void)
{
    static float copper[4] = {0.35, 0.62, 0.52, 1};
    int i;

    for (i = 0; i < 3; i++)
	makercubenobtm(0, 0.04 + 0.05 * i, 0.12 - 0.03 * i, 0.82 - 0.04 * i, 0.04, 0.72 - 0.05 * i, darkStone);
    makercubenobtm(0, 0.55, -0.1, 0.66, 0.4, 0.48, stone);
    for (i = 0; i < 6; i++)
	makercube(-0.55 + 0.22 * i, 0.5, 0.5, 0.035, 0.34, 0.035, white);
    makercube(0, 0.87, 0.45, 0.66, 0.05, 0.12, white);
    makercube(0, 0.98, 0.45, 0.3, 0.06, 0.08, gold);
    /* the green roof, and a golden lyre */
    makercube(0, 1.0, -0.1, 0.6, 0.06, 0.42, copper);
    makercube(0, 1.12, -0.14, 0.44, 0.07, 0.32, copper);
    makercube(0, 1.24, -0.14, 0.26, 0.06, 0.2, copper);
    for (i = -1; i < 2; i += 2)
	makercube(0.06 * i, 1.14, 0.45, 0.015, 0.1, 0.015, gold);
    makercube(0, 1.06, 0.45, 0.07, 0.015, 0.015, gold);
    for (i = -1; i < 2; i++)
	makercube(0.24 * i, 0.36, 0.385, 0.06, 0.2, 0.006, black);
}

void drawMonument(int shape, int counter)
{
    if (shape == CLOCKSHAPE)
	drawClock((counter < 0) ? 0 : counter);
    else if (shape == STADIUMSHAPE)
	drawStadium();
    else
	drawOpera();
}

/* the last note goes through the city */

void drawNote(float still)
{
    float x = noteX + globalxshift + scrollX, z = noteZ + globalzshift + scrollZ, r, a, fade;
    int i, k;

    if (note <= 0)
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);
    for (k = 0; k < 3; k++)
	{
	r = note + still * NOTESPEED - 0.45 * k;
	if (r < 0.1)
	    continue;
	fade = 0.6 * (1 - note / NOTERANGE) + 0.15;
	glBegin(GL_QUAD_STRIP);
	for (i = 0; i <= 40; i++)
	    {
	    a = i * TWOPI / 40;
	    glColor4f(1, 0.85, 0.4, 0);
	    glVertex3f(x + r * sin(a), PLANEY + 0.05, z + r * cos(a));
	    glColor4f(1, 0.9, 0.5, fade);
	    glVertex3f(x + r * sin(a), PLANEY + 0.5 + 0.12 * sin(8 * a), z + r * cos(a));
	    }
	glEnd();
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}
