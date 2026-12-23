/*
 * war.c
 * the campaign of the army: the defense (defend.c) of several cities, each one
 * against another monster. What is left of the money is kept, and a research
 * is chosen between two battles
 */

#include "game.h"
#include "language.h"

#define BATTLES	    6
#define FALLTIME    70	    /* steps to see the monster on the ground */
#define WARPLACE    57	    /* the record, see modes.c */

enum research { MONEYSTUDY, SHELLSTUDY, ARMORSTUDY, PRICESTUDY };

int warGame;
int research[NUMUPGRADES];  /* there are as many as improvements of the monsters */

static int battle, saved, record;
static int foes[BATTLES], cities[BATTLES];

/* before the first city is loaded; its number */

int startWar(void)
{
    int i, j, k;

    warGame = (gameMode == GAMEWAR) && (mode == PLAYMODE);
    memset(research, 0, sizeof(research));
    battle = saved = record = 0;
    if (!warGame)
	return(startCity);
    /* the first monster is the one of the menu */
    foes[0] = Googelon.monster;
    for (i = 1; i < BATTLES; i++)
	{
	foes[i] = rand() % NUMMONSTERS;
	for (j = 0; j < i; j++)
	    if (foes[i] == foes[j])
		{
		foes[i] = (foes[i] + 1) % NUMMONSTERS;
		j = -1;
		}
	}
    /* the cities follow each other in their order, two are skipped at random */
    k = rand() % 2;
    for (i = 0; i < BATTLES; i++)
	{
	cities[i] = (k < maxLevels) ? k : maxLevels - 1;
	k += 1 + (rand() % 3 == 0);
	}
    return(cities[0]);
}

int warFirst(void)
{
    return(foes[0]);
}

int battleNow(void)
{
    return(battle);
}

int battlesWon(void)
{
    return(saved);
}

int battlesInAll(void)
{
    return(BATTLES);
}

int warBest(void)
{
    return(bestTime(WARPLACE));
}

int warRecord(void)
{
    return(record);
}

/* what the researches change                                       */

float warIncome(void)
{
    return(warGame ? 1 + 0.25 * research[MONEYSTUDY] : 1);
}

/* the first monsters are weaker than in the defense, the last ones resist better */

float warShells(void)
{
    return(warGame ? (1 + 0.25 * research[SHELLSTUDY]) * (1.3 - 0.1 * battle) : 1);
}

int warArmor(void)
{
    return(warGame ? research[ARMORSTUDY] : 0);
}

float warPrice(void)
{
    return(warGame ? 1 - 0.15 * research[PRICESTUDY] : 1);
}

static void nextBattle(void)
{
    battle += 1;
    currentLevel = cities[battle];
    keycontrol = 0;
    Googelon.monster = foes[battle];
    Googelon = resetMonsterParameters(Googelon);
    Googelon.headHorzRotate = 0;
    resetPowers();
    resetSecond();
    resetPlants();
    resetKraken();
    resetHydrax();
    resetKongar();
    resetMorphax();
    loadLevel(currentLevel);
    prepareDefend();
    choicesLeft = 1;
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
#endif
}

static void endWar(void)
{
    record = saved > warBest();
    if (record && !replaying())
	writeTime(WARPLACE, saved);
}

/* a battle is over; returns 1 when there is another one */

int warGoesOn(int won)
{
    static int wait;

    if (!warGame)
	return(0);
    if (won && Googelon.monsterIsDead && (wait++ < FALLTIME))
	return(1);
    wait = 0;
    saved += won;
    if (won && (battle + 1 < BATTLES))
	{
	nextBattle();
	return(2);
	}
    endWar();
    return(0);
}
