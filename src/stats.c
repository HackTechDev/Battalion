/*
 * stats.c
 * what the player has done since the first game, the achievements it gives,
 * and the screen which shows them
 */

#include "game.h"
#include "language.h"

char statsFullPath[MAXPATH];
int showTrophies;	    /* is it on the screen? */
int achievements;	    /* one bit for each, see enum achievement */

static int page;
static long total[NUMSTATS], city[NUMSTATS];	/* city: since it was loaded */
static int games[NUMMONSTERS];		/* for each monster */
static int pending;	    /* achievements which were not announced yet */
static int steps, changed;

/* names in the file, in the order of enum statistic */
static const char * statNames[NUMSTATS] = {
    "games", "seconds", "buildings", "vehicles", "trains", "cars", "bosses",
    "rivals", "cities", "combo", "best"};

/* the ones which keep the greatest value, instead of a sum */

static int isRecord(int stat)
{
    return((stat == STATCOMBO) || (stat == STATBEST));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the file                                                         */

void loadStats(void)
{
    FILE * f = fopen(statsFullPath, "r");
    char name[32];
    long value;
    int i;

    if (f == NULL)
	return;
    while (fscanf(f, "%31s %ld", name, &value) == 2)
	{
	if (value < 0)
	    continue;
	for (i = 0; i < NUMSTATS; i++)
	    if (same(name, (char *) statNames[i]))
		total[i] = value;
	if (same(name, "achievements"))
	    achievements = value & ((1 << NUMACHIEVEMENTS) - 1);
	if (same(name, "met"))
	    metOnes = value;
	if (same(name, "weaknesses"))
	    knownWeaks = value;
	if ((sscanf(name, "monster_%d", &i) == 1) && (i >= 0) && (i < NUMMONSTERS))
	    games[i] = value;
	}
    fclose(f);
}

void saveStats(void)
{
    FILE * f;
    int i;

    if (!changed || replaying())
	return;
    f = fopen(statsFullPath, "w");
    if (f == NULL)
	return;
    for (i = 0; i < NUMSTATS; i++)
	fprintf(f, "%s %ld\n", statNames[i], total[i]);
    for (i = 0; i < NUMMONSTERS; i++)
	fprintf(f, "monster_%d %d\n", i, games[i]);
    fprintf(f, "achievements %d\nmet %d\nweaknesses %d\n", achievements, metOnes, knownWeaks);
    fclose(f);
    changed = 0;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* what happens in the game                                         */

/* the computer's games do not count, nor does the monster it drives */

static int counted(void)
{
    return((mode == PLAYMODE) && !defendGame && !ownGame && !arenaGame && !editing && !modGame && !specialGame);
}

void countStat(int stat, int amount)
{
    if (!counted())
	return;
    city[stat] += amount;
    if (!isRecord(stat))
	total[stat] += amount;
    else if (amount > total[stat])
	total[stat] = amount;
    changed = 1;
}

long totalStat(int stat)
{
    return(total[stat]);
}

long cityStat(int stat)
{
    return(city[stat]);
}

void startCityStats(void)
{
    memset(city, 0, sizeof(city));
}

/* to write the file again */

void statsChanged(void)
{
    changed = 1;
}

void countGame(void)
{
    startCityStats();
    if (!counted())
	return;
    countStat(STATGAMES, 1);
    games[Googelon.monster] += 1;
}

void achieve(int which)
{
    if ((mode != PLAYMODE) || (achievements & (1 << which)))
	return;
    achievements |= 1 << which;
    pending |= 1 << which;
    changed = 1;
    saveStats();
}

/* a replay counts for nothing */

static struct { long total[NUMSTATS]; int games[NUMMONSTERS], achievements, changed; } kept;

void keepStats(void)
{
    memcpy(kept.total, total, sizeof(total));
    memcpy(kept.games, games, sizeof(games));
    kept.achievements = achievements;
    kept.changed = changed;
}

void returnStats(void)
{
    memcpy(total, kept.total, sizeof(total));
    memcpy(games, kept.games, sizeof(games));
    achievements = kept.achievements;
    changed = kept.changed;
    pending = 0;
}

static int favoriteMonster(void)
{
    int i, best = 0;

    for (i = 1; i < NUMMONSTERS; i++)
	if (games[i] > games[best])
	    best = i;
    return((games[best] > 0) ? best : -1);
}

/* those which only depend on the numbers */

static void checkTotals(void)
{
    int i, played = 0;

    for (i = 0; i < NUMMONSTERS; i++)
	played += games[i] > 0;
    if (total[STATBUILDINGS] >= 100)
	achieve(ACH100BUILDINGS);
    if (total[STATBUILDINGS] >= 1000)
	achieve(ACH1000BUILDINGS);
    if (total[STATVEHICLES] >= 200)
	achieve(ACHVEHICLES);
    if (total[STATTRAINS] >= 1)
	achieve(ACHTRAIN);
    if (total[STATBOSSES] >= 5)
	achieve(ACHBOSSES);
    if (total[STATRIVALS] >= 3)
	achieve(ACHRIVALS);
    if (total[STATCOMBO] >= 5)
	achieve(ACHCOMBO);
    if (total[STATBEST] >= 25000)
	achieve(ACHSCORE);
    if (played == NUMMONSTERS)
	achieve(ACHMONSTERS);
    if (survivalGame && (wave >= 10))
	achieve(ACHWAVES);
    if (onTop())
	achieve(ACHCLIMB);
    if (hardRoad && (levelEndCount > 0))
	achieve(ACHROAD);
    if (cityMedal == GOLD)
	achieve(ACHGOLD);
}

/* one step */

void updateStats(void)
{
    static char line[80];
    int i;

    if (!counted())
	return;

    if (++steps >= 1000 / STEPTIME)
	{
	steps = 0;
	countStat(STATTIME, 1);
	countStat(STATCOMBO, comboFactor());
	countStat(STATBEST, Googelon.monsterScore);
	checkTotals();
	}

    /* one at a time, when nothing else is said */
    if (!pending || (currentNews() != NULL))
	return;
    for (i = 0; !(pending & (1 << i)); i++)
	;
    pending &= ~(1 << i);
    snprintf(line, sizeof(line), "%s: %s", T(achievement), texts[TEXT_ach_buildings + 2 * i][language]);
    announce(line);
#ifdef SOUND
    doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, 0, 0, 0);
#endif
}

/* the city is razed; its boss is dead too */

void countCity(int boss)
{
    countStat(STATCITIES, 1);
    if (boss)
	countStat(STATBOSSES, 1);
    countStat(STATBEST, Googelon.monsterScore);
    if (counted())
	checkTotals();
    saveStats();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the screen                                                       */

void openTrophies(void)
{
    showTrophies = 1;
    page = 0;
}

void trophiesKey(int key)
{
    if ((key == GLUT_KEY_LEFT) || (key == GLUT_KEY_RIGHT))
	{
	page = (page + ((key == GLUT_KEY_LEFT) ? NUMPAGES - 1 : 1)) % NUMPAGES;
	openColors();
	}
    else if ((page == PAGEMODS) && ((key == GLUT_KEY_UP) || (key == GLUT_KEY_DOWN)))
	moveMod((key == GLUT_KEY_UP) ? -1 : 1);
    else if ((page == PAGECOLORS) && (key == GLUT_KEY_UP))
	moveColor(-1);
    else if ((page == PAGECOLORS) && (key == GLUT_KEY_DOWN))
	moveColor(1);
}

int trophiesPage(void)
{
    return(page);
}

/* the names of the menu end with the key */

char * monsterName(int monster)
{
    static const int names[NUMMONSTERS] = {TEXT_googelon, TEXT_vapour, TEXT_techs, TEXT_flutter,
					   TEXT_mekagon, TEXT_arachna, TEXT_vermis, TEXT_florax, TEXT_kraken, TEXT_hydrax, TEXT_kongar, TEXT_morphax, TEXT_medusar, TEXT_granitor};
    static char line[40];

    snprintf(line, sizeof(line), "%s", texts[names[monster]][language]);
    line[strcspn(line, "-")] = '\0';
    return(line);
}

static void showStats(void)
{
    char line[80];
    int i, best = favoriteMonster();
    float y;

    for (i = 0; i < NUMSTATS + 1; i++)
	{
	y = 1.4 - 0.45 * i;
	glColor3f(0.85, 0.85, 0.85);
	showSmall(-4.5, y, texts[TEXT_stat_games + i][language]);
	if (i == NUMSTATS)
	    snprintf(line, sizeof(line), "%s", (best < 0) ? "-" : monsterName(best));
	else if (i == STATTIME)
	    snprintf(line, sizeof(line), "%ld h %02ld", total[i] / 3600, total[i] / 60 % 60);
	else
	    snprintf(line, sizeof(line), (i == STATCOMBO) ? "x%ld" : "%ld", total[i]);
	glColor3f(1, 1, 1);
	showSmall(1.6, y, line);
	}
}

static void showAchievements(void)
{
    int i, won;
    float y;

    for (i = 0; i < NUMACHIEVEMENTS; i++)
	{
	y = 1.6 - 0.33 * i;
	won = (achievements >> i) & 1;
	if (won)
	    glColor3f(1, 0.85, 0.1);
	else
	    glColor3f(0.8, 0.74, 0.68);
	glBegin(won ? GL_QUADS : GL_LINE_LOOP);
	    glVertex2f(-4.75, y + 0.02);
	    glVertex2f(-4.55, y + 0.02);
	    glVertex2f(-4.55, y + 0.22);
	    glVertex2f(-4.75, y + 0.22);
	glEnd();
	showSmall(-4.4, y, texts[TEXT_ach_buildings + 2 * i][language]);
	if (won)
	    glColor3f(1, 1, 1);
	showSmall(-1.25, y, texts[TEXT_ach_buildings + 2 * i + 1][language]);
	}
}

void showTrophiesScreen(void)
{
    char line[80];
    int i, won = 0;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    showPanel(-5, 5, -4.6, 3, lod);

    for (i = 0; i < NUMACHIEVEMENTS; i++)
	won += (achievements >> i) & 1;
    if (page == PAGEACHIEVEMENTS)
	snprintf(line, sizeof(line), "%s: %d/%d", T(achievementspage), won, NUMACHIEVEMENTS);
    else
	snprintf(line, sizeof(line), "%s", (page == PAGECOLORS) ? T(colorspage) : (page == PAGEMODS) ? T(modspage) : T(statspage));
    glColor3f(1, 1, 1);
    showTitle(2.3, line);
    if (page == PAGEACHIEVEMENTS)
	showAchievements();
    else if (page == PAGECOLORS)
	showColors();
    else if (page == PAGEMODS)
	showMods();
    else
	showStats();
    glColor3f(1, 1, 1);
    showTitle(-4.35, ((page == PAGECOLORS) || (page == PAGEMODS)) ? T(colorshelp) : T(trophieshelp));
    glPopAttrib();
}
