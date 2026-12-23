/*
 * perch.c
 * Vehicles posted on the hills: they do not move, but see farther. They must be
 * reached up there, shot from below, or thrown down with the rocks of the hill
 */

#include "game.h"

#define PERCH	    0.62    /* the top of a hill */
#define PERCHRANGE  1.3
#define FARAWAY	    5	    /* not too near to the place where the monster arrives */
#define MAXPERCHED  4

/* at the beginning of a city, except in the first one */

void placePerched(int city)
{
    struct tree * t;
    struct tank * tank;
    int wanted = ownGame ? 2 : 1 + city / 2, i = 0;

    if ((mode != PLAYMODE) || withoutArmy() || editing || challengeGame || ((city < 1) && !ownGame && !dailyGame))
	return;
    if (wanted > MAXPERCHED)
	wanted = MAXPERCHED;
    for (t = treelist->next; (t != NULL) && (i < wanted); t = t->next)
	if ((t->type == 3) && (t->treeshape == 0) && (hypot(t->x, t->z) > FARAWAY))
	    {
	    tank = tanklist->next;
	    addNewTank(targets, t->x, t->z, ((city >= 4) && (i % 2)) ? MASERTANK : TANK, tanklist, treelist, mainCounter, firingDelay, &Googelon);
	    if (tanklist->next == tank)
		return;
	    tank = tanklist->next;
	    tank->perched = 1;
	    tank->y = PLANEY + PERCH;
	    tank->range *= PERCHRANGE;
	    tank->damage += 1;
	    setMotion(&tank->motion, tank->x, tank->y, tank->z);
	    i += 1;
	    }
}

int perchedLeft(void)
{
    struct tank * t;
    int count = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	count += (t->perched && (t->damage > 0));
    return(count);
}

/* the hill in x, z loses its rocks: what stands on it falls with them */

void throwDown(float x, float z, struct monsterInfo * m)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (t->perched && (t->damage > 0) && (hypot(t->x - x, t->z - z) < 1))
	    {
	    t->perched = 0;
	    t->y = PLANEY;
	    hitTank(t, 10, m);
	    }
}

/* sandbags around it: the center of the drawing is the vehicle */

void drawSandbags(void)
{
    static float bag[] = {0.66, 0.56, 0.36, 1}, dark[] = {0.52, 0.43, 0.27, 1};
    int i;

    for (i = 0; i < 4; i++)
	{
	glPushMatrix();
	glRotatef(90 * i + 45, 0, 1, 0);
	makercube(0, 0.03, 0.27, 0.13, 0.035, 0.04, (i % 2) ? bag : dark);
	makercube(0.02, 0.09, 0.27, 0.09, 0.03, 0.035, (i % 2) ? dark : bag);
	glPopMatrix();
	}
}
