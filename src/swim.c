/*
 * swim.c
 * the lakes: the player's monster swims in them, and dives when it stays
 * still. Nobody sees it any more under the water, where it recovers, except
 * the patrol boats, which come with the alert
 */

#include "game.h"

#define SWIMDEPTH   0.55    /* what is under the water when it swims */
#define DIVEDEPTH   1.6	    /* and when it dives */
#define SINKING	    0.08    /* at each step */
#define DIVEDELAY   25	    /* steps without moving before it dives */
#define BREATH	    300	    /* steps under the water */
#define SWIMSPEED   0.6
#define DIVEENERGY  0.1	    /* more energy at each step */

#define MAXBOATS    2
#define LAKESIZE    12	    /* smaller lakes have no boat */
#define BOATTIME    400	    /* steps between two boats */
#define BOATSPEED   0.03
#define BOATRANGE   5
#define CHARGETIME  50	    /* between two depth charges */
#define CHARGERANGE 2.5
#define CHARGEPOWER 6

static int swimming;	    /* the player's monster is in the water */
static int still;	    /* steps since it moved or fired */
static int breath = BREATH;
static float depth, oldDepth;
static int boatTime;

void resetSwim(void)
{
    swimming = still = 0;
    breath = BREATH;
    depth = oldDepth = 0;
    boatTime = BOATTIME / 2;
}

static struct tree * waterAt(float x, float z)
{
    struct tree * t;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 2) && (fabs(t->x - x) < 0.32) && (fabs(t->z - z) < 0.32))
	    return(t);
    return(NULL);
}

int overWater(float x, float z)
{
    return(waterAt(x, z) != NULL);
}

static int sinks(struct monsterInfo * m)
{
    return((m->monster != VAPOUR) && (m->monster != FLUTTER) && (m->monster != VERMIS) && (m->monster != HYDRAX) && (m->monster != MEDUSAR) && (flyHeight(m, 1) < 0.3));
}

/* only the players go in the water, as the others always did without it */

int canSwim(struct monsterInfo * m)
{
    return((mode == PLAYMODE) && ((m == &Googelon) || m->human));
}

int isDiving(struct monsterInfo * m)
{
    return((m == &Googelon) && (depth > 1.2));
}

int breathLeft(void)
{
    return((depth > 1.2) ? breath * 100 / BREATH : 0);
}

float swimSpeed(void)
{
    return(swimming ? krakenSwim(SWIMSPEED) : 1);
}

int isSwimming(void)
{
    return(swimming);
}

/* how deep to draw a monster, for the image between two steps */

float swimDepth(struct monsterInfo * m, int isTarget, float x, float z, float now)
{
    if (!isTarget)
	return(oldDepth + (depth - oldDepth) * now);
    return((m->human && sinks(m) && (waterAt(x, z) != NULL)) ? SWIMDEPTH : 0);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* patrol boats: launchers which stay on the water                  */

static void addBoat(void)
{
    struct tree * t, * place = NULL;
    struct tank * boat;
    int size = 0, boats = 0;
    float d, best = 1e6;

    for (boat = tanklist->next; boat != NULL; boat = boat->next)
	boats += boat->boat;
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 2) && (t->treeshape == 0) && ((d = hypot(t->x, t->z)) < 14))
	    {
	    size += 1;
	    if ((d > 3.5) && (d < best))
		{
		best = d;
		place = t;
		}
	    }
    /* the player who commands the army buys everything */
    if (withoutArmy() || arenaGame || (boats >= MAXBOATS) || (size < LAKESIZE) || (place == NULL))
	return;

    boat = tanklist->next;
    addNewTank(targets, place->x, place->z, LAUNCHER, tanklist, treelist, armyAge(), firingDelay, &Googelon);
    if (tanklist->next == boat)
	return;
    boat = tanklist->next;
    boat->boat = 1;
    boat->range = BOATRANGE;
    boat->goalx = place->x - globalxshift;
    boat->goalz = place->z - globalzshift;
    perhapsSubmarine(boat);
}

/* from one piece of water to the next one, not too near the monster */

void moveBoat(struct tank * b)
{
    struct tree * t;
    float x = b->goalx + globalxshift, z = b->goalz + globalzshift;
    float d = hypot(x - b->x, z - b->z), value, best = 1e6, nextx = x, nextz = z;

    if (d > BOATSPEED)
	{
	b->x += (x - b->x) / d * BOATSPEED;
	b->z += (z - b->z) / d * BOATSPEED;
	b->path = atan2(x - b->x, z - b->z);
	return;
	}

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 2) && (t->treeshape == 0) && (hypot(t->x - x, t->z - z) < 0.9) &&
	    (hypot(t->x - x, t->z - z) > 0.1))
	    {
	    value = fabs(hypot(t->x, t->z) - (isDiving(&Googelon) ? 1 : 2.5)) + (rand() % 100) * 0.006;
	    if (value < best)
		{
		best = value;
		nextx = t->x;
		nextz = t->z;
		}
	    }
    b->goalx = nextx - globalxshift;
    b->goalz = nextz - globalzshift;
}

static void depthCharges(void)
{
    struct tank * b;
    int i;

    if (!isDiving(&Googelon) || ((mainCounter % CHARGETIME) != 0))
	return;

    for (b = tanklist->next; b != NULL; b = b->next)
	if (b->boat && (hypot(b->x, b->z) < CHARGERANGE))
	    {
	    Googelon.energyRemaining -= CHARGEPOWER;
	    for (i = 0; i < 25; i++)
		addProjectile(randy(0.4), PLANEY + 0.15, randy(0.4), PROJWATER,
			      randy(0.02), 0.04 + randy(0.03), randy(0.02), 0, NULL);
#ifdef SOUND
	    doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE, 0, 0, 0);
#endif
	    return;
	    }
}

/* one step */

void updateSwim(void)
{
    float goal = 0;

    oldDepth = depth;
    if ((mode != PLAYMODE) || Googelon.monsterIsDead)
	{
	swimming = 0;
	depth = 0;
	return;
	}

    swimming = sinks(&Googelon) && (waterAt(0, 0) != NULL);
    if (Googelon.monsterGo || Googelon.monsterBack || Googelon.beamOn || (strikeAngle(0, 0) != 0) || !swimming)
	still = 0;
    else
	still += 1;

    if (swimming)
	{
	goal = SWIMDEPTH;
	if ((still > DIVEDELAY) && (breath > 0))
	    goal = DIVEDEPTH;
	}
    if (depth < goal)
	depth = (depth + SINKING > goal) ? goal : depth + SINKING;
    else
	depth = (depth - SINKING < goal) ? goal : depth - SINKING;

    if (isDiving(&Googelon))
	{
	breath -= 1;
	/* it must come up for some time */
	if (breath == 0)
	    still = -BREATH / 3;
	Googelon.energyRemaining += DIVEENERGY;
	if (Googelon.energyRemaining > maxEnergy())
	    Googelon.energyRemaining = maxEnergy();
	}
    else if (breath < BREATH)
	breath = (breath + 3 > BREATH) ? BREATH : breath + 3;

    if ((alertLevel() > 0) && !inRespite() && (--boatTime <= 0))
	{
	boatTime = BOATTIME;
	addBoat();
	}
    depthCharges();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

/* waves around the monster, and bubbles when it is under the water */

void drawSwim(float now)
{
    float r, a, t = mainCounter + now;
    int i, j;

    if (!swimming || (lod < 0))
	return;

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT);
    glEnable(GL_BLEND);
    glLineWidth(1.5);
    for (i = 0; i < 3; i++)
	{
	r = fmod(t * 0.02 + i / 3.0, 1);
	glColor4f(0.85, 0.93, 1, 0.8 * (1 - r));
	glBegin(GL_LINE_LOOP);
	for (j = 0; j < 20; j++)
	    {
	    a = j * TWOPI / 20;
	    glVertex3f((0.25 + 0.45 * r) * sin(a), PLANEY + 0.012, (0.25 + 0.45 * r) * cos(a));
	    }
	glEnd();
	}
    glPopAttrib();

    if (isDiving(&Googelon))
	for (i = 0; i < 6; i++)
	    {
	    static float foam[4] = {0.9, 0.96, 1, 1};

	    r = fmod(t * 0.03 + i * 0.37, 1);
	    makercube(0.16 * sin(i * 2.4), PLANEY + 0.02 + 0.12 * r, 0.16 * cos(i * 2.4),
		      0.03 * (1 - r) + 0.005, 0.03 * (1 - r) + 0.005, 0.03 * (1 - r) + 0.005, foam);
	    }
}

void drawBoat(struct tank * b)
{
    static float hull[4] = {0.42, 0.46, 0.52, 1}, deck[4] = {0.62, 0.65, 0.68, 1};
    static float dark[4] = {0.15, 0.16, 0.2, 1};

    if (b->kind == SUBMARINE)
	{
	drawSubmarine(b, 0);
	return;
	}
    glPushMatrix();
    glTranslatef(b->x, PLANEY + 0.02, b->z);
    glRotatef(b->path * 180 / PI, 0, 1, 0);
    makercube(0, 0.05, -0.05, 0.12, 0.05, 0.3, hull);
    makercube(0, 0.06, 0.3, 0.075, 0.05, 0.07, hull);
    makercube(0, 0.11, -0.02, 0.1, 0.012, 0.26, deck);
    makercube(0, 0.18, -0.08, 0.07, 0.07, 0.09, deck);
    makercube(0, 0.2, 0.012, 0.06, 0.02, 0.006, dark);
    makercube(0, 0.32, -0.1, 0.01, 0.09, 0.01, dark);
    makercube(0, 0.15, 0.15, 0.04, 0.03, 0.04, dark);
    makercube(0, 0.17, 0.24, 0.012, 0.012, 0.08, dark);
    makercube(0, 0.15, -0.26, 0.05, 0.03, 0.04, dark);
    glPopMatrix();
}
