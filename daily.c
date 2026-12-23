/*
 * daily.c
 * the city of the day: drawn at random from the date, so that it is the
 * same for every player
 */

#include <time.h>

#include "game.h"

/* The generator is written here because rand() is not the same everywhere. */
/* The order of the draws matters: changing it changes all the cities.      */

static unsigned int state;

static int pick(int n)
{
    state = state * 1103515245u + 12345u;
    return((int) (((state >> 16) & 0x7fff) % n));
}

int dailyDate;		    /* day of the current city, such as 20261222 */
int weekDate;		    /* the monday of the challenge of the week */

/* BATTALIONDATE plays the city of another day */

static int currentDay(void)
{
    char * date = getenv("BATTALIONDATE");
    time_t now = time(NULL);
    struct tm * t = localtime(&now);

    if ((date != NULL) && (atoi(date) > 0))
	return(atoi(date));
    if (t == NULL)
	return(20000101);
    return((t->tm_year + 1900) * 10000 + (t->tm_mon + 1) * 100 + t->tm_mday);
}

/* the challenge of the week is another city, which lasts seven days */

static int isWeekly(void)
{
    return(gameMode == GAMEWEEK);
}

static int currentWeek(void)
{
    int day = currentDay();
    struct tm t;

    memset(&t, 0, sizeof(t));
    t.tm_year = day / 10000 - 1900;
    t.tm_mon = day / 100 % 100 - 1;
    t.tm_mday = day % 100;
    t.tm_hour = 12;
    t.tm_isdst = -1;
    mktime(&t);
    t.tm_mday -= (t.tm_wday + 6) % 7;
    t.tm_isdst = -1;
    mktime(&t);
    return((t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday);
}

int dailyDay(void)
{
    return(isWeekly() ? weekDate : dailyDate);
}

/* the scores; the ghost is beside them */

char * dailyPath(void)
{
    static char path[MAXPATH + 32];

    if (!isWeekly())
	return(dailyFullPath);
    besideScores(path, sizeof(path), "battalion_weekly");
    return(path);
}

static void seed(int use)
{
    state = (unsigned int) dailyDay() * 31u + use + (isWeekly() ? 7919 : 0);
    pick(2);
    pick(2);
}

/* called before the city or its scores are shown: another day starts with */
/* new scores                                                              */

void prepareDaily(void)
{
    int now = isWeekly() ? currentWeek() : currentDay(), * date = isWeekly() ? &weekDate : &dailyDate;

    if (*date == now)
	return;
    *date = now;
    remove(dailyPath());
    saveSettings();
}

char * dailyName(void)
{
    static const char * first[] = {"Mira", "Bronto", "Nova", "Salta", "Gran", "Belle", "Monte",
				   "Ferro", "Luna", "Kaiju", "Tokio", "Alta", "Robo", "Magna"};
    static const char * last[]  = {"ville", "burg", "polis", "port", "mar", "ton", "city",
				   "stadt", "grad", "fort"};
    static char name[40];
    const char * start;

    seed(1);
    start = first[pick(sizeof(first) / sizeof(first[0]))];
    snprintf(name, sizeof(name), "%s%s", start, last[pick(sizeof(last) / sizeof(last[0]))]);
    return(name);
}

/* the rules which change this week: one or two of those of mods.c */

int weekMods(void)
{
    seed(4);
    return(1 + pick((1 << NUMMODS) - 2));
}

/* a number from 0 to n-1 for this day: weather, boss... */

int dailyChoice(int use, int n)
{
    seed(use);
    return(pick(n));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

#define MAXSTREETS 5
#define MAXTHINGS  600

static struct
    {
    float x, z;
    int type, shape;
    } things[MAXTHINGS];

static int thingCount;

static struct road roads[MAXROADSONPLANE];
static int streetTiles;

static void addTile(float x, float z, int type)
{
    int i;

    for (i = 0; i < streetTiles; i++)
	if ((roads[i].x == x) && (roads[i].y == z))
	    {
	    if (roads[i].type != type)
		roads[i].type = 2;
	    return;
	    }

    if (streetTiles >= MAXROADSONPLANE - 1)
	return;
    roads[streetTiles].x = x;
    roads[streetTiles].y = z;
    roads[streetTiles].type = type;
    streetTiles += 1;
}

/* the middle is kept for the monster of the player */

static int isFree(float x, float z, float distance)
{
    float d;
    int i;

    if (hypot(x, z) < 1.6)
	return(0);

    for (i = 0; i < thingCount; i++)
	{
	d = (things[i].type == 3) ? 1.3 : distance;
	if ((fabs(things[i].x - x) < d) && (fabs(things[i].z - z) < d))
	    return(0);
	}

    for (i = 0; i < streetTiles; i++)
	if ((fabs(roads[i].x - x) < 0.55) && (fabs(roads[i].y - z) < 0.55))
	    return(0);
    return(1);
}

static void put(float x, float z, int type, int shape)
{
    if (thingCount >= MAXTHINGS)
	return;
    things[thingCount].x = x;
    things[thingCount].z = z;
    things[thingCount].type = type;
    things[thingCount].shape = shape;
    thingCount += 1;
}

static void plantTrees(int count, float x0, float x1, float z0, float z1)
{
    float x, z;
    int shape;

    for (; count > 0; count--)
	{
	x = x0 + (x1 - x0) * pick(1000) * 0.001;
	z = z0 + (z1 - z0) * pick(1000) * 0.001;
	shape = pick(2);
	if (isFree(x, z, 0.6))
	    put(x, z, 0, shape);
	}
}

static void digLake(float x, float z, int nx, int nz)
{
    int i, j, corner;

    for (i = 0; i < nx; i++)
	for (j = 0; j < nz; j++)
	    {
	    corner = 0;
	    if (i == 0)
		corner = (j == 0) ? 3 : (j == nz - 1) ? 2 : 0;
	    else if (i == nx - 1)
		corner = (j == 0) ? 4 : (j == nz - 1) ? 1 : 0;
	    put(x + 0.6 * i, z + 0.6 * j, 2, corner);
	    }
}

/* streets on both sides of the one which goes through the middle */

static int drawStreets(int * at)
{
    int west[2], count = 0, n, i, place;

    n = 1 + pick(2);
    for (i = 0, place = 0; i < n; i++)
	west[i] = place -= 6 + pick(3);
    while (n > 0)
	at[count++] = west[--n];
    at[count++] = 0;
    n = 1 + pick(2);
    for (i = 0, place = 0; i < n; i++)
	at[count++] = place += 6 + pick(3);
    return(count);
}

/* one theme for each block */

static void buildBlock(int x0, int x1, int z0, int z1)
{
    static const int shapes[5][8] = {
	{1, 22, 23, 24, 37, 22, 23, 37},    /* towers */
	{0, 2, 18, 34, 36, 25, 34, 36},	    /* offices */
	{5, 5, 13, 5, 5, 13, 5, 5},	    /* houses */
	{4, 11, 12, 30, 8, 9, 35, 35},	    /* factories and gas */
	{6, 7, 10, 28, 29, 34, 7, 28}};	    /* shops */
    int theme = pick(6), i, j, shape, built, nx, nz;
    float x, z;

    if (theme == 5)
	{
	nx = 3 + pick(3);
	nz = 3 + pick(3);
	digLake(x0 + 2.1, z0 + 2.1, nx, nz);
	plantTrees(25, x0 + 0.8, x1 - 0.8, z0 + 0.8, z1 - 0.8);
	return;
	}

    for (i = 0; i < (x1 - x0) / 2; i++)
	for (j = 0; j < (z1 - z0) / 2; j++)
	    {
	    built = (pick(100) < 85);
	    shape = shapes[theme][pick(8)];
	    x = x0 + 1 + 2 * i;
	    z = z0 + 1 + 2 * j;
	    if (built && isFree(x, z, 0.75))
		put(x, z, 1, shape);
	    }
    plantTrees(6, x0 + 0.8, x1 - 0.8, z0 + 0.8, z1 - 0.8);
}

/* build the city; its vehicles come afterwards, see addDailyTanks() */

void buildDailyCity(void)
{
    int xs[MAXSTREETS], zs[MAXSTREETS], nx, nz, i, j;
    int west, east, north, south;

    seed(0);
    thingCount = streetTiles = 0;

    nx = drawStreets(xs);
    nz = drawStreets(zs);
    west = xs[0];
    east = xs[nx - 1];
    north = zs[0];
    south = zs[nz - 1];

    for (i = 0; i < nx; i++)
	for (j = north * 2; j <= south * 2; j++)
	    addTile(xs[i], j * 0.5, 1);
    for (i = 0; i < nz; i++)
	for (j = west * 2; j <= east * 2; j++)
	    addTile(j * 0.5, zs[i], 0);

    for (i = 0; i < nx - 1; i++)
	for (j = 0; j < nz - 1; j++)
	    buildBlock(xs[i], xs[i + 1], zs[j], zs[j + 1]);

    for (i = west; i <= east; i += 4)
	put(i, south + 2.5, 1, 3);	    /* power line */
    put(west - 3, 0, 1, 31);		    /* masers */
    put(east + 3, 0, 1, 32);		    /* helicopters */
    put(west - 4, north - 3, 3, 13);	    /* hills */
    put(east + 4, south + 5, 3, 13);
    plantTrees(40, west - 5, east + 5, north - 6, north - 1);
    plantTrees(20, west - 5, east + 5, south + 4, south + 8);

    roadSystem = (struct road *) calloc(streetTiles + 1, sizeof(struct road));
    if (roadSystem == NULL)
	{
	showError("Could not allocate the roads of the city of the day\n");
	return;
	}
    memcpy(roadSystem, roads, streetTiles * sizeof(struct road));
    roadSystem[streetTiles].type = NULLROAD;

    for (i = 0; i < thingCount; i++)
	addScenery(things[i].x, things[i].z, things[i].type, things[i].shape);
}

void addDailyTanks(void)
{
    static const int types[] = {TANK, TANK, TANK, LAUNCHER, MASERTANK, HELO};
    int i, x, z, side;

    seed(2);
    for (i = 8 + pick(9); i > 0; i--)
	{
	x = pick(31) - 15;
	side = pick(2) ? 1 : -1;
	z = side * (24 + pick(9));
	addNewTank(targets, x, z, types[pick(6)], tanklist, treelist, mainCounter, firingDelay, &Googelon);
	}
}
