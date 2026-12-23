/*
 * onehand.c
 * to play with one hand: the arrows drive the monster, which aims and attacks
 * by itself what is in front of it; the keys around the arrows do the rest.
 * It presses the same keys as a player, so that a replay needs nothing else
 */

#include "game.h"

#define WIDTH	    110	    /* tenths of a degree on each side, where it attacks */
#define TIRED	    12	    /* under this energy, only the vehicles */
#define PUSHTIME    4	    /* steps between two pushes when two beams meet */

int oneHand;		    /* a setting */

static int pressed;	    /* the bits which it holds, not the player */

static int driving(void)
{
    return(oneHand && (mode == PLAYMODE) && !defendGame && !paused && !editing && !photoMode && !onHold() && !Googelon.monsterIsDead);
}

/* how far the attack of each monster goes, as in its sheet */

static float reachNow(void)
{
    switch (Googelon.monster)
	{
	case VAPOUR:	return(2);
	case VERMIS:	return(2);
	case FLORAX:	return(isRooted(&Googelon) ? 4.4 : 2.5);
	case KRAKEN:	return(2.2);
	case KONGAR:	return(2.2);
	case HYDRAX:	return(3.3);
	case MEDUSAR:	return(1.9);
	case GRANITOR:	return(1.7);
	case MORPHAX:	return(isButterfly(&Googelon) ? 3 : 1.8);
	}
    return(4.5);
}

static int angleLeft(float x, float z)
{
    int a = ((int) (atan2(x, z) * 1800 / PI) - Googelon.headHorzRotate) % 3600;

    return((a > 1800) ? a - 3600 : (a < -1800) ? a + 3600 : a);
}

/* one step, before the keys are recorded */

void helpHand(void)
{
    struct tank * t;
    struct tree * b;
    struct targetInfo * r;
    float d, best = 1e6, reach, low = 0, slope;
    int bits = 0, vert, left, wide;

    if (!driving())
	{
	keycontrol &= ~pressed;
	pressed = 0;
	return;
	}

    reach = reachNow();
    /* what is near needs less care */
#define INFRONT(x, z)	((left = abs(angleLeft(x, z))), (wide = (hypot(x, z) < 1.5) ? 4 * WIDTH : WIDTH), (left < wide))
    for (t = tanklist->next; t != NULL; t = t->next)
	{
	d = hypot(t->x, t->z);
	/* the vehicles first */
	if ((t->damage > 0) && (d < reach) && (0.5 * d < best) && INFRONT(t->x, t->z))
	    {
	    best = 0.5 * d;
	    low = d;
	    slope = ((t->type == TANK) || (t->type == LAUNCHER) || (t->type == MASERTANK)) ? 0 :
		((t->type == HERO) || (t->type == MECHAG)) ? 0.6 : t->y - PLANEY;
	    low = (1.2 - slope) / ((d > 0.1) ? d : 0.1);
	    }
	}
    for (r = targets->next; r != NULL; r = r->next)
	{
	d = hypot(r->x, r->z);
	if (!r->monster.monsterIsDead && !friends(&Googelon, &r->monster) && !isHidden(&r->monster) && (d < reach) &&
	    (0.5 * d < best) && INFRONT(r->x, r->z))
	    {
	    best = 0.5 * d;
	    low = 0.4 / ((d > 0.1) ? d : 0.1);
	    }
	}
    if (Googelon.energyRemaining > TIRED)
	for (b = treelist->next; b != NULL; b = b->next)
	    {
	    d = hypot(b->x, b->z);
	    if ((b->type == 1) && b->intact && !isShielded(b) && !isBridge(b) && (d < reach) && (d < best) && INFRONT(b->x, b->z))
		{
		best = d;
		low = 0.75 / ((d > 0.1) ? d : 0.1);
		}
	    }

    if (best < 1e5)
	{
	bits = KEY_FIRE;
	vert = (low > 0.64) ? 400 : asin(low) * 1800 / PI;
	if (vert < Googelon.headVertRotate - 10)
	    bits |= KEY_UP;
	else if (vert > Googelon.headVertRotate + 10)
	    bits |= KEY_DOWN;
	}
    if ((bits & KEY_FIRE) && clashing() && (mainCounter % PUSHTIME == 0))
	clashPush(0);

    /* a key which the player holds stays held */
    keycontrol &= ~(pressed & ~bits);
    pressed = bits & ~(keycontrol & ~pressed);
    keycontrol |= bits;
}

/* the keys which are around the arrows; returns 0 for another one */

int handKey(int key)
{
    if (!driving())
	return(0);
    switch (key)
	{
	case GLUT_KEY_PAGE_UP:	    startStrike(0);
				    break;
	case GLUT_KEY_PAGE_DOWN:    if (holding() && (Googelon.energyRemaining < 0.5 * maxEnergy()))
					eatHeld();
				    else
					grabOrThrow();
				    break;
	case GLUT_KEY_END:	    startDodge(0, turningNow(keycontrol));
				    break;
	case GLUT_KEY_HOME:	    if (nearTower() || climbing())
					climbKey();
				    else
					flyKey(0);
				    break;
	case GLUT_KEY_INSERT:	    startSecond();
				    break;
	default:		    return(0);
	}
    return(1);
}

int handEnter(int key)
{
    if ((key != 13) || !driving())
	return(0);
    startPower();
    return(1);
}

/* how bright are the sudden lights: 1, or much less for sensitive eyes */

int flashes = 1;	    /* a setting */

float flashLight(void)
{
    return(flashes ? 1 : 0.25);
}

/* what makes a light tremble, step by step */

float flashTime(float time)
{
    return(flashes ? time : 0);
}
