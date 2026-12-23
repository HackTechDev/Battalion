/*
 * roar.c
 * the cry of the player's monster: the passers-by and the cars run away, and
 * the vehicles which are near stop for a moment
 */

#include "game.h"

#define ROARRANGE   5
#define ROARREST    375	    /* steps before another one */
#define DAZETIME    75
#define FRIGHTTIME  200
#define RINGTIME    15

static int rest;	    /* steps before it can cry again */
static int dishTime;	    /* steps left to the wave of a torn dish */
static int fright;	    /* steps during which the inhabitants run farther */

void resetRoar(void)
{
    rest = fright = dishTime = 0;
}

int roarRest(void)
{
    return(rest);
}

int frightened(void)
{
    return(fright > 0);
}

void waveOfDish(void)
{
    dishTime = RINGTIME;
}

void startRoar(void)
{
    struct tank * t;

    recordCall(CALLROAR, 0, 0, 0);
    if ((rest > 0) || Googelon.monsterIsDead || isHidden(&Googelon))
	return;

    rest = ROARREST;
    fright = FRIGHTTIME;

    /* a boss is not afraid, and a plane cannot stop */
    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->strength == 0) && (t->type != AIRPLANE) && (t->type != FIGHTER) && (hypot(t->x, t->z) < ROARRANGE))
	    {
	    t->dazed = DAZETIME;
#ifdef SOUND
	    if (t->maserCount > 0)
		{
		stopSound(t->source);
		t->source = 0;
		}
#endif
	    t->maserCount = 0;
	    }
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
#endif
}

void updateRoar(void)
{
    struct tank * t;

    if (rest > 0)
	rest -= 1;
    if (fright > 0)
	fright -= 1;
    if (dishTime > 0)
	dishTime -= 1;
    for (t = tanklist->next; t != NULL; t = t->next)
	if (t->dazed > 0)
	    t->dazed -= 1;
}

/* three rings which go away, and stars around the vehicles */

void drawRoar(float still)
{
    struct tank * t;
    float age = ROARREST - rest + still, r, a;
    int i, j;

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);

    glColor3f(1, 0.9, 0.2);
    glBegin(GL_TRIANGLES);
    for (t = tanklist->next; t != NULL; t = t->next)
	for (i = 0; (i < 3) && (t->dazed > 0); i++)
	    {
	    a = (mainCounter + still) * 0.25 + i * TWOPI / 3;
	    for (j = -1; j < 2; j += 2)
		{
		glVertex3f(t->x + 0.15 * sin(a) - 0.035, t->y + 0.35 - 0.02 * j, t->z + 0.15 * cos(a));
		glVertex3f(t->x + 0.15 * sin(a) + 0.035, t->y + 0.35 - 0.02 * j, t->z + 0.15 * cos(a));
		glVertex3f(t->x + 0.15 * sin(a), t->y + 0.35 + 0.04 * j, t->z + 0.15 * cos(a));
		}
	    }
    glEnd();

    if (dishTime > 0)
	age = RINGTIME - dishTime + still;
    if (((rest > 0) || (dishTime > 0)) && (age < RINGTIME) && (lod > 0))
	{
	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	for (i = 0; i < 3; i++)
	    {
	    r = ROARRANGE * age / RINGTIME - i * 0.6;
	    if (r <= 0)
		continue;
	    glBegin(GL_QUAD_STRIP);
	    for (j = 0; j <= 32; j++)
		{
		a = j * TWOPI / 32;
		glColor4f(dishTime ? 0.3 : 1, 1, 1, 0);
		glVertex3f((r - 0.3 < 0 ? 0 : r - 0.3) * sin(a), PLANEY + 0.5, (r - 0.3 < 0 ? 0 : r - 0.3) * cos(a));
		glColor4f(dishTime ? 0.3 : 1, 1, 1, 0.6 * (1 - age / RINGTIME));
		glVertex3f(r * sin(a), PLANEY + 0.5, r * cos(a));
		}
	    glEnd();
	    }
	}
    glPopAttrib();
}
