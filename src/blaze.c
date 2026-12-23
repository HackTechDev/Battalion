/*
 * blaze.c
 * the fires which go from building to building with the wind, and the
 * firemen who come by the road to put them out
 *
 * They have their own random numbers, drawn again in each city, and their
 * places are relative to the ground.
 */

#include "game.h"
#include "language.h"

#define BLAZETIME   450	    /* steps */
#define SPREADTIME  60	    /* between two attempts */
#define REACH	    1.7	    /* how far it jumps */
#define MAXJUMPS    3	    /* generations: a fire does not cross the whole city */
#define CHANCE	    30	    /* per cent of the ruins catch fire */

static struct
    {
    float x, z;
    int left;		    /* steps, 0 = free */
    int jumps;		    /* generations before this one */
    int mine;		    /* started by the player */
    } blazes[MAXBLAZES];

#define TRUCKSPEED  0.06
#define TRUCKWAY    9	    /* it appears at this distance */
#define TRUCKNEAR   2.6	    /* length of its jet */
#define TRUCKDELAY  500
#define TRUCKSCORE  50

static struct
    {
    float x, z, oldx, oldz;
    int dirx, dirz;
    int target;		    /* the fire, -1 = none */
    int here, spraying;
    int wait;
    } truck;

static float windX, windZ;
static int jumping = -1;    /* the fire which is burning something */
static unsigned int randomState = 1;

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

/* at the beginning of a city */

void planBlazes(int city)
{
    float a;

    memset(blazes, 0, sizeof(blazes));
    memset(&truck, 0, sizeof(truck));
    truck.target = -1;
    truck.wait = TRUCKDELAY / 4;
    jumping = -1;
    randomState = 5150 + 41 * city;
    a = dice(628) * 0.01;
    windX = sin(a);
    windZ = cos(a);
}

int blazeCount(void)
{
    int i, n = 0;

    for (i = 0; i < MAXBLAZES; i++)
	n += blazes[i].left > 0;
    return(n);
}

int firemenHere(void)
{
    return(truck.here);
}

/* for the scenarios too, in local coordinates */

void startBlaze(float x, float z, int mine)
{
    int i;

    for (i = 0; i < MAXBLAZES; i++)
	if (blazes[i].left == 0)
	    {
	    blazes[i].x = x - globalxshift;
	    blazes[i].z = z - globalzshift;
	    blazes[i].left = BLAZETIME;
	    blazes[i].jumps = (jumping >= 0) ? blazes[jumping].jumps + 1 : 0;
	    blazes[i].mine = mine;
	    return;
	    }
}

/* a tree or a building has just been destroyed */

void catchFire(struct tree * t, struct monsterInfo * m)
{
    if ((mode != PLAYMODE) || challengeGame || defendGame || arenaGame || (currentSky() == SKYRAIN) || underSea() || (t->type > 1))
	return;
    if ((jumping >= 0) || (dice(100) < ((currentSky() == SKYSNOW) ? CHANCE / 2 : CHANCE)))
	startBlaze(t->x, t->z, m == &Googelon);
}

/* something intact which the wind reaches */

static void spread(int i)
{
    struct tree * t, * chosen = NULL;
    float x = blazes[i].x + globalxshift, z = blazes[i].z + globalzshift, dx, dz, d, value, best = 0.25;

    if (blazes[i].jumps >= MAXJUMPS)
	return;
    for (t = treelist->next; t != NULL; t = t->next)
	{
	if ((t->type > 1) || !t->intact || isBridge(t) || isDefense(t) || isShielded(t) || (t->treeshape == BASESHAPE) ||
	    ((t->type == 1) && (t->treeshape == 33)))
	    continue;
	dx = t->x - x;
	dz = t->z - z;
	d = hypot(dx, dz);
	if ((d > REACH) || (d < 0.01))
	    continue;
	/* what is in the wind, and the trees more easily */
	value = (dx * windX + dz * windZ) / d + ((t->type == 0) ? 0.3 : 0) + 0.01 * dice(40);
	if (value > best)
	    {
	    best = value;
	    chosen = t;
	    }
	}
    if (chosen == NULL)
	return;
    jumping = i;
    hitTree(chosen, blazes[i].mine ? &Googelon : NULL, 1);
    jumping = -1;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the firemen                                                      */

static int roadAt(float x, float z)
{
    int i;

    for (i = 0; (roadSystem != NULL) && (roadSystem[i].type != NULLROAD); i++)
	if ((fabs(roadSystem[i].x - x) < 0.1) && (fabs(roadSystem[i].y - z) < 0.1))
	    return(1);
    return(0);
}

/* from the end of a road which goes near a fire */

static void callTruck(void)
{
    static const int ways[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int i, r, w, n, longest = 6;

    for (i = 0; i < MAXBLAZES; i++)
	{
	if (blazes[i].left == 0)
	    continue;
	for (r = 0; (roadSystem != NULL) && (roadSystem[r].type != NULLROAD); r++)
	    {
	    if (hypot(roadSystem[r].x - blazes[i].x, roadSystem[r].y - blazes[i].z) > 0.8 * TRUCKNEAR)
		continue;
	    for (w = 0; w < 4; w++)
		{
		for (n = 0; (n < TRUCKWAY * 2) && roadAt(roadSystem[r].x - ways[w][0] * 0.5 * (n + 1),
							 roadSystem[r].y - ways[w][1] * 0.5 * (n + 1)); n++)
		    ;
		if (n <= longest)
		    continue;
		longest = n;
		truck.here = 1;
		truck.target = i;
		truck.dirx = ways[w][0];
		truck.dirz = ways[w][1];
		truck.x = truck.oldx = roadSystem[r].x - ways[w][0] * 0.5 * n;
		truck.z = truck.oldz = roadSystem[r].y - ways[w][1] * 0.5 * n;
		}
	    }
	if (truck.here)
	    {
#ifdef SOUND
	    doSoundAt(getFreeSource(), SIREN, AL_FALSE, truck.x + globalxshift, 0, truck.z + globalzshift);
#endif
	    return;
	    }
	}
}

static int nearestBlaze(void)
{
    float d, best = TRUCKNEAR;
    int i, found = -1;

    for (i = 0; i < MAXBLAZES; i++)
	if ((blazes[i].left > 0) && ((d = hypot(blazes[i].x - truck.x, blazes[i].z - truck.z)) < best))
	    {
	    best = d;
	    found = i;
	    }
    return(found);
}

static void updateTruck(void)
{
    if (!truck.here)
	{
	if (truck.wait > 0)
	    truck.wait -= 1;
	else if (mainCounter % 25 == 0)
	    callTruck();
	return;
	}

    truck.oldx = truck.x;
    truck.oldz = truck.z;
    if (hurtAt(truck.x, truck.z, 0.1))
	{
	truck.here = truck.spraying = 0;
	truck.wait = TRUCKDELAY;
	addBoom(truck.x + globalxshift, PLANEY + 0.15, truck.z + globalzshift, NULL);
	smokeTank(truck.x + globalxshift, PLANEY + 0.15, truck.z + globalzshift, 0);
	Googelon.monsterScore += TRUCKSCORE;
	return;
	}

    truck.target = nearestBlaze();
    truck.spraying = truck.target >= 0;
    if (truck.spraying)
	{
	blazes[truck.target].left -= 6;
	if (blazes[truck.target].left < 0)
	    blazes[truck.target].left = 0;
	}
    else if (roadAt(truck.x + truck.dirx * 0.25, truck.z + truck.dirz * 0.25) ||
	     roadAt(truck.x + truck.dirx * 0.5, truck.z + truck.dirz * 0.5) ||
	     (fmod(fabs(truck.dirx ? truck.x : truck.z), 0.5) > 0.07))
	{
	truck.x += truck.dirx * TRUCKSPEED;
	truck.z += truck.dirz * TRUCKSPEED;
	}
    else
	{
	truck.here = 0;		/* the end of the road */
	truck.wait = TRUCKDELAY;
	}
}

/* one step */

void updateBlazes(void)
{
    int i;

    for (i = 0; i < MAXBLAZES; i++)
	{
	if (blazes[i].left == 0)
	    continue;
	/* the rain, which may come with a disaster, puts them out */
	blazes[i].left -= ((currentSky() == SKYRAIN) && (blazes[i].left > 5)) ? 5 : 1;
	if ((blazes[i].left > 0) && ((BLAZETIME - blazes[i].left) % SPREADTIME == SPREADTIME - 1))
	    spread(i);
	if ((blazes[i].left + 7 * i) % 12 == 0)
	    smokeTank(blazes[i].x + globalxshift + 0.4 * windX, PLANEY + 0.5, blazes[i].z + globalzshift + 0.4 * windZ, 0);
	}
    updateTruck();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static void flame(float x, float z, float height, float width, float red)
{
    static const int side[5][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}};
    int i;

    glBegin(GL_TRIANGLE_FAN);
	glColor3f(1, 0.95, 0.4);
	glVertex3f(x + 0.45 * height * windX, PLANEY + height, z + 0.45 * height * windZ);
	glColor3f(1, red, 0.02);
	for (i = 0; i < 5; i++)
	    glVertex3f(x + side[i][0] * width, PLANEY, z + side[i][1] * width);
    glEnd();
}

static void drawTruck(float now)
{
    static float red[4] = {0.85, 0.08, 0.05, 1}, white[4] = {0.92, 0.92, 0.95, 1}, dark[4] = {0.1, 0.1, 0.12, 1};
    static float blue[4] = {0.2, 0.4, 1, 1};
    float x = truck.oldx + (truck.x - truck.oldx) * now + globalxshift + scrollX;
    float z = truck.oldz + (truck.z - truck.oldz) * now + globalzshift + scrollZ, t, fx, fz;
    int i;

    if ((fabs(x - eyeX) > PLANESIZE) || (fabs(z - eyeZ) > PLANESIZE))
	return;
    glPushMatrix();
    glTranslatef(x, PLANEY, z);
    glRotatef(atan2(truck.dirx, truck.dirz) * 180 / PI, 0, 1, 0);
    makercube(0, 0.13, -0.06, 0.08, 0.07, 0.16, red);
    makercube(0, 0.12, 0.16, 0.08, 0.06, 0.06, red);
    makercube(0, 0.15, 0.2, 0.07, 0.025, 0.025, dark);
    makercube(0, 0.225, -0.05, 0.03, 0.012, 0.2, white);
    makercube((mainCounter / 4 % 2) ? 0.04 : -0.04, 0.2, 0.16, 0.025, 0.02, 0.02, blue);
    for (i = 0; i < 4; i++)
	makercube((i % 2) ? 0.08 : -0.08, 0.04, (i < 2) ? 0.12 : -0.14, 0.015, 0.04, 0.04, dark);
    glPopMatrix();

    if (!truck.spraying || (truck.target < 0))
	return;
    fx = blazes[truck.target].x + globalxshift + scrollX;
    fz = blazes[truck.target].z + globalzshift + scrollZ;
    glColor3f(0.6, 0.8, 1);
    for (i = 0; i < 10; i++)
	{
	t = fmod(i * 0.1 + (mainCounter + now) * 0.05, 1);
	glPushMatrix();
	glTranslatef(x + (fx - x) * t, PLANEY + 0.25 + 1.6 * t * (1 - t), z + (fz - z) * t);
	makercube(0, 0, 0, 0.025, 0.025, 0.025, white);
	glPopMatrix();
	}
}

void drawBlazes(float now)
{
    float x, z, size;
    int i, j, n;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glShadeModel(GL_SMOOTH);
    for (i = 0; i < MAXBLAZES; i++)
	{
	x = blazes[i].x + globalxshift + scrollX;
	z = blazes[i].z + globalzshift + scrollZ;
	if ((blazes[i].left == 0) || (fabs(x - eyeX) > PLANESIZE) || (fabs(z - eyeZ) > PLANESIZE))
	    continue;
	size = (blazes[i].left < 100) ? 0.4 + 0.006 * blazes[i].left : 1;
	for (j = 0; j < 7; j++)
	    {
	    n = j * 37 + i * 11;
	    flame(x + 0.3 * sin(n), z + 0.3 * cos(n * 1.7),
		  size * (0.45 + 0.2 * sin((mainCounter + now) * 0.5 + n)), 0.11 * size, 0.25 + 0.05 * (j % 5));
	    }
	}
    glPopAttrib();
    if (truck.here)
	drawTruck(now);
}

/* at night */

void lightBlazes(void)
{
    float x, z;
    int i;

    for (i = 0; i < MAXBLAZES; i++)
	if (blazes[i].left > 0)
	    {
	    x = blazes[i].x + globalxshift + scrollX;
	    z = blazes[i].z + globalzshift + scrollZ;
	    if ((fabs(x - eyeX) > PLANESIZE) || (fabs(z - eyeZ) > PLANESIZE))
		continue;
	    groundLight(x, z, 1.8, 0.4, 0.2, 0.05);
	    halo(x, PLANEY + 0.35, z, 0.8, 0.4, 0.2, 0.05);
	    }
}

/* its direction, shown on the mini-map while something burns */

int blazePlace(int i, float * x, float * z)
{
    if ((i >= MAXBLAZES) || (blazes[i].left == 0))
	return(0);
    *x = blazes[i].x + globalxshift;
    *z = blazes[i].z + globalzshift;
    return(1);
}

int windNow(float * x, float * z)
{
    *x = windX;
    *z = windZ;
    return(blazeCount() > 0);
}
