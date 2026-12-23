/*
 * funfair.c
 * the big wheel of Luna-Park: once destroyed, it comes off and rolls through
 * the town, away from who has hit it
 */

#include "game.h"

#define MAXWHEELS   2
#define WHEELSPEED  0.09
#define WHEELTIME   130	    /* steps before it lies down */
#define WHEELHIT    0.6
#define WHEELFORCE  2

static struct { float x, z, xv, zv; int left; } wheels[MAXWHEELS];

void resetFunfair(void)
{
    memset(wheels, 0, sizeof(wheels));
}

int wheelsRolling(void)
{
    int i, count = 0;

    for (i = 0; i < MAXWHEELS; i++)
	count += wheels[i].left > 0;
    return(count);
}

void rollWheel(struct tree * t)
{
    float d = hypot(t->x, t->z);
    int i;

    for (i = 0; i < MAXWHEELS; i++)
	if (wheels[i].left == 0)
	    {
	    wheels[i].x = t->x - globalxshift;
	    wheels[i].z = t->z - globalzshift;
	    wheels[i].xv = (d > 0.1) ? WHEELSPEED * t->x / d : WHEELSPEED;
	    wheels[i].zv = (d > 0.1) ? WHEELSPEED * t->z / d : 0;
	    wheels[i].left = WHEELTIME;
	    return;
	    }
}

/* one step */

void updateFunfair(void)
{
    struct tree * t;
    struct tank * tank;
    float x, z;
    int i;

    for (i = 0; i < MAXWHEELS; i++)
	{
	if (wheels[i].left == 0)
	    continue;
	wheels[i].left -= 1;
	wheels[i].x += wheels[i].xv;
	wheels[i].z += wheels[i].zv;
	x = wheels[i].x + globalxshift;
	z = wheels[i].z + globalzshift;
	if (wheels[i].left == 0)
	    {
	    smokeTank(x, PLANEY + 0.3, z, 1);
	    addShake(x, z, 1);
	    continue;
	    }
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type <= 1) && t->intact && (t->treeshape != 33) && !isBridge(t) &&
		(hypot(t->x - x, t->z - z) < WHEELHIT))
		{
		hitTree(t, &Googelon, WHEELFORCE);
		/* each building slows it down */
		if (t->type == 1)
		    wheels[i].left -= (wheels[i].left > 12) ? 10 : wheels[i].left - 1;
		}
	for (tank = tanklist->next; tank != NULL; tank = tank->next)
	    if ((tank->damage > 0) && (tank->y < PLANEY + 1.4) && (hypot(tank->x - x, tank->z - z) < WHEELHIT))
		hitTank(tank, 3, &Googelon);
	}
}

void drawFunfair(float still)
{
    float x, z, back = 1 - still;
    int i;

    for (i = 0; i < MAXWHEELS; i++)
	{
	if (wheels[i].left == 0)
	    continue;
	x = wheels[i].x - wheels[i].xv * back + globalxshift + scrollX;
	z = wheels[i].z - wheels[i].zv * back + globalzshift + scrollZ;
	if ((fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	glPushMatrix();
	glTranslatef(x, PLANEY + 0.72, z);
	glRotatef(atan2(wheels[i].xv, wheels[i].zv) * 180 / PI - 90, 0, 1, 0);
	/* it lies down at the end */
	if (wheels[i].left < 20)
	    {
	    glTranslatef(0, -0.034 * (20 - wheels[i].left + still), 0);
	    glRotatef(4.4 * (20 - wheels[i].left + still), 1, 0, 0);
	    }
	drawWheel(-(WHEELTIME - wheels[i].left + still) * WHEELSPEED / 0.72 * 180 / PI);
	glPopMatrix();
	}
}
