/*
 * modes.c
 * the games which are neither the campaign nor one of its variants. Only one
 * is played at a time: specialGame is its number, see enum gamemode
 */

#include "game.h"
#include "language.h"

int specialGame;	    /* 0 in the other modes, and in the demonstration */

#define BEFOREBOSS  75	    /* steps before each boss */

static int spent;	    /* steps since the beginning */
static int record;	    /* the player has never done better */
static int beaten, fighting, bossWait;	/* bosses */

/* a new game, before the first city is loaded */

void startModes(void)
{
    specialGame = ((mode == PLAYMODE) && (gameMode >= FIRSTSPECIAL)) ? gameMode : 0;
    spent = record = beaten = fighting = 0;
    bossWait = BEFOREBOSS;
}

/* nothing comes to attack the player */

int withoutArmy(void)
{
    return((mode == PLAYMODE) && (defendGame || arenaGame || (specialGame == GAMECALM) || (specialGame == GAMEBOSSES)));
}

/* those which cannot be played by two */

int soloMode(int which)
{
    return((which == GAMECHRONO) || (which == GAMEBOSSES));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the time trial: the best time of each city is kept beside the    */
/* scores, and its ghost in a file of its own (ghost.c)             */

#define TIMESFILE   "battalion_chrono"
#define MAXCITIES   40

static void readTimes(int * times)
{
    char path[MAXPATH + 32];
    FILE * f;
    int i;

    memset(times, 0, MAXCITIES * sizeof(int));
    besideScores(path, sizeof(path), TIMESFILE);
    f = fopen(path, "r");
    if (f == NULL)
	return;
    for (i = 0; (i < MAXCITIES) && (fscanf(f, "%d", &times[i]) == 1); i++)
	if (times[i] < 0)
	    times[i] = 0;
    fclose(f);
}

/* in steps, 0 if there is none; called at each image by the menu */

int bestTime(int city)
{
    static int times[MAXCITIES], known;

    if (city < 0)	    /* they have changed */
	known = 0;
    if (!known)
	readTimes(times);
    known = 1;
    return(((city >= 0) && (city < MAXCITIES)) ? times[city] : 0);
}

static void writeTime(int city, int steps)
{
    char path[MAXPATH + 32];
    int times[MAXCITIES], i;
    FILE * f;

    if ((city < 0) || (city >= MAXCITIES))
	return;
    readTimes(times);
    times[city] = steps;
    besideScores(path, sizeof(path), TIMESFILE);
    f = fopen(path, "w");
    if (f == NULL)
	{
	showError("Could not save the times\n");
	return;
	}
    for (i = 0; i < MAXCITIES; i++)
	fprintf(f, "%d\n", times[i]);
    fclose(f);
    bestTime(-1);
}

char * showTime(int steps)
{
    static char line[16];
    int tenths = steps * STEPTIME / 100;

    snprintf(line, sizeof(line), "%d:%02d.%d", tenths / 600, tenths / 10 % 60, tenths % 10);
    return(line);
}

/* what the clock of the screen shows, or -1 */

int modeClock(void)
{
    return(((specialGame == GAMECHRONO) || (specialGame == GAMEBOSSES)) ? spent : -1);
}

int modeRecord(void)
{
    return(record);
}

/* the last building has fallen: only once, when the player is alive */

void modeCityDone(void)
{
    if (specialGame != GAMECHRONO)
	return;
    record = (bestTime(currentLevel) == 0) || (spent < bestTime(currentLevel));
    if (record && !replaying())
	{
	keepGhost();
	writeTime(currentLevel, spent);
	}
}

/* at the end of the game, instead of the usual text, or NULL */

char * modeResult(void)
{
    static char line[120];

    if (specialGame == GAMEBOSSES)
	snprintf(line, sizeof(line), T(bossesdone), beaten, showTime(spent));
    else if ((specialGame == GAMECHRONO) && victory)
	snprintf(line, sizeof(line), T(citytime), levelNames[currentLevel], showTime(spent));
    else
	return(NULL);
    if (record)
	snprintf(line + strlen(line), sizeof(line) - strlen(line), " (%s)", T(newrecord));
    return(line);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the bosses, one after the other, each in its city: no army, and  */
/* the energy is not given back, but each one is worth an improvement */

#define AFTERBOSS   60
#define COUNTPLACE  (MAXCITIES - 2)	/* the record, after those of the cities */
#define TIMEPLACE   (MAXCITIES - 1)

int bossesBeaten(void)
{
    return(beaten);
}

static void endBosses(void)
{
    int best = bestTime(COUNTPLACE);

    record = (beaten > best) || ((beaten == best) && (beaten > 0) && (spent < bestTime(TIMEPLACE)));
    if (record && !replaying())
	{
	writeTime(COUNTPLACE, beaten);
	writeTime(TIMEPLACE, spent);
	}
}

/* the record of the mode chosen in the menu, or NULL */

char * modeBest(void)
{
    static char line[60];

    if ((gameMode == GAMECHRONO) && (bestTime(startCity) > 0))
	snprintf(line, sizeof(line), "%s: %s", T(newrecord), showTime(bestTime(startCity)));
    else if ((gameMode == GAMEBOSSES) && (bestTime(COUNTPLACE) > 0))
	snprintf(line, sizeof(line), "%s: %d/%d", T(newrecord), bestTime(COUNTPLACE), maxLevels);
    else
	return(NULL);
    return(line);
}

/* the player is dead */

void modeLost(void)
{
    if (specialGame == GAMEBOSSES)
	endBosses();
}

/* the end of a game which is won, without its score */

static void winMode(void)
{
    victory = 1;
    mode = DEMOMODE;
    view = OMNISCIENTVIEW;
    Googelon.beamOn = 0;
#ifdef SOUND
    stopSound(Googelon.source);
    playMusic(SUCCESS_MUSIC, AL_FALSE);
#endif
}

static void updateBosses(void)
{
    if (Googelon.monsterIsDead || (Googelon.energyRemaining <= 0))
	return;
    if (fighting)
	{
	if (bossHealth() >= 0)
	    return;
	fighting = 0;
	beaten += 1;
	bossWait = AFTERBOSS;
	}
    if (--bossWait > 0)
	return;
    if (beaten <= currentLevel)
	{
	/* there may be no room for it: later */
	fighting = callBoss();
	bossWait = 1;
	}
    else if (currentLevel + 1 < maxLevels)
	{
	loadLevel(++currentLevel);
	earnUpgrade();
	bossWait = BEFOREBOSS;
	}
    else
	{
	endBosses();
	winMode();
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* the only rule which is shown when a city begins, or NULL */

char * modeRule(void)
{
    return((specialGame == GAMECALM) ? T(calmrule) : (specialGame == GAMECHRONO) ? T(chronorule) :
	   (specialGame == GAMEBOSSES) ? T(bossesrule) : NULL);
}

/* a city is loaded: its first vehicles go away */

void planModes(void)
{
    struct tank * t;

    if (!specialGame || !withoutArmy())
	return;
    while ((t = tanklist->next) != NULL)
	{
	tanklist->next = t->next;
	free(t);
	}
}

/* one step, after everything has moved */

void updateModes(void)
{
    struct targetInfo * t = secondPlayer();

    if (!specialGame || (mode != PLAYMODE) || victory)
	return;

    /* the fall of the last building stops the clock */
    if ((buildingsToDestroy > 0) || (specialGame == GAMEBOSSES))
	spent += 1;

    if (specialGame == GAMECALM)
	{
	Googelon.energyRemaining = maxEnergy();
	if ((t != NULL) && !t->monster.monsterIsDead)
	    t->monster.energyRemaining = MAXLIFE;
	}
    if (specialGame == GAMEBOSSES)
	updateBosses();
}
