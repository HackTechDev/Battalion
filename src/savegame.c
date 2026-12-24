/*
 * savegame.c
 * the campaign is saved at the beginning of each city, so that it can be
 * continued after the program is closed. There may be several ones, each in
 * its file: a new campaign takes an empty place, or that of the oldest one
 */

#include "game.h"
#include "language.h"

char saveFullPath[MAXPATH];

/* what is written in the file, one line each; the improvements follow */

struct save
    {
    int city, monster, difficulty, score, energy, choices, hard, baby, age, away;
    int upgrades[NUMUPGRADES];
    };

#define NUMSAVES    3
#define NOSAVE	    -1

static struct save saved;	    /* the one which is read, written or continued */
static struct save saves[NUMSAVES];
static int available[NUMSAVES];	    /* there is a game to continue */
static int current = NOSAVE;	    /* the one which is played */

int showSaves;			    /* the list is on the screen */
static int line, sure;		    /* sure: once more, and it is erased */

#define SAVEVERSION 5	    /* the first one had no road, the second one no little monster, the third one no age, the fourth one no absent general */

static void savePath(char * path, int size, int which)
{
    if (which == 0)
	snprintf(path, size, "%s", saveFullPath);
    else
	snprintf(path, size, "%s%d", saveFullPath, which + 1);
}

/* a file which was changed or cut is ignored */

static int readSave(int which)
{
    char path[MAXPATH + 16];
    FILE * f;
    int i, version = 0, count;

    savePath(path, sizeof(path), which);
    f = fopen(path, "r");
    if (f == NULL)
	return(0);

    count = fscanf(f, "%d %d %d %d %d %d %d", &version, &saved.city, &saved.monster,
		   &saved.difficulty, &saved.score, &saved.energy, &saved.choices);
    for (i = 0; i < NUMUPGRADES; i++)
	count += fscanf(f, "%d", &saved.upgrades[i]);
    saved.hard = saved.baby = saved.age = saved.away = 0;
    if (version >= 2)
	count += fscanf(f, "%d", &saved.hard) - 1;
    if (version >= 3)
	count += fscanf(f, "%d", &saved.baby) - 1;
    if (version >= 4)
	count += fscanf(f, "%d", &saved.age) - 1;
    if (version >= 5)
	count += fscanf(f, "%d", &saved.away) - 1;
    fclose(f);

    if ((count != 7 + NUMUPGRADES) || (version < 1) || (version > SAVEVERSION) ||
	(saved.city < 0) || (saved.city >= maxLevels) ||
	(saved.monster < 0) || (saved.monster >= NUMMONSTERS) ||
	(saved.difficulty < 0) || (saved.difficulty > MAXDIFFICULTY) ||
	(saved.score < 0) || (saved.energy < 1) || (saved.energy > 1000) ||
	(saved.choices < 0) || (saved.choices > 100) ||
	(saved.baby < 0) || (saved.baby > 1000) || (saved.age < 0) || (saved.age > 1000000000) ||
	(saved.away < 0) || (saved.away > 1))
	return(0);
    for (i = 0; i < NUMUPGRADES; i++)
	if ((saved.upgrades[i] < 0) || (saved.upgrades[i] > MAXUPGRADE))
	    return(0);
    return(1);
}

void loadSave(void)
{
    int i;

    for (i = 0; i < NUMSAVES; i++)
	{
	available[i] = readSave(i);
	saves[i] = saved;
	}
}

/* the newest one, or NOSAVE */

static int newest(void)
{
    int i, best = NOSAVE;

    for (i = 0; i < NUMSAVES; i++)
	if (available[i] && ((best == NOSAVE) || (saves[i].age > saves[best].age)))
	    best = i;
    return(best);
}

/* for a new campaign */

static int freeSlot(void)
{
    int i, best = 0;

    for (i = 0; i < NUMSAVES; i++)
	{
	if (!available[i])
	    return(i);
	if (saves[i].age < saves[best].age)
	    best = i;
	}
    return(best);
}

/* called at the beginning of the second city and of the next ones */

void saveGame(void)
{
    char path[MAXPATH + 16];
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
    saved.away = chiefAway();
    memcpy(saved.upgrades, upgrades, sizeof(saved.upgrades));
    saved.age = (newest() == NOSAVE) ? 1 : saves[newest()].age + 1;
    if (current == NOSAVE)
	current = freeSlot();
    saves[current] = saved;
    available[current] = 1;

    savePath(path, sizeof(path), current);
    f = fopen(path, "w");
    if (f == NULL)
	return;
    fprintf(f, "%d %d %d %d %d %d %d\n", SAVEVERSION, saved.city, saved.monster,
	    saved.difficulty, saved.score, saved.energy, saved.choices);
    for (i = 0; i < NUMUPGRADES; i++)
	fprintf(f, "%d ", saved.upgrades[i]);
    fprintf(f, "%d %d %d %d\n", saved.hard, saved.baby, saved.age, saved.away);
    fclose(f);
}

/* can the game which is played now be continued later? */

int isSaved(void)
{
    return((current != NOSAVE) && available[current]);
}

/* a new game starts: the saved one stays until this one is saved too */

void leaveSave(void)
{
    current = NOSAVE;
}

/* the game is won or lost: it cannot be continued */

static void removeSave(int which)
{
    char path[MAXPATH + 16];

    savePath(path, sizeof(path), which);
    remove(path);
    available[which] = 0;
}

void forgetSave(void)
{
    if ((current == NOSAVE) || replaying())
	return;
    removeSave(current);
    current = NOSAVE;
}

int canContinue(void)
{
    int i, n = 0;

    for (i = 0; i < NUMSAVES; i++)
	n += available[i];
    return(n);
}

char * savedCity(void)
{
    return(levelNames[saves[newest()].city]);
}

int savedScore(void)
{
    return(saves[newest()].score);
}

static void continueSave(int which)
{
    int chosenMode = gameMode, chosenCity = startCity, chosenPlayers = players;

    if (!available[which])
	return;
    saved = saves[which];
    showSaves = 0;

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
    current = which;
}

/* from the menu: the only one, or the list */

void continueGame(void)
{
    if (canContinue() == 1)
	continueSave(newest());
    else if (canContinue() > 1)
	{
	line = newest();
	sure = 0;
	showSaves = 1;
	}
}

/* the city which is played begins again */

void continueAgain(void)
{
    if (current != NOSAVE)
	continueSave(current);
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
    forgetChief(saved.away);
    memcpy(upgrades, saved.upgrades, sizeof(saved.upgrades));
    choicesLeft = saved.choices;
    Googelon.energyRemaining = saved.energy;
    if (Googelon.energyRemaining > maxEnergy())
	Googelon.energyRemaining = maxEnergy();
    memcpy(&saved, kept, sizeof(saved));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the list of the campaigns                                        */

#define SAVETOP	    1.3
#define SAVESTEP    1.45

void savesKey(int key)
{
    if ((key == 27) || (key == 'c') || (key == 'C'))
	showSaves = 0;
    else if ((key == 13) || (key == ' '))
	continueSave(line);
    else if (((key == 8) || (key == 127)) && available[line])
	{
	if (sure)
	    removeSave(line);
	sure = !sure;
	return;
	}
    sure = 0;
}

void savesArrow(int key)
{
    if (key == GLUT_KEY_UP)
	line = (line + NUMSAVES - 1) % NUMSAVES;
    else if (key == GLUT_KEY_DOWN)
	line = (line + 1) % NUMSAVES;
    sure = 0;
}

/* out of the box: back to the menu */

void clickSaves(float x, float y)
{
    int which = floor((SAVETOP + 0.55 - y) / SAVESTEP);

    if ((fabs(x) > 5) || (y > 3) || (y < -4.2))
	showSaves = 0;
    else if ((which >= 0) && (which < NUMSAVES))
	{
	line = which;
	sure = 0;
	continueSave(which);
	}
}

void showSaveScreen(void)
{
    char text[80];
    float y;
    int i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    showPanel(-5, 5, -4.2, 3, lod);
    glColor3f(1, 1, 1);
    showTitle(2.3, T(savestitle));
    for (i = 0; i < NUMSAVES; i++)
	{
	y = SAVETOP - SAVESTEP * i;
	if (i == line)
	    {
	    glColor3f(0.45, 0.17, 0);
	    glRectf(-4.7, y - 0.75, 4.7, y + 0.5);
	    }
	if (!available[i])
	    {
	    glColor3f(0.7, 0.6, 0.5);
	    showSmall(-4.4, y - 0.2, T(nosave));
	    continue;
	    }
	showName(-4.4, y, saves[i].monster, i == line);
	if (i == line)
	    glColor3f(1, 0.9, 0.1);
	else
	    glColor3f(1, 1, 1);
	showSmall(-0.4, y, levelNames[saves[i].city]);
	snprintf(text, sizeof(text), "%d/%d", saves[i].city + 1, maxLevels);
	showSmall(3.4, y, text);
	snprintf(text, sizeof(text), "%s", TDIFFICULTY(saves[i].difficulty));
	showSmall(-4.4, y - 0.5, text);
	snprintf(text, sizeof(text), "%s: %d", T(score), saves[i].score);
	showSmall(-0.4, y - 0.5, text);
	}
    glColor3f(1, sure ? 0.7 : 1, sure ? 0.1 : 1);
    showSmall(-4.4, -3.2, sure ? T(savesure) : T(saveshelp));
    glColor3f(1, 1, 1);
    showSmall(-4.4, -3.75, T(savesrule));
    glPopAttrib();
}
