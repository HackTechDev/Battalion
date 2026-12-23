/*
 * alert.c
 * the more the player destroys, the more the army sends; it calms down when
 * the monster keeps quiet
 */

#include "game.h"

#define STARHEAT    20.0    /* heat of each star */
#define HARDSTARS   2
#define BUILDINGHEAT 4.0
#define VEHICLEHEAT  1.5
#define QUIETTIME   100	    /* steps without any destruction before it falls */
#define COOLING	    0.08    /* then heat lost at each step */
#define HIDDEN	    8.0	    /* no vehicle nearer than this: twice as fast */

static float heat;
static int quiet;	    /* steps since the last destruction */
static int stars;

/* what each level changes: time between two arrivals, and "age" of the  */
/* army, which decides what it can send (see addNewTank())               */

static const struct
    {
    float arrival;
    int age;
    } levels[MAXALERT + 1] = {
	{1.5,  600},		/* tanks, helicopters and launchers */
	{1.2,  900},		/* masers and fighters */
	{1.0,  1200},		/* bombers */
	{0.85, 1800},		/* MechaG */
	{0.7,  2500},		/* Hunters */
	{0.6,  3500}};		/* heroes */

void resetAlert(void)
{
    heat = 0;
    quiet = stars = 0;
}

int alertLevel(void)
{
    return(stars);
}

/* the demonstration goes on as before */

static int watched(void)
{
    return((mode == PLAYMODE) && !withoutArmy());
}

/* something was destroyed by a player */

void raiseAlert(int building)
{
    if (!watched())
	return;

    quiet = 0;
    heat += building ? BUILDINGHEAT : VEHICLEHEAT;
    if (heat > STARHEAT * MAXALERT + STARHEAT / 2)
	heat = STARHEAT * MAXALERT + STARHEAT / 2;
}

/* something good for the inhabitants */

void calmAlert(float loss)
{
    if (!watched())
	return;
    heat = (heat > loss) ? heat - loss : 0;
}

static int hidden(void)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (hypot(t->x, t->z) < HIDDEN)
	    return(0);
    return(1);
}

/* one step */

void updateAlert(void)
{
    int before = stars, i;

    if (!watched() || Googelon.monsterIsDead || (levelEndCount > 0))
	return;

    quiet += 1;
    if (quiet > QUIETTIME)
	heat -= hidden() ? 2 * COOLING : COOLING;
    if (heat < 0)
	heat = 0;
    /* the city at the end of a hard road waits for the monster */
    if (hardRoad && (heat < HARDSTARS * STARHEAT))
	heat = HARDSTARS * STARHEAT;

    if (underSiege() || storySiege())
	heat = STARHEAT * MAXALERT;
    stars = heat / STARHEAT;
    if (stars > MAXALERT)
	stars = MAXALERT;

    if (stars <= before)
	return;

    /* from the third star, a few vehicles come at once */
    if ((stars >= 3) && !inRespite())
	for (i = 0; (i < 2) && (numTanksOnPlane + i < MAXTANKSONPLANE / 2); i++)
	    addNewTank(targets, 0, 0, -1, tanklist, treelist, armyAge(), firingDelay, &Googelon);
#ifdef SOUND
    doSoundAt(getFreeSource(), SIREN, AL_FALSE, 0, 0, 0);
#endif
}

float alertArrival(void)
{
    return(watched() ? levels[stars].arrival : 1);
}

/* the waves of the survival mode still make it older */

int armyAge(void)
{
    if (!watched())
	return(danger());
    return(levels[stars].age + wave * WAVEDANGER);
}
