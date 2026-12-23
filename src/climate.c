/*
 * climate.c
 * what the hour and the weather change in the game: the rain puts out the
 * fires, the snow slows the vehicles down, and the army is short-sighted
 * at night
 *
 * The hour advances too: the evening, then the night.
 *
 * It follows the sky of the city, even when the weather is not drawn.
 */

#include "game.h"
#include "language.h"

#define SNOWSPEED   0.65    /* of the vehicles on the ground */
#define NIGHTRANGE  0.65    /* of what they see */
#define SEENTIME    50	    /* steps during which a shot betrays the monster */
#define RAINFALL    0.0010  /* added to the fall of the fires: they go out */

static int seen;	    /* steps left */

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* in the desert the sand rises from time to time: nobody sees far,  */
/* the aircraft struggle, and the monster too                        */

#define STORMCYCLE  1500    /* steps between two storms */
#define STORMSTART  600	    /* the first one comes sooner */
#define STORMTIME   550
#define STORMFADE   50
#define STORMRANGE  0.6	    /* of what they see, which is lost */
#define STORMAIR    0.5	    /* of the speed of the aircraft, which is lost */
#define STORMWALK   0.15    /* of that of the monster */

static int stormStep;

/* from 0 to 1 */

float stormForce(void)
{
    int step = (stormStep + STORMCYCLE - STORMSTART) % STORMCYCLE;

    if ((currentSky() != SKYSAND) || (stormStep < STORMSTART) || (step >= STORMTIME))
	return(0);
    if (step < STORMFADE)
	return((float) step / STORMFADE);
    if (step > STORMTIME - STORMFADE)
	return((float) (STORMTIME - step) / STORMFADE);
    return(1);
}

float stormSpeed(void)
{
    return(1 - STORMWALK * stormForce());
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the day goes on in the clear cities: the evening, then the night, and */
/* in survival mode the morning and another day                          */

#define DAYLENGTH   1750    /* steps before the light changes: 70 s */
#define FADETIME    500	    /* steps of the change */

static const int hours[] = {SKYDAY, SKYSUNSET, SKYNIGHT, SKYSUNSET};
#define NUMHOURS    4

static int hour = -1;	    /* place in hours[], -1 = the sky never changes */
int dayTime;		    /* steps since the last change */

/* the sky of the city has just been loaded */

void resetDay(void)
{
    dayTime = 0;
    hour = -1;
    if ((mode == PLAYMODE) && !editing && !ownGame && !challengeGame && (currentSky() <= SKYSUNSET))
	hour = (currentSky() == SKYDAY) ? 0 : 1;
}

/* the sky which comes, and how much of it is already there, from 0 to 1; */
/* -1 if nothing changes                                                   */

int nextSky(float * part)
{
    if ((hour < 0) || (photoHour() >= 0) || (dayTime < DAYLENGTH) || ((hours[hour] == SKYNIGHT) && !survivalGame))
	return(-1);
    *part = (float) (dayTime - DAYLENGTH) / FADETIME;
    return(hours[(hour + 1) % NUMHOURS]);
}

static void updateDay(void)
{
    float part;
    int next;

    if (hour < 0)
	return;
    dayTime += 1;
    next = nextSky(&part);
    if (next < 0)
	return;
    if ((part == 0) && (next != SKYDAY))
	announce((next == SKYNIGHT) ? T(nightfalls) : (hour == 2) ? T(dawn) : T(dusk));
    if (part >= 1)
	{
	setSky(next);
	hour = (hour + 1) % NUMHOURS;
	dayTime = 0;
	}
}


void resetClimate(void)
{
    seen = 0;
    stormStep = 0;
}

/* one step */

void updateClimate(void)
{
    updateDay();
    stormStep += 1;
    if ((mode == PLAYMODE) && (currentSky() == SKYSAND) &&
	((stormStep + STORMCYCLE - STORMSTART) % STORMCYCLE == 1) && (stormStep > STORMSTART))
	announce(T(sandstorm));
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
    if (!onGround(type) && (type != MECHAG) && (type != HERO))
	return((1 - STORMAIR * stormForce()) * seaVehicle(1));
    return(((currentSky() == SKYSNOW) && onGround(type)) ? SNOWSPEED : onGround(type) ? seaVehicle(0) : 1);
}

/* how far a vehicle sees the monster m; the bosses are not concerned */

float sightRange(struct tank * t, struct monsterInfo * m)
{
    if (isHidden(m) || inMist(m))
	return(0);
    /* even a beam does not betray it */
    if ((stormForce() > 0) && (t->strength == 0))
	return(t->range * (1 - STORMRANGE * stormForce()));
    if ((t->strength > 0) || (currentSky() != SKYNIGHT) ||
	((m == &Googelon) ? (seen > 0) || inTheLight() : m->beamOn))
	return(t->range);
    return(t->range * NIGHTRANGE);
}

/* it comes nearer if it does not see enough, but nobody follows a diver */

int tooFar(struct tank * t, struct monsterInfo * m)
{
    return(!isHidden(m) && !inMist(m) && (t->rad > 0.9 * sightRange(t, m)));
}

/* added to the speed of the flames towards the ground, where they go out; */
/* those of a monster resist better                                         */

float rainOnFire(struct monsterInfo * owner)
{
    if (currentSky() != SKYRAIN)
	return(0);
    return((owner != NULL) ? RAINFALL / 3 : RAINFALL);
}
