/*
 * rage.c
 * when the player's monster is about to die, it is stronger and faster for
 * a few seconds, once in each city
 */

#include "game.h"
#include "language.h"

#define RAGEENERGY  15
#define RAGETIME    200	    /* steps */
#define RAGESPEED   1.4
#define RAGEWOUND   0.5	    /* part of the wounds which it feels */

static int rage;	    /* steps left */
static int used;	    /* already in this city */

void resetRage(void)
{
    rage = used = 0;
}

int rageTime(void)
{
    return(rage);
}

float rageSpeed(void)
{
    return((rage > 0) ? RAGESPEED : 1);
}

float rageWound(struct monsterInfo * m)
{
    return(((rage > 0) && (m == &Googelon)) ? RAGEWOUND : 1);
}

/* added to the force of what hits a building */

int rageForce(struct monsterInfo * m)
{
    return((rage > 0) && (m == &Googelon));
}

void updateRage(void)
{
    if (rage > 0)
	rage = Googelon.monsterIsDead ? 0 : rage - 1;

    if ((mode != PLAYMODE) || used || Googelon.monsterIsDead ||
	(Googelon.energyRemaining <= 0) || (Googelon.energyRemaining >= RAGEENERGY))
	return;

    used = 1;
    rage = RAGETIME;
    announce(T(rage));
    achieve(ACHRAGE);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
#endif
}

/* red flames which rise around it */

void drawRage(float still)
{
    float a, r, y, top = Googelon.height - PLANEY, t = mainCounter + still, size;
    int i;

    if (rage == 0)
	return;

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);
    if (lod > 0)
	{
	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	}

    glBegin(GL_TRIANGLES);
    for (i = 0; i < 28; i++)
	{
	a = i * 2.4 + 0.05 * t;
	y = fmod(i * 0.37 + t * 0.06, 1);
	r = 0.45 * (1 - 0.4 * y);
	size = 0.09 * (1 - y) + 0.03;
	glColor4f(1, 0.15, 0, 0.7 * (1 - y));
	glVertex3f(r * sin(a) - size * cos(a), PLANEY + y * top, r * cos(a) + size * sin(a));
	glVertex3f(r * sin(a) + size * cos(a), PLANEY + y * top, r * cos(a) - size * sin(a));
	glColor4f(1, 0.7, 0, 0);
	glVertex3f(r * sin(a), PLANEY + y * top + 5 * size, r * cos(a));
	}
    glEnd();
    glPopAttrib();
}
