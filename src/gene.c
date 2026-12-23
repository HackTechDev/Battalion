/*
 * gene.c
 * what an expedition (trek.c) leaves to the next ones: genes, found one after
 * the other. One of them is chosen in the menu, and changes the beginning and
 * the rules of the expedition. They do nothing in the other modes
 */

#include "game.h"
#include "language.h"

#define ENOUGH	    3	    /* cities to raze to bring one back */
#define THICKSKIN   0.75    /* part of the wounds */
#define SWIFTNESS   1.2
#define RAGEGAUGE   1.6
#define MEAL	    0.8	    /* energy for each building */
#define SECONDLIFE  0.5	    /* part of the energy */

enum { NOGENE, THICK, HUNGRY, SWIFT, FURIOUS, LUCKY, TWOHEARTS };

int genes, gene;	    /* settings: how many are known, the one which is chosen */
static int used, found;	    /* the second heart; genes brought back by this game */

/* a new game */

void startGene(void)
{
    if (gene > genes)
	gene = genes;
    used = found = 0;
}

static int has(int which)
{
    return(trekking() && (gene == which));
}

void nextGene(void)
{
    gene = (gene + 1) % (genes + 1);
}

char * geneName(int which)
{
    return(texts[TEXT_gene0 + which][language]);
}

/* in the menu, with what it does */

char * geneMenu(void)
{
    static char line[80];

    snprintf(line, sizeof(line), "v-%s: %s", T(genetitle), geneName(gene));
    return(line);
}

/* the improvements with which the expedition begins */

void giveGene(void)
{
    if (has(FURIOUS))
	givePower();
    if (has(HUNGRY))
	upgrades[UPENERGY] = 1;
}

float geneWound(struct monsterInfo * m)
{
    return(((m == &Googelon) && has(THICK)) ? THICKSKIN : 1);
}

float geneSpeed(void)
{
    return(has(SWIFT) ? SWIFTNESS : 1);
}

float geneGauge(void)
{
    return(has(FURIOUS) ? RAGEGAUGE : 1);
}

/* improvements more on each road */

int geneGift(void)
{
    return(has(LUCKY));
}

/* the player has razed a building */

void geneMeal(struct monsterInfo * m)
{
    if ((m != &Googelon) || !has(HUNGRY) || Googelon.monsterIsDead || (Googelon.energyRemaining <= 0))
	return;
    Googelon.energyRemaining += MEAL;
    if (Googelon.energyRemaining > maxEnergy())
	Googelon.energyRemaining = maxEnergy();
}

/* just before the monster dies: once in an expedition */

void secondHeart(void)
{
    if (!has(TWOHEARTS) || used || (Googelon.energyRemaining > 0))
	return;
    used = 1;
    Googelon.energyRemaining = SECONDLIFE * maxEnergy();
    announce(T(secondheart));
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
#endif
}

/* the expedition is over */

void bringGene(int done)
{
    if (done < ENOUGH)
	return;
    found = (done >= trekLegs()) ? 2 : 1;
    if (found > NUMGENES - genes)
	found = NUMGENES - genes;
    if (!found || replaying())
	return;
    genes += found;
    saveSettings();
}

/* the last one brought back, or NULL */

char * newGene(void)
{
    return(found ? geneName(genes) : NULL);
}
