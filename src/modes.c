/*
 * modes.c
 * the games which are neither the campaign nor one of its variants. Only one
 * is played at a time: specialGame is its number, see enum gamemode
 */

#include "game.h"
#include "language.h"

int specialGame;	    /* 0 in the other modes, in the demonstration, and in the */
			    /* challenge of the week, which is a city of the day      */

#define BEFOREBOSS  75	    /* steps before each boss */

static int spent;	    /* steps since the beginning */
static int record;	    /* the player has never done better */
static int beaten, fighting, bossWait;	/* bosses */

#define MAXFLAGS    300
#define LANDTIME    (180 * 1000 / STEPTIME)
#define LANDREST    100	    /* steps before a dead monster comes back */

static struct { float x, z; int who; } flags[MAXFLAGS];	/* relative to the ground */
static int flagCount, lands[2];

/* a new game, before the first city is loaded */

void startModes(void)
{
    specialGame = ((mode == PLAYMODE) && (gameMode >= FIRSTSPECIAL) && (gameMode != GAMEWEEK) && (gameMode != GAMEWAR) && !editing) ? gameMode : 0;
    startTour();
    spent = record = beaten = fighting = 0;
    bossWait = BEFOREBOSS;
    flagCount = lands[0] = lands[1] = 0;
}

/* nothing comes to attack the player */

int withoutArmy(void)
{
    return((mode == PLAYMODE) && (scenarioPeace() || defendGame || arenaGame || (specialGame == GAMECALM) || (specialGame == GAMEBOSSES) || (specialGame == GAMELAND) || (specialGame == GAMEGOLF) || (specialGame == GAMERACE) || (specialGame == GAMEHILL) || training()));
}

/* those where the monster has an opponent, a friend or the computer */

int facesFoe(int which)
{
    return((which == GAMEARENA) || (which == GAMELAND) || (which == GAMEHILL));
}

/* those where a dead monster comes back a little later */

int comesBack(void)
{
    return((specialGame == GAMELAND) || (specialGame == GAMEHILL));
}

/* a city drawn from the date, see daily.c */

int isDaily(int which)
{
    return((which == GAMEDAILY) || (which == GAMEWEEK));
}

/* the cities of the player, one or all of them */

int isOwn(int which)
{
    return((which == GAMEOWN) || (which == GAMETOUR));
}

/* those which cannot be played by two */

int soloMode(int which)
{
    return((which == GAMECHRONO) || (which == GAMEBOSSES) || (which == GAMEWEEK) || (which == GAMEGOLF) || (which == GAMETREK) || (which == GAMEWAR) || (which == GAMESTORY) || (which == GAMEHIDE) || (which == GAMETRAINING) || (which == GAMETOURNEY));
}

/* those where the last building does not end the city */

int endsItself(void)
{
    return((specialGame == GAMEBOSSES) || (specialGame == GAMELAND) || golfing() || racing() || (specialGame == GAMEHILL) || storyOn() || training());
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the time trial: the best time of each city is kept beside the    */
/* scores, and its ghost in a file of its own (ghost.c)             */

#define TIMESFILE   "battalion_chrono"
#define MAXCITIES   60	    /* 11 cities, the golf from 20, the bosses at 38, the races from 40, the expedition at 55, the war at 57, the training at 58, the tournament at 59 */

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

void writeTime(int city, int steps)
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
    return(((specialGame == GAMECHRONO) || (specialGame == GAMEBOSSES) || (specialGame == GAMERACE)) ? spent :
	   (specialGame == GAMELAND) ? LANDTIME - spent : -1);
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
    else if (specialGame == GAMESTORY)
	return(storyResult());
    else if (specialGame == GAMEHIDE)
	return(hideResult());
    else if (specialGame == GAMETOURNEY)
	return(tourneyResult());
    else if (specialGame == GAMETREK)
	{
	record = trekRecord();
	snprintf(line, sizeof(line), T(trekover), trekDone(), trekLegs(), Googelon.monsterScore);
	if (newGene() != NULL)
	    {
	    snprintf(line, sizeof(line), "%d/%d - %s: %s", trekDone(), trekLegs(), T(genefound), newGene());
	    return(line);
	    }
	}
    else if ((specialGame == GAMELAND) && victory && (winner == 0))
	snprintf(line, sizeof(line), T(tie), lands[0], lands[1]);
    else if ((specialGame == GAMEHILL) && victory && winner)
	snprintf(line, sizeof(line), T(arenawon), winner, summitTime(winner - 1), summitTime(2 - winner));
    else if ((specialGame == GAMEHILL) && victory)
	snprintf(line, sizeof(line), T(tie), summitTime(0), summitTime(1));
    else if ((specialGame == GAMERACE) && victory && winner)
	snprintf(line, sizeof(line), T(arenawon), winner, gatesPassed(winner - 1), gatesPassed(2 - winner));
    else if ((specialGame == GAMELAND) && victory)
	snprintf(line, sizeof(line), T(arenawon), winner, lands[winner - 1], lands[2 - winner]);
    else if ((specialGame == GAMEGOLF) && victory)
	{
	record = golfRecord();
	snprintf(line, sizeof(line), T(golfdone), golfStrokes(), golfPar());
	}
    else if (((specialGame == GAMECHRONO) || (specialGame == GAMERACE)) && victory)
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
#define COUNTPLACE  38	/* the record, after those of the cities */
#define TIMEPLACE   39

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
    else if ((gameMode == GAMEWAR) && (warBest() > 0))
	snprintf(line, sizeof(line), "%s: %d/%d", T(newrecord), warBest(), battlesInAll());
    else if ((gameMode == GAMETRAINING) && (trainingBest() > 0))
	snprintf(line, sizeof(line), "%s: %d", T(newrecord), trainingBest());
    else if ((gameMode == GAMETOURNEY) && (tourneyTitles() > 0))
	snprintf(line, sizeof(line), "%s: %d", T(titleswon), tourneyTitles());
    else if ((gameMode == GAMESTORY) && storyEnds)
	snprintf(line, sizeof(line), "%s: %d/2", T(endsseen), (storyEnds & 1) + (storyEnds >> 1));
    else if ((gameMode == GAMETREK) && (trekBestScore() > 0))
	snprintf(line, sizeof(line), "%s: %d/%d, %d", T(newrecord), trekBest(), trekLegs(), trekBestScore());
    else if ((gameMode == GAMERACE) && (raceBest(startCity) > 0))
	snprintf(line, sizeof(line), "%s: %s", T(newrecord), showTime(raceBest(startCity)));
    else if ((gameMode == GAMEGOLF) && (golfBest(startCity) > 0))
	snprintf(line, sizeof(line), "%s: %d", T(newrecord), golfBest(startCity));
    else if (gameMode == GAMEWEEK)
	return(modNames(weekMods()));
    else
	return(NULL);
    return(line);
}

/* the player is dead */

void modeLost(void)
{
    if (specialGame == GAMEBOSSES)
	endBosses();
    else if (specialGame == GAMETREK)
	endTrek();
}

/* the end of a game which is won, without its score */

void winMode(void)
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
/* the territory: each building belongs to the monster which has    */
/* destroyed it, and the greatest number wins                       */

int territory(int who)
{
    return(lands[who]);
}

void claimLand(struct tree * t, struct monsterInfo * m)
{
    int who = (m == &Googelon) ? 0 : 1;

    if ((specialGame != GAMELAND) || (m == NULL) || !m->human || (flagCount >= MAXFLAGS))
	return;
    flags[flagCount].x = t->x - globalxshift;
    flags[flagCount].z = t->z - globalzshift;
    flags[flagCount++].who = who;
    lands[who] += 1;
}

static int wakeUp(struct monsterInfo * m)
{
    int score = m->monsterScore, human = m->human;

    if (!m->monsterIsDead || (m->timeDead < LANDREST))
	return(0);
    *m = resetMonsterParameters(*m);
    m->monsterScore = score;
    m->human = human;
    m->energyRemaining = MAXLIFE / 2;
    return(1);
}

static void updateLand(void)
{
    struct targetInfo * t = secondPlayer();

    wakeUp(&Googelon);
    if (t != NULL)
	wakeUp(&t->monster);
    else
	placeSecond();
    if ((spent < LANDTIME) && (buildingsToDestroy > 0))
	return;
    winner = (lands[0] > lands[1]) ? 1 : (lands[0] < lands[1]) ? 2 : 0;
    winMode();
}

static void updateHill(void)
{
    struct targetInfo * t = secondPlayer();

    if (wakeUp(&Googelon))
	leaveSummit(0);
    if (t == NULL)
	{
	placeSecond();
	leaveSummit(1);
	}
    else if (wakeUp(&t->monster))
	leaveSummit(1);
    if (updateSummit())
	winMode();
}

/* a disc and a flag for each building, with the colors of drawMarks() */

void drawLand(void)
{
    static const float colors[2][3] = {{1, 0.85, 0.1}, {0.2, 0.6, 1}};
    float x, z, a, wave = 0.03 * sin(mainCounter * 0.3);
    int i, j;

    if (specialGame != GAMELAND)
	return;
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    for (i = 0; i < flagCount; i++)
	{
	x = flags[i].x + globalxshift + scrollX;
	z = flags[i].z + globalzshift + scrollZ;
	if ((fabs(x - eyeX) > PLANESIZE) || (fabs(z - eyeZ) > PLANESIZE))
	    continue;
	glColor3fv(colors[flags[i].who]);
	glBegin(GL_TRIANGLE_FAN);
	for (j = 0; j < 12; j++)
	    {
	    a = j * TWOPI / 12;
	    glVertex3f(x + 0.45 * sin(a), PLANEY + 0.02, z + 0.45 * cos(a));
	    }
	glEnd();
	glBegin(GL_TRIANGLES);
	    glVertex3f(x, PLANEY + 1.1, z);
	    glVertex3f(x, PLANEY + 0.75, z);
	    glVertex3f(x + 0.45, PLANEY + 0.92 + wave, z + wave);
	glEnd();
	glColor3f(0.85, 0.85, 0.85);
	glBegin(GL_QUADS);
	    glVertex3f(x - 0.02, PLANEY, z);
	    glVertex3f(x + 0.02, PLANEY, z);
	    glVertex3f(x + 0.02, PLANEY + 1.1, z);
	    glVertex3f(x - 0.02, PLANEY + 1.1, z);
	glEnd();
	}
    glPopAttrib();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* the only rule which is shown when a city begins, or NULL */

char * modeRule(void)
{
    return((scenarioRule() != NULL) ? scenarioRule() : (specialGame == GAMECALM) ? T(calmrule) : (specialGame == GAMECHRONO) ? T(chronorule) :
	   (specialGame == GAMEBOSSES) ? T(bossesrule) : (specialGame == GAMELAND) ? T(landrule) :
	   (specialGame == GAMEGOLF) ? T(golfrule) : (specialGame == GAMERACE) ? T(racerule) : (specialGame == GAMEHILL) ? T(hillrule) : training() ? T(trainingrule) : ((specialGame == GAMETREK) && (trekDone() == 0)) ? T(trekrule) : NULL);
}

/* a city is loaded: its first vehicles go away */

void planModes(void)
{
    struct tank * t;

    /* the time to read what the player has written */
    if (ownGame && !editing)
	levelStartCount += 2 * storyLength();
    startScenario();
    planStory();
    planHide();
    if ((!specialGame && !ownGame) || !withoutArmy())
	return;
    while ((t = tanklist->next) != NULL)
	{
	tanklist->next = t->next;
	free(t);
	}
    planGolf();
    planRace();
    planSummit();
    planTraining();
}

/* one step, after everything has moved */

void updateModes(void)
{
    struct targetInfo * t = secondPlayer();

    updateScenario();
    if (!specialGame || (mode != PLAYMODE) || victory)
	return;

    /* the fall of the last building stops the clock */
    if ((buildingsToDestroy > 0) || (specialGame == GAMEBOSSES) || racing())
	spent += 1;

    if (specialGame == GAMECALM)
	{
	Googelon.energyRemaining = maxEnergy();
	if ((t != NULL) && !t->monster.monsterIsDead)
	    t->monster.energyRemaining = MAXLIFE;
	}
    if (training())
	updateTraining();
    else if (specialGame == GAMEBOSSES)
	updateBosses();
    else if (specialGame == GAMELAND)
	updateLand();
    else if (summiting())
	updateHill();
    else if (golfing() && updateGolf())
	winMode();
    else if (racing() && ((winner = updateRace()) > 0))
	{
	if (duoGame == ONEPLAYER)
	    winner = 0;
	record = raceRecord(spent);
	if (record && !replaying())
	    keepGhost();
	winMode();
	}
}
