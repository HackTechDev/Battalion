/*
 * traps.c
 * what the army hides in the ground: mines, nets under leaves and pits under
 * branches. They can be seen by who looks at the ground, and what hits the
 * ground destroys them. Always at the same places in a city
 */

#include "game.h"
#include "language.h"

enum { NOTRAP, MINE, SNARE, PIT };

#define MAXTRAPS    12
#define FIRSTTRAPS  1	    /* none in the first city */
#define NEARSTART   3.5
#define FARTRAPS    15
#define TRAPSIZE    0.3	    /* a monster steps on it when its middle is so near */
#define MINEWOUND   7
#define PITTIME     90	    /* steps in the pit */
#define PITDEPTH    0.55
#define CLIMBOUT    10	    /* steps won each time the monster turns the other way */

/* relative to the ground */
static struct { float x, z; int kind; } traps[MAXTRAPS];
static int pitTime, side, lastHead;
static float depth, oldDepth;
static unsigned int randomState;

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

static int trapNear(float x, float z)
{
    int i;

    for (i = 0; i < MAXTRAPS; i++)
	if (traps[i].kind && (hypot(traps[i].x - x, traps[i].z - z) < 2))
	    return(1);
    return(0);
}

void placeTraps(int city)
{
    int i, tries, wanted = 4 + city;
    float x, z, r, a;

    memset(traps, 0, sizeof(traps));
    pitTime = side = 0;
    depth = oldDepth = 0;
    lastHead = Googelon.headHorzRotate;
    if (!generalHere() || (city < FIRSTTRAPS))
	return;
    if (wanted > MAXTRAPS)
	wanted = MAXTRAPS;
    randomState = 1234567u + 7919u * city;
    for (i = 0; i < wanted; i++)
	for (tries = 0; tries < 60; tries++)
	    {
	    r = NEARSTART + (FARTRAPS - NEARSTART) * dice(1000) / 1000.0;
	    a = dice(3600) * PI / 1800;
	    x = r * sin(a);
	    z = r * cos(a);
	    if (freePlace(x, z, 0.42) && !trapNear(x, z))
		{
		traps[i].x = x;
		traps[i].z = z;
		traps[i].kind = MINE + i % 3;
		break;
		}
	    }
}

/* for the tests */

void putTrap(int which, float x, float z)
{
    traps[0].kind = which;
    traps[0].x = x - globalxshift;
    traps[0].z = z - globalzshift;
}

int trapsLeft(void)
{
    int i, n = 0;

    for (i = 0; i < MAXTRAPS; i++)
	n += (traps[i].kind != NOTRAP);
    return(n);
}

/* steps during which the monster cannot walk */

int inPit(void)
{
    return(pitTime);
}

float pitDepth(float now)
{
    return(oldDepth + (depth - oldDepth) * now);
}

/* does it walk on the ground? */

static int steps(struct monsterInfo * m)
{
    return(!m->monsterIsDead && !isHidden(m) && (m->monster != VAPOUR) && (m->monster != FLUTTER) && (m->monster != MEDUSAR) &&
	   (footOf(m) < 0.15) && (dodgeWound(m) > 0) && (gripHeight(m, 1) < 0.1));
}

static void explode(int i, int score)
{
    float x = traps[i].x + globalxshift, z = traps[i].z + globalzshift;

    traps[i].kind = NOTRAP;
    addBoom(x, PLANEY + 0.05, z, NULL);
    if (score)
	Googelon.monsterScore += score;
#ifdef SOUND
    doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE, x, 0, z);
#endif
}

static void spring(int i, struct monsterInfo * m)
{
    int which = traps[i].kind;

    if (which == MINE)
	{
	m->energyRemaining -= woundOf(m, MINEWOUND);
	addShake(traps[i].x + globalxshift, traps[i].z + globalzshift, 0.7);
	explode(i, 0);
	announce(T(mine));
	return;
	}
    /* the others only hold the first player */
    if (m != &Googelon)
	return;
    traps[i].kind = NOTRAP;
    if (which == SNARE)
	{
	catchInNet();
	return;
	}
    pitTime = PITTIME;
    side = 0;
    announce(T(pit));
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, 0, 0, 0);
#endif
}

/* one step */

void updateTraps(void)
{
    struct targetInfo * second = secondPlayer();
    int i, turning = Googelon.headHorzRotate - lastHead;
    float x, z;

    lastHead = Googelon.headHorzRotate;
    turning = (abs(turning) > 1800) ? 0 : (turning > 0) - (turning < 0);
    oldDepth = depth;
    if (pitTime > 0)
	{
	pitTime -= 1;
	if ((turning != 0) && (turning != side))
	    {
	    pitTime -= CLIMBOUT;
	    side = turning;
	    }
	if ((pitTime < 0) || Googelon.monsterIsDead)
	    pitTime = 0;
	depth += (PITDEPTH - depth) * 0.4;
	}
    else
	depth = (depth > 0.07) ? depth - 0.07 : 0;

    for (i = 0; i < MAXTRAPS; i++)
	{
	if (!traps[i].kind)
	    continue;
	x = traps[i].x + globalxshift;
	z = traps[i].z + globalzshift;
	if ((hypot(x, z) < TRAPSIZE) && steps(&Googelon))
	    spring(i, &Googelon);
	else if ((second != NULL) && (traps[i].kind == MINE) && (hypot(x - second->x, z - second->z) < TRAPSIZE) && steps(&second->monster))
	    spring(i, &second->monster);
	/* far from the feet, only a weapon can hurt it */
	else if ((hypot(x, z) > Googelon.width + 0.15) && hurtAt(traps[i].x, traps[i].z, 0.1))
	    {
	    if (traps[i].kind == MINE)
		explode(i, 15);
	    else
		{
		traps[i].kind = NOTRAP;
		Googelon.monsterScore += 10;
		}
	    announce(T(trapgone));
	    }
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing: discreet, flat on the ground                            */

static void disc(float x, float z, float radius, float y, const float * color)
{
    int j;

    glColor3fv(color);
    glBegin(GL_TRIANGLE_FAN);
    for (j = 0; j < 10; j++)
	glVertex3f(x + radius * sin(j * TWOPI / 10), y, z + radius * cos(j * TWOPI / 10));
    glEnd();
}

void drawTraps(void)
{
    static const float earth[3] = {0.33, 0.27, 0.16}, metal[3] = {0.22, 0.24, 0.2}, red[3] = {1, 0.15, 0.05};
    static const float leaf[3][3] = {{0.2, 0.38, 0.1}, {0.42, 0.4, 0.12}, {0.13, 0.28, 0.08}}, black[3] = {0.04, 0.03, 0.02};
    float x, z, y = PLANEY + 0.006, a;
    int i, j;

    if (lod < 0)
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_LINE_BIT);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);

    if (depth > 0.02)
	disc(0, 0, 0.5, y, black);
    for (i = 0; i < MAXTRAPS; i++)
	{
	x = traps[i].x + globalxshift + scrollX;
	z = traps[i].z + globalzshift + scrollZ;
	if (!traps[i].kind || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	if (traps[i].kind == MINE)
	    {
	    disc(x, z, 0.11, y, earth);
	    disc(x, z, 0.06, y, metal);
	    if ((mainCounter + 13 * i) % 60 < 8)
		disc(x, z, 0.03, y, red);
	    continue;
	    }
	/* leaves for the net, branches for the pit */
	for (j = 0; j < 14; j++)
	    {
	    a = j * 2.4 + i;
	    if (traps[i].kind == SNARE)
		disc(x + 0.075 * sqrt(j) * sin(a), z + 0.075 * sqrt(j) * cos(a), 0.045, y, leaf[(i + j) % 3]);
	    else
		{
		glColor3fv(leaf[(j % 4) ? 1 : 0]);
		glLineWidth(2);
		glBegin(GL_LINES);
		glVertex3f(x - 0.3 + 0.045 * j, y, z - 0.28 + 0.04 * sin(a));
		glVertex3f(x - 0.3 + 0.045 * (j + sin(a)), y, z + 0.28 + 0.04 * cos(a));
		glEnd();
		}
	    }
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}
