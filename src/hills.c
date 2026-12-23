/*
 * hills.c
 * Googelon, Mekagon, Arachna and Kongar walk up the hills, which stop the others.
 * The volcano stops them too
 */

#include "game.h"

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

static float groundHeight(float x, float z)
{
    struct tree * t;
    float h, highest = 0;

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

static void walkOne(struct monsterInfo * m, float x, float z, int away)
{
    float wanted;

    m->oldHill = m->hill;
    if (!climbsHills(m))
	return;

    /* in the air, the hill does not count any more */
    wanted = away ? 0 : groundHeight(x, z) * (1 - ((m->monster == MEKAGON) ? m->dig : 0));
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
}

/* another city */

void resetHills(void)
{
    Googelon.height -= Googelon.hill;
    Googelon.bottom -= Googelon.hill;
    Googelon.hill = Googelon.oldHill = 0;
}
