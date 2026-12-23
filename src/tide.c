/*
 * tide.c
 * the big harbour: the tide goes down, dries the shore and opens a way to
 * the island, then comes back up to the quays, and drowns the vehicles which
 * stand there. A freighter sails there too, and a submarine of the army
 *
 * The water is made of pieces of lake (type 2). Those of the shore become
 * dry (DRYLAKE) when the sea is lower than them. The big city has the same sea
 * at the same place: see harbour() and mega() in tools/makeCity.py.
 */

#include "game.h"
#include "language.h"

#define PERIOD	    2400    /* steps from one high tide to the next one */
#define COLUMNS	    31
#define FIRSTX	    -9.0
#define TILE	    0.6
#define ROWS	    6
#define SHORE	    -12.8   /* the first row which the sea leaves */
#define ISLANDX	    -5.4
#define PATHZ	    -14.0
#define MAXTILES    (ROWS * COLUMNS + 9)

#define SHIPLANE    -16.6
#define SHIPEND	    6.6
#define SHIPSPEED   0.012
#define SHIPSTOP    250
#define SHIPHITS    5
#define SHIPSCORE   250
#define SINKTIME    150
#define SHIPDELAY   1500

#define SUBPERIOD   300
#define SUBUNDER    190	    /* of them under the water */
#define SUBDELAY    28	    /* between two missiles */

static struct { struct tree * tree; float level; } tiles[MAXTILES];
static int tileCount, clockNow, wasRising;
static struct
    {
    int here, dir, wait, hits, sinking, rest;
    float x, oldX;
    } ship;

int tideHere(void)
{
    return(tileCount > 0);
}

/* -1 at low tide, 1 at high tide; it begins in the middle, and goes down */

float tideLevel(void)
{
    return((tileCount > 0) ? -sin(clockNow * TWOPI / PERIOD) : 0);
}

static void addTile(float x, float z, float level)
{
    addScenery(x, z, 2, 0);
    tiles[tileCount].tree = treelist->next;
    tiles[tileCount++].level = level;
}

static void setWater(void)
{
    float level = tideLevel();
    int i;

    for (i = 0; i < tileCount; i++)
	tiles[i].tree->type = (level >= tiles[i].level) ? 2 : DRYLAKE;
}

/* a city has just been read */

void placeTides(int city)
{
    int i, j;

    tileCount = clockNow = 0;
    wasRising = 0;
    memset(&ship, 0, sizeof(ship));
    if (ownGame || dailyGame || arenaGame || challengeGame || editing || ((city != TIDECITY) && (city != MEGACITY)))
	return;
    for (j = 0; j < ROWS; j++)
	for (i = 0; i < COLUMNS; i++)
	    addTile(FIRSTX + TILE * i, SHORE + TILE * j, -0.75 + 0.3 * j + 0.1 * sin(i * 0.9) + 0.06 * sin(i * 2.3));
    /* the way to the island */
    for (j = 0; j < 2; j++)
	for (i = -1; i < 2; i++)
	    addTile(ISLANDX + TILE * i, PATHZ + TILE * j, -0.35);
    ship.here = ship.dir = 1;
    ship.x = ship.oldX = -SHIPEND;
    setWater();
}

/* to be stuck in the mud makes a ship fragile */

int isStranded(struct tree * t)
{
    return((t->type == 1) && (t->treeshape == CARGOSHAPE) && (tileCount > 0) && (tideLevel() < -0.45));
}

static void drown(struct tree * tile)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (!t->boat && (t->strength == 0) && (t->damage > 0) && (t->y < PLANEY + 0.3) &&
	    ((t->type == TANK) || (t->type == LAUNCHER) || (t->type == MASERTANK)) &&
	    (fabs(t->x - tile->x) < 0.4) && (fabs(t->z - tile->z) < 0.4))
	    hitTank(t, 99, NULL);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

int shipPlaceNow(float * x, float * z)
{
    *x = ship.x + globalxshift;
    *z = SHIPLANE + globalzshift;
    return(ship.here && (ship.sinking == 0));
}

static void updateFreighter(void)
{
    struct tank * t;
    int i;

    ship.oldX = ship.x;
    if (!ship.here)
	{
	if (--ship.rest <= 0)
	    {
	    ship.here = ship.dir = 1;
	    ship.hits = ship.sinking = ship.wait = 0;
	    ship.x = ship.oldX = -SHIPEND;
	    }
	return;
	}
    if (ship.sinking > 0)
	{
	if (++ship.sinking > SINKTIME)
	    {
	    ship.here = 0;
	    ship.rest = SHIPDELAY;
	    }
	return;
	}
    /* it leaves the place to the battleship */
    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->strength > 0) && (t->boss == BOSSSHIP))
	    {
	    ship.here = 0;
	    ship.rest = SHIPDELAY;
	    return;
	    }

    if (ship.wait > 0)
	ship.wait -= 1;
    else
	{
	ship.x += ship.dir * SHIPSPEED;
	if (ship.dir * ship.x >= SHIPEND)
	    {
	    ship.dir = -ship.dir;
	    ship.wait = SHIPSTOP;
	    }
	}

    if (clockNow % 6)
	return;
    for (i = -1; i < 2; i++)
	if (hurtAt(ship.x + 0.7 * i, SHIPLANE, 0.4))
	    break;
    if (i == 2)
	return;
    ship.hits += 1;
    smokeTank(ship.x + globalxshift, PLANEY + 0.4, SHIPLANE + globalzshift, 0);
    if (ship.hits < SHIPHITS)
	return;
    ship.sinking = 1;
    for (i = 0; i < 9; i++)
	addBoom(ship.x + globalxshift + randy(1), PLANEY + 0.3 + randy(0.2), SHIPLANE + globalzshift + randy(0.3), &Googelon);
    if (mode == PLAYMODE)
	{
	Googelon.monsterScore += SHIPSCORE;
	announce(T(shipsunk));
	}
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, ship.x + globalxshift, 0, SHIPLANE + globalzshift);
#endif
}

void updateTides(void)
{
    float level;
    int i, wet, rising;

    if (tileCount == 0)
	return;
    clockNow += 1;
    level = tideLevel();
    for (i = 0; i < tileCount; i++)
	{
	wet = (level >= tiles[i].level);
	if (wet && (tiles[i].tree->type == DRYLAKE))
	    drown(tiles[i].tree);
	tiles[i].tree->type = wet ? 2 : DRYLAKE;
	}
    rising = (-cos(clockNow * TWOPI / PERIOD) > 0);
    if ((rising != wasRising) && (mode == PLAYMODE))
	announce(rising ? T(tiderises) : T(tidefalls));
    wasRising = rising;
    updateFreighter();
}

/* for the scenarios */

void setTide(int steps)
{
    clockNow = steps;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the submarine: a boat, which nothing reaches under the water       */

int isUnder(struct tank * t)
{
    return(t->boat && (t->kind == SUBMARINE) && (mainCounter % SUBPERIOD < SUBUNDER));
}

/* a new boat of the army */

void perhapsSubmarine(struct tank * t)
{
    struct tank * other;

    if ((tileCount == 0) || (alertLevel() < 2))
	return;
    for (other = tanklist->next; other != NULL; other = other->next)
	if (other->kind == SUBMARINE)
	    return;
    makeSpecial(t, SUBMARINE);
}

void submarineFires(struct tank * t, struct monsterInfo * m)
{
    float d = hypot(t->x, t->z);

    if (isUnder(t) || (m != &Googelon) || (d < 0.5))
	return;
    t->count = SUBDELAY;
    addProjectile(t->x, PLANEY + 0.45, t->z, PROJROCKET, -t->x / 16, ((m->height + m->bottom) * 0.5 - PLANEY - 0.45) / 16, -t->z / 16, accuracy, NULL);
    projectFlight->next->strong = 1;
#ifdef SOUND
    doSoundAt(getFreeSource(), TANKFIRE, AL_FALSE, t->x, 0, t->z);
#endif
}

void drawSubmarine(struct tank * t, int model)
{
    static float hull[4] = {0.14, 0.17, 0.2, 1}, tower[4] = {0.2, 0.24, 0.28, 1}, red[4] = {0.7, 0.1, 0.08, 1};
    int c = mainCounter % SUBPERIOD, i;
    float down = model ? 0 : (c < SUBUNDER - 20) ? ((c < 20) ? c / 20.0 : 1) : (c < SUBUNDER) ? (SUBUNDER - c) / 20.0 : 0;

    glPushMatrix();
    if (!model)
	{
	glTranslatef(t->x, PLANEY - 0.3 * down, t->z);
	glRotatef(t->path * 180 / PI, 0, 1, 0);
	}
    if (down < 1)
	{
	makercube(0, 0.03, 0, 0.09, 0.07, 0.42, hull);
	makercube(0, 0.03, 0.46, 0.055, 0.045, 0.06, hull);
	makercube(0, 0.03, -0.46, 0.05, 0.04, 0.06, hull);
	makercube(0, 0.09, -0.5, 0.012, 0.08, 0.04, red);
	for (i = 0; i < 4; i++)
	    makercube(0, 0.102, -0.1 - 0.08 * i, 0.04, 0.006, 0.025, tower);
	}
    makercube(0, 0.16, 0.08, 0.045, 0.08, 0.1, tower);
    makercube(0, 0.18, 0.12, 0.13, 0.008, 0.035, tower);
    /* only the periscope is always above the water */
    makercube(0.015, 0.36, 0.1, 0.008, 0.13, 0.008, hull);
    makercube(0.015, 0.48, 0.115, 0.012, 0.012, 0.022, red);
    glPopMatrix();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static void containers(int from, int to, float y, int seed)
{
    static float colors[5][4] = {{0.75, 0.2, 0.15, 1}, {0.15, 0.35, 0.65, 1}, {0.85, 0.6, 0.15, 1}, {0.25, 0.5, 0.3, 1}, {0.8, 0.8, 0.78, 1}};
    int i, j, k;

    for (i = from; i < to; i++)
	for (j = -1; j < 2; j++)
	    for (k = 0; k <= (i * 7 + j * 3 + seed) % 3; k++)
		makercube(0.155 * i, y + 0.055 + 0.11 * k, 0.1 * j, 0.073, 0.052, 0.045, colors[(i * 3 + j + k * 2 + seed + 20) % 5]);
}

/* along x; its hull is as long as 1.8 */

static void freighter(int seed)
{
    static float hull[4] = {0.55, 0.13, 0.12, 1}, black[4] = {0.12, 0.13, 0.16, 1}, white[4] = {0.92, 0.92, 0.88, 1}, blue[4] = {0.2, 0.4, 0.6, 1};

    makercube(0, 0.04, 0, 0.85, 0.06, 0.18, hull);
    makercube(0.02, 0.15, 0, 0.9, 0.06, 0.2, black);
    makercube(0.96, 0.17, 0, 0.06, 0.05, 0.11, black);
    makercube(-0.68, 0.36, 0, 0.12, 0.16, 0.17, white);
    makercube(-0.555, 0.44, 0, 0.006, 0.03, 0.15, blue);
    makercube(-0.75, 0.58, 0, 0.05, 0.08, 0.05, hull);
    containers(-3, 6, 0.21, seed);
}

/* the shapes of the harbour, at the height 0 */

void drawHarbour(struct tree * t)
{
    static float steel[4] = {0.95, 0.55, 0.1, 1}, dark[4] = {0.3, 0.3, 0.33, 1}, box[4] = {0.15, 0.35, 0.65, 1};
    int i, j;

    switch (t->treeshape)
	{
	case CARGOSHAPE:
	    glPushMatrix();
	    if (isStranded(t))
		{
		glTranslatef(0, -0.03, 0);
		glRotatef(9, 1, 0, 0);
		}
	    else if (tileCount > 0)
		glTranslatef(0, 0.04 + 0.05 * tideLevel() + 0.01 * sin(mainCounter * 0.07 + t->number), 0);
	    freighter(t->number);
	    glPopMatrix();
	    break;
	case GANTRYSHAPE:
	    for (i = -1; i < 2; i += 2)
		{
		for (j = -1; j < 2; j += 2)
		    makercube(0.24 * i, 0.55, 0.22 * j, 0.03, 0.55, 0.03, steel);
		makercube(0.24 * i, 0.3, 0, 0.02, 0.02, 0.22, steel);
		makercube(0.24 * i, 0.03, 0, 0.06, 0.03, 0.3, dark);
		}
	    /* its arm goes over the water, to the north */
	    makercube(0, 1.12, -0.45, 0.07, 0.035, 0.95, steel);
	    makercube(0, 1.35, 0, 0.025, 0.2, 0.025, steel);
	    makercube(0, 1.1, 0.3, 0.12, 0.09, 0.1, dark);
	    makercube(0, 0.93, -0.85, 0.006, 0.16, 0.006, dark);
	    makercube(0, 0.72, -0.85, 0.075, 0.052, 0.045, box);
	    break;
	case STACKSHAPE:
	    containers(-2, 3, 0, t->number);
	    glPushMatrix();
	    glTranslatef(0, 0, 0.32);
	    containers(-2, 3, 0, t->number + 4);
	    glPopMatrix();
	    break;
	}
}

void drawContainer(int color)
{
    static float colors[3][4] = {{0.8, 0.15, 0.1, 1}, {0.15, 0.35, 0.65, 1}, {0.25, 0.5, 0.3, 1}}, white[4] = {0.95, 0.95, 0.9, 1};

    makercube(0, 0, 0, 0.17, 0.12, 0.28, colors[color % 3]);
    makercube(0, 0, 0, 0.175, 0.03, 0.12, white);
}

/* the mud which the sea has left, flat on the ground */

void drawMud(void)
{
    float x, z, d;
    int i;

    if ((tileCount == 0) || (tideLevel() > 0.75))
	return;
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glBegin(GL_QUADS);
    for (i = 0; i < tileCount; i++)
	{
	x = tiles[i].tree->x + scrollX;
	z = tiles[i].tree->z + scrollZ;
	/* the last rows are the pavement of the quays */
	if ((tiles[i].tree->type != DRYLAKE) || (i % (ROWS * COLUMNS) >= (ROWS - 2) * COLUMNS) || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	/* wetter near the water */
	d = 0.35 * (tiles[i].level - tideLevel());
	glColor3f(0.36 + d, 0.29 + 0.8 * d, 0.19 + 0.5 * d);
	glVertex3f(x - 0.3, PLANEY + 0.002, z - 0.3);
	glVertex3f(x + 0.3, PLANEY + 0.002, z - 0.3);
	glVertex3f(x + 0.3, PLANEY + 0.002, z + 0.3);
	glVertex3f(x - 0.3, PLANEY + 0.002, z + 0.3);
	if (i % 5 == 0)
	    {
	    /* a pool */
	    glColor3f(0.2, 0.35, 0.5);
	    glVertex3f(x - 0.16, PLANEY + 0.0025, z);
	    glVertex3f(x, PLANEY + 0.0025, z - 0.1);
	    glVertex3f(x + 0.2, PLANEY + 0.0025, z);
	    glVertex3f(x, PLANEY + 0.0025, z + 0.12);
	    }
	}
    glEnd();
    glPopAttrib();
}

void drawFreighter(float still)
{
    float x = ship.oldX + (ship.x - ship.oldX) * still + globalxshift + scrollX, z = SHIPLANE + globalzshift + scrollZ, down = (float) ship.sinking / SINKTIME;

    if (!ship.here || (tileCount == 0) || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	return;
    glPushMatrix();
    glTranslatef(x, PLANEY - 0.8 * down, z);
    if (ship.dir < 0)
	glRotatef(180, 0, 1, 0);
    glRotatef(35 * down, 0, 0, 1);
    freighter(3);
    glPopMatrix();
}
