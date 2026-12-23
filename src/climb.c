/*
 * climb.c
 * the player's monster climbs on a tall building, to reach the helicopters
 * which come around it; but the building cracks, and falls down in the end
 */

#include "game.h"
#include "language.h"

#define CLIMBRANGE  1.4
#define CLIMBTIME   45	    /* steps to go up */
#define EDGE	    0.5	    /* distance to the middle of the tower while climbing */
#define WALKPART    0.2	    /* part of the time to reach its foot, and its middle */
#define CRACKTIME   75	    /* steps between two cracks */
#define FALLSPEED   0.02    /* more at each step */
#define FALLENERGY  15
#define SKYHEIGHT   2.4	    /* of a skyscraper, see sky.c */
#define CROSSSPEED  0.045   /* on the footbridge between two of them */
#define BUZZRANGE   1.2	    /* how near the helicopters come */

enum climbing { ONGROUND, GOINGUP, ONTOP, GOINGDOWN, FALLING, CROSSING };

static int state;
static float part;	    /* of the way, from 0 to 1 */
static float rise, oldRise; /* height of its feet */
static float speed;
static float baseHeight, baseBottom;
static float startX, startZ, towerX, towerZ;	/* relative to the ground */
static float top;
static int cracks;	    /* steps before the next one */
static int released;	    /* the key which walks is no longer held */
static float crossed, nextX, nextZ;	/* the footbridge and the roof at its end */
static int crossings;	    /* for the scenarios */

/* height of what can be climbed, or 0 */

float tallHeight(struct tree * t)
{
    switch (t->treeshape)
	{
	case 1:
	case 14:
	case NEONSHAPE:	return(1.6 + floorsHeight(t));
	case 22:
	case 23:
	case 24:
	case 37:    return(1.5 + floorsHeight(t));
	/* the small ones only when they are high enough */
	case 34:
	case 36:    return((floorsHeight(t) > 0.5) ? 1 + floorsHeight(t) : 0);
	case SKYSHAPE:	return(SKYHEIGHT);
	}
    return(0);
}

/* Kongar climbs on any building: the height of the roofs, as they are drawn */

static float roofHeight(int shape)
{
    static const float roofs[] = {
	0.7, 1.6, 0.75, 0, 1.0, 0.6, 0.6, 0.8, 0.6, 1.2,	/* 0 to 9; 3 is a pylon, 10 is flat */
	0, 1.6, 0.8, 0.6, 1.6, 0.8, 0.8, 0.8, 0.7, 0.8,
	0.8, 0.6, 1.5, 1.5, 1.5, 0.65, 0.84, 0.84, 0.7, 0.6,
	0.6, 0, 0, 0, 0.6, 0.86, 1.0, 1.5, 0.62, 0,		/* 31 and 32 are too low, 39 is a bridge */
	0, 0, 0.75, 1.27, 0.44, 1.1, 1.8, 2.0, 0.54, 0,		/* 40, 41, 49 to 51: see isDefense() */
	0, 0, 0.84, 1.05, 0.59, 1.6, 1.02, 0.72};		/* 52 to 57 */

    if (shape == SKYSHAPE)
	return(SKYHEIGHT);
    if ((shape < 0) || (shape >= (int) (sizeof(roofs) / sizeof(roofs[0]))))
	return(0);
    return(roofs[shape]);
}

static float towerHeight(struct tree * t)
{
    if ((t->type != 1) || !t->intact)
	return(0);
    return((Googelon.monster == KONGAR) ? roofHeight(t->treeshape) + floorsHeight(t) : tallHeight(t));
}

static struct tree * towerAt(float x, float z, float range)
{
    struct tree * t, * found = NULL;
    float d, rank, best = 1e5;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((towerHeight(t) > 0) && ((d = hypot(t->x - x, t->z - z)) < range) &&
	    /* Kongar would rather take the highest one */
	    ((rank = d - ((Googelon.monster == KONGAR) ? towerHeight(t) : 0)) < best))
	    {
	    best = rank;
	    found = t;
	    }
    return(found);
}

/* the place of the monster changes with its height */

static void setRise(float r)
{
    rise = r;
    Googelon.height = baseHeight + rise + Googelon.hill;
    Googelon.bottom = baseBottom + rise + Googelon.hill;
}

/* another city or another monster, which may already have its own height */

void resetClimb(void)
{
    if ((state != ONGROUND) && (fabs(Googelon.height - baseHeight - rise - Googelon.hill) < 0.01))
	setRise(0);
    state = ONGROUND;
    rise = oldRise = part = 0;
    crossings = 0;
}

int climbing(void)
{
    return(state != ONGROUND);
}

int onTop(void)
{
    return(state == ONTOP);
}

float climbHeight(float now)
{
    return(oldRise + (rise - oldRise) * now + flyHeight(&Googelon, now) + hillHeight(&Googelon, now));
}

/* height of what the weapons of a monster start from */

float footOf(struct monsterInfo * m)
{
    return(((m == &Googelon) ? rise : rideHeight(m, 1)) + flyHeight(m, 1) + hillHeight(m, 1));
}

int canClimb(int monster)
{
    /* the others fly, dig or have no hands */
    return((monster == GOOGELON) || (monster == TECHS) || (monster == MEKAGON) || (monster == KONGAR) || (monster == ARACHNA));
}

int nearTower(void)
{
    return(towerAt(0, 0, CLIMBRANGE) != NULL);
}

/* the same key goes up and down */

void climbKey(void)
{
    struct tree * t;

    recordCall(CALLCLIMB, 0, 0, 0);
    if ((mode != PLAYMODE) || Googelon.monsterIsDead || clashing())
	return;
    if ((state == GOINGUP) || (state == ONTOP))
	{
	state = GOINGDOWN;
	return;
	}
    if ((state != ONGROUND) || !canClimb(Googelon.monster) || (flyHeight(&Googelon, 1) > 0))
	return;

    t = towerAt(0, 0, CLIMBRANGE);
    if (t == NULL)
	{
	announce((Googelon.monster == KONGAR) ? T(noroof) : T(notower));
	return;
	}
    state = GOINGUP;
    part = 0;
    released = 0;
    cracks = CRACKTIME;
    baseHeight = Googelon.height - Googelon.hill;
    baseBottom = Googelon.bottom - Googelon.hill;
    top = towerHeight(t);
    startX = -globalxshift;
    startZ = -globalzshift;
    towerX = t->x - globalxshift;
    towerZ = t->z - globalzshift;
}

/* to its foot, along its wall, then to the middle of its roof */

static void place(void)
{
    float dx = startX - towerX, dz = startZ - towerZ, d = hypot(dx, dz);
    float away, height;

    if (d < EDGE)
	d = EDGE;
    if (part < WALKPART)
	{
	away = d + (EDGE - d) * part / WALKPART;
	height = 0;
	}
    else if (part < 1 - WALKPART)
	{
	away = EDGE;
	height = top * (part - WALKPART) / (1 - 2 * WALKPART);
	}
    else
	{
	away = EDGE * (1 - part) / WALKPART;
	height = top;
	}
    if (hypot(dx, dz) > 0.01)
	{
	dx /= hypot(dx, dz);
	dz /= hypot(dx, dz);
	}
    scrollWorld(towerX + dx * away + globalxshift, towerZ + dz * away + globalzshift);
    setRise(height);
}

/* the helicopters want to see it nearer */

static void callHelicopters(void)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->type == HELO) && (t->finalR > BUZZRANGE))
	    t->finalR = BUZZRANGE;
}

static void land(void)
{
    int i;

    setRise(0);
    state = ONGROUND;
    Googelon.energyRemaining -= FALLENERGY;
    addCrater(0, 0, 0.6);
    for (i = 0; i < 6; i++)
	addBoom(randy(0.5), PLANEY + 0.2, randy(0.5), NULL);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, 0, 0, 0);
#endif
}

int roofsCrossed(void)
{
    return(crossings);
}

/* does it leave this roof by a footbridge? */

static int cross(struct tree * tower)
{
    struct tree * next;

    if (!Googelon.monsterGo || (tower->treeshape != SKYSHAPE) || ((next = nextRoof(tower, Googelon.headHorzRotate)) == NULL))
	return(0);
    state = CROSSING;
    crossed = 0;
    nextX = next->x - globalxshift;
    nextZ = next->z - globalzshift;
    return(1);
}

static void walkAcross(struct tree * tower)
{
    float d = hypot(nextX - towerX, nextZ - towerZ);
    struct tree * next = towerAt(nextX + globalxshift, nextZ + globalzshift, 0.2);

    if (next == NULL)
	{
	state = FALLING;
	speed = 0;
	return;
	}
    crossed += CROSSSPEED / d;
    if (crossed > 1)
	crossed = 1;
    Googelon.monsterMoving = 1;
    scrollWorld(towerX + (nextX - towerX) * crossed + globalxshift, towerZ + (nextZ - towerZ) * crossed + globalzshift);
    if (crossed < 1)
	return;
    /* it will go down on the other side */
    startX = nextX + (nextX - towerX) / d;
    startZ = nextZ + (nextZ - towerZ) / d;
    towerX = nextX;
    towerZ = nextZ;
    state = ONTOP;
    part = 1;
    crossings += 1;
    released = 0;
    cracks = CRACKTIME;
}

/* one step, before the monster moves */

void updateClimb(void)
{
    struct tree * tower;
    int walks = Googelon.monsterGo || Googelon.monsterBack, goes = Googelon.monsterGo;

    oldRise = rise;
    if (state == ONGROUND)
	return;
    if (Googelon.monsterIsDead)
	{
	/* its body goes down with the tower */
	setRise((rise > 0.05) ? rise - 0.05 : 0);
	if (rise == 0)
	    state = ONGROUND;
	return;
	}

    Googelon.monsterGo = Googelon.monsterBack = 0;
    tower = towerAt(towerX + globalxshift, towerZ + globalzshift, 0.2);

    if (state == FALLING)
	{
	speed += FALLSPEED;
	if (rise <= speed)
	    land();
	else
	    setRise(rise - speed);
	return;
	}

    if (tower == NULL)
	{
	state = (rise > 0) ? FALLING : ONGROUND;
	speed = 0;
	return;
	}

    if (state == CROSSING)
	{
	walkAcross(tower);
	return;
	}
    if (!walks)
	released = 1;
    Googelon.monsterGo = goes;
    if ((state == ONTOP) && cross(tower))
	{
	Googelon.monsterGo = 0;
	return;
	}
    Googelon.monsterGo = 0;
    if (walks && released && (state != GOINGDOWN))
	state = GOINGDOWN;

    if (state == GOINGUP)
	part += ((Googelon.monster == KONGAR) ? 2.0 : 1.0) / CLIMBTIME;	/* the best climber */
    else if (state == GOINGDOWN)
	part -= 1.0 / CLIMBTIME;
    else
	callHelicopters();

    if (part >= 1)
	{
	part = 1;
	state = ONTOP;
	}
    if (part <= 0)
	{
	part = 0;
	state = ONGROUND;
	}
    if (state != ONTOP)
	Googelon.monsterMoving = 1;
    place();

    if ((rise > 0) && (--cracks <= 0))
	{
	cracks = CRACKTIME;
	hitTree(tower, &Googelon, 1);
	}
}
