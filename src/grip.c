/*
 * grip.c
 * a weakened rival can be seized, lifted over the head and thrown: it hurts
 * what it falls on, and itself. It struggles, and escapes if one waits
 */

#include "game.h"
#include "language.h"

#define GRIPRANGE   1.5
#define GRIPANGLE   1.0	    /* on each side of what the monster looks at */
#define WEAKENOUGH  35	    /* energy under which a rival can be lifted */
#define HOLDTIME    100	    /* steps before it escapes */
#define LIFTSTEP    0.12
#define LIFTHEIGHT  1.25
#define TOSSSPEED   0.27
#define TOSSUP	    0.09
#define FALLWOUND   12	    /* on the ground, */
#define WALLWOUND   20	    /* and on a building */

enum { FREE, HELD, TOSSED };

static int state, prey;	    /* its monsterID */
static int left;
static float height, oldHeight;	/* of its feet */
static float xv, yv, zv;

void resetGrip(void)
{
    state = FREE;
    height = oldHeight = 0;
}

int gripping(void)
{
    return(state == HELD);
}

static struct targetInfo * findPrey(void)
{
    struct targetInfo * t;

    for (t = targets->next; t != NULL; t = t->next)
	if (t->monster.monsterID == prey)
	    return(t);
    return(NULL);
}

/* the rival which is held or thrown does nothing by itself */

int isGripped(struct monsterInfo * m)
{
    return((state != FREE) && (m->monsterID == prey) && (m != &Googelon));
}

float gripHeight(struct monsterInfo * m, float now)
{
    return(isGripped(m) ? oldHeight + (height - oldHeight) * now : 0);
}

static int inFront(float x, float z)
{
    float a = fabs(fmod(atan2(x, z) - Googelon.headHorzRotate * BIG_DEG_TO_RAD, TWOPI));

    return(((a > PI) ? TWOPI - a : a) < GRIPANGLE);
}

static void toss(void)
{
    float a = Googelon.headHorzRotate * BIG_DEG_TO_RAD;

    state = TOSSED;
    xv = TOSSSPEED * sin(a);
    zv = TOSSSPEED * cos(a);
    yv = TOSSUP;
#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, 0, 0, 0);
#endif
}

/* the key which grabs; returns 0 when there is no rival to take */

int gripKey(void)
{
    struct targetInfo * t, * best = NULL;
    float d, near = GRIPRANGE;

    if (state == HELD)
	{
	toss();
	return(1);
	}
    if ((state != FREE) || (mode != PLAYMODE) || climbing() || clashing() || holding())
	return(0);

    for (t = targets->next; t != NULL; t = t->next)
	if (!t->monster.monsterIsDead && !friends(&Googelon, &t->monster) && !isHidden(&t->monster) && !isFlying(&t->monster) &&
	    ((d = hypot(t->x, t->z)) < near) && inFront(t->x, t->z))
	    {
	    near = d;
	    best = t;
	    }
    if (best == NULL)
	return(0);
    if (best->monster.energyRemaining >= WEAKENOUGH)
	{
	announce(T(toostrong));
	return(1);
	}
    state = HELD;
    prey = best->monster.monsterID;
    left = HOLDTIME;
    height = oldHeight = 0;
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + best->monster.monster, AL_FALSE, 0, 0, 0);
#endif
    return(1);
}

static void fall(struct targetInfo * t, struct tree * wall)
{
    int i, wound = wall ? WALLWOUND : FALLWOUND;
    struct tank * tank;

    state = FREE;
    height = oldHeight = 0;
    if (wall)
	hitTree(wall, &Googelon, 4);
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if ((hypot(tank->x - t->x, tank->z - t->z) < 1) && (tank->y < PLANEY + 1))
	    hitTank(tank, 6, &Googelon);
    addCrater(t->x, t->z, 0.6);
    t->monster.energyRemaining -= wound;
    t->monster.hitByPlayer = 1;
    for (i = 0; i < wound; i++)
	addScore(MONSTER, &Googelon);
    for (i = 0; i < 6; i++)
	addBoom(t->x + randy(0.4), PLANEY + 0.2 + randy(0.2), t->z + randy(0.4), &Googelon);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, t->x, 0, t->z);
#endif
}

/* one step, after everything has moved */

void updateGrip(void)
{
    struct targetInfo * t;
    struct tree * tree;
    float a;

    if (state == FREE)
	return;
    t = findPrey();
    if ((t == NULL) || t->monster.monsterIsDead || ((state == HELD) && Googelon.monsterIsDead))
	{
	resetGrip();
	return;
	}

    oldHeight = height;
    if (state == HELD)
	{
	a = Googelon.headHorzRotate * BIG_DEG_TO_RAD;
	t->x = 0.12 * sin(a);
	t->z = 0.12 * cos(a);
	height = (height + LIFTSTEP > LIFTHEIGHT) ? LIFTHEIGHT : height + LIFTSTEP;
	if (--left <= 0)
	    {
	    /* it jumps down, in front of the player */
	    t->x = 1.1 * sin(a);
	    t->z = 1.1 * cos(a);
	    resetGrip();
	    announce(T(escaped));
	    }
	return;
	}

    t->x += xv;
    t->z += zv;
    height += yv;
    yv -= GRAVITY;
    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type == 1) && tree->intact && (tree->treeshape != 33) && !isBridge(tree) &&
	    (hypot(tree->x - t->x, tree->z - t->z) < 0.6) && (PLANEY + height < tree->y + tree->height + 0.8))
	    {
	    /* it falls at the foot of the building */
	    t->x -= 2 * xv;
	    t->z -= 2 * zv;
	    fall(t, tree);
	    return;
	    }
    if (height <= 0)
	fall(t, NULL);
}
