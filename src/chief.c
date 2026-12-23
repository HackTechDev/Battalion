/*
 * chief.c
 * the general comes in person when three stars are lit, once in each city, in
 * his command tank. Without him, the army has no tactic in the next city
 */

#include "game.h"
#include "language.h"

#define CHIEFSTARS  3
#define FIRSTCHIEF  1	    /* not in the first city */
#define CHIEFFORCE  12
#define CHIEFSCORE  400
#define FIRETIME    275	    /* the count of a MechaG loses 5 at each step */
#define CALLTIME    350	    /* steps between two vehicles which he calls */

static int came, beaten, absent, sinceCall;

/* a new game, or a saved one */

void forgetChief(int away)
{
    came = beaten = sinceCall = 0;
    absent = away;
}

/* when a city is loaded: what happened in the previous one */

void resetChief(void)
{
    absent = beaten;
    came = beaten = sinceCall = 0;
}

int chiefBeaten(void)
{
    return(beaten);
}

/* he was beaten in the previous city: nobody commands in this one */

int chiefAway(void)
{
    return(absent);
}

void callChief(void)
{
    struct tank * before = tanklist->next;
    float a = randy(PI);

    came = 1;
    addNewTank(targets, 11 * sin(a), 11 * cos(a), MECHAG, tanklist, treelist, mainCounter, firingDelay, &Googelon);
    if (tanklist->next == before)
	return;
    makeSpecial(tanklist->next, COMMANDER);
    generalSays(TEXT_chiefcomes);
#ifdef SOUND
    doSoundAt(getFreeSource(), SIREN, AL_FALSE, 0, 0, 0);
#endif
}

/* one step */

void updateChief(void)
{
    if (!generalHere() || storyOn() || absent || came || Googelon.monsterIsDead || (buildingsToDestroy <= 0) || (currentLevel < FIRSTCHIEF))
	return;
    if ((alertLevel() >= CHIEFSTARS) && !inRespite())
	callChief();
}

void startChief(struct tank * t)
{
    t->damage = CHIEFFORCE;
    t->finalR = 3;
    t->range = 6;
    t->minrange = 0;
    t->speed *= 1.3;
    t->count = FIRETIME;
}

/* a heavy shell, and now and then a vehicle which he calls */

void chiefFires(struct tank * t, struct monsterInfo * m)
{
    float a = t->theta;

    t->count = FIRETIME;
    addProjectile(t->x + 0.5 * sin(a), PLANEY + 0.5, t->z + 0.5 * cos(a), PROJROCKET, sin(a) * t->rad / 13,
		  ((m->height + m->bottom) * 0.5 - PLANEY - 0.5) / 13, cos(a) * t->rad / 13, accuracy, NULL);
    projectFlight->next->strong = 1;
#ifdef SOUND
    doSoundAt(getFreeSource(), TANKFIRE, AL_FALSE, t->x, 0, t->z);
#endif
    sinceCall += FIRETIME / 5;
    if ((sinceCall >= CALLTIME) && (numTanksOnPlane < MAXTANKSONPLANE / 2))
	{
	sinceCall = 0;
	addNewTank(targets, 0, 0, -1, tanklist, treelist, armyAge(), firingDelay, &Googelon);
	}
}

void chiefLost(void)
{
    beaten = 1;
    Googelon.monsterScore += CHIEFSCORE;
    generalSays(TEXT_chiefdown);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* c: age of the wreck; the ground is at PLANEY */

void drawChief(struct tank * t, int counter, int c)
{
    static float green[4] = {0.25, 0.33, 0.2, 1}, dark[4] = {0.12, 0.13, 0.12, 1}, steel[4] = {0.5, 0.52, 0.5, 1};
    static float gold[4] = {0.95, 0.78, 0.2, 1}, red[4] = {0.8, 0.1, 0.1, 1}, coat[4] = {0.3, 0.36, 0.22, 1};
    static float skin[4] = {0.9, 0.7, 0.55, 1}, white[4] = {0.95, 0.95, 0.95, 1};
    int i;

    glPushMatrix();
    glTranslatef(0, PLANEY - 0.004 * c, 0);
    if (c > 0)
	glRotatef((c > 20) ? 20 : c, 0, 0, 1);
    for (i = -1; i <= 1; i += 2)
	{
	makercube(0.24 * i, 0.09, 0, 0.07, 0.09, 0.42, dark);
	makercube(0.24 * i, 0.09, 0, 0.075, 0.04, 0.44, steel);
	}
    makercube(0, 0.19, 0, 0.24, 0.08, 0.38, green);
    makercube(0, 0.36, -0.05, 0.19, 0.09, 0.22, green);
    makercube(0, 0.38, 0.35, 0.035, 0.035, 0.24, steel);
    makercube(0, 0.38, 0.6, 0.05, 0.05, 0.03, dark);
    makercube(0, 0.28, 0.375, 0.16, 0.015, 0.01, gold);
    /* the flag */
    makercube(-0.15, 0.68, -0.24, 0.008, 0.28, 0.008, steel);
    for (i = 0; i < 4; i++)
	makercube(-0.15, 0.88, -0.29 - 0.06 * i, 0.012 + 0.012 * sin(counter * 0.3 + i), 0.065, 0.03, (i % 2) ? gold : red);
    /* and himself, who salutes */
    if (c == 0)
	{
	makercube(0.05, 0.56, -0.08, 0.055, 0.12, 0.04, coat);
	makercube(0.05, 0.62, -0.038, 0.02, 0.02, 0.005, gold);
	makercube(0.05, 0.74, -0.08, 0.04, 0.05, 0.04, skin);
	makercube(0.05, 0.725, -0.036, 0.035, 0.01, 0.008, white);
	makercube(0.05, 0.8, -0.08, 0.06, 0.018, 0.06, coat);
	makercube(0.05, 0.795, -0.02, 0.045, 0.008, 0.02, dark);
	glPushMatrix();
	glTranslatef(-0.02, 0.65, -0.08);
	glRotatef((counter % 100 < 50) ? 150 : 20, 0, 0, -1);
	makercube(0, -0.07, 0, 0.016, 0.07, 0.02, coat);
	glPopMatrix();
	makercube(0.12, 0.58, -0.08, 0.016, 0.08, 0.02, coat);
	}
    glPopMatrix();
}
