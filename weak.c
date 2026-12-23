/*
 * weak.c
 * the weak point of each boss: what hits it hurts twice, and breaks it in
 * the end, with one of its weapons
 */

#include "game.h"
#include "language.h"

#define WEAKPART    0.2	    /* part of the strength of the boss */

/* does something at x, y, z touch it? */

static int touches(struct tank * t, float x, float y, float z)
{
    if (isTitan(t))
	return(touchesTitan(t, x, y, z));
    switch (t->boss)
	{
	/* the head */
	case BOSSMECHAG:
	case BOSSHERO:	    return(y > t->y + 0.8);

	/* the engine */
	case BOSSTRAIN:	    return(hypot(x - t->x, z - t->z) < 0.55);

	/* the bridge and the funnel */
	case BOSSSHIP:	    return(y > PLANEY + 0.6);

	/* the reactor, under it */
	case BOSSUFO:	    return(y < t->y - 0.02);
	}
    return(0);
}

int weakBroken(struct tank * t)
{
    return((t->strength > 0) && t->broken);
}

/* a hit on the boss: gives what to add to its damage */

int hitWeak(struct tank * t, float x, float y, float z)
{
    int i;

    if ((t->strength <= 0) || t->broken || !touches(t, x, y, z))
	return(0);

    t->weak += 1;
    if (t->weak < WEAKPART * t->strength)
	return(1);

    t->broken = 1;
    achieve(ACHWEAK);
    announce(texts[TEXT_weakdone + t->boss][language]);
    weakPlace(t, &x, &y, &z);
    for (i = 0; i < 8; i++)
	addBoom(x + randy(0.3), y + randy(0.3), z + randy(0.3), NULL);
#ifdef SOUND
    doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE, x, y, z);
#endif
    return(1);
}

void weakPlace(struct tank * t, float * x, float * y, float * z)
{
    *x = t->x;
    *y = t->y;
    *z = t->z;
    if (isTitan(t))
	titanWeakPlace(t, x, y, z);
    switch (t->boss)
	{
	case BOSSMECHAG:
	case BOSSHERO:	    *y = t->y + 1.25;
			    break;
	case BOSSTRAIN:	    *y = PLANEY + 0.5;
			    break;
	case BOSSSHIP:	    *y = PLANEY + 0.95;
			    break;
	case BOSSUFO:	    *y = t->y - 0.2;
			    break;
	}
}

/* a broken part smokes */

void updateWeak(void)
{
    struct tank * t;
    float x, y, z;

    if (mainCounter % 6)
	return;
    for (t = tanklist->next; t != NULL; t = t->next)
	if (weakBroken(t))
	    {
	    weakPlace(t, &x, &y, &z);
	    smokeTank(x, y, z, 0);
	    }
}

/* four corners around the weak point, which open and close; always in */
/* front of the boss, as they show where to aim                         */

void drawWeak(void)
{
    struct tank * t;
    float x, y, z, size, m[16];
    float rx, ry, rz, ux, uy, uz;
    int i, sx, sy;

    if (mode != PLAYMODE)
	return;

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_DEPTH_TEST);
    glLineWidth(2.01);
    glShadeModel(GL_FLAT);
    for (t = tanklist->next; t != NULL; t = t->next)
	{
	if ((t->strength <= 0) || t->broken || (hypot(t->x, t->z) > PLANESIZE))
	    continue;
	weakPlace(t, &x, &y, &z);
	x += scrollX;
	z += scrollZ;
	size = 0.3 + 0.05 * sin(mainCounter * 0.25);

	/* the right and the top of the screen */
	glGetFloatv(GL_MODELVIEW_MATRIX, m);
	rx = m[0]; ry = m[4]; rz = m[8];
	ux = m[1]; uy = m[5]; uz = m[9];

	glColor3f(1, 0.9 - 0.7 * t->weak / (WEAKPART * t->strength), 0.1);
	glBegin(GL_LINES);
	for (i = 0; i < 4; i++)
	    {
	    sx = (i & 1) ? 1 : -1;
	    sy = (i & 2) ? 1 : -1;
#define CORNER(a, b) glVertex3f(x + (a) * rx + (b) * ux, y + (a) * ry + (b) * uy, z + (a) * rz + (b) * uz)
	    CORNER(sx * size, sy * size);
	    CORNER(sx * size * 0.5, sy * size);
	    CORNER(sx * size, sy * size);
	    CORNER(sx * size, sy * size * 0.5);
	    }
	glEnd();
	}
    glPopAttrib();
}
