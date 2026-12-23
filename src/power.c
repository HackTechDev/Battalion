/*
 * power.c
 * the power plants: when one falls, its district has no electricity any
 * more, which silences its turrets and puts out its windows and its neons
 */

#include "game.h"
#include "language.h"

#define MAXPLANTS   4
#define DISTRICT    8	    /* radius */
#define PLANTROOM   1.3
#define BLINKTIME   40	    /* steps during which the light hesitates */

/* the districts in the dark, relative to the ground */
static struct { float x, z; int since, eaten; } dark[MAXPLANTS];
static int darkCount;

int isPowerPlant(struct tree * t)
{
    return((t->type == 1) && (t->treeshape == POWERSHAPE));
}

int hasPower(float x, float z)
{
    int i;

    for (i = 0; i < darkCount; i++)
	if ((hypot(x - globalxshift - dark[i].x, z - globalzshift - dark[i].z) < DISTRICT) &&
	    ((mainCounter - dark[i].since > BLINKTIME) || (mainCounter / 3 % 3 > 0)))
	    return(0);
    return(1);
}

/* what the plant feeds: a turret counts as much as five buildings */

static int needs(float x, float z)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && t->intact && (hypot(t->x - x, t->z - z) < DISTRICT))
	    n += (t->treeshape == TURRETSHAPE) ? 5 : isPowerPlant(t) ? -1000 : 1;
    return(n);
}

/* always in the same place, after the turrets; none in the first city */

void placePlants(int city)
{
    float r, a, x, z, bestX = 0, bestZ = 0;
    int i, j, n, best;

    darkCount = 0;
    if ((mode != PLAYMODE) || (city == 0) || challengeGame || editing || arenaGame || ownGame || (specialGame && withoutArmy()))
	return;
    for (i = 0; i < ((city > 3) ? 2 : 1); i++)
	{
	best = 12;
	for (r = 5; r < 18; r += 1)
	    for (j = 0; j < 16; j++)
		{
		a = j * TWOPI / 16;
		x = r * sin(a);
		z = r * cos(a);
		if (!freePlace(x, z, PLANTROOM) || ((n = needs(x, z)) <= best))
		    continue;
		best = n;
		bestX = x;
		bestZ = z;
		}
	if (best > 12)
	    buildDefense(bestX, bestZ, POWERSHAPE);
	}
}

void plantFalls(struct tree * t)
{
    if (!isPowerPlant(t) || (darkCount >= MAXPLANTS))
	return;
    dark[darkCount].x = t->x - globalxshift;
    dark[darkCount].z = t->z - globalzshift;
    dark[darkCount].eaten = 0;
    dark[darkCount++].since = mainCounter;
    announce(T(powerdown));
}

/* what is left in the ruins, see mutation.c */

int takeWaste(float range)
{
    int i;

    for (i = 0; i < darkCount; i++)
	if (!dark[i].eaten && (hypot(dark[i].x + globalxshift, dark[i].z + globalzshift) < range))
	    {
	    dark[i].eaten = 1;
	    return(1);
	    }
    return(0);
}

void drawWaste(void)
{
    static float yellow[4] = {0.95, 0.8, 0.1, 1}, black[4] = {0.1, 0.1, 0.1, 1};
    float x, z, a, r;
    int i, j;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    for (i = 0; i < darkCount; i++)
	{
	x = dark[i].x + globalxshift + scrollX;
	z = dark[i].z + globalzshift + scrollZ;
	if (dark[i].eaten || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	/* a puddle which shines, and three barrels */
	r = 0.65 + 0.06 * sin(mainCounter * 0.15);
	glBegin(GL_TRIANGLE_FAN);
	glColor3f(0.6, 1, 0.2);
	glVertex3f(x, PLANEY + 0.03, z);
	glColor3f(0.2, 0.7, 0.1);
	for (j = 0; j <= 14; j++)
	    {
	    a = j * TWOPI / 14;
	    glVertex3f(x + r * (1 + 0.15 * sin(3 * a)) * sin(a), PLANEY + 0.03, z + r * cos(a));
	    }
	glEnd();
	for (j = 0; j < 3; j++)
	    {
	    glPushMatrix();
	    glTranslatef(x + 0.35 * sin(j * 2.1), PLANEY + 0.14, z + 0.35 * cos(j * 2.1));
	    makercube(0, 0, 0, 0.08, 0.14, 0.08, yellow);
	    makercube(0, 0.02, 0, 0.085, 0.03, 0.085, black);
	    glPopMatrix();
	    }
	}
    glPopAttrib();
}

int darkDistricts(void)
{
    return(darkCount);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* two cooling towers, the hall and its chimney                     */

static void tower(float x, float z)
{
    static const float radius[5] = {0.3, 0.23, 0.19, 0.19, 0.22};
    float a;
    int i, j;

    for (i = 0; i < 4; i++)
	{
	glBegin(GL_QUAD_STRIP);
	for (j = 0; j <= 12; j++)
	    {
	    a = j * TWOPI / 12;
	    /* the side of the sun is lighter */
	    glColor3f(0.68 + 0.14 * sin(a), 0.68 + 0.14 * sin(a), 0.66 + 0.14 * sin(a));
	    glVertex3f(x + radius[i + 1] * sin(a), (i + 1) * 0.25, z + radius[i + 1] * cos(a));
	    glVertex3f(x + radius[i] * sin(a), i * 0.25, z + radius[i] * cos(a));
	    }
	glEnd();
	}
}

void drawPlant(int counter)
{
    static float wall[4] = {0.62, 0.6, 0.55, 1}, roof[4] = {0.35, 0.38, 0.42, 1};
    static float red[4] = {0.85, 0.15, 0.1, 1}, white[4] = {0.9, 0.9, 0.9, 1}, spark[4] = {0.5, 0.9, 1, 1};
    float up;
    int i, j;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glShadeModel(GL_SMOOTH);
    tower(-0.45, -0.35);
    tower(0.3, -0.45);

    /* their steam */
    glColor3f(0.95, 0.95, 0.97);
    for (i = 0; i < 2; i++)
	for (j = 0; j < 4; j++)
	    {
	    up = fmod(j * 0.25 + counter * 0.006 + i * 0.1, 1);
	    glPushMatrix();
	    glTranslatef((i ? 0.3 : -0.45) + 0.25 * up * up, 1.02 + 0.8 * up, (i ? -0.45 : -0.35));
	    glRotatef(90 * up + 40 * j, 0.3, 1, 0.2);
	    glScalef(1 - 0.5 * up, 1 - 0.5 * up, 1 - 0.5 * up);
	    makercube(0, 0, 0, 0.14, 0.09, 0.14, white);
	    glPopMatrix();
	    }
    glPopAttrib();

    makercube(-0.1, 0.17, 0.4, 0.5, 0.17, 0.2, wall);
    makercube(-0.1, 0.36, 0.4, 0.52, 0.02, 0.22, roof);
    for (i = 0; i < 5; i++)
	makercube(0.6, 0.12 + 0.2 * i, 0.4, 0.05, 0.1, 0.05, (i % 2) ? white : red);
    for (i = 0; i < 3; i++)
	{
	makercube(-0.45 + 0.35 * i, 0.14, 0.72, 0.05, 0.14, 0.05, roof);
	if (counter / 4 % 3 == i)
	    makercube(-0.45 + 0.35 * i, 0.32, 0.72, 0.03, 0.03, 0.03, spark);
	}
}
