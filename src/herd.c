/*
 * herd.c
 * the cows of the meadows around the city, and the meals of the player's
 * monster. They have their own random numbers and are only a decoration for
 * the rest of the game; their places are relative to the ground
 */

#include "game.h"

#define HERDS	    3
#define HERDSIZE    5
#define NUMCOWS	    (HERDS * HERDSIZE)
#define COWFEAR	    2.5
#define COWROOM	    0.45

static struct
    {
    float x, z, oldx, oldz;
    int angle, oldAngle;    /* tenths of a degree */
    int here, walk;	    /* steps before it stops */
    int spots;
    } cows[NUMCOWS];

static unsigned int randomState = 1;

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

/* at the beginning of a city: a herd where nothing is built */

void placeHerds(int city)
{
    float r, a, x = 0, z = 0;
    int i, h, try, found;

    randomState = 1234 + 7 * city;
    memset(cows, 0, sizeof(cows));
    if (editing || underSea())
	return;
    for (h = 0; h < HERDS; h++)
	{
	for (try = found = 0; (try < 60) && !found; try++)
	    {
	    r = 4 + dice(120) * 0.1;
	    a = dice(628) * 0.01;
	    x = r * sin(a);
	    z = r * cos(a);
	    found = freePlace(x, z, 1.2);
	    }
	for (i = h * HERDSIZE; found && (i < (h + 1) * HERDSIZE); i++)
	    {
	    cows[i].x = cows[i].oldx = x + (dice(140) - 70) * 0.01 - globalxshift;
	    cows[i].z = cows[i].oldz = z + (dice(140) - 70) * 0.01 - globalzshift;
	    cows[i].angle = cows[i].oldAngle = dice(3600);
	    cows[i].spots = dice(3);
	    cows[i].here = 1;
	    }
	}
}

int countCows(void)
{
    int i, n = 0;

    for (i = 0; i < NUMCOWS; i++)
	n += cows[i].here;
    return(n);
}

/* the distance of the nearest cow, and its number in *which */

float nearestCow(int * which)
{
    float d, best = 1e6;
    int i;

    for (i = 0; i < NUMCOWS; i++)
	{
	d = hypot(cows[i].x + globalxshift, cows[i].z + globalzshift);
	if (cows[i].here && (d < best))
	    {
	    best = d;
	    *which = i;
	    }
	}
    return(best);
}

/* for the tests */

int cowPlace(float * x, float * z)
{
    int i = -1;

    nearestCow(&i);
    if (i < 0)
	return(0);
    *x = cows[i].x + globalxshift;
    *z = cows[i].z + globalzshift;
    return(1);
}

void takeCow(int which)
{
    cows[which].here = 0;
}

void updateHerds(void)
{
    float x, z, d, speed;
    int i, turn;

    for (i = 0; i < NUMCOWS; i++)
	{
	cows[i].oldx = cows[i].x;
	cows[i].oldz = cows[i].z;
	cows[i].oldAngle = cows[i].angle;
	if (!cows[i].here)
	    continue;
	x = cows[i].x + globalxshift;
	z = cows[i].z + globalzshift;
	d = hypot(x, z);
	speed = 0;
	if (d < COWFEAR * (frightened() ? 2 : 1))
	    {
	    speed = 0.03;
	    turn = ((int) (atan2(x, z) * RAD_TO_BIG_DEG) - cows[i].angle) % 3600;
	    turn = (turn > 1800) ? turn - 3600 : (turn < -1800) ? turn + 3600 : turn;
	    cows[i].angle += (turn > 150) ? 150 : (turn < -150) ? -150 : turn;
	    }
	else if (cows[i].walk > 0)
	    {
	    cows[i].walk -= 1;
	    speed = 0.004;
	    }
	else if (dice(200) == 0)
	    {
	    cows[i].walk = 60;
	    cows[i].angle += dice(1200) - 600;
	    }
	if (speed == 0)
	    continue;
	x += speed * sin(cows[i].angle * BIG_DEG_TO_RAD);
	z += speed * cos(cows[i].angle * BIG_DEG_TO_RAD);
	/* it does not cross what is built, but it leaves it */
	if (freePlace(x, z, COWROOM) || !freePlace(cows[i].x + globalxshift, cows[i].z + globalzshift, COWROOM))
	    {
	    cows[i].x = x - globalxshift;
	    cows[i].z = z - globalzshift;
	    }
	else if (d >= COWFEAR)
	    cows[i].angle += 900;
	}
}

/* its feet are at the height 0 */

void drawCow(int spots)
{
    static float white[4] = {0.93, 0.92, 0.88, 1}, brown[4] = {0.45, 0.25, 0.12, 1}, black[4] = {0.12, 0.12, 0.12, 1},
		 pink[4] = {0.9, 0.65, 0.6, 1};
    float * coat = (spots == 1) ? brown : white;
    int i;

    for (i = 0; i < 4; i++)
	makercubenobtm((i % 2) ? 0.03 : -0.03, 0.03, (i < 2) ? 0.06 : -0.06, 0.01, 0.03, 0.01, coat);
    makercube(0, 0.095, 0, 0.045, 0.04, 0.09, coat);
    makercube(0, 0.11, -0.03, 0.047, 0.027, 0.025, (spots == 2) ? brown : black);
    makercube(0, 0.135, 0.115, 0.025, 0.027, 0.035, coat);
    makercube(0, 0.125, 0.15, 0.02, 0.014, 0.01, pink);
}

void drawHerds(float still)
{
    float x, z;
    int i;

    for (i = 0; i < NUMCOWS; i++)
	{
	x = cows[i].oldx + (cows[i].x - cows[i].oldx) * still + globalxshift + scrollX;
	z = cows[i].oldz + (cows[i].z - cows[i].oldz) * still + globalzshift + scrollZ;
	if (!cows[i].here || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	glPushMatrix();
	glTranslatef(x, PLANEY, z);
	glRotatef(0.1 * (cows[i].oldAngle + (cows[i].angle - cows[i].oldAngle) * still), 0, 1, 0);
	drawCow(cows[i].spots);
	glPopMatrix();
	}
}
