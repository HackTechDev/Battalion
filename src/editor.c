/*
 * editor.c
 * the city of the player: it is drawn with the mouse or the keys on a grid,
 * kept in the directory of the scores, and played like the other ones
 */

#include "game.h"
#include "language.h"
#include <dirent.h>
#ifdef WIN32
    #include <direct.h>
#endif

#define HALFGRID    15	    /* cells on each side of the middle */
#define GRIDSIZE    (2 * HALFGRID + 1)
#define MAXPARTS    650	    /* less than MAXTREESONPLANE: a base and turrets come later */
#define MAXROADCELLS 320
#define EMPTY	    -1
#define LISTLINES   10	    /* items which are shown at once */
#define LISTTOP	    2.1
#define LISTSTEP    0.42
#define HOLDDELAY   8	    /* steps before a held arrow repeats */
#define NEARVIEW    -2
#define FARVIEW	    14

int editing;		    /* the editor is open */
int ownGame;		    /* the current game is in the city of the player */
char cityFullPath[MAXPATH];   /* the first city; the other ones add their number to it */
int ownSlot;		    /* the one which is chosen, a setting */

#define NAMELENGTH  20

static char ownName[NAMELENGTH + 1];	/* empty = none */
static int naming;	    /* the keys write the name */

#define STORYLENGTH 140	    /* shown when the city begins */
#define STORYWIDTH  33	    /* letters of a line */
#define STORYLINES  5

static char story[STORYLENGTH + 1];
static int telling;	    /* the keys write the story */
static int tourSlot = -1;   /* the city of the game which plays them all */

/* the files of the other players, see importKey() */

#define SHAREDIR    "cities"
#define SHAREEND    ".city"
#define MAXFILES    100
#define FILELENGTH  40
#define FILELINES   12

static char files[MAXFILES][FILELENGTH + 1];
static int fileCount, fileLine, importing;

/* The letters are those of the file: do not change them. The radius is in */
/* cells, and the parts are the pieces of scenery which addScenery() makes */

enum brushes { BRUSHROAD, BRUSHWATER, BRUSHTREE, BRUSHPALM, BRUSHHILL, BRUSHVOLCANO };

static const struct { char letter; int name, type, shape, radius, parts; } items[] = {
    {'#', TEXT_item_road,	0, 0,		 0, 0},
    {'~', TEXT_item_water,	2, 0,		 0, 4},
    {'t', TEXT_item_tree,	0, 0,		 0, 1},
    {'p', TEXT_item_palm,	0, PALMSHAPE,	 0, 1},
    {'h', TEXT_item_hill,	3, 13,		 1, 9},
    {'V', TEXT_item_volcano,	3, VOLCANOSHAPE, 2, 45},
    {'a', TEXT_item_house,	1, 5,		 0, 1},
    {'b', TEXT_item_food,	1, 6,		 0, 1},
    {'c', TEXT_item_office,	1, 36,		 0, 1},
    {'d', TEXT_item_block,	1, 1,		 0, 1},
    {'e', TEXT_item_tower,	1, 37,		 0, 1},
    {'f', TEXT_item_factory,	1, 12,		 0, 1},
    {'g', TEXT_item_gas,	1, 35,		 0, 1},
    {'i', TEXT_item_cooling,	1, 4,		 0, 1},
    {'j', TEXT_item_watertower,	1, 9,		 0, 1},
    {'k', TEXT_item_monument,	1, 7,		 0, 1},
    {'l', TEXT_item_fountain,	1, 29,		 0, 1},
    {'m', TEXT_item_hut,	1, HUTSHAPE,	 0, 1},
    {'n', TEXT_item_temple,	1, TEMPLESHAPE,	 0, 1},
    {'o', TEXT_item_igloo,	1, IGLOOSHAPE,	 0, 1},
    {'q', TEXT_item_station,	1, STATIONSHAPE, 0, 1},
    {'r', TEXT_item_neon,	1, NEONSHAPE,	 0, 1},
    {'s', TEXT_item_spire,	1, SPIRESHAPE,	 0, 1},
    {'u', TEXT_item_biodome,	1, BIODOMESHAPE, 0, 1},
    {'A', TEXT_item_stilts,	1, STILTSHAPE,	 0, 1},
    {'C', TEXT_item_pyramid,	1, PYRAMIDSHAPE, 0, 1},
    {'D', TEXT_item_adobe,	1, ADOBESHAPE,	 0, 1},
    {'E', TEXT_item_wheel,	1, WHEELSHAPE,	 0, 1},
    {'F', TEXT_item_tent,	1, TENTSHAPE,	 0, 1},
    {'I', TEXT_item_carousel,	1, CAROUSELSHAPE, 0, 1},
    {'B', TEXT_item_bridge,	1, BRIDGESHAPE,	 0, 10},    /* three cells, see deep() */
    {'T', TEXT_item_turret,	1, TURRETSHAPE,	 0, 1},
    {'G', TEXT_item_generator,	1, GENERATORSHAPE, 0, 1},
    {'H', TEXT_item_power,	1, POWERSHAPE,	 1, 1}};

#define NUMITEMS ((int) (sizeof(items) / sizeof(items[0])))
#define MAXSHIELDS  2	    /* generators */
#define NUMUNDO	    60

/* the bosses which can be chosen; the first line is for the one which the */
/* number of buildings gives, and nobody knows if there is a sea            */

static const int ownBosses[] = {-1, BOSSMECHAG, BOSSTRAIN, BOSSHERO, BOSSUFO, BOSSGOLEM, BOSSBREAKER, BOSSNEON};

#define NUMOWNBOSSES ((int) (sizeof(ownBosses) / sizeof(ownBosses[0])))

static signed char cells[GRIDSIZE][GRIDSIZE];	/* [z][x] */
static int ownSkyNumber, loaded;
static int bossChoice;	    /* in ownBosses[] */

/* the previous grids; they turn when there are too many */

static struct
    {
    signed char cells[GRIDSIZE][GRIDSIZE];
    } undo[NUMUNDO];

static int undoCount, undoNext;
static int brush = 6;
static int cursorI, cursorJ;	    /* the cell under the cursor, 0 = middle */
static float cameraX, cameraZ, wantedX, wantedZ, zoom = 5;
static int held, heldTime;
static int stroke;		    /* the button of the mouse: 1 places, -1 erases */
static int wantsNew;		    /* the key was pressed once */

#define MESSAGETIME 50
static char * message;
static int messageTime;

static void tell(char * text)
{
    message = text;
    messageTime = MESSAGETIME;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the grid                                                         */

static int inGrid(int i, int j)
{
    return((abs(i) <= HALFGRID) && (abs(j) <= HALFGRID));
}

static int cellAt(int i, int j)
{
    return(inGrid(i, j) ? cells[j + HALFGRID][i + HALFGRID] : EMPTY);
}

static void setCell(int i, int j, int item)
{
    cells[j + HALFGRID][i + HALFGRID] = item;
}

static void clearGrid(void)
{
    memset(cells, EMPTY, sizeof(cells));
}

static int isRoad(int i, int j)
{
    return(cellAt(i, j) == BRUSHROAD);
}

static int countParts(void)
{
    int i, j, n = 0;

    for (j = -HALFGRID; j <= HALFGRID; j++)
	for (i = -HALFGRID; i <= HALFGRID; i++)
	    if (cellAt(i, j) != EMPTY)
		n += items[cellAt(i, j)].parts;
    return(n);
}

/* half of the length of an item, along the axis z: a bridge is not square */

static int deep(int item)
{
    return((items[item].shape == BRIDGESHAPE) ? 1 : items[item].radius);
}

static int countItems(int shape)
{
    int i, j, n = 0;

    for (j = -HALFGRID; j <= HALFGRID; j++)
	for (i = -HALFGRID; i <= HALFGRID; i++)
	    n += (cellAt(i, j) != EMPTY) && (items[cellAt(i, j)].type == 1) && (items[cellAt(i, j)].shape == shape);
    return(n);
}

/* what nobody has to destroy */

static int isExtra(int item)
{
    return((items[item].type == 1) &&
	   ((items[item].shape == BRIDGESHAPE) || (items[item].shape == TURRETSHAPE) || (items[item].shape == GENERATORSHAPE) ||
	    (items[item].shape == POWERSHAPE)));
}

/* before a change */

static void rememberGrid(void)
{
    if ((undoCount > 0) && !memcmp(undo[(undoNext + NUMUNDO - 1) % NUMUNDO].cells, cells, sizeof(cells)))
	return;
    memcpy(undo[undoNext].cells, cells, sizeof(cells));
    undoNext = (undoNext + 1) % NUMUNDO;
    if (undoCount < NUMUNDO)
	undoCount += 1;
}

static int countRoads(void)
{
    int i, j, n = 0;

    for (j = -HALFGRID; j <= HALFGRID; j++)
	for (i = -HALFGRID; i <= HALFGRID; i++)
	    n += isRoad(i, j);
    return(n);
}

int ownBuildings(void)
{
    int i, j, n = 0;

    loadOwnCity();
    for (j = -HALFGRID; j <= HALFGRID; j++)
	for (i = -HALFGRID; i <= HALFGRID; i++)
	    n += (cellAt(i, j) != EMPTY) && (items[cellAt(i, j)].type == 1) && !isExtra(cellAt(i, j));
    return(n);
}

/* the cell whose item covers this one, which may be a wide one beside it */

static int coveredBy(int i, int j, int * ci, int * cj)
{
    int a, b, item;

    for (b = -2; b <= 2; b++)
	for (a = -2; a <= 2; a++)
	    {
	    item = cellAt(i + a, j + b);
	    if ((item != EMPTY) && (abs(a) <= items[item].radius) && (abs(b) <= deep(item)))
		{
		*ci = i + a;
		*cj = j + b;
		return(1);
		}
	    }
    return(0);
}

/* the middle is kept for the monster, which can only be on a road */

static int canPlace(int item, int i, int j)
{
    int a, b, ci, cj, r = items[item].radius, d = deep(item);

    if (!inGrid(i - r, j - d) || !inGrid(i + r, j + d))
	return(0);
    if ((item != BRUSHROAD) && (abs(i) <= r + 1) && (abs(j) <= d + 1))
	return(0);
    if ((items[item].shape == GENERATORSHAPE) && (countItems(GENERATORSHAPE) >= MAXSHIELDS))
	return(0);
    if (countParts() + items[item].parts > MAXPARTS)
	return(0);
    if ((item == BRUSHROAD) && (countRoads() >= MAXROADCELLS))
	return(0);

    /* a small item takes the place of another one */
    for (b = -d; b <= d; b++)
	for (a = -r; a <= r; a++)
	    if (coveredBy(i + a, j + b, &ci, &cj) && ((d > 0) || (deep(cellAt(ci, cj)) > 0)))
		return(0);
    return(1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the file: the number of the sky, then one letter for each cell   */

static void defaultCity(void)
{
    int i, j;

    clearGrid();
    ownSkyNumber = SKYDAY;
    bossChoice = 0;
    clearScenario();
    ownName[0] = '\0';
    for (i = -10; i <= 10; i++)
	{
	setCell(i, 0, BRUSHROAD);
	setCell(0, i, BRUSHROAD);
	}
    for (j = -6; j <= 6; j += 4)
	for (i = -6; i <= 6; i += 4)
	    setCell(i, j, (abs(i) + abs(j) == 4) ? 10 : (abs(i) + abs(j) == 12) ? 8 : (i * j > 0) ? 7 : 6);
}

/* what is not in the font would be a hole in the text */

static int nameLetter(int c)
{
    return((c >= ' ') && (c < 127) && (c != '%'));
}

/* the city which is shown or played */

static int slotNow(void)
{
    return((tourSlot >= 0) ? tourSlot : ownSlot);
}

static void slotPath(char * path, int size, int slot)
{
    if (slot == 0)
	snprintf(path, size, "%s", cityFullPath);
    else
	snprintf(path, size, "%s%d", cityFullPath, slot + 1);
}

/* the first line has the number of the sky, then the name; the older files */
/* have no name                                                             */

static void readCityFile(FILE * f)
{
    char row[STORYLENGTH + 64];
    int i, j, k, n, number;

    if ((fgets(row, sizeof(row), f) == NULL) || (sscanf(row, "%d%n", &number, &n) != 1))
	return;
    clearGrid();
    /* the tens are the boss */
    bossChoice = ((number >= 0) && (number / 10 < NUMOWNBOSSES)) ? number / 10 : 0;
    number %= 10;
    ownSkyNumber = ((number >= 0) && (number < NUMSKIES)) ? number : SKYDAY;
    ownName[0] = '\0';
    while (row[n] == ' ')
	n++;
    for (i = 0; (i < NAMELENGTH) && nameLetter(row[n + i]); i++)
	ownName[i] = row[n + i];
    ownName[i] = '\0';
    for (j = -HALFGRID; (j <= HALFGRID) && (fgets(row, sizeof(row), f) != NULL); j++)
	for (i = 0; (i < GRIDSIZE) && (row[i] > ' '); i++)
	    for (k = 0; k < NUMITEMS; k++)
		if ((row[i] == items[k].letter) && canPlace(k, i - HALFGRID, j))
		    setCell(i - HALFGRID, j, k);

    /* the older files have no story */
    story[0] = '\0';
    if (fgets(row, sizeof(row), f) != NULL)
	for (i = 0; (i < STORYLENGTH) && nameLetter(row[i]); i++)
	    {
	    story[i] = row[i];
	    story[i + 1] = '\0';
	    }
    clearScenario();
    if (fgets(row, sizeof(row), f) != NULL)
	readScenario(row);
}

static signed char startCells[GRIDSIZE][GRIDSIZE];	/* those of a city which has no file */
static int isNew;

void loadOwnCity(void)
{
    FILE * f;
    char path[MAXPATH + 16];

    if (loaded)
	return;
    loaded = 1;
    isNew = 0;
    story[0] = '\0';
    defaultCity();
    slotPath(path, sizeof(path), slotNow());
    f = fopen(path, "r");
    if (f == NULL)
	{
	/* it is not written until the player changes something */
	memcpy(startCells, cells, sizeof(cells));
	isNew = 1;
	return;
	}
    readCityFile(f);
    fclose(f);
}

static void writeCityFile(FILE * f)
{
    int i, j;

    fprintf(f, "%d%s%s\n", ownSkyNumber + 10 * bossChoice, ownName[0] ? " " : "", ownName);
    for (j = -HALFGRID; j <= HALFGRID; j++)
	{
	for (i = -HALFGRID; i <= HALFGRID; i++)
	    putc((cellAt(i, j) == EMPTY) ? '.' : items[cellAt(i, j)].letter, f);
	putc('\n', f);
	}
    if (story[0] || hasScenario())
	fprintf(f, "%s\n", story);
    if (hasScenario())
	writeScenario(f);
}

static void saveOwnCity(void)
{
    char path[MAXPATH + 16];
    FILE * f;

    if (isNew && !ownName[0] && !story[0] && !hasScenario() && (ownSkyNumber == SKYDAY) && (bossChoice == 0) &&
	!memcmp(startCells, cells, sizeof(cells)))
	return;
    isNew = 0;

    slotPath(path, sizeof(path), ownSlot);
    f = fopen(path, "w");
    if (f == NULL)
	{
	showError("Could not save the city\n");
	return;
	}
    writeCityFile(f);
    fclose(f);
}

/* the name of the chosen city, or its number */

char * ownCityName(void)
{
    static char line[NAMELENGTH + 24];

    loadOwnCity();
    if (ownName[0])
	return(ownName);
    snprintf(line, sizeof(line), "%s %d", T(owncity), slotNow() + 1);
    return(line);
}

/* from the menu */

static int hasReceived(void)
{
    char path[MAXPATH + 16];
    FILE * f;

    slotPath(path, sizeof(path), OWNCITIES);
    f = fopen(path, "r");
    if (f != NULL)
	fclose(f);
    return(f != NULL);
}

void nextOwnCity(void)
{
    ownSlot = (ownSlot + 1) % (OWNCITIES + hasReceived());
    loaded = 0;
    saveSettings();
}

/* its number, or a word for the one which came by a link */

char * ownCityNumber(void)
{
    static char line[40];

    if (ownSlot < OWNCITIES)
	snprintf(line, sizeof(line), "%d/%d", ownSlot + 1, OWNCITIES);
    else
	snprintf(line, sizeof(line), "%s", T(received));
    return(line);
}

/* A city which a friend has sent has its own place after those of the */
/* player, until the next one: nothing is lost. The menu shows it.      */

void receiveCity(const char * path)
{
    FILE * f = fopen(path, "r");

    if (f == NULL)
	return;
    ownSlot = OWNCITIES;
    loaded = 1;
    isNew = 0;
    clearGrid();
    ownName[0] = story[0] = '\0';
    ownSkyNumber = bossChoice = 0;
    clearScenario();
    readCityFile(f);
    fclose(f);
    saveOwnCity();
    gameMode = GAMEOWN;
    showOptions = 1;
    saveSettings();
}

/* the browser has copied the link, see shareCity() in web.c */

void cityLinked(void)
{
    tell(T(linked));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* all the cities of the player, one after the other                */

/* the first one after this place where there is something to destroy, */
/* or -1                                                               */

int nextOfTour(int from)
{
    int kept = tourSlot, i, found = -1;
    char path[MAXPATH + 16];
    FILE * f;

    for (i = from + 1; (i < OWNCITIES) && (found < 0); i++)
	{
	tourSlot = i;
	loaded = 0;
	/* the player has never opened the other ones */
	slotPath(path, sizeof(path), i);
	f = fopen(path, "r");
	if (f == NULL)
	    continue;
	fclose(f);
	if (ownBuildings() > 0)
	    found = i;
	}
    tourSlot = kept;
    loaded = 0;
    return(found);
}

/* a game starts, or the demonstration */

void startTour(void)
{
    int before = tourSlot;

    tourSlot = -1;
    if (specialGame == GAMETOUR)
	tourSlot = nextOfTour(-1);
    if (tourSlot != before)
	loaded = 0;
}

/* the city is destroyed: returns 0 if it was the last one */

int leaveTourCity(void)
{
    int next = nextOfTour(tourSlot);

    if (next < 0)
	return(0);
    tourSlot = next;
    currentLevel = ownLevel();
    loadLevel(currentLevel);
    earnUpgrade();
    return(1);
}

int storyLength(void)
{
    loadOwnCity();
    return(strlen(story));
}

/* cut between the words; from is the first letter of the line, and the */
/* next one is returned                                                 */

static int storyLine(int from, char * line)
{
    int n = strlen(story + from), i;

    if (n > STORYWIDTH)
	{
	for (n = STORYWIDTH; (n > 0) && (story[from + n] != ' '); n--)
	    ;
	if (n == 0)
	    n = STORYWIDTH;
	}
    memcpy(line, story + from, n);
    line[n] = '\0';
    for (i = from + n; story[i] == ' '; i++)
	;
    return(i);
}

/* returns 0 if there is none: the name of the city is enough */

int showStory(void)
{
    char line[STORYWIDTH + 1];
    int i, at;

    if (!ownGame || (storyLength() == 0))
	return(0);
    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    showPanel(-4.6, 4.6, (scenarioRule() != NULL) ? -2.4 : -2, 2, lod);
    glColor3f(1, 0.9, 0.1);
    showTitle(1.3, ownCityName());
    glColor3f(1, 1, 1);
    for (i = at = 0; (i < STORYLINES) && story[at]; i++)
	{
	at = storyLine(at, line);
	showTitle(0.6 - 0.5 * i, line);
	}
    if (scenarioRule() != NULL)
	{
	glColor3f(1, 0.7, 0.1);
	showTitle(-2.05, scenarioRule());
	}
    glPopAttrib();
    return(1);
}

/* -1 if the player has not chosen it */

int ownBoss(void)
{
    return(ownBosses[bossChoice]);
}

/* the turrets and the generators of the player, instead of those of the */
/* game; returns 0 if there are none                                    */

int placeOwnDefenses(void)
{
    int i, j, n = 0;

    for (j = -HALFGRID; j <= HALFGRID; j++)
	for (i = -HALFGRID; i <= HALFGRID; i++)
	    if ((cellAt(i, j) != EMPTY) && (items[cellAt(i, j)].type == 1) &&
		((items[cellAt(i, j)].shape == TURRETSHAPE) || (items[cellAt(i, j)].shape == GENERATORSHAPE) ||
		 (items[cellAt(i, j)].shape == POWERSHAPE)))
		{
		buildDefense(i, j, items[cellAt(i, j)].shape);
		n += 1;
		}
    return(n);
}

int ownSky(void)
{
    return(ownSkyNumber);
}

/* its boss, which also gives the turrets and the bonus: no battleship, as */
/* there may be no sea                                                     */

int ownLevel(void)
{
    int n = ownBuildings(), level = (n < 25) ? 0 : (n < 50) ? 2 : (n < 90) ? 1 : 4;

    return((level < maxLevels) ? level : 0);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* building it                                                      */

static int addRoad(int n, float x, float z, int type)
{
    if (n >= MAXROADSONPLANE - 1)
	return(n);
    roadSystem[n].x = x;
    roadSystem[n].y = z;
    roadSystem[n].type = type;
    return(n + 1);
}

/* the roads and the scenery; the lists are empty */

/* does a bridge begin beside this cell? */

static int isBridgeEnd(int i, int j)
{
    int a = cellAt(i, j - 2), b = cellAt(i, j + 2);

    return(((a != EMPTY) && (items[a].shape == BRIDGESHAPE) && (items[a].type == 1)) ||
	   ((b != EMPTY) && (items[b].shape == BRIDGESHAPE) && (items[b].type == 1)));
}

void buildOwnCity(void)
{
    int i, j, n = 0, item, alongX, alongZ;

    loadOwnCity();
    roadSystem = (struct road *) calloc(3 * countRoads() + 1, sizeof(struct road));
    if (roadSystem == NULL)
	{
	showError("Could not allocate the roads of the city\n");
	return;
	}

    for (j = -HALFGRID; j <= HALFGRID; j++)
	for (i = -HALFGRID; i <= HALFGRID; i++)
	    {
	    item = cellAt(i, j);
	    if (item == EMPTY)
		continue;
	    if (item == BRUSHROAD)
		{
		alongX = isRoad(i - 1, j) || isRoad(i + 1, j);
		alongZ = isRoad(i, j - 1) || isRoad(i, j + 1) || isBridgeEnd(i, j);
		n = addRoad(n, i, j, (alongX && alongZ) ? 2 : alongZ ? 1 : 0);
		if (isRoad(i + 1, j))
		    n = addRoad(n, i + 0.5, j, 0);
		if (isRoad(i, j + 1))
		    n = addRoad(n, i, j + 0.5, 1);
		}
	    else if (item == BRUSHWATER)
		{
		addScenery(i - 0.25, j - 0.25, 2, 0);
		addScenery(i + 0.25, j - 0.25, 2, 0);
		addScenery(i - 0.25, j + 0.25, 2, 0);
		addScenery(i + 0.25, j + 0.25, 2, 0);
		}
	    else if (items[item].shape == BRIDGESHAPE)
		{
		addScenery(i, j - 0.45, 1, BRIDGESHAPE);
		addScenery(i, j + 0.45, 1, BRIDGESHAPE);
		}
	    else if (isExtra(item))
		{
		/* those of a game come later, see placeOwnDefenses() */
		if (editing)
		    {
		    addScenery(i, j, 1, items[item].shape);
		    buildingsToDestroy -= 1;
		    }
		}
	    else if (item == BRUSHTREE)
		addScenery(i, j, 0, (i * 7 + j * 3) & 1);
	    else
		addScenery(i, j, items[item].type, items[item].shape);
	    }
    roadSystem[n].type = NULLROAD;
}

/* after each change */

static void rebuild(void)
{
    struct tree * t;

    while (treelist->next != NULL)
	{
	t = treelist->next;
	treelist->next = t->next;
	free(t);
	}
    clearRoads();
    buildingsToDestroy = 0;
    buildOwnCity();
    isolateTrees();
}

static void place(void)
{
    if (cellAt(cursorI, cursorJ) == brush)
	return;
    if (!canPlace(brush, cursorI, cursorJ))
	{
	/* the mouse goes over many cells: only the keys say why */
	if (stroke == 0)
	    tell((countParts() + items[brush].parts > MAXPARTS) ? T(cityfull) : T(noroom));
	return;
	}
    setCell(cursorI, cursorJ, brush);
    rebuild();
}

static void erase(void)
{
    int i, j;

    if (!coveredBy(cursorI, cursorJ, &i, &j))
	return;
    setCell(i, j, EMPTY);
    rebuild();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* opening and closing                                              */

void openEditor(void)
{
    editing = 1;
    mode = PLAYMODE;
    showOptions = 0;
    setPlayConditions();
    cursorI = cursorJ = 0;
    cameraX = cameraZ = wantedX = wantedZ = 0;
    held = heldTime = stroke = wantsNew = messageTime = 0;
    keycontrol = 0;
    naming = telling = importing = undoCount = 0;
    isolateTrees();
}

static void closeEditor(void)
{
    saveOwnCity();
    editing = 0;
    keycontrol = 0;
    mode = DEMOMODE;
    setPlayConditions();
    showOptions = 1;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the keys                                                         */

static void moveCell(int bits)
{
    int i = cursorI + ((bits & KEY_RIGHT) != 0) - ((bits & KEY_LEFT) != 0);
    int j = cursorJ + ((bits & KEY_BACK) != 0) - ((bits & KEY_FORW) != 0);

    if (!inGrid(i, j))
	return;
    cursorI = i;
    cursorJ = j;
    wantedX = i;
    wantedZ = j;
}

static int arrowBit(int key)
{
    switch (key)
	{
	case GLUT_KEY_LEFT:	return(KEY_LEFT);
	case GLUT_KEY_RIGHT:	return(KEY_RIGHT);
	case GLUT_KEY_UP:	return(KEY_FORW);
	case GLUT_KEY_DOWN:	return(KEY_BACK);
	}
    return(0);
}

void editorArrow(int key)
{
    if (importing)
	{
	if ((key == GLUT_KEY_UP) && (fileLine > 0))
	    fileLine -= 1;
	if ((key == GLUT_KEY_DOWN) && (fileLine < fileCount - 1))
	    fileLine += 1;
	return;
	}
    held |= arrowBit(key);
    heldTime = 0;
    moveCell(arrowBit(key));
}

void editorRelease(int key)
{
    held &= ~arrowBit(key);
}

static void changeBrush(int change)
{
    brush = (brush + change + NUMITEMS) % NUMITEMS;
}

static void changeZoom(float change)
{
    zoom += change;
    zoom = (zoom < NEARVIEW) ? NEARVIEW : (zoom > FARVIEW) ? FARVIEW : zoom;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* sharing: a city is a small file, in the directory "cities" which is  */
/* next to the scores                                                   */

void besideScores(char * path, int size, const char * name)
{
    char * end;

    snprintf(path, size, "%s", cityFullPath);
    end = strrchr(path, '/');
    snprintf((end == NULL) ? path : end + 1, size - ((end == NULL) ? 0 : end + 1 - path), "%s", name);
}

static void shareDirectory(char * path, int size)
{
    besideScores(path, size, SHAREDIR);
#ifdef WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

static int compareFiles(const void * a, const void * b)
{
    return(strcmp(a, b));
}

static void listFiles(void)
{
    char path[MAXPATH + 16];
    struct dirent * entry;
    DIR * dir;
    int n;

    fileCount = fileLine = 0;
    shareDirectory(path, sizeof(path));
    dir = opendir(path);
    if (dir == NULL)
	return;
    while ((fileCount < MAXFILES) && ((entry = readdir(dir)) != NULL))
	{
	n = strlen(entry->d_name) - strlen(SHAREEND);
	if ((n < 1) || (n > FILELENGTH) || strcmp(entry->d_name + n, SHAREEND))
	    continue;
	memcpy(files[fileCount], entry->d_name, n);
	files[fileCount++][n] = '\0';
	}
    closedir(dir);
    qsort(files, fileCount, sizeof(files[0]), compareFiles);
}

/* the name of the file is the one of the city, without what a system refuses */

static void exportCity(void)
{
    static char said[120];
    char path[MAXPATH + 80], name[NAMELENGTH + 24];
    FILE * f;
    int i;

    snprintf(name, sizeof(name), "%s", ownCityName());
    for (i = 0; name[i] != '\0'; i++)
	if (!(((name[i] >= '0') && (name[i] <= '9')) || ((name[i] >= 'a') && (name[i] <= 'z')) || ((name[i] >= 'A') && (name[i] <= 'Z'))))
	    name[i] = '-';
    shareDirectory(path, MAXPATH + 16);
    snprintf(path + strlen(path), sizeof(path) - strlen(path), "/%s%s", name, SHAREEND);
    f = fopen(path, "w");
    if (f == NULL)
	{
	tell(T(noexport));
	return;
	}
    writeCityFile(f);
    fclose(f);
    snprintf(said, sizeof(said), "%s: %s/%s%s", T(exported), SHAREDIR, name, SHAREEND);
    tell(said);
#ifdef __EMSCRIPTEN__
    shareCity(path);
#endif
}

static void importCity(void)
{
    char path[MAXPATH + 80];
    FILE * f;
    int number;

    shareDirectory(path, MAXPATH + 16);
    snprintf(path + strlen(path), sizeof(path) - strlen(path), "/%s%s", files[fileLine], SHAREEND);
    f = fopen(path, "r");
    if ((f == NULL) || (fscanf(f, "%d", &number) != 1))
	{
	if (f != NULL)
	    fclose(f);
	tell(T(nocity));
	return;
	}
    rewind(f);
    rememberGrid();
    readCityFile(f);
    fclose(f);
    rebuild();
    loadSky(0);
    tell(T(imported));
}

static void importKey(int key)
{
    if ((key == 27) || (key == 'i'))
	importing = 0;
    else if ((key == 13) && (fileCount > 0))
	{
	importing = 0;
	importCity();
	}
}

static void nameKey(int key)
{
    int n = strlen(ownName);

    if ((key == 13) || (key == 27))
	naming = 0;
    else if ((key == 8) || (key == 127))
	ownName[(n > 0) ? n - 1 : 0] = '\0';
    else if (nameLetter(key) && (n < NAMELENGTH))
	{
	ownName[n] = key;
	ownName[n + 1] = '\0';
	}
}

static void storyKey(int key)
{
    int n = strlen(story);

    if ((key == 13) || (key == 27))
	telling = 0;
    else if ((key == 8) || (key == 127))
	story[(n > 0) ? n - 1 : 0] = '\0';
    else if (nameLetter(key) && (n < STORYLENGTH))
	{
	story[n] = key;
	story[n + 1] = '\0';
	}
}

static void undoChange(void)
{
    if (undoCount == 0)
	{
	tell(T(noundo));
	return;
	}
    undoNext = (undoNext + NUMUNDO - 1) % NUMUNDO;
    undoCount -= 1;
    memcpy(cells, undo[undoNext].cells, sizeof(cells));
    rebuild();
}

void editorKey(int key)
{
    int sure = wantsNew;

    if (naming)
	{
	nameKey(key);
	return;
	}
    if (telling)
	{
	storyKey(key);
	return;
	}
    if (importing)
	{
	importKey(key);
	return;
	}
    if ((key >= 'A') && (key <= 'Z'))
	key += 'a' - 'A';

    wantsNew = 0;
    switch (key)
	{
	case 27:	closeEditor();
			break;
	case 13:
	case ' ':
	case 'x':	rememberGrid();
			place();
			break;
	case 8:
	case 127:
	case 'z':	rememberGrid();
			erase();
			break;
	case '\t':
	case 'b':	changeBrush(1);
			break;
	case 'v':	changeBrush(-1);
			break;
	case '+':
	case '=':	changeZoom(-1.5);
			break;
	case '-':	changeZoom(1.5);
			break;
	case 's':	ownSkyNumber = (ownSkyNumber + 1) % NUMSKIES;
			loadSky(0);
			break;
	case 'u':	undoChange();
			break;
	case 'k':	bossChoice = (bossChoice + 1) % NUMOWNBOSSES;
			break;
	case 'o':	changeScenario(SCENARIOGOAL);
			break;
	case 'd':	changeScenario(SCENARIOTIME);
			break;
	case 'a':	changeScenario(SCENARIOARMY);
			break;
	case 'e':	exportCity();
			break;
	case 'i':	listFiles();
			importing = 1;
			messageTime = 0;
			break;
	case 'h':	telling = 1;
			messageTime = 0;
			break;
	case 'r':	naming = 1;
			messageTime = 0;
			break;
	case 'c':	saveOwnCity();
			nextOwnCity();
			loadOwnCity();
			undoCount = 0;
			rebuild();
			loadSky(0);
			break;
	case 'n':	if (sure)
			    {
			    messageTime = 0;
			    rememberGrid();
			    clearGrid();
			    rebuild();
			    }
			else
			    {
			    wantsNew = 1;
			    tell(T(surenew));
			    }
			break;
	}
}

/* one step: the camera follows the cursor of the keys */

void updateEditor(void)
{
    if (held)
	{
	heldTime += 1;
	if ((heldTime > HOLDDELAY) && (heldTime % 2))
	    moveCell(held);
	}
    if (messageTime > 0)
	messageTime -= 1;
    cameraX += 0.25 * (wantedX - cameraX);
    cameraZ += 0.25 * (wantedZ - cameraZ);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the mouse; the middle button moves the camera                    */

static int pointCell(int px, int py)
{
    float x, z;
    int i, j;

    if (!groundAt(px, py, &x, &z))
	return(0);
    i = floor(x + 0.5);
    j = floor(z + 0.5);
    if (!inGrid(i, j))
	return(0);
    cursorI = i;
    cursorJ = j;
    return(1);
}

static int firstLine(void)
{
    int first = brush - LISTLINES / 2;

    if (first > NUMITEMS - LISTLINES)
	first = NUMITEMS - LISTLINES;
    return((first < 0) ? 0 : first);
}

void editorButton(int button, int down, int px, int py)
{
    float x, y;
    int which;

    stroke = 0;
    if (!down || importing || telling)
	return;
    if (button == GLUT_LEFT_BUTTON)
	{
	textPlace(px, py, &x, &y);
	which = floor((LISTTOP + 0.3 - y) / LISTSTEP);
	if ((x < -3.35) && (which >= 0) && (which < LISTLINES))
	    {
	    brush = firstLine() + which;
	    return;
	    }
	}
    if ((button == 3) || (button == 4))
	changeBrush((button == 3) ? -1 : 1);
    else if (!pointCell(px, py))
	return;
    else if (button == GLUT_MIDDLE_BUTTON)
	{
	wantedX = cursorI;
	wantedZ = cursorJ;
	}
    else
	{
	stroke = (button == GLUT_LEFT_BUTTON) ? 1 : -1;
	rememberGrid();
	editorDrag(px, py);
	}
}

void editorDrag(int px, int py)
{
    int i, n, fromI = cursorI, fromJ = cursorJ, toI, toJ;

    if ((stroke == 0) || !pointCell(px, py))
	return;

    /* a fast mouse jumps over cells: they are filled too */
    toI = cursorI;
    toJ = cursorJ;
    n = (abs(toI - fromI) > abs(toJ - fromJ)) ? abs(toI - fromI) : abs(toJ - fromJ);
    for (i = (n > 0); i <= n; i++)
	{
	if (n > 0)
	    {
	    cursorI = fromI + (int) floor((float) (toI - fromI) * i / n + 0.5);
	    cursorJ = fromJ + (int) floor((float) (toJ - fromJ) * i / n + 0.5);
	    }
	if (stroke > 0)
	    place();
	else
	    erase();
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

float editorDistance(void)
{
    return(editing ? zoom : 0);
}

void centerEditor(void)
{
    if (editing)
	glTranslatef(-cameraX, 0, -cameraZ);
}

static void square(float x, float z, float r, float d, float y)
{
    glBegin(GL_LINE_LOOP);
	glVertex3f(x - r, y, z - d);
	glVertex3f(x + r, y, z - d);
	glVertex3f(x + r, y, z + d);
	glVertex3f(x - r, y, z + d);
    glEnd();
}

void drawEditor(void)
{
    float r = items[brush].radius + 0.5, d = deep(brush) + 0.5;
    int i;

    if (!editing)
	return;
    rememberCamera();

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_LIGHTING_BIT | GL_DEPTH_BUFFER_BIT);
    glShadeModel(GL_FLAT);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glLineWidth(1.01);
    glColor4f(1, 1, 1, 0.25);
    glBegin(GL_LINES);
    for (i = -HALFGRID; i <= HALFGRID + 1; i++)
	{
	glVertex3f(i - 0.5, PLANEY + 0.02, -HALFGRID - 0.5);
	glVertex3f(i - 0.5, PLANEY + 0.02, HALFGRID + 0.5);
	glVertex3f(-HALFGRID - 0.5, PLANEY + 0.02, i - 0.5);
	glVertex3f(HALFGRID + 0.5, PLANEY + 0.02, i - 0.5);
	}
    glEnd();

    /* where the monster arrives */
    glLineWidth(2.51);
    glColor4f(1, 0.6, 0.2, 0.9);
    square(0, 0, 1.5, 1.5, PLANEY + 0.03);

    if (canPlace(brush, cursorI, cursorJ))
	signColor(SIGNITEM);
    else
	signColor(SIGNFOE);
    square(cursorI, cursorJ, r, d, PLANEY + 0.04);
    square(cursorI, cursorJ, r, d, PLANEY + 0.6);
    glPopAttrib();
}

static int messageBlink(void)
{
    return(mainCounter % 20 < 10);
}

static void showImport(void)
{
    char line[80];
    int i, first = fileLine - FILELINES / 2;

    if (first > fileCount - FILELINES)
	first = fileCount - FILELINES;
    if (first < 0)
	first = 0;
    showPanel(-3.2, 4.4, -3.4, 3.2, lod);
    glColor3f(1, 1, 1);
    showSmall(-2.7, 2.6, T(importtitle));
    if (fileCount == 0)
	{
	showTitle(0.6, T(nofile));
	snprintf(line, sizeof(line), "%s/", SHAREDIR);
	showTitle(0, line);
	}
    for (i = first; (i < fileCount) && (i < first + FILELINES); i++)
	{
	if (i == fileLine)
	    glColor3f(1, 0.9, 0.1);
	else
	    glColor3f(1, 1, 1);
	showSmall(-2.7, 1.9 - 0.4 * (i - first), files[i]);
	}
    glColor3f(1, 1, 1);
    showSmall(-2.7, -3.2, T(importhelp));
}

void showEditor(void)
{
    char line[80];
    int i, which;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);

    showPanel(-6.7, -3.35, LISTTOP - LISTSTEP * LISTLINES + 0.05, LISTTOP + 0.95, lod);
    glColor3f(1, 0.9, 0.1);
    snprintf(line, sizeof(line), "%s: %d", T(buildings), buildingsToDestroy);
    showSmall(-6.5, LISTTOP + 0.5, line);
    for (i = 0; i < LISTLINES; i++)
	{
	which = firstLine() + i;
	if (which == brush)
	    glColor3f(1, 0.9, 0.1);
	else
	    glColor3f(1, 1, 1);
	showSmall(-6.5, LISTTOP - LISTSTEP * i, texts[items[which].name][language]);
	}

    glColor3f(1, 1, 1);
    if (naming)
	{
	snprintf(line, sizeof(line), "%s: %s%s", T(name), ownName, (messageBlink() ? "_" : ""));
	glColor3f(1, 0.9, 0.1);
	showTitle(4.4, line);
	glColor3f(1, 1, 1);
	}
    else
	{
	snprintf(line, sizeof(line), "%s  %s", ownCityNumber(), ownCityName());
	showTitle(4.4, line);
	}
    snprintf(line, sizeof(line), "%s: %d %%", T(usedroom), countParts() * 100 / MAXPARTS);
    showSmall(3.2, 4.4, line);
    snprintf(line, sizeof(line), "K-%s: %s", T(editboss), (ownBoss() < 0) ? T(automatic) : texts[TEXT_bossname + ownBoss()][language]);
    showSmall(3.2, 3.9, line);
    for (i = 0; i < NUMSCENARIO; i++)
	showSmall(3.2, 3.4 - 0.5 * i, scenarioText(i));
    showPanel(-6.7, 6.7, -5.15, -3.3, lod);
    glColor3f(1, 1, 1);
    showSmall(-6.5, -3.68, T(editorhelp));
    showSmall(-6.5, -4.09, T(editorhelp2));
    showSmall(-6.5, -4.5, T(editorhelp4));
    showSmall(-6.5, -4.91, T(editorhelp3));
    if (telling)
	{
	char text[STORYWIDTH + 1];
	int at;

	showPanel(-4.6, 4.6, -1.8, 2, lod);
	glColor3f(1, 0.9, 0.1);
	snprintf(line, sizeof(line), "%s (%d)%s", T(story), STORYLENGTH - (int) strlen(story), messageBlink() ? " _" : "");
	showTitle(1.3, line);
	glColor3f(1, 1, 1);
	for (i = at = 0; (i < STORYLINES) && story[at]; i++)
	    {
	    at = storyLine(at, text);
	    showTitle(0.6 - 0.5 * i, text);
	    }
	}
    if (importing)
	showImport();
    if (messageTime > 0)
	{
	glColor3f(1, 0.7, 0.1);
	showTitle(3.6, message);
	}
    glPopAttrib();
}
