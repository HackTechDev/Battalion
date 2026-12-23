/*
 * parry.c
 * a strike at the right moment sends the shells and the rays of the army
 * back to it: only its first steps count
 */

#include "game.h"
#include "language.h"

#define PARRYSTEPS  6
#define PARRYRANGE  1.1
#define BACKSPEED   0.4
#define BACKRANGE   9	    /* where it looks for a vehicle to send them to */

static int parries;	    /* in this city */

void resetParry(void)
{
    parries = 0;
}

int parriesMade(void)
{
    return(parries);
}

static int parryingNow(int who)
{
    return((strikeStep(who) > 0) && (strikeStep(who) <= PARRYSTEPS));
}

int parrying(struct monsterInfo * m)
{
    struct targetInfo * t = secondPlayer();

    return((m == &Googelon) ? parryingNow(0) : (t != NULL) && (m == &t->monster) && parryingNow(1));
}

static void noteParry(int who)
{
    parries += 1;
    if (who == 0)
	announce(T(parried));
#ifdef SOUND
    doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, 0, 0, 0);
#endif
}

/* the ray of the vehicle t hurts the monster m, or itself */

void takeRay(struct monsterInfo * m, struct tank * t, float energy)
{
    if (wallStops(m, t->x, t->z, energy))
	return;
    if (!parrying(m))
	{
	m->energyRemaining -= woundOf(m, energy);
	return;
	}
    if (mainCounter % 3 == 0)
	hitTank(t, 1, m);
    if (strikeStep(m != &Googelon) == PARRYSTEPS)
	noteParry(m != &Googelon);
}

static void sendBack(struct projectile * p, struct monsterInfo * m)
{
    struct tank * t, * best = NULL;
    float d, near = BACKRANGE;

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && ((d = hypot(t->x - p->x, t->z - p->z)) < near))
	    {
	    near = d;
	    best = t;
	    }
    if (best != NULL)
	{
	d = sqrt(near * near + (best->y - p->y) * (best->y - p->y)) + 0.01;
	p->xv = BACKSPEED * (best->x - p->x) / d;
	p->yv = BACKSPEED * (best->y + 0.1 - p->y) / d;
	p->zv = BACKSPEED * (best->z - p->z) / d;
	}
    else
	{
	p->xv = -p->xv;
	p->yv = 0;
	p->zv = -p->zv;
	}
    p->type = PROJTECHS;	/* it does not fall, and does not hurt its owner */
    p->mine = m;
    p->strong = 0;
    p->count = 0;
}

/* before doUpdate(), where the shells hurt */

void updateParry(void)
{
    struct targetInfo * t = secondPlayer();
    struct monsterInfo * m;
    struct projectile * p;
    float x, z;
    int who, any;

    for (who = 0; who < 2; who++)
	{
	if (!parryingNow(who) || (who && (t == NULL)))
	    continue;
	m = who ? &t->monster : &Googelon;
	x = who ? t->x : 0;
	z = who ? t->z : 0;
	any = 0;
	for (p = projectFlight->next; p != NULL; p = p->next)
	    if (((p->type == PROJTANK) || (p->type == PROJROCKET) || (p->type == PROJHERO) || (p->type == PROJTECHS)) &&
		(p->mine != m) && !friends(p->mine, m) && (hypot(p->x - x, p->z - z) < PARRYRANGE) &&
		(p->y > m->bottom - 0.2) && (p->y < m->height + 0.6) &&
		((p->x - x) * p->xv + (p->z - z) * p->zv < 0))
		{
		sendBack(p, m);
		any = 1;
		}
	if (any)
	    noteParry(who);
	}
}
