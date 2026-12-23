/*
 * savegame.c
 * the campaign is saved at the beginning of each city, so that it can be
 * continued after the program is closed
 */

#include "game.h"

char saveFullPath[MAXPATH];

/* what is written in the file, one line each; the improvements follow */

static struct
    {
    int city, monster, difficulty, score, energy, choices, hard, baby;
    int upgrades[NUMUPGRADES];
    } saved;

static int available;	    /* there is a game to continue */
static int current;	    /* and it is the one which is played */

#define SAVEVERSION 3	    /* the first one had no road, the second one no little monster */

/* a file which was changed or cut is ignored */

void loadSave(void)
{
    FILE * f = fopen(saveFullPath, "r");
    int i, version = 0, count;

    available = 0;
    if (f == NULL)
	return;

    count = fscanf(f, "%d %d %d %d %d %d %d", &version, &saved.city, &saved.monster,
		   &saved.difficulty, &saved.score, &saved.energy, &saved.choices);
    for (i = 0; i < NUMUPGRADES; i++)
	count += fscanf(f, "%d", &saved.upgrades[i]);
    saved.hard = saved.baby = 0;
    if (version >= 2)
	count += fscanf(f, "%d", &saved.hard) - 1;
    if (version >= 3)
	count += fscanf(f, "%d", &saved.baby) - 1;
    fclose(f);

    if ((count != 7 + NUMUPGRADES) || (version < 1) || (version > SAVEVERSION) ||
	(saved.city < 0) || (saved.city >= maxLevels) ||
	(saved.monster < 0) || (saved.monster >= NUMMONSTERS) ||
	(saved.difficulty < 0) || (saved.difficulty > MAXDIFFICULTY) ||
	(saved.score < 0) || (saved.energy < 1) || (saved.energy > 1000) ||
	(saved.choices < 0) || (saved.choices > 100) ||
	(saved.baby < 0) || (saved.baby > 1000))
	return;
    for (i = 0; i < NUMUPGRADES; i++)
	if ((saved.upgrades[i] < 0) || (saved.upgrades[i] > MAXUPGRADE))
	    return;

    available = 1;
}

/* called at the beginning of the second city and of the next ones */

void saveGame(void)
{
    FILE * f;
    int i;

    if (replaying() || (mode != PLAYMODE) || survivalGame || dailyGame || challengeGame || defendGame || ownGame || duoGame || modGame || specialGame || Googelon.monsterIsDead)
	return;

    saved.city = currentLevel;
    saved.monster = Googelon.monster;
    saved.difficulty = difficulty;
    saved.score = Googelon.monsterScore;
    saved.energy = (Googelon.energyRemaining < 1) ? 1 : (int) Googelon.energyRemaining;
    saved.choices = choicesLeft;
    saved.hard = hardRoad;
    saved.baby = babyEnergy();
    memcpy(saved.upgrades, upgrades, sizeof(saved.upgrades));
    available = current = 1;

    f = fopen(saveFullPath, "w");
    if (f == NULL)
	return;
    fprintf(f, "%d %d %d %d %d %d %d\n", SAVEVERSION, saved.city, saved.monster,
	    saved.difficulty, saved.score, saved.energy, saved.choices);
    for (i = 0; i < NUMUPGRADES; i++)
	fprintf(f, "%d ", saved.upgrades[i]);
    fprintf(f, "%d %d\n", saved.hard, saved.baby);
    fclose(f);
}

/* can the game which is played now be continued later? */

int isSaved(void)
{
    return(current && available);
}

/* a new game starts: the saved one stays until this one is saved too */

void leaveSave(void)
{
    current = 0;
}

/* the game is won or lost: it cannot be continued */

void forgetSave(void)
{
    if (!current || replaying())
	return;

    remove(saveFullPath);
    available = current = 0;
}

int canContinue(void)
{
    return(available);
}

char * savedCity(void)
{
    return(levelNames[saved.city]);
}

int savedScore(void)
{
    return(saved.score);
}

void continueGame(void)
{
    int chosenMode = gameMode, chosenCity = startCity, chosenPlayers = players;

    if (!available)
	return;

    /* the choices of the menu stay as they were */
    gameMode = GAMECAMPAIGN;
    players = ONEPLAYER;
    startCity = saved.city;
    if (reachedCity < saved.city)
	reachedCity = saved.city;
    difficulty = saved.difficulty;
    Googelon.monster = saved.monster;
    mode = PLAYMODE;
    showOptions = 0;

    setPlayConditions();

    gameMode = chosenMode;
    startCity = chosenCity;
    players = chosenPlayers;

    takeSaved(0);
}

/* what comes from the previous cities; film: the game which was recorded */

void takeSaved(int film)
{
    static int filmed[sizeof(saved) / sizeof(int)];
    int kept[sizeof(saved) / sizeof(int)];

    memcpy(kept, &saved, sizeof(saved));
    if (film)
	memcpy(&saved, filmed, sizeof(saved));
    else
	{
	memcpy(filmed, &saved, sizeof(saved));
	recordCall(CALLCONTINUE, 0, 0, 0);
	}

    Googelon.monsterScore = saved.score;
    startCampaign(saved.hard);
    giveBaby(saved.baby);
    memcpy(upgrades, saved.upgrades, sizeof(saved.upgrades));
    choicesLeft = saved.choices;
    Googelon.energyRemaining = saved.energy;
    if (Googelon.energyRemaining > maxEnergy())
	Googelon.energyRemaining = maxEnergy();
    memcpy(&saved, kept, sizeof(saved));
    current = !film;
}
