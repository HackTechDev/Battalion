/*
 * challenge.c
 * the challenges: short missions, each with its own rule. They give neither
 * score nor medal, only a mark in the menu
 */

#include "game.h"
#include "language.h"

#define NUMRUSH	    3	    /* bosses one after the other */
#define RUSHTIME    50	    /* steps between two of them */
#define RACETIME    90	    /* seconds */
#define WEAKLIFE    25	    /* the greatest energy of a weak monster */
#define HUNTTIME    150
#define PREYS	    25
#define SIEGETIME   120

enum challenges { NOFIRE, BOSSRUSH, RACE, WEAK, HUNT, SIEGE };

int challenge;		    /* chosen in the menu */
int challengesDone;	    /* one bit for each one which was won */
int challengeGame;	    /* the current game is a challenge */

static const struct
    {
    int city;
    int seconds;	    /* 0 without any limit */
    } missions[NUMCHALLENGES] = {
	{0, 0}, {0, 0}, {0, RACETIME}, {0, 0}, {2, HUNTTIME}, {4, SIEGETIME}};

static const int rush[NUMRUSH] = {BOSSMECHAG, BOSSHERO, BOSSUFO};

int challengeSpent;	    /* steps */
static int beaten;	    /* bosses */
static int bossWait;	    /* steps before the next one */
static int won;

char * challengeName(int i)
{
    return(texts[TEXT_challenge_nofire + 2 * i][language]);
}

char * challengeRule(int i)
{
    return(texts[TEXT_challenge_nofire + 2 * i + 1][language]);
}

int challengeCity(void)
{
    return(missions[challenge].city);
}

/* before the city is loaded */

void startChallenge(void)
{
    challengeGame = (gameMode == GAMECHALLENGE) && (mode == PLAYMODE);
    challengeSpent = beaten = won = 0;
    bossWait = RUSHTIME;
}

int challengeWon(void)
{
    return(won);
}

/* what the rules change                                            */

int cannotFire(void)
{
    return(challengeGame && (challenge == NOFIRE) && (mode == PLAYMODE));
}

int isWeak(void)
{
    return(challengeGame && (challenge == WEAK) && (mode == PLAYMODE));
}

float weakEnergy(void)
{
    return(WEAKLIFE);
}

int underSiege(void)
{
    return(challengeGame && (challenge == SIEGE) && (mode == PLAYMODE));
}

/* the boss on the ground, or -1 for the one of the city */

int rushBoss(void)
{
    if (!challengeGame || (challenge != BOSSRUSH))
	return(-1);
    return(rush[(beaten < NUMRUSH) ? beaten : NUMRUSH - 1]);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static int preys(void)
{
    return(killtanks + killmtanks + killlaunchers + killhelos + killfighters +
	   killplanes + killCHHs + killheros + killmechags);
}

/* seconds left, 0 without any limit */

int challengeTime(void)
{
    int left = missions[challenge].seconds * 1000 / STEPTIME - challengeSpent;

    if (!challengeGame || (missions[challenge].seconds == 0) || (left <= 0))
	return(0);
    return((left - 1) * STEPTIME / 1000 + 1);
}

/* what has been done, on the screen; an empty text if it can be seen elsewhere */

void challengeProgress(char * line, int size)
{
    line[0] = '\0';
    if (challenge == BOSSRUSH)
	snprintf(line, size, "%d/%d", beaten, NUMRUSH);
    else if (challenge == HUNT)
	snprintf(line, size, "%d/%d", preys(), PREYS);
}

static void succeed(void)
{
    won = 1;
    challengesDone |= 1 << challenge;
    saveSettings();

    /* the same end as the one of a campaign, without its score */
    victory = 1;
    mode = DEMOMODE;
    view = OMNISCIENTVIEW;
    Googelon.beamOn = 0;
#ifdef SOUND
    stopSound(Googelon.source);
    playMusic(SUCCESS_MUSIC, AL_FALSE);
#endif
}

/* one step */

void updateChallenge(void)
{
    int tooLate, done = 0;

    if (!challengeGame || (mode != PLAYMODE) || victory || Googelon.monsterIsDead ||
	(Googelon.energyRemaining <= 0) || (levelStartCount > 0))
	return;

    challengeSpent += 1;
    tooLate = (missions[challenge].seconds > 0) && (challengeSpent >= missions[challenge].seconds * 1000 / STEPTIME);

    switch (challenge)
	{
	case BOSSRUSH:
	    if (bossHealth() >= 0)
		{
		bossWait = -1;
		break;
		}
	    if (bossWait < 0)
		{
		beaten += 1;
		countStat(STATBOSSES, 1);
		bossWait = RUSHTIME;
		giveCityEnergy();
		}
	    if (beaten == NUMRUSH)
		done = 1;
	    else if (bossWait > 0)
		bossWait -= 1;
	    else if (!callBoss())
		bossWait = 1;
	    break;

	case HUNT:
	    done = (preys() >= PREYS);
	    break;

	case SIEGE:
	    done = tooLate;
	    tooLate = 0;
	    break;

	default:
	    done = (buildingsToDestroy <= 0);
	}

    if (done)
	succeed();
    else if (tooLate)
	Googelon.energyRemaining = 0;
}
