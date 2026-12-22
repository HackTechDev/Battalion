/*
 * climate.c
 * what the hour and the weather change in the game: the rain puts out the
 * fires, the snow slows the vehicles down, and the army is short-sighted
 * at night
 *
 * It follows the sky of the city, even when the weather is not drawn.
 */

#include "game.h"

#define SNOWSPEED   0.65    /* of the vehicles on the ground */
#define NIGHTRANGE  0.65    /* of what they see */
#define SEENTIME    50	    /* steps during which a shot betrays the monster */
#define RAINFALL    0.0010  /* added to the fall of the fires: they go out */

static int seen;	    /* steps left */

void resetClimate(void)
{
    seen = 0;
}

/* one step */

void updateClimate(void)
{
    if (Googelon.beamOn)
	seen = SEENTIME;
    else if (seen > 0)
	seen -= 1;
}

static int onGround(int type)
{
    return((type == TANK) || (type == LAUNCHER) || (type == MASERTANK));
}

float climateSpeed(int type)
{
    return(((currentSky() == SKYSNOW) && onGround(type)) ? SNOWSPEED : 1);
}

/* how far a vehicle sees the monster m; the bosses are not concerned */

float sightRange(struct tank * t, struct monsterInfo * m)
{
    if (isDiving(m) || inMist(m))
	return(0);
    if ((t->strength > 0) || (currentSky() != SKYNIGHT) ||
	((m == &Googelon) ? (seen > 0) : m->beamOn))
	return(t->range);
    return(t->range * NIGHTRANGE);
}

/* it comes nearer if it does not see enough, but nobody follows a diver */

int tooFar(struct tank * t, struct monsterInfo * m)
{
    return(!isDiving(m) && !inMist(m) && (t->rad > 0.9 * sightRange(t, m)));
}

/* added to the speed of the flames towards the ground, where they go out; */
/* those of a monster resist better                                         */

float rainOnFire(struct monsterInfo * owner)
{
    if (currentSky() != SKYRAIN)
	return(0);
    return((owner != NULL) ? RAINFALL / 3 : RAINFALL);
}
