/*
 * wall.c
 * a piece of wall torn off a damaged building: the monster holds it in front
 * of itself, and it stops the shells and the rays which come from there. What
 * is left of it is thrown like any other thing (see melee.c)
 */

#include "game.h"
#include "language.h"

#define WALLHITS    10	    /* shells before it breaks */
#define STRONGHIT   3	    /* of a boss */
#define RAYHIT	    4	    /* energy of a ray which is worth a shell */
#define WALLRANGE   0.95
#define WALLANGLE   1.05    /* on each side */

static int left;	    /* shells before it breaks, 0 = there is no wall */
static float heat;	    /* of the rays */
static int blocked;	    /* in this city, for the scenarios */

void forgetWall(void)
{
    left = blocked = 0;
    heat = 0;
}

void takeWall(void)
{
    left = WALLHITS;
    heat = 0;
}

int wallLeft(void)
{
    return(left);
}

int wallBlocks(void)
{
    return(blocked);
}

/* can a piece of this building be taken? */

int givesWall(struct tree * t)
{
    return((t->type == 1) && t->intact && (t->wounds > 0) && (buildingStrength(t->treeshape) > 1) && !isDefense(t) &&
	   !isBridge(t) && (t->treeshape != BASESHAPE) && (t->treeshape != 33) && !isShielded(t));
}

static int inFront(float x, float z)
{
    float a = fabs(fmod(atan2(x, z) - Googelon.headHorzRotate * BIG_DEG_TO_RAD, TWOPI));

    return(((a > PI) ? TWOPI - a : a) < WALLANGLE);
}

static void wear(int hits)
{
    float a = Googelon.headHorzRotate * BIG_DEG_TO_RAD;

    blocked += 1;
    smokeTank(0.7 * sin(a), PLANEY + 0.7 + footOf(&Googelon), 0.7 * cos(a), 0);
#ifdef SOUND
    doSoundAt(getFreeSource(), SLAG, AL_FALSE, 0, 0, 0);
#endif
    left -= hits;
    if (left > 0)
	return;
    left = 0;
    loseHeld();
    announce(T(wallbroken));
    addBoom(0.7 * sin(a), PLANEY + 0.7 + footOf(&Googelon), 0.7 * cos(a), &Googelon);
}

/* a ray which comes from x, z: does the wall stop it? */

int wallStops(struct monsterInfo * m, float x, float z, float energy)
{
    if ((m != &Googelon) || (left == 0) || !inFront(x, z))
	return(0);
    heat += energy;
    if (heat >= RAYHIT)
	{
	heat = 0;
	wear(1);
	}
    return(1);
}

/* before doUpdate(), where the shells hurt */

void updateWall(void)
{
    struct projectile * before, * p;
    int hits;

    if ((left == 0) || Googelon.monsterIsDead)
	return;
    for (before = projectFlight; (left > 0) && ((p = before->next) != NULL); )
	if (((p->type == PROJTANK) || (p->type == PROJROCKET) || (p->type == PROJHERO) || (p->type == PROJTECHS)) &&
	    (p->mine != &Googelon) && !friends(p->mine, &Googelon) && (hypot(p->x, p->z) < WALLRANGE) && inFront(p->x, p->z) &&
	    (p->y > Googelon.bottom - 0.2) && (p->y < Googelon.height + 0.4) && (p->x * p->xv + p->z * p->zv < 0))
	    {
	    hits = p->strong ? STRONGHIT : 1;
	    addBoom(p->x, p->y, p->z, NULL);
	    before->next = p->next;
	    free(p);
	    wear(hits);
	    }
	else
	    before = p;
}

/* around its middle, more and more broken */

void drawWall(int hits)
{
    static float concrete[4] = {0.62, 0.6, 0.56, 1}, frame[4] = {0.45, 0.43, 0.4, 1}, glass[4] = {0.35, 0.5, 0.62, 1}, iron[4] = {0.4, 0.22, 0.12, 1};
    int i, j, gone = (WALLHITS - hits) * 9 / WALLHITS;
    static const char order[9] = {2, 8, 5, 0, 6, 1, 7, 3, 4};	/* the corners first */

    for (i = 0; i < 9; i++)
	{
	for (j = 0; (j < 9) && (order[j] != i); j++)
	    ;
	if (j < gone)
	    continue;
	glPushMatrix();
	glTranslatef(0.34 * (i % 3 - 1), 0.4 * (i / 3 - 1), 0);
	makercube(0, 0, 0, 0.17, 0.2, 0.05, concrete);
	makercube(0, 0.02, 0.05, 0.1, 0.12, 0.012, frame);
	makercube(0, 0.02, 0.058, 0.08, 0.1, 0.01, glass);
	glPopMatrix();
	}
    /* the irons which held it */
    for (i = 0; i < 4; i++)
	makercube(-0.45 + 0.3 * i, 0.66, 0, 0.012, 0.1 + 0.03 * (i % 2), 0.012, iron);
}
