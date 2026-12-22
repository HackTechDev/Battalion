/*
 * powers.c
 * what makes the player's monster stronger: combos
 */

#include "battalion.h"

extern struct monsterInfo Googelon;

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* combos: what is destroyed in a row is worth more and more        */

#define COMBOTIME   50	    /* steps before a combo is lost */
#define COMBOSIZE   4	    /* destructions to reach the next factor */
#define MAXCOMBO    5

static int comboCount, comboTime;

int comboFactor(void)
{
    int factor = 1 + comboCount / COMBOSIZE;

    return((factor > MAXCOMBO) ? MAXCOMBO : factor);
}

/* the player has destroyed something: give the points to add */

int comboPoints(int points)
{
    comboCount += 1;
    comboTime = COMBOTIME;

    return(points * (comboFactor() - 1));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a new game starts                                                */

void resetPowers(void)
{
    comboCount = comboTime = 0;
}

/* called at each step of the simulation */

void updatePowers(void)
{
    if (comboTime > 0)
	comboTime -= 1;
    else
	comboCount = 0;
}
