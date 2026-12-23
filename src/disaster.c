/*
 * disaster.c
 * once in each city, an earthquake, a tornado or an eruption, which strikes
 * the city, the army and the monsters. The moment and the kind are drawn
 * with its own random numbers
 */

#include "game.h"
#include "language.h"

#define SOONEST	    1500    /* steps before it comes */
#define LATEST	    4000
#define QUAKETIME   150
#define TORNADOTIME 500
#define WARNTIME    75
#define TORNADOSPEED 0.05
#define FUNNEL	    0.9	    /* what is nearer is caught */
#define PULL	    2.5	    /* and what is nearer is drawn */

static int kind;	    /* the current one, 0 = none */
static int left;	    /* steps before the end */
static int warning;	    /* steps before it begins */
static int next;	    /* steps before it comes */
static float tx, tz, course;/* the tornado, relative to the ground */
static unsigned int randomState = 1, seed;

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

/* when the program starts */

void seedDisasters(unsigned int value)
{
    seed = value;
}

unsigned int disasterSeed(void)
{
    return(seed);
}

/* at the beginning of a city; the city of the day has always the same one */

void planDisaster(int city)
{
    randomState = 4321 + 17 * city + (dailyGame ? 0 : seed++);
    dice(2);
    kind = left = warning = 0;
    next = SOONEST + dice(LATEST - SOONEST);
}

int currentDisaster(void)
{
    return(kind);
}

void startDisaster(int which)
{
    float a = dice(628) * 0.01;

    if ((which == ERUPTION) && !volcanoHere())
	which = QUAKE;
    if ((which == TORNADO) && underSea())
	which = QUAKE;
    if (which == ERUPTION)
	{
	startEruption();
	return;
	}

    kind = which;
    warning = WARNTIME;
    if (kind == TORNADO)
	{
	left = TORNADOTIME;
	announce(T(tornado));
	/* it comes from the horizon, and passes near the monster */
	tx = 9 * sin(a) - globalxshift;
	tz = 9 * cos(a) - globalzshift;
	course = a + PI + (dice(60) - 30) * 0.01;
	}
    else
	{
	left = QUAKETIME;
	announce(T(quake));
	}
}

static void hurt(struct monsterInfo * m, float energy)
{
    if (!m->monsterIsDead && !isHidden(m))
	m->energyRemaining -= energy * rageWound(m) * plantWound(m);	/* the resistance does not help */
}

/* the tremors: what flies feels nothing */

static void shakeCity(void)
{
    struct tree * t;
    struct tank * tank;
    struct targetInfo * target;
    float x, z;

    shakeGround(0, 0, 0.9);
    if (left % 6)
	return;

#ifdef SOUND
    if (left % 30 == 0)
	doSoundAt(getFreeSource(), CRASH, AL_FALSE, 0, 0, 0);
#endif
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && t->intact && (fabs(t->x) < PLANESIZE) && (fabs(t->z) < PLANESIZE) && (dice(45) == 0))
	    hitTree(t, NULL, 2);
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if ((tank->y < PLANEY + 0.4) && (tank->strength == 0))
	    {
	    tank->dazed = 12;
	    if (dice(40) == 0)
		hitTank(tank, 3, NULL);
	    }
    for (target = targets->next; target != NULL; target = target->next)
	if (target->monster.bottom < PLANEY + 0.3)
	    hurt(&target->monster, 1.2);
    if (Googelon.bottom < PLANEY + 0.3)
	hurt(&Googelon, 1.2);

    x = (dice(140) - 70) * 0.1;
    z = (dice(140) - 70) * 0.1;
    if (left % 18 == 0)
	addCrater(x, z, 0.6);
}

/* does something stop the monster which is drawn by the wind? */

static int stopped(float xv, float zv)
{
    struct tree * t;

    if (goesThrough(&Googelon))
	return(0);
    for (t = treelist->next; t != NULL; t = t->next)
	if (((t->type == 1) || (t->type == 3)) && !isBridge(t) && (t->height > PLANEY) &&
	    (hypot(t->x - xv, t->z - zv) < 0.6) && (hypot(t->x - xv, t->z - zv) < hypot(t->x, t->z)))
	    return(1);
    return(0);
}

static void blowCity(void)
{
    struct tree * t;
    struct tank * tank;
    struct targetInfo * target;
    float x, z, d;

    course += 0.02 * sin(left * 0.05);
    tx += TORNADOSPEED * sin(course);
    tz += TORNADOSPEED * cos(course);
    x = tx + globalxshift;
    z = tz + globalzshift;
    shakeGround(x, z, 0.3);
    if (left % 8 == 0)
	smokeTank(x, PLANEY + 0.2, z, 0);
#ifdef SOUND
    if (left % 40 == 0)
	doSoundAt(getFreeSource(), SWIPE, AL_FALSE, x, 0, z);
#endif

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type <= 1) && (t->treeshape != 33) && (hypot(t->x - x, t->z - z) < FUNNEL) && ((t->type == 0) || (left % 12 == 0)))
	    hitTree(t, NULL, 1);
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	{
	d = hypot(tank->x - x, tank->z - z);
	if (d < FUNNEL)
	    hitTank(tank, 1, NULL);
	else if ((d < PULL) && (tank->strength == 0))
	    {
	    tank->x += 0.02 * (x - tank->x) / d;
	    tank->z += 0.02 * (z - tank->z) / d;
	    }
	}
    for (target = targets->next; target != NULL; target = target->next)
	if (hypot(target->x - x, target->z - z) < FUNNEL)
	    hurt(&target->monster, 0.3);

    d = hypot(x, z);
    if (isHidden(&Googelon) || Googelon.monsterIsDead || climbing())
	return;
    if (d < FUNNEL)
	hurt(&Googelon, 0.3);
    else if ((d < PULL) && !stopped(0.02 * x / d, 0.02 * z / d))
	scrollWorld(0.02 * x / d, 0.02 * z / d);
}

void updateDisaster(void)
{
    if ((mode != PLAYMODE) || challengeGame || defendGame || arenaGame || specialGame || Googelon.monsterIsDead)
	return;

    if ((next > 0) && (levelStartCount == 0) && (--next == 0))
	startDisaster(volcanoHere() ? 1 + dice(3) : 1 + dice(2));
    if (kind == 0)
	return;
    if (warning > 0)
	{
	warning -= 1;
	if (kind == QUAKE)
	    shakeGround(0, 0, 0.2);
	return;
	}
    if (kind == QUAKE)
	shakeCity();
    else
	blowCity();
    if (--left == 0)
	kind = 0;
}

/* the funnel, and what turns in it */

void drawDisaster(float still)
{
    static float plank[4] = {0.45, 0.33, 0.2, 1}, sheet[4] = {0.6, 0.6, 0.62, 1};
    float x, z, t = mainCounter + still, y0, y1, r0, r1, a, part, shade, bend0, bend1;
    int i, j;

    if (kind != TORNADO)
	return;
    x = tx + globalxshift + scrollX - (1 - still) * TORNADOSPEED * sin(course);
    z = tz + globalzshift + scrollZ - (1 - still) * TORNADOSPEED * cos(course);
    part = (left < 50) ? left / 50.0 : (warning > 0) ? 1 - (float) warning / WARNTIME : 1;

    for (i = 0; i < 14; i++)
	{
	y0 = fmod(i * 0.31 + t * 0.012, 1);
	r0 = 0.25 + 1.1 * y0 * y0;
	a = i * 2.1 + t * 0.22;
	glPushMatrix();
	glTranslatef(x + r0 * part * sin(a), PLANEY + 0.1 + 3 * y0, z + r0 * part * cos(a));
	glRotatef(t * 13 + i * 50, 1, 0.6, 0.3);
	makercube(0, 0, 0, 0.09, 0.015, 0.05, (i % 2) ? plank : sheet);
	glPopMatrix();
	}

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);
    if (lod > 0)
	{
	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	}
    for (j = 0; j < 12; j++)
	{
	y0 = j / 12.0;
	y1 = (j + 1) / 12.0;
	r0 = part * (0.16 + 1.25 * y0 * y0);
	r1 = part * (0.16 + 1.25 * y1 * y1);
	bend0 = 0.25 * y0 * sin(t * 0.05 + 3 * y0);
	bend1 = 0.25 * y1 * sin(t * 0.05 + 3 * y1);
	glBegin(GL_QUAD_STRIP);
	for (i = 0; i <= 18; i++)
	    {
	    a = i * TWOPI / 18;
	    shade = 0.42 + 0.13 * sin(3 * a - t * 0.35 + 5 * y0);
	    glColor4f(shade, shade, shade + 0.03, 0.75 * (1 - 0.7 * y0));
	    glVertex3f(x + bend0 + r0 * sin(a), PLANEY + 4 * y0, z + r0 * cos(a));
	    shade = 0.42 + 0.13 * sin(3 * a - t * 0.35 + 5 * y1);
	    glColor4f(shade, shade, shade + 0.03, 0.75 * (1 - 0.7 * y1));
	    glVertex3f(x + bend1 + r1 * sin(a), PLANEY + 4 * y1, z + r1 * cos(a));
	    }
	glEnd();
	}
    glPopAttrib();
}
