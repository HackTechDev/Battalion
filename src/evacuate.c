/*
 * evacuate.c
 * From the second star, the inhabitants leave the city: buses follow the
 * streets to their end, and a helicopter takes people on board before it flies
 * away. Each one which leaves calms the army down; stopping it gives points.
 * Drawn like the traffic, with their own random numbers.
 */

#include "game.h"
#include "language.h"

#define BUSES	    4
#define BUSSPEED    0.045
#define BUSDELAY    60	    /* steps between two of them */
#define TILE	    0.5	    /* between two pieces of road */
#define LONGROAD    10	    /* pieces, before the end of the road is an exit */
#define LONGTRIP    700	    /* steps */
#define GONE	    14	    /* so far from the monster, it is saved */
#define PEOPLESCORE 200
#define CALMS	    8	    /* taken from the alert */
#define BOARDING    220	    /* steps on the ground */
#define RISING	    0.04
#define CRUISE	    2.2
#define FLYSPEED    0.06

/* the places are relative to the ground */
static struct
    {
    int wait, on, age, tiles;
    float x, z, oldx, oldz, left;
    int dirx, dirz;
    } buses[BUSES];

static struct { int on, age; float x, y, z, oldx, oldy, oldz, dirx, dirz; } copter;

static int started, saved, stopped;
static unsigned int randomState = 1;

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

void resetEvacuation(int city)
{
    memset(buses, 0, sizeof(buses));
    memset(&copter, 0, sizeof(copter));
    started = saved = stopped = 0;
    randomState = 77 + 13 * city;
}

int peopleSaved(void)
{
    return(saved);
}

int busesStopped(void)
{
    return(stopped);
}

/* those which are in the city; the place is the one of the last of them */

int evacuating(float * x, float * z)
{
    int i, count = 0;

    for (i = 0; i < BUSES; i++)
	if (buses[i].on)
	    {
	    count += 1;
	    *x = buses[i].x + globalxshift;
	    *z = buses[i].z + globalzshift;
	    }
    if (copter.on)
	{
	count += 1;
	*x = copter.x + globalxshift;
	*z = copter.z + globalzshift;
	}
    return(count);
}

/* the place of the number n of them, or 0 when there is none left */

int evacueePlace(int n, float * x, float * z)
{
    int i;

    for (i = 0; i < BUSES; i++)
	if (buses[i].on && (n-- == 0))
	    {
	    *x = buses[i].x + globalxshift;
	    *z = buses[i].z + globalzshift;
	    return(1);
	    }
    *x = copter.x + globalxshift;
    *z = copter.z + globalzshift;
    return(copter.on && (n == 0));
}

static float away(float x, float z)
{
    return(hypot(x + globalxshift, z + globalzshift));
}

/* near enough to be seen, not under the feet of the monster */

static int goodPlace(float x, float z)
{
    float d = away(x, z);

    return((d > 3.5) && (d < 9));
}

static void startBus(int i)
{
    int try, count = 0, r;

    for (r = 0; (roadSystem != NULL) && (roadSystem[r].type != NULLROAD); r++)
	count += 1;
    for (try = 0; (try < 60) && (count > 0); try++)
	{
	r = dice(count);
	if ((roadSystem[r].type > 1) || !goodPlace(roadSystem[r].x, roadSystem[r].y))
	    continue;
	buses[i].x = buses[i].oldx = roadSystem[r].x;
	buses[i].z = buses[i].oldz = roadSystem[r].y;
	buses[i].dirx = buses[i].dirz = 0;
	buses[i].left = 0;
	buses[i].age = buses[i].tiles = 0;
	buses[i].on = 1;
	return;
	}
}

static void startCopter(void)
{
    struct tree * t;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && t->intact && !isDefense(t) && (t->treeshape != BASESHAPE) && !isBridge(t) && (t->treeshape < 31) && goodPlace(t->x - globalxshift, t->z - globalzshift) &&
	    freePlace(t->x + 0.9, t->z, 0.55))
	    {
	    copter.x = copter.oldx = t->x + 0.9 - globalxshift;
	    copter.z = copter.oldz = t->z - globalzshift;
	    copter.y = copter.oldy = 0.15;
	    copter.age = 0;
	    copter.on = 1;
	    return;
	    }
}

static void leaves(void)
{
    saved += 1;
    calmAlert(CALMS);
    announce(T(evacsaved));
}

static void isStopped(float x, float y, float z)
{
    x += globalxshift;
    z += globalzshift;
    addBoom(x, PLANEY + y, z, NULL);
    smokeTank(x, PLANEY + y, z, 0);
    leaveBuilding(x, z);
    stopped += 1;
    Googelon.monsterScore += PEOPLESCORE;
    raiseAlert(1);
    announce(T(evacstopped));
#ifdef SOUND
    doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE, x, 0, z);
#endif
}

/* on a piece of road: the way which leads the farthest from the monster,
   straight on if it does not matter. Returns 0 at the end of the road */

static int chooseStreet(int i)
{
    static const int ways[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    float value, best = -1000;
    int k, dx, dz, choice = -1;

    for (k = 0; k < 4; k++)
	{
	dx = ways[k][0];
	dz = ways[k][1];
	if (((dx == -buses[i].dirx) && (dz == -buses[i].dirz)) ||
	    !roadGoes(buses[i].x + dx * TILE, buses[i].z + dz * TILE, dx, dz))
	    continue;
	value = away(buses[i].x + dx * TILE, buses[i].z + dz * TILE) + ((dx == buses[i].dirx) && (dz == buses[i].dirz) ? 0.6 : 0);
	if (value > best)
	    {
	    best = value;
	    choice = k;
	    }
	}
    if (choice < 0)
	return(0);
    buses[i].dirx = ways[choice][0];
    buses[i].dirz = ways[choice][1];
    buses[i].left = TILE;
    buses[i].tiles += 1;
    return(1);
}

static void updateBus(int i)
{
    float step = BUSSPEED;

    buses[i].oldx = buses[i].x;
    buses[i].oldz = buses[i].z;
    if (!buses[i].on)
	return;
    buses[i].age += 1;
    if (hurtAt(buses[i].x, buses[i].z, 0.12))
	{
	buses[i].on = 0;
	isStopped(buses[i].x, 0.15, buses[i].z);
	return;
	}
    if ((away(buses[i].x, buses[i].z) > GONE) || (buses[i].age > LONGTRIP))
	{
	buses[i].on = 0;
	leaves();
	return;
	}
    if (buses[i].left <= 0)
	{
	/* a dead end near the start: it turns back */
	if (!chooseStreet(i))
	    {
	    if (buses[i].tiles >= LONGROAD)
		{
		buses[i].on = 0;
		leaves();
		}
	    buses[i].dirx = buses[i].dirz = 0;
	    return;
	    }
	}
    if (step > buses[i].left)
	step = buses[i].left;
    buses[i].x += buses[i].dirx * step;
    buses[i].z += buses[i].dirz * step;
    buses[i].left -= step;
    if (buses[i].left < 0.001)
	buses[i].left = 0;
}

/* in the air, what flies through it, and the arms of a monster on a tower */

static int hitInTheAir(void)
{
    struct projectile * p;
    float x = copter.x + globalxshift, z = copter.z + globalzshift, y = PLANEY + copter.y;

    for (p = projectFlight->next; p != NULL; p = p->next)
	if ((p->mine != NULL) && (fabs(p->y - y) < 0.4) && (hypot(p->x - x, p->z - z) < 0.45))
	    return(1);
    return((Googelon.bottom > PLANEY + 0.6) && !Googelon.monsterIsDead && (hypot(x, z) < 0.8) && (Googelon.bottom < y) && (Googelon.height > y));
}

static void updateCopter(void)
{
    float d;

    copter.oldx = copter.x;
    copter.oldy = copter.y;
    copter.oldz = copter.z;
    if (!copter.on)
	return;
    copter.age += 1;
    if ((copter.y < 0.5) ? hurtAt(copter.x, copter.z, 0.25) : hitInTheAir())
	{
	copter.on = 0;
	isStopped(copter.x, copter.y, copter.z);
	return;
	}
    if (copter.age < BOARDING)
	{
	if (copter.age % 12 == 0)
	    leaveBuilding(copter.x - 0.9 + globalxshift, copter.z + globalzshift);
	d = away(copter.x, copter.z);
	if (d > 0.1)
	    {
	    copter.dirx = (copter.x + globalxshift) / d;
	    copter.dirz = (copter.z + globalzshift) / d;
	    }
	return;
	}
    if (copter.y < CRUISE)
	copter.y += RISING;
    if (copter.y > 0.8)
	{
	copter.x += copter.dirx * FLYSPEED;
	copter.z += copter.dirz * FLYSPEED;
	}
    if (away(copter.x, copter.z) > GONE)
	{
	copter.on = 0;
	leaves();
	}
}

/* one step */

void updateEvacuation(void)
{
    int i;

    if ((mode != PLAYMODE) || withoutArmy() || challengeGame || Googelon.monsterIsDead)
	return;
    if (!started && (alertLevel() >= 2))
	{
	started = 1;
	for (i = 0; i < BUSES; i++)
	    buses[i].wait = 1 + i * BUSDELAY;
	startCopter();
	announce(T(evacuation));
	}
    for (i = 0; i < BUSES; i++)
	{
	if ((buses[i].wait > 0) && (--buses[i].wait == 0))
	    startBus(i);
	updateBus(i);
	}
    updateCopter();
}

static void drawBus(void)
{
    static float body[4] = {0.98, 0.78, 0.1, 1}, glass[4] = {0.15, 0.2, 0.3, 1}, roof[4] = {0.95, 0.95, 0.95, 1};
    int i;

    makercubenobtm(0, 0.09, 0, 0.075, 0.065, 0.24, body);
    makercubenobtm(0, 0.165, 0, 0.07, 0.012, 0.23, roof);
    for (i = -2; i < 3; i++)
	makercube(0, 0.115, 0.09 * i, 0.077, 0.022, 0.034, glass);
    makercube(0, 0.115, 0.23, 0.06, 0.025, 0.012, glass);
}

static void drawCopter(float turn)
{
    static float white[4] = {0.95, 0.95, 0.97, 1}, red[4] = {0.85, 0.1, 0.1, 1}, glass[4] = {0.2, 0.3, 0.45, 1}, dark[4] = {0.25, 0.25, 0.28, 1};

    makercube(0, 0, 0, 0.13, 0.12, 0.2, white);
    makercube(0, 0.03, 0.19, 0.1, 0.07, 0.05, glass);
    makercube(0, 0.03, -0.36, 0.035, 0.035, 0.18, white);
    makercube(0, 0.1, -0.52, 0.015, 0.09, 0.04, red);
    /* a red cross on each side */
    makercube(0, 0, -0.03, 0.133, 0.055, 0.018, red);
    makercube(0, 0, -0.03, 0.133, 0.018, 0.055, red);
    makercube(0.1, -0.14, 0, 0.012, 0.012, 0.2, dark);
    makercube(-0.1, -0.14, 0, 0.012, 0.012, 0.2, dark);
    makercube(0, 0.14, 0, 0.015, 0.03, 0.015, dark);
    glRotatef(turn, 0, 1, 0);
    makercube(0, 0.18, 0, 0.5, 0.006, 0.025, dark);
    makercube(0, 0.18, 0, 0.025, 0.006, 0.5, dark);
}

void drawEvacuation(float still)
{
    float x, z;
    int i;

    for (i = 0; i < BUSES; i++)
	{
	if (!buses[i].on)
	    continue;
	x = buses[i].oldx + (buses[i].x - buses[i].oldx) * still - 0.1 * buses[i].dirz + globalxshift + scrollX;
	z = buses[i].oldz + (buses[i].z - buses[i].oldz) * still + 0.1 * buses[i].dirx + globalzshift + scrollZ;
	if ((fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	glPushMatrix();
	glTranslatef(x, PLANEY, z);
	glRotatef(buses[i].dirx ? buses[i].dirx * 90 : (buses[i].dirz >= 0) ? 0 : 180, 0, 1, 0);
	drawBus();
	glPopMatrix();
	}
    if (!copter.on)
	return;
    x = copter.oldx + (copter.x - copter.oldx) * still + globalxshift + scrollX;
    z = copter.oldz + (copter.z - copter.oldz) * still + globalzshift + scrollZ;
    if ((fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	return;
    glPushMatrix();
    glTranslatef(x, PLANEY + copter.oldy + (copter.y - copter.oldy) * still, z);
    glRotatef(atan2(copter.dirx, copter.dirz) * 180 / PI, 0, 1, 0);
    if (underSea())
	{
	glRotatef(180, 0, 1, 0);
	drawPocketSubmarine(0);
	}
    else
	drawCopter((copter.age + still) * ((copter.age < BOARDING - 60) ? 7 : 41));
    glPopMatrix();
}
