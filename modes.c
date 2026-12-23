/*
 * modes.c
 * the games which are neither the campaign nor one of its variants. Only one
 * is played at a time: specialGame is its number, see enum gamemode
 */

#include "game.h"
#include "language.h"

int specialGame;	    /* 0 in the other modes, and in the demonstration */

static int spent;	    /* steps since the beginning */
static int record;	    /* the city was destroyed in less time than ever */

/* a new game, before the first city is loaded */

void startModes(void)
{
    specialGame = ((mode == PLAYMODE) && (gameMode >= FIRSTSPECIAL)) ? gameMode : 0;
    spent = record = 0;
}

/* nothing comes to attack the player */

int withoutArmy(void)
{
    return((mode == PLAYMODE) && (defendGame || arenaGame || (specialGame == GAMECALM)));
}

/* those which cannot be played by two */

int soloMode(int which)
{
    return(which == GAMECHRONO);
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
    return((specialGame == GAMECHRONO) ? spent : -1);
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

    if ((specialGame != GAMECHRONO) || !victory)
	return(NULL);
    snprintf(line, sizeof(line), T(citytime), levelNames[currentLevel], showTime(spent));
    if (record)
	snprintf(line + strlen(line), sizeof(line) - strlen(line), " (%s)", T(newrecord));
    return(line);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* the only rule which is shown when a city begins, or NULL */

char * modeRule(void)
{
    return((specialGame == GAMECALM) ? T(calmrule) : (specialGame == GAMECHRONO) ? T(chronorule) : NULL);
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
    if (buildingsToDestroy > 0)
	spent += 1;

    if (specialGame == GAMECALM)
	{
	Googelon.energyRemaining = maxEnergy();
	if ((t != NULL) && !t->monster.monsterIsDead)
	    t->monster.energyRemaining = MAXLIFE;
	}
}
