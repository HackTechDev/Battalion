/*
 * general.c
 * the one who commands the army: a name for each difficulty, a tactic for
 * each city, and something to say on the radio, see radio.c
 *
 * The tactic only depends on the city and on the difficulty, so that nothing
 * has to be saved: two cities in a row never have the same one.
 */

#include "game.h"
#include "language.h"

enum tactic { ARMOUR, AIRFORCE, SNIPERS, PACKS, TRAP, NUMTACTICS };

#define PACKTIME    450	    /* steps between two packs */
#define PACKSIZE    3
#define TRAPTIME    900	    /* steps of silence at the beginning of the city */
#define MANYLOSSES  15
#define FIRSTWORDS  90	    /* steps before he speaks */
#define AWAYARRIVAL 1.35	    /* nobody commands: fewer vehicles */
#define LONGREST    900	    /* between two remarks */

/* the share of each type, TANK to FIGHTER, multiplied for each tactic */
static const float shares[NUMTACTICS][9] = {
    /* tank maser helo mechag chh hero plane launcher fighter */
    {2.2, 0.8, 0.4, 1, 1, 1, 0.5, 1.6, 0.4},
    {0.4, 0.4, 2.6, 1, 1, 1, 2.4, 0.4, 2.6},
    {0.5, 2.6, 0.7, 1, 1, 1, 1.0, 1.5, 0.7},
    {1.0, 1.0, 1.0, 1, 1, 1, 1.0, 1.0, 1.0},
    {1.0, 1.2, 1.0, 1, 1, 1, 1.0, 1.2, 1.0}};

static int steps, losses, lastRemark, seenBoss, warned, mourned;

int generalHere(void)
{
    return((mode == PLAYMODE) && (!specialGame || storyOn()) && !challengeGame && !defendGame && !arenaGame && !ownGame && !editing);
}

/* the armour comes first, as it is the easiest to understand */

int tacticNow(void)
{
    return((generalHere() && !chiefAway()) ? (currentLevel + (difficulty == MAXDIFFICULTY) + survivalGame * wave / 3) % NUMTACTICS : -1);
}

float tacticShare(int type)
{
    return((tacticNow() < 0) ? 1 : shares[tacticNow()][type]);
}

/* multiplies the time between two arrivals */

float tacticArrival(void)
{
    if (generalHere() && chiefAway())
	return(AWAYARRIVAL);
    switch (tacticNow())
	{
	case PACKS: return(1.8);
	case TRAP:  return((steps < TRAPTIME) ? 6 : 0.75);
	}
    return(1);
}

void generalSays(int text)
{
    static char line[120];

    snprintf(line, sizeof(line), "%s: %s", texts[chiefAway() ? TEXT_deputy : TEXT_general_easy + difficulty][language], texts[text][language]);
    sayRadio(line, 1);
    lastRemark = steps;
}

void resetGeneral(void)
{
    steps = losses = seenBoss = warned = mourned = 0;
    lastRemark = -LONGREST;
}

/* called by noteLoss() */

void generalLoses(void)
{
    losses += 1;
}

/* one step */

void updateGeneral(void)
{
    struct tank * t;
    int i, boss = 0;

    if (!generalHere() || Googelon.monsterIsDead)
	return;
    steps += 1;

    /* a pack arrives at once, from the same moment but from anywhere */
    if ((tacticNow() == PACKS) && (steps % PACKTIME == 0) && (buildingsToDestroy > 0))
	for (i = 0; (i < PACKSIZE) && (numTanksOnPlane + i < MAXTANKSONPLANE / 2); i++)
	    addNewTank(targets, 0, 0, -1, tanklist, treelist, armyAge(), firingDelay, &Googelon);

    for (t = tanklist->next; t != NULL; t = t->next)
	boss |= (t->strength > 0);

    if (steps == FIRSTWORDS)
	generalSays(chiefAway() ? TEXT_chiefaway : TEXT_tactic_armour + tacticNow());
    else if ((tacticNow() == TRAP) && (steps == TRAPTIME))
	generalSays(TEXT_general_trap);
    else if (boss && !seenBoss)
	seenBoss = 1;	/* the reporter announces it */
    else if (seenBoss && !boss && (mourned < 1))
	{
	mourned = 1;
	generalSays(TEXT_general_bossdown);
	}
    else if ((steps - lastRemark > LONGREST) && (losses >= MANYLOSSES))
	{
	losses = 0;
	generalSays(TEXT_general_losses + (steps / 100) % 2);
	}
    else if (!warned && (Googelon.energyRemaining < 30) && (steps - lastRemark > LONGREST / 3))
	{
	warned = 1;
	generalSays(TEXT_general_kill);
	}
}
