/*
 * hills.c
 * Googelon, Mekagon, Arachna and Kongar walk up the hills, which stop the others.
 * The volcano stops them too
 */

#include "game.h"
#include "language.h"

#define HALFPART    0.3	    /* each part of a hill is a square */
#define HILLTOP	    0.6
#define STEEP	    0.12    /* no more at each step, where two parts do not meet */

int climbsHills(struct monsterInfo * m)
{
    return((m->monster == GOOGELON) || (m->monster == MEKAGON) || (m->monster == ARACHNA) || (m->monster == KONGAR));
}

int isHill(struct tree * t)
{
    return((t->type == 3) && (t->treeshape <= 12));
}

/* the mountain does not stop them either: its cliffs do, see mountain.c */

int walkedOn(struct tree * t)
{
    return(isHill(t) || ((t->type == 3) && ((t->treeshape == CRAGSHAPE) || (t->treeshape == MOUNTAINSHAPE))));
}

/* height of a part, x and z from its middle: the slopes of drawHills() */

static float partHeight(int shape, float x, float z)
{
    float turned = x, h;

    if ((fabs(x) > HALFPART + 0.001) || (fabs(z) > HALFPART + 0.001))
	return(0);
    if (shape == 0)
	return(HILLTOP);

    /* the same turns as the drawing, the other way round */
    switch ((shape - 1) % 4)
	{
	case 1:	x = z;
		z = -turned;
		break;
	case 2:	x = -x;
		z = -z;
		break;
	case 3:	x = -z;
		z = turned;
		break;
	}

    if (shape <= 4)			/* a side */
	h = HALFPART - z;
    else if (shape <= 8)		/* a corner */
	h = -x - z;
    else				/* a corner inside */
	h = HILLTOP - x - z;
    return((h < 0) ? 0 : (h > HILLTOP) ? HILLTOP : h);
}

static float groundHeight(struct monsterInfo * m, float x, float z)
{
    struct tree * t;
    float h, highest = mountainUnder(m, x, z);

    if (summiting())
	{
	h = summitHeight(x, z);
	if (h > highest)
	    highest = h;
	}
    if (!climbsHills(m))
	return(summiting() ? highest : 0);

    for (t = treelist->next; t != NULL; t = t->next)
	if (isHill(t) && ((h = partHeight(t->treeshape, x - t->x, z - t->z)) > highest))
	    highest = h;
    return(highest);
}

/* height of the ground under a monster, between the previous step and this one */

float hillHeight(struct monsterInfo * m, float now)
{
    return(m->oldHill + (m->hill - m->oldHill) * now);
}

/* a slope gives a run-up to the player: what it meets at the bottom is
   thrown down. It ends little by little on the flat */

#define RUNUP	    1.6	    /* for each unit of height */
#define MAXRUNUP    1.4
#define TIRED	    0.94
#define CHARGE	    0.35    /* enough to throw down what is in front */
#define CHARGETIME  4	    /* steps between two hits */
#define CHARGEREACH 1.1

static float runUp;
static int chargeCount;

float slopeSpeed(void)
{
    return(1 + 0.5 * runUp);
}

int runningDown(void)
{
    return(runUp > CHARGE);
}

static void updateRunUp(void)
{
    float fall = Googelon.oldHill - Googelon.hill;

    /* only forward, and on its feet */
    if ((mode != PLAYMODE) || Googelon.monsterIsDead || !Googelon.monsterGo || climbing() || (Googelon.dig > 0))
	{
	runUp = 0;
	return;
	}
    if ((fall > 0) && (runUp < CHARGE) && (runUp + RUNUP * fall >= CHARGE))
	announce(T(chargenews));
    runUp = (fall > 0) ? runUp + RUNUP * fall : runUp * TIRED;
    if (fall < 0)			/* another slope stops it */
	runUp *= 0.7;
    if (runUp > MAXRUNUP)
	runUp = MAXRUNUP;

    if (!runningDown())
	return;
    smokeFeet(0, 0);
    chargeCount += 1;
    if ((chargeCount % CHARGETIME == 0) &&
	(sweep(0, 0, Googelon.headHorzRotate, &Googelon, CHARGEREACH, 0.9, 1.2, 3 + 4 * runUp, 1, 60) > 0))
	shakeGround(0, 0, 0.8);
}

static void walkOne(struct monsterInfo * m, float x, float z, int away)
{
    float wanted;

    m->oldHill = m->hill;
    if (!climbsHills(m) && (!summiting() || (m->monster == FLUTTER)))
	return;

    /* in the air, the hill does not count any more */
    wanted = away ? 0 : groundHeight(m, x, z) * (1 - ((isFlying(m) || (m->monster == VERMIS)) ? m->dig : 0));
    if (wanted > m->hill + STEEP)
	wanted = m->hill + STEEP;
    if (wanted < m->hill - STEEP)
	wanted = m->hill - STEEP;
    m->hill = wanted;

    /* what touches it depends on its height */
    m->height += m->hill - m->oldHill;
    m->bottom += m->hill - m->oldHill;
}

/* one step, after everything has moved */

void updateHills(void)
{
    struct targetInfo * r;

    walkOne(&Googelon, 0, 0, climbing());
    for (r = targets->next; r != NULL; r = r->next)
	walkOne(&r->monster, r->x, r->z, 0);
    updateRunUp();
}

/* another city */

void resetHills(void)
{
    Googelon.height -= Googelon.hill;
    Googelon.bottom -= Googelon.hill;
    Googelon.hill = Googelon.oldHill = 0;
    runUp = 0;
    chargeCount = 0;
}
