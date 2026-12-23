/*
 * dodge.c
 * a quick leap aside, to avoid a shell: the monster goes to the side of the
 * turn which the player holds, or away from what comes, and nothing hurts it
 * until it lands
 */

#include "game.h"

#define DODGETIME   8	    /* steps */
#define DODGEREST   75	    /* steps before another one */
#define DODGELENGTH 2.0
#define DODGEHEIGHT 0.45
#define DODGECOST   1.5	    /* energy */
#define NEARSHELL   6	    /* what is farther does not matter */

static struct { int time, rest, side; float x, z; } leaps[2];

void resetDodge(void)
{
    memset(leaps, 0, sizeof(leaps));
}

int dodgeRest(void)
{
    return(leaps[0].rest);
}

static int leaping(struct monsterInfo * m)
{
    struct targetInfo * t = secondPlayer();

    return((m == &Googelon) ? leaps[0].time > 0 : (t != NULL) && (m == &t->monster) && (leaps[1].time > 0));
}

float dodgeWound(struct monsterInfo * m)
{
    return(leaping(m) ? 0 : 1);
}

/* the side to leap to, away from the nearest shell: -1, 1 or 0 */

static int sideOfShell(float x, float z, float angle)
{
    struct projectile * p;
    float d, best = NEARSHELL, side = 0;

    for (p = projectFlight->next; p != NULL; p = p->next)
	{
	d = hypot(p->x - x, p->z - z);
	if (d < best)
	    {
	    best = d;
	    /* the direction of the shell, seen from the monster */
	    side = (p->x - x) * cos(angle) - (p->z - z) * sin(angle);
	    }
	}
    return((side > 0) ? 1 : (side < 0) ? -1 : 0);
}

/* turning: -1 to the left, 1 to the right, 0 if the player does not say */

void startDodge(int who, int turning)
{
    struct targetInfo * t = secondPlayer();
    struct monsterInfo * m = who ? ((t == NULL) ? NULL : &t->monster) : &Googelon;
    float angle;

    recordCall(CALLDODGE, who, turning, 0);
    if ((m == NULL) || m->monsterIsDead || (leaps[who].rest > 0) || isHidden(m) || isRooted(m) || (!who && climbing()) ||
	(m->energyRemaining <= DODGECOST))
	return;

    angle = m->headHorzRotate * BIG_DEG_TO_RAD;
    if (turning == 0)
	turning = sideOfShell(who ? t->x : 0, who ? t->z : 0, angle);
    if (turning == 0)
	turning = -leaps[who].side;
    leaps[who].side = turning ? turning : 1;
    leaps[who].time = DODGETIME;
    leaps[who].rest = DODGEREST;
    noteDrill(DRILLDODGE);
    /* the monster looks towards sin, cos: its right is -cos, sin */
    leaps[who].x = -leaps[who].side * cos(angle) * DODGELENGTH / DODGETIME;
    leaps[who].z = leaps[who].side * sin(angle) * DODGELENGTH / DODGETIME;
    m->energyRemaining -= DODGECOST;
#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, who ? t->x : 0, 0, who ? t->z : 0);
#endif
}

/* a building or another monster stops it, but not the trees */

static int isRoom(int who, float x, float z)
{
    struct tree * tree;
    struct targetInfo * t;
    float fromX = 0, fromZ = 0;

    if (who && ((t = secondPlayer()) != NULL))
	{
	fromX = t->x;
	fromZ = t->z;
	}
    /* what already touches it does not hold it back */
    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type == 1) && tree->intact && (tree->treeshape != BRIDGESHAPE) && (hypot(tree->x - x, tree->z - z) < 0.75) &&
	    (hypot(tree->x - x, tree->z - z) < hypot(tree->x - fromX, tree->z - fromZ)))
	    return(0);
    for (t = targets->next; t != NULL; t = t->next)
	if (!(who && (t == secondPlayer())) && !t->monster.monsterIsDead && (hypot(t->x - x, t->z - z) < 0.8))
	    return(0);
    return(!who || (hypot(x, z) > 0.8));
}

/* before doUpdate(): the shells are tested at the new place */

void updateDodge(void)
{
    struct targetInfo * t = secondPlayer();
    int who;
    float x, z;

    for (who = 0; who < 2; who++)
	{
	if (leaps[who].rest > 0)
	    leaps[who].rest -= 1;
	if (leaps[who].time == 0)
	    continue;
	leaps[who].time -= 1;
	if (who && (t == NULL))
	    continue;
	x = leaps[who].x + (who ? t->x : 0);
	z = leaps[who].z + (who ? t->z : 0);
	if (!isRoom(who, x, z))
	    continue;
	if (who)
	    {
	    t->x = x;
	    t->z = z;
	    }
	else
	    scrollWorld(x, z);
	}
}

/* drawn only: the monster is over the ground */

float dodgeHeight(int who, float still)
{
    float part = (DODGETIME - leaps[who].time - 1 + still) / DODGETIME;

    if (leaps[who].time == 0)
	return(0);
    return(4 * DODGEHEIGHT * part * (1 - part));
}
