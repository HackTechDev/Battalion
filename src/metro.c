/*
 * metro.c
 * In the biggest cities, a train runs under the longest street which is not
 * the one of the monster. Those who walk above it break the street open; the
 * train which finds a hole derails. Until then it brings vehicles, from the
 * second star, to the stations of both ends.
 */

#include "game.h"
#include "language.h"

#define TILE	    0.5	    /* between two pieces of road */
#define MAXCELLS    44
#define MINCELLS    24
#define CARS	    3
#define TRAINSPEED  0.11
#define STOP	    45	    /* steps in a station */
#define TROOPS	    2	    /* vehicles which leave one train */
#define CROWD	    10	    /* no more of them when there are so many vehicles */
#define NEARBY	    9
#define FOOT	    0.45    /* the ground gives way so far from the monster */
#define DERAILSCORE 300
#define STATIONSCORE 50
#define FLIGHT	    26	    /* steps before the wagons are on the ground */
#define NOLINE	    -1

/* the places are relative to the ground */
static int cells = NOLINE, alongX;
static float startX, startZ;
static char holes[MAXCELLS];
static struct { int there, closed; float x, z; } stations[2];
static struct { int on, dir, wait, troops; float place, before; } train;
static struct { int age; float x, z; } wreck;
static int came;	    /* vehicles brought by the trains */

static int metroCity(int city)
{
    return((city == 3) || (city == 4) || (city == 7) || (city == 10) || (city == 12) || (city == MEGACITY));
}

static int isRoad(float x, float z)
{
    int i;

    for (i = 0; roadSystem[i].type != NULLROAD; i++)
	if ((fabs(roadSystem[i].x - x) < 0.1) && (fabs(roadSystem[i].y - z) < 0.1))
	    return(1);
    return(0);
}

static float cellX(float n)
{
    return(startX + (alongX ? n * TILE : 0));
}

static float cellZ(float n)
{
    return(startZ + (alongX ? 0 : n * TILE));
}

/* on one side of the street, near an end of the line */

static void placeStation(int which)
{
    int i, side;
    float x, z;

    stations[which].there = stations[which].closed = 0;
    for (i = 1; i < cells / 3; i++)
	for (side = -1; side < 2; side += 2)
	    {
	    x = cellX(which ? cells - 1 - i : i) + (alongX ? 0 : 0.55 * side);
	    z = cellZ(which ? cells - 1 - i : i) + (alongX ? 0.55 * side : 0);
	    if (isRoad(x, z) || isRoad(x + (alongX ? 0 : 0.2 * side), z + (alongX ? 0.2 * side : 0)) || !freePlace(x, z, 0.7))
		continue;
	    stations[which].there = 1;
	    stations[which].x = x;
	    stations[which].z = z;
	    return;
	    }
}

/* a city has just been read: the world has not moved yet */

void placeMetro(int city)
{
    float x, z, best = 0, value, side;
    int i, n, axis;

    cells = NOLINE;
    memset(holes, 0, sizeof(holes));
    memset(&train, 0, sizeof(train));
    memset(stations, 0, sizeof(stations));
    wreck.age = came = 0;
    if (ownGame || dailyGame || arenaGame || challengeGame || editing || !metroCity(city) || (roadSystem == NULL))
	return;
    for (i = 0; roadSystem[i].type != NULLROAD; i++)
	for (axis = 0; axis < 2; axis++)
	    {
	    x = roadSystem[i].x;
	    z = roadSystem[i].y;
	    side = fabs(axis ? z : x);
	    /* not the street where the monster begins, nor one of the suburbs */
	    if ((side < 2) || (side > 11) || (fabs(axis ? x : z) > 12))
		continue;
	    for (n = 0; (n < MAXCELLS) && isRoad(x + (axis ? n * TILE : 0), z + (axis ? 0 : n * TILE)); n++)
		;
	    value = n - 0.8 * side;
	    if ((n >= MINCELLS) && (value > best))
		{
		best = value;
		cells = n;
		alongX = axis;
		startX = x;
		startZ = z;
		}
	    }
    if (cells == NOLINE)
	return;
    placeStation(0);
    placeStation(1);
    train.on = 1;
    train.dir = 1;
    train.wait = STOP;
}

/* where it can be broken: the nearest piece of the street */

int metroThere(float * x, float * z)
{
    if (cells == NOLINE)
	return(0);
    *x = cellX(cells / 2) + globalxshift;
    *z = cellZ(cells / 2) + globalzshift;
    return(1);
}

int metroStation(int which, float * x, float * z)
{
    *x = stations[which].x + globalxshift;
    *z = stations[which].z + globalzshift;
    return((cells != NOLINE) && stations[which].there && !stations[which].closed);
}

int metroHoles(void)
{
    int i, n = 0;

    for (i = 0; i < cells; i++)
	n += holes[i];
    return(n);
}

int metroTroops(void)
{
    return(came);
}

int metroRuns(void)
{
    return((cells != NOLINE) && train.on);
}

/* somebody walks there; the digger breaks the tunnel from below */

static void walk(struct monsterInfo * m, float x, float z)
{
    int i, broken = 0;
    float along, across;

    if (m->monsterIsDead || (m->monster == FLUTTER) || isFlying(m) || (m->hill > 0.3) || ((m == &Googelon) && climbing()))
	return;
    along = alongX ? x - globalxshift - startX : z - globalzshift - startZ;
    across = alongX ? z - globalzshift - startZ : x - globalxshift - startX;
    if (fabs(across) < FOOT)
	for (i = 0; i < cells; i++)
	    if (!holes[i] && (fabs(along - i * TILE) < FOOT))
		{
		holes[i] = 1;
		broken = 1;
		cutRoads(cellX(i) + globalxshift, cellZ(i) + globalzshift, 0.1, 0.1);
		smokeFeet(cellX(i) + globalxshift, cellZ(i) + globalzshift);
		}
    for (i = 0; i < 2; i++)
	if (stations[i].there && !stations[i].closed && (hypot(x - globalxshift - stations[i].x, z - globalzshift - stations[i].z) < 0.6))
	    {
	    stations[i].closed = broken = 1;
	    smokeTank(stations[i].x + globalxshift, PLANEY + 0.1, stations[i].z + globalzshift, 0);
	    if (mode == PLAYMODE)
		m->monsterScore += STATIONSCORE;
	    }
    if (!broken)
	return;
    if ((metroHoles() > 0) && train.on && (m == &Googelon) && !wreck.age && (metroHoles() <= 3))
	announce(T(metroopen));
    shakeGround(x, z, 0.4);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, x, 0, z);
#endif
}

/* the wagons fly out of the hole */

static void derail(int cell)
{
    struct tree * t;
    float x, z;

    train.on = 0;
    wreck.age = 1;
    wreck.x = cellX(cell);
    wreck.z = cellZ(cell);
    x = wreck.x + globalxshift;
    z = wreck.z + globalzshift;
    addBoom(x, PLANEY + 0.2, z, NULL);
    smokeTank(x, PLANEY + 0.2, z, 0);
    shakeGround(x, z, 0.8);
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && t->intact && !isBridge(t) && (hypot(t->x - x, t->z - z) < 1.2))
	    hitTree(t, &Googelon, 1);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, x, 0, z);
#endif
    if (mode != PLAYMODE)
	return;
    Googelon.monsterScore += DERAILSCORE;
    announce(T(metroderail));
}

static int crowd(void)
{
    struct tank * t;
    int n = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	n += (t->damage > 0) && (hypot(t->x, t->z) < NEARBY);
    return(n);
}

/* the train is in a station */

static void unload(void)
{
    int which = (train.dir > 0) ? 1 : 0;
    float x, z;

    if ((train.troops <= 0) || (train.wait % 18) || !metroStation(which, &x, &z))
	return;
    train.troops -= 1;
    addNewTank(targets, x, z, (rand() % 3) ? TANK : LAUNCHER, tanklist, treelist, armyAge(), firingDelay, &Googelon);
    smokeFeet(x, z);
    if (came == 0)
	announce(T(metrotroops));
    came += 1;
}

/* one step */

void updateMetro(void)
{
    struct targetInfo * r;
    float head;
    int i;

    if (cells == NOLINE)
	return;
    if ((wreck.age > 0) && (wreck.age < FLIGHT))
	wreck.age += 1;
    walk(&Googelon, 0, 0);
    for (r = targets->next; r != NULL; r = r->next)
	walk(&r->monster, r->x, r->z);
    if (!train.on)
	return;

    train.before = train.place;
    if (train.wait > 0)
	{
	unload();
	if (--train.wait == 0)
	    train.dir = (train.place > cells / 2) ? -1 : 1;
	return;
	}
    train.place += train.dir * TRAINSPEED / TILE;
    head = train.place + train.dir * CARS / 2.0;
    for (i = 0; i < cells; i++)
	if (holes[i] && (fabs(head - i) < 0.6))
	    {
	    derail(i);
	    return;
	    }
    if ((head <= 0) || (head >= cells - 1))
	{
	train.wait = STOP;
	train.troops = ((mode == PLAYMODE) && !withoutArmy() && !defendGame && (alertLevel() >= 2) && (crowd() < CROWD)) ? TROOPS : 0;
	return;
	}
    /* it is felt through the ground */
    if ((fabs(cellX(train.place) + globalxshift) < 1.5) && (fabs(cellZ(train.place) + globalzshift) < 1.5))
	addShake(0, 0, 0.12);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

/* a flat rectangle on the street: along and across it, from its middle */

static void patch(float n, float from, float to, float left, float right, float y)
{
    float x = cellX(n) + globalxshift + scrollX, z = cellZ(n) + globalzshift + scrollZ;

    y += PLANEY;
    if (alongX)
	{
	glVertex3f(x + from, y, z + left);
	glVertex3f(x + to, y, z + left);
	glVertex3f(x + to, y, z + right);
	glVertex3f(x + from, y, z + right);
	}
    else
	{
	glVertex3f(x + left, y, z + from);
	glVertex3f(x + left, y, z + to);
	glVertex3f(x + right, y, z + to);
	glVertex3f(x + right, y, z + from);
	}
}

/* the grilles of the street, lit by the train, and the holes; right above the
   roads, before what stands on the ground */

void drawMetroGround(float still)
{
    float n, light;
    int i, j;

    if ((cells == NOLINE) || (lod < 0))
	return;
    n = train.before + (train.place - train.before) * still;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glBegin(GL_QUADS);
    for (i = 0; i < cells; i++)
	{
	if (holes[i])
	    {
	    glColor3f(0.42, 0.37, 0.3);
	    patch(i, -0.29, 0.29, -0.3, 0.3, 0.004);
	    glColor3f(0.07, 0.07, 0.08);
	    patch(i, -0.26, 0.26, -0.24, 0.24, 0.005);
	    /* the wall which is seen, and the rails at the bottom */
	    glColor3f(0.25, 0.24, 0.23);
	    patch(i, -0.26, 0.26, -0.24, -0.15, 0.006);
	    glColor3f(0.5, 0.5, 0.52);
	    patch(i, -0.26, 0.26, -0.06, -0.04, 0.006);
	    patch(i, -0.26, 0.26, 0.1, 0.12, 0.006);
	    glColor3f(0.24, 0.17, 0.1);
	    for (j = -1; j < 2; j++)
		patch(i, j * 0.17 - 0.03, j * 0.17 + 0.03, -0.11, 0.17, 0.0055);
	    }
	else if (i % 2)
	    {
	    light = train.on ? 1 - fabs(n - i) / 2.6 : 0;
	    if (light < 0)
		light = 0;
	    for (j = -1; j < 2; j++)
		{
		glColor3f(0.12 + 0.88 * light, 0.12 + 0.72 * light, 0.14 + 0.2 * light);
		patch(i, j * 0.07 - 0.02, j * 0.07 + 0.02, 0.09, 0.2, 0.004);
		}
	    }
	}
    glEnd();
    glPopAttrib();
    glColor3f(1, 1, 1);
}

static void drawWagon(void)
{
    static float body[4] = {0.85, 0.87, 0.9, 1}, band[4] = {0.1, 0.45, 0.75, 1}, glass[4] = {0.1, 0.13, 0.18, 1}, wheel[4] = {0.15, 0.15, 0.16, 1};

    makercube(0, 0.15, 0, 0.11, 0.1, 0.27, body);
    makercube(0, 0.09, 0, 0.113, 0.025, 0.272, band);
    makercube(0, 0.18, 0, 0.114, 0.035, 0.22, glass);
    makercube(0, 0.18, 0, 0.08, 0.035, 0.274, glass);
    makercube(0, 0.03, 0.15, 0.09, 0.03, 0.05, wheel);
    makercube(0, 0.03, -0.15, 0.09, 0.03, 0.05, wheel);
}

static void drawStation(int closed)
{
    static float stone[4] = {0.72, 0.7, 0.66, 1}, dark[4] = {0.08, 0.08, 0.1, 1}, green[4] = {0.12, 0.42, 0.3, 1};
    static float sign[4] = {0.95, 0.8, 0.15, 1}, letter[4] = {0.1, 0.1, 0.3, 1};
    int i;

    if (closed)
	{
	for (i = 0; i < 6; i++)
	    makercube(0.14 * sin(i * 2.1), 0.03, 0.16 * cos(i * 1.7), 0.07, 0.03 + 0.01 * (i % 3), 0.06, (i % 2) ? stone : green);
	return;
	}
    makercube(0, 0.01, 0, 0.17, 0.01, 0.24, dark);
    for (i = 0; i < 4; i++)
	makercube(0, 0.024 - 0.004 * i, 0.2 - 0.09 * i, 0.15, 0.004, 0.03, stone);
    makercube(-0.18, 0.09, 0, 0.02, 0.09, 0.26, green);
    makercube(0.18, 0.09, 0, 0.02, 0.09, 0.26, green);
    makercube(0, 0.09, -0.26, 0.2, 0.09, 0.02, green);
    makercube(0.18, 0.3, 0.26, 0.015, 0.3, 0.015, green);
    makercube(0.18, 0.66, 0.26, 0.11, 0.1, 0.02, sign);
    /* the letter M */
    for (i = -1; i < 2; i += 2)
	{
	makercube(0.18, 0.66, 0.26 + 0.022 * i, 0.075, 0.012, 0.002, sign);
	makercube(0.12, 0.66, 0.26 + 0.022 * i, 0.012, 0.065, 0.004, letter);
	makercube(0.24, 0.66, 0.26 + 0.022 * i, 0.012, 0.065, 0.004, letter);
	makercube(0.155, 0.685, 0.26 + 0.022 * i, 0.016, 0.025, 0.004, letter);
	makercube(0.205, 0.685, 0.26 + 0.022 * i, 0.016, 0.025, 0.004, letter);
	makercube(0.18, 0.66, 0.26 + 0.022 * i, 0.014, 0.025, 0.004, letter);
	}
}

void drawMetro(float still)
{
    float t, a, y;
    int i;

    if (cells == NOLINE)
	return;
    for (i = 0; i < 2; i++)
	if (stations[i].there)
	    {
	    glPushMatrix();
	    glTranslatef(stations[i].x + globalxshift + scrollX, PLANEY, stations[i].z + globalzshift + scrollZ);
	    if (alongX)
		glRotatef(90, 0, 1, 0);
	    drawStation(stations[i].closed);
	    glPopMatrix();
	    }
    if (wreck.age == 0)
	return;
    t = (wreck.age >= FLIGHT) ? 1 : (wreck.age + still) / FLIGHT;
    for (i = 0; i < CARS; i++)
	{
	a = 0.7 + i * 2.2;
	y = 0.02 + (1.5 + 0.3 * i) * 4 * t * (1 - t);
	glPushMatrix();
	glTranslatef(wreck.x + globalxshift + scrollX + 0.6 * t * sin(a), PLANEY + y, wreck.z + globalzshift + scrollZ + 0.6 * t * cos(a));
	glRotatef(i * 65 + 300 * t, 0, 1, 0);
	glRotatef(360 * t + (i == 1) * 90 * t, 0, 0, 1);
	if (i == 1)
	    glTranslatef(0.11 * t, -0.15 * t, 0);
	drawWagon();
	glPopMatrix();
	}
    glColor3f(1, 1, 1);
}
