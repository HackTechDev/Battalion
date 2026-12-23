/*
 * squad.c
 * the vehicles which work together: a tank whose dome takes the blows for
 * those around it, a truck which repairs them, and a helicopter whose light
 * shows the monster to all the others. Their field kind tells which one it is
 */

#include "game.h"
#include "language.h"

#define GUARDRANGE  1.3
#define CHARGES	    4	    /* blows which a dome stops */
#define HOLDTIME    12	    /* steps during which one charge protects */
#define REPAIRRANGE 2.6
#define REPAIRTIME  50
#define LIGHTRANGE  3.5
#define LIGHTACCURACY 1.8
#define MECHANICAGE 600	    /* age of the army from which they come */
#define GUARDAGE    800
#define SPOTTERAGE  900
#define SHARE	    6	    /* one vehicle of its type out of so many */

static int spotted, wasSpotted;	    /* steps */

void resetSquad(void)
{
    spotted = wasSpotted = 0;
}

void startSquad(struct tank * t)
{
    if (t->kind == GUARD)
	{
	t->damage = 2;
	t->finalR = 1.4;
	t->speed *= 1.1;
	t->maserCount = CHARGES;
	}
    else if (t->kind == MECHANIC)
	{
	t->damage = 2;
	t->finalR = 3.2;
	}
    else
	{
	t->finalR = 1.8;
	t->range = LIGHTRANGE;
	}
    t->count = 0;
}

/* which one this reinforcement is, 0 = none */

int squadKind(int type)
{
    int age = armyAge();

    if ((type == TANK) && (age >= GUARDAGE) && noneOf(GUARD) && (rand() % SHARE == 0))
	return(GUARD);
    if ((type == LAUNCHER) && (age >= MECHANICAGE) && noneOf(MECHANIC) && (rand() % SHARE == 0))
	return(MECHANIC);
    if ((type == HELO) && (age >= SPOTTERAGE) && noneOf(SPOTTER) && (rand() % SHARE == 0))
	return(SPOTTER);
    return(0);
}

/* a vehicle is about to be destroyed: a dome near it may take the blow */

int guardSaves(struct tank * t)
{
    struct tank * g;

    if ((t->kind == GUARD) || (t->strength > 0))
	return(0);
    for (g = tanklist->next; g != NULL; g = g->next)
	{
	if ((g->kind != GUARD) || (g->damage <= 0) || (hypot(g->x - t->x, g->z - t->z) > GUARDRANGE) || (t->y > PLANEY + 0.6) ||
	    ((g->maserCount <= 0) && (g->busy <= 0)))
	    continue;
	if (g->busy <= 0)
	    {
	    g->maserCount -= 1;
	    g->busy = HOLDTIME;
#ifdef SOUND
	    doSoundAt(getFreeSource(), ELECTRIC, AL_FALSE, g->x, 0, g->z);
#endif
	    }
	t->damage = 1;
	return(1);
	}
    return(0);
}

/* the nearest thing which can be repaired */

static void repair(struct tank * truck)
{
    struct tank * t;
    struct tree * b;
    int full;

    for (t = tanklist->next; t != NULL; t = t->next)
	{
	if ((t == truck) || (t->damage <= 0) || (hypot(t->x - truck->x, t->z - truck->z) > REPAIRRANGE))
	    continue;
	if ((t->kind == GUARD) && (t->maserCount < CHARGES))
	    t->maserCount += 1;
	else
	    {
	    full = (t->strength > 0) ? t->strength : t->kind ? 0 : vehicleTuning(t->type)->strength;
	    if (t->damage >= full)
		continue;
	    t->damage += 1;
	    }
	truck->busy = 20;
	return;
	}
    for (b = treelist->next; b != NULL; b = b->next)
	if (isDefense(b) && b->intact && (b->wounds > 0) && (hypot(b->x - truck->x, b->z - truck->z) < REPAIRRANGE))
	    {
	    b->wounds -= 1;
	    truck->busy = 20;
	    return;
	    }
}

/* one step */

void updateSquad(void)
{
    struct tank * t;

    wasSpotted = spotted;
    if (spotted > 0)
	spotted -= 1;
    for (t = tanklist->next; t != NULL; t = t->next)
	{
	if ((t->kind < GUARD) || (t->kind > SPOTTER) || (t->damage <= 0))
	    continue;
	if (t->busy > 0)
	    t->busy -= 1;
	if (t->dazed > 0)
	    continue;
	if ((t->kind == MECHANIC) && ((mainCounter + 7 * t->number) % REPAIRTIME == 0))
	    repair(t);
	if ((t->kind == SPOTTER) && (hypot(t->x, t->z) < LIGHTRANGE) && !Googelon.monsterIsDead && !isHidden(&Googelon) && !inMist(&Googelon))
	    spotted = 5;
	}
    if (spotted && !wasSpotted && (mode == PLAYMODE))
	announce(T(spotted));
}

int inTheLight(void)
{
    return(spotted > 0);
}

/* multiplies the accuracy of the army */

float lightAccuracy(void)
{
    return(spotted ? LIGHTACCURACY : 1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static float white[4] = {0.9, 0.9, 0.88, 1}, dark[4] = {0.15, 0.16, 0.18, 1}, orange[4] = {0.95, 0.5, 0.1, 1};
static float blue[4] = {0.3, 0.75, 1, 1}, steel[4] = {0.55, 0.57, 0.6, 1}, glass[4] = {0.5, 0.7, 0.85, 1};

/* the center of the drawing is the vehicle, which looks along z */

void drawSquad(struct tank * t, int counter, int wreck)
{
    int i;

    if (t->kind == GUARD)
	{
	drawPlainTank();
	makercube(0, 0.2, -0.05, 0.05, 0.05, 0.05, steel);
	for (i = 0; i < CHARGES; i++)
	    makercube(0, 0.27 + 0.04 * i, -0.05, 0.055, 0.012, 0.055, (!wreck && (i < t->maserCount)) ? blue : dark);
	}
    else if (t->kind == MECHANIC)
	{
	for (i = 0; i < 6; i++)
	    makercube((i % 2) ? 0.1 : -0.1, 0.04, (i / 2 - 1) * 0.15, 0.02, 0.04, 0.04, dark);
	makercube(0, 0.09, 0, 0.1, 0.03, 0.25, orange);
	makercube(0, 0.17, 0.17, 0.09, 0.08, 0.07, orange);
	makercube(0, 0.2, 0.215, 0.08, 0.03, 0.03, glass);
	makercube(0, 0.17, -0.09, 0.09, 0.05, 0.14, white);
	/* its arm unfolds when it works */
	glPushMatrix();
	glTranslatef(0, 0.24, -0.05);
	glRotatef((t->busy > 0) ? 15 * sin(counter * 0.4) : 180, 0, 1, 0);
	glRotatef((t->busy > 0) ? -40 : -5, 1, 0, 0);
	makercube(0, 0, 0.12, 0.018, 0.018, 0.14, steel);
	makercube(0, 0, 0.28, 0.04, 0.012, 0.03, dark);
	glPopMatrix();
	if ((t->busy > 0) && (counter % 4 < 2))
	    makercube(0.06 * sin(counter), 0.38, 0.2, 0.015, 0.015, 0.015, blue);
	}
    else
	{
	glPushMatrix();
	glRotatef(180, 0, 1, 0);
	drawHelo((counter * 9) % 360, wreck);
	glPopMatrix();
	makercube(0, -0.13, 0.1, 0.05, 0.05, 0.05, white);
	}
}

/* the domes and the lights, seen through */

void drawSquads(void)
{
    struct tank * t;
    float x, z, light, y, r, a, up;
    int i, k, row;

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    for (t = tanklist->next; t != NULL; t = t->next)
	{
	x = t->x;
	z = t->z;
	if ((t->damage <= 0) || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	if ((t->kind == GUARD) && ((t->maserCount > 0) || (t->busy > 0)))
	    {
	    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	    light = 0.1 + 0.03 * t->maserCount + 0.03 * t->busy * flashLight();
	    for (row = 0; row < 4; row++)
		{
		glBegin(GL_QUAD_STRIP);
		for (i = 0; i <= 18; i++)
		    for (k = 1; k >= 0; k--)
			{
			up = (row + k) * PI / 8;
			a = i * TWOPI / 18;
			r = GUARDRANGE * cos(up);
			glColor4f(0.3, 0.7, 1, light);
			glVertex3f(x + r * sin(a), PLANEY + 0.7 * sin(up), z + r * cos(a));
			}
		glEnd();
		}
	    }
	/* from the helicopter to the ground around the monster */
	if ((t->kind == SPOTTER) && inTheLight() && (hypot(x, z) < LIGHTRANGE))
	    {
	    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	    y = t->y - 0.13;
	    glBegin(GL_TRIANGLE_FAN);
	    glColor4f(1, 1, 0.75, 0.3);
	    glVertex3f(x, y, z);
	    glColor4f(1, 1, 0.75, 0.1);
	    for (i = 0; i <= 18; i++)
		glVertex3f(0.6 * sin(i * TWOPI / 18), PLANEY + 0.01, 0.6 * cos(i * TWOPI / 18));
	    glEnd();
	    glBegin(GL_TRIANGLE_FAN);
	    glColor4f(1, 1, 0.75, 0.3);
	    glVertex3f(0, PLANEY + 0.012, 0);
	    for (i = 0; i <= 18; i++)
		glVertex3f(0.6 * sin(i * TWOPI / 18), PLANEY + 0.012, 0.6 * cos(i * TWOPI / 18));
	    glEnd();
	    }
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}
