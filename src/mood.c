/*
 * mood.c
 * the music follows what happens: calm when the monster is hidden or left
 * alone, tense with the alert, the bosses and the missile
 */

#include "game.h"

#define ALONETIME   200	    /* steps without any danger before the calm */
#define DANGER	    6	    /* distance of a vehicle which counts */

static int noDanger;
static float moods[2];	    /* calm and tense, from 0 to 1 */

static float tension(void)
{
    float stars = (alertLevel() - 1) / 3.0;

    if (bossHealth() >= 0)
	return(1);
    if ((missileTime() > 0) || clashing() || (Googelon.energyRemaining < MAXLIFE / 6))
	return(1);
    return((stars < 0) ? 0 : (stars > 1) ? 1 : stars);
}

float wantedMood(int tense)
{
    return(moods[tense]);
}

static void findMood(void)
{
    struct tank * t;

    moods[0] = moods[1] = 0;
    if ((mode != PLAYMODE) || victory || Googelon.monsterIsDead || editing)
	{
	noDanger = 0;
	return;
	}
    noDanger += 1;
    for (t = tanklist->next; t != NULL; t = t->next)
	if (hypot(t->x, t->z) < DANGER)
	    noDanger = 0;
    if (Googelon.beamOn)
	noDanger = 0;
    moods[1] = tension();
    if (isHidden(&Googelon) || inMist(&Googelon))
	{
	moods[0] = 1;
	moods[1] *= 0.3;    /* it is still there, far away */
	}
    else if ((noDanger > ALONETIME) && (moods[1] == 0))
	moods[0] = 1;
}

/* called at each step */

void updateMood(void)
{
    findMood();
#ifdef SOUND
    setMood(moods[0], moods[1]);
#endif
}
