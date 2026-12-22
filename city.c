/*
 * city.c
 * damage of the buildings
 */

#include "game.h"

#define HITDELAY    6	    /* steps during which a building resists after a hit */

static int cityStep;	    /* steps since the start of the program */

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* hits needed to destroy a building: the big ones are stronger     */

int buildingStrength(int shape)
{
    switch (shape)
	{
	case 1:
	case 11:
	case 14:
	case 22:
	case 23:
	case 24:
	case 37:    return(3);

	case 0:
	case 2:
	case 4:
	case 8:
	case 12:
	case 18:
	case 19:
	case 20:
	case 21:
	case 30:
	case 34:
	case 36:    return(2);
	}
    return(1);
}

/* a weapon of the monster m, or of nobody, hits a tree or a building; */
/* force is the number of hits which the weapon is worth               */

void hitTree(struct tree * t, struct monsterInfo * m, int force)
{
    if (!t->intact)
	return;

    if (t->type == 1)
	{
	if ((t->wounds > 0) && (cityStep - t->lastHit < HITDELAY) && (force < 2))
	    return;

	t->wounds += force;
	t->lastHit = cityStep;

	if (t->wounds < buildingStrength(t->treeshape))
	    {
	    smokeTank(t->x, PLANEY + 0.5, t->z, 0);
#ifdef SOUND
	    doSoundAt(getFreeSource(), SLAG, AL_FALSE, t->x, 0, t->z);
#endif
	    return;
	    }
	addScore(BUILDING, m);
	}

    t->intact = 0;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* one step of the city                                             */

void updateCity(void)
{
    struct tree * t;

    cityStep += 1;

    /* the damaged buildings burn */
    if (cityStep % 8 == 0)
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type == 1) && t->intact && (t->wounds > 0) &&
		(fabs(t->x) < PLANESIZE) && (fabs(t->z) < PLANESIZE))
		smokeWound(t->x, t->z, t->number);
}
