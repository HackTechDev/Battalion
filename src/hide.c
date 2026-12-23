/*
 * hide.c
 * hide and seek, one of the modes of modes.c: the monster looks like one of
 * the buildings of a district, and has to eat the others without being seen.
 * The player of the army aims at the ground with the cursor of defend.c. The
 * monster is driven by the computer, or by a second player on the same screen
 */

#include "game.h"
#include "language.h"
#include <ctype.h>

#define DISTRICT    7.5	    /* radius of the ground */
#define HIDETIME    150	    /* seconds */
#define LIVES	    3	    /* shells to find the monster */
#define FEAST	    10	    /* buildings which let it win */
#define ROOM	    0.8	    /* between two buildings */
#define MOUTH	    1.5	    /* what it can reach */
#define BITETIME    100	    /* steps between two meals */
#define WALK	    0.045
#define FALLTIME    14	    /* steps before a shell lands */
#define SHELLRANGE  0.75
#define RELOAD	    50
#define PROBETIME   200
#define SHOWN	    20	    /* steps during which a monster which is hit is seen */
#define AWAY	    1000
#define VIEWHIDE    7

#define GRID	    40	    /* cells of the way to the next meal */
#define CELL	    (2 * DISTRICT / GRID)

static struct tree * disguise;		/* in the list of the scenery, at the place of the monster */
static float centerX, centerZ;		/* relative to the ground, as the shell */
static int spent, lives, atFirst, reload, probe, falling, seen, bite, hiderKeys, result;
static float shellX, shellZ;
static int thinking;			/* the computer */
static short far[GRID][GRID];		/* cells to go to the meal, 0 = it is not known */
static float goalX, goalZ;
static struct tree * prey;

int hiding(void)
{
    return((specialGame == GAMEHIDE) && (mode == PLAYMODE));
}

/* the second player is the monster */

static int humanHides(void)
{
    return(players != ONEPLAYER);
}

/* what must be neither drawn nor hurt */

int isDisguised(void)
{
    return(hiding() && (disguise != NULL) && (seen == 0) && !result);
}

int isDisguise(struct tree * t)
{
    return(hiding() && (t == disguise));
}

int hideEaten(void)
{
    return(atFirst - buildingsToDestroy);
}

int hideLives(void)
{
    return(lives);
}

static int ordinary(struct tree * t)
{
    return((t->type == 1) && t->intact && (t != disguise) && !isDefense(t) && !isBridge(t));
}

static float fromCenter(float x, float z)
{
    return(hypot(x - globalxshift - centerX, z - globalzshift - centerZ));
}

/* can the monster stand there? */

static int hasPlace(float x, float z)
{
    struct tree * t;

    if (fromCenter(x, z) > DISTRICT)
	return(0);
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t != disguise) && (t->intact || (t->type == 2)) && (hypot(t->x - x, t->z - z) < ((t->type == 1) ? (tallHeight(t) ? 1.1 : ROOM) : (t->type == 2) ? 1.6 : 0.5)))
	    return(0);
    return(1);
}

static struct tree * nearestMeal(float reach)
{
    struct tree * t, * best = NULL;
    float d;

    for (t = treelist->next; t != NULL; t = t->next)
	if (ordinary(t))
	    {
	    d = hypot(t->x, t->z);
	    if (d < reach)
		{
		reach = d;
		best = t;
		}
	    }
    return(best);
}

/* any building of the district, and a place beside it */

static int chooseMeal(void)
{
    struct tree * t;
    int count = 0, i, first;
    float a;

    prey = NULL;
    for (t = treelist->next; t != NULL; t = t->next)
	if (ordinary(t) && (fromCenter(t->x, t->z) < DISTRICT - 1) && (rand() % ++count == 0))
	    prey = t;
    if (prey == NULL)
	return(0);
    first = rand() % 16;
    for (i = 0; i < 16; i++)
	{
	a = (first + i) * TWOPI / 16;
	goalX = prey->x + 1.2 * sin(a) - globalxshift;
	goalZ = prey->z + 1.2 * cos(a) - globalzshift;
	if (hasPlace(goalX + globalxshift, goalZ + globalzshift))
	    return(1);
	}
    prey = NULL;
    return(0);
}

static void middleOf(int i, int j, float * x, float * z)
{
    *x = centerX + (i + 0.5) * CELL - DISTRICT + globalxshift;
    *z = centerZ + (j + 0.5) * CELL - DISTRICT + globalzshift;
}

static void cellOf(float x, float z, int * i, int * j)
{
    *i = (x - globalxshift - centerX + DISTRICT) / CELL;
    *j = (z - globalzshift - centerZ + DISTRICT) / CELL;
    *i = (*i < 0) ? 0 : (*i >= GRID) ? GRID - 1 : *i;
    *j = (*j < 0) ? 0 : (*j >= GRID) ? GRID - 1 : *j;
}

/* how far each cell is from the goal; returns 0 if the monster cannot go */

static int findWay(void)
{
    static short queue[GRID * GRID][2];
    static const int side[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int first = 0, last = 1, i, j, k, l, m;
    float x, z;

    memset(far, 0, sizeof(far));
    cellOf(goalX + globalxshift, goalZ + globalzshift, &i, &j);
    far[i][j] = 1;
    queue[0][0] = i;
    queue[0][1] = j;
    while (first < last)
	{
	i = queue[first][0];
	j = queue[first++][1];
	for (k = 0; k < 4; k++)
	    {
	    l = i + side[k][0];
	    m = j + side[k][1];
	    if ((l < 0) || (m < 0) || (l >= GRID) || (m >= GRID) || far[l][m])
		continue;
	    middleOf(l, m, &x, &z);
	    if (!hasPlace(x, z))
		continue;
	    far[l][m] = far[i][j] + 1;
	    queue[last][0] = l;
	    queue[last++][1] = m;
	    }
	}
    cellOf(0, 0, &i, &j);
    return(far[i][j] > 0);
}

/* towards the next cell, or the goal when it is near */

static void nextStep(float * x, float * z)
{
    int i, j, k, l, best, bi = 0, bj = 0;

    *x = goalX + globalxshift;
    *z = goalZ + globalzshift;
    cellOf(0, 0, &i, &j);
    best = far[i][j] ? far[i][j] : GRID * GRID;
    if (best <= 2)
	return;
    for (k = i - 1; k <= i + 1; k++)
	for (l = j - 1; l <= j + 1; l++)
	    if (((k == i) || (l == j)) && (k >= 0) && (l >= 0) && (k < GRID) && (l < GRID) && far[k][l] && (far[k][l] < best))
		{
		best = far[k][l];
		bi = k;
		bj = l;
		}
    if (best < GRID * GRID)
	middleOf(bi, bj, x, z);
}

/* the look of an ordinary house of the city, which is not too tall */

static void takeLook(struct tree * from)
{
    struct tree * t, * best = NULL;
    float d, nearest = AWAY;

    if ((from != NULL) && (tallHeight(from) == 0))
	best = from;
    for (t = treelist->next; (t != NULL) && (from == NULL); t = t->next)
	{
	d = hypot(t->x, t->z);
	if (ordinary(t) && (tallHeight(t) == 0) && (d < nearest))
	    {
	    nearest = d;
	    best = t;
	    }
	}
    if (best == NULL)
	return;
    disguise->treeshape = best->treeshape;
    disguise->number = best->number;
    disguise->floors = best->floors;
}

static void wearLook(void)
{
    disguise->x = isDisguised() ? 0 : AWAY;
    disguise->z = 0;
    disguise->intact = 1;
    disguise->wounds = disguise->opened = 0;
}

/* the city is loaded */

void planHide(void)
{
    struct tree * t, * u;
    int count, best = 0, before = buildingsToDestroy, i;

    disguise = prey = NULL;
    spent = reload = probe = falling = seen = hiderKeys = result = 0;
    lives = LIVES;
    bite = BITETIME;
    thinking = BITETIME;
    if (!hiding())
	return;

    /* the district is the one where the buildings are the closest */
    centerX = centerZ = 0;
    for (t = treelist->next; t != NULL; t = t->next)
	{
	if (!ordinary(t))
	    continue;
	count = 0;
	for (u = treelist->next; u != NULL; u = u->next)
	    count += ordinary(u) && (hypot(u->x - t->x, u->z - t->z) < DISTRICT - 1);
	if (count > best)
	    {
	    best = count;
	    centerX = t->x;
	    centerZ = t->z;
	    }
	}
    for (i = 0; (i < 50) && !chooseMeal(); i++)
	;
    if (prey != NULL)
	scrollWorld(goalX + globalxshift, goalZ + globalzshift);
    prey = NULL;

    addScenery(0, 0, 1, 1);
    buildingsToDestroy = before;
    disguise = treelist->next;
    takeLook(NULL);
    wearLook();
    atFirst = buildingsToDestroy;
}

/* the cursor starts in the middle */

void hideCursor(float * x, float * z)
{
    *x = centerX;
    *z = centerZ;
}

void keepInDistrict(float * x, float * z)
{
    float d = hypot(*x - centerX, *z - centerZ);

    if (d <= DISTRICT)
	return;
    *x = centerX + (*x - centerX) * DISTRICT / d;
    *z = centerZ + (*z - centerZ) * DISTRICT / d;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the army                                                         */

void hideFire(void)
{
    float x, z;

    if (result || (reload > 0) || falling)
	return;
    cursorPlace(&x, &z);
    shellX = x - globalxshift;
    shellZ = z - globalzshift;
    falling = FALLTIME;
    reload = RELOAD;
#ifdef SOUND
    doSoundAt(getFreeSource(), SLAG, AL_FALSE, x, 0, z);
#endif
}

/* how far is it from the cursor? */

void hideProbe(void)
{
    float x, z, d;

    if (result || (probe > 0))
	return;
    cursorPlace(&x, &z);
    d = hypot(x, z);
    probe = PROBETIME;
    announce((d < 2.5) ? T(probehot) : (d < 5.5) ? T(probewarm) : T(probecold));
#ifdef SOUND
    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
}

static void land(void)
{
    struct tree * t, * hit = NULL;
    float x = shellX + globalxshift, z = shellZ + globalzshift, d, nearest = SHELLRANGE;

    addBoom(x, PLANEY + 0.3, z, NULL);
    addBoom(x + 0.2, PLANEY + 0.6, z, NULL);
    smokeTank(x, PLANEY + 0.3, z, 1);
#ifdef SOUND
    doSoundAt(getFreeSource(), SLAG, AL_FALSE, x, 0, z);
#endif
    if (hypot(x, z) < SHELLRANGE)
	{
	lives -= 1;
	seen = SHOWN;
	announce(T(hidehit));
	/* it does not stay there */
	thinking = 0;
	return;
	}
    for (t = treelist->next; t != NULL; t = t->next)
	{
	d = hypot(t->x - x, t->z - z);
	if (ordinary(t) && (d < nearest))
	    {
	    nearest = d;
	    hit = t;
	    }
	}
    if (hit != NULL)
	{
	hitTree(hit, NULL, 20);
	announce(T(hidemiss));
	}
    if (hypot(x, z) < 3)
	thinking = 0;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the monster                                                      */

/* returns 0 if something is in the way */

static int walk(float dx, float dz)
{
    float d = hypot(dx, dz);

    if (d < 0.01)
	return(1);
    dx *= WALK / d;
    dz *= WALK / d;
    if (!hasPlace(dx, dz))
	return(0);
    scrollWorld(dx, dz);
    return(1);
}

static void eat(void)
{
    struct tree * meal = nearestMeal(MOUTH);

    if ((meal == NULL) || (bite > 0))
	return;
    bite = BITETIME;
    takeLook(meal);
    hitTree(meal, &Googelon, 20);
}

/* the keys of the second player, on the left of the keyboard */

void setHider(int keys)
{
    recordCall(CALLHIDER, keys, 0, 0);
    hiderKeys = keys;
}

int hideKey(int key, int down)
{
    static const struct { int key, bit; } keys[] = {
	{'t', KEY_FORW}, {'g', KEY_BACK}, {'f', KEY_LEFT}, {'h', KEY_RIGHT}, {'x', KEY_FIRE}};
    int i, now;

    if (!hiding() || !humanHides())
	return(0);
    for (i = 0; i < 5; i++)
	if (keys[i].key == tolower(key))
	    {
	    now = down ? hiderKeys | keys[i].bit : hiderKeys & ~keys[i].bit;
	    if (now != hiderKeys)
		setHider(now);
	    return(1);
	    }
    return(0);
}

static void drivePlayer(void)
{
    float x = ((hiderKeys & KEY_RIGHT) != 0) - ((hiderKeys & KEY_LEFT) != 0);
    float z = ((hiderKeys & KEY_BACK) != 0) - ((hiderKeys & KEY_FORW) != 0);
    float a = 0.1 * yrot * DEG_TO_RAD, dx = x * cos(a) - z * sin(a), dz = x * sin(a) + z * cos(a);

    /* it slides along what it meets */
    if (!walk(dx, dz) && !walk(dx, 0))
	walk(0, dz);
    if (hiderKeys & KEY_FIRE)
	eat();
}

/* it goes to a building, waits, eats it, and goes away */

static void driveComputer(void)
{
    static const int patience[MAXDIFFICULTY + 1] = {170, 120, 70};
    static int stuck;
    float x, z, dx, dz;

    if (prey == NULL)
	{
	if (--thinking > 0)
	    return;
	/* the shells do not land where the enemy does not look */
	cursorPlace(&x, &z);
	if (chooseMeal() && (hypot(goalX - x + globalxshift, goalZ - z + globalzshift) < 2))
	    chooseMeal();
	if ((prey != NULL) && !findWay())
	    prey = NULL;
	stuck = 0;
	thinking = prey ? patience[difficulty] + rand() % 60 : 1;
	return;
	}
    if (!prey->intact)
	{
	prey = NULL;
	return;
	}
    dx = goalX + globalxshift;
    dz = goalZ + globalzshift;
    if (hypot(dx, dz) > 2 * WALK)
	{
	nextStep(&dx, &dz);
	if (!walk(dx, dz) && !walk(dx, 0) && !walk(0, dz) && (++stuck > 10))
	    prey = NULL;
	return;
	}
    if (--thinking > 0)
	return;
    eat();
    if (!bite || (nearestMeal(MOUTH) == NULL))
	prey = NULL;
    if (bite == BITETIME)
	{
	prey = NULL;
	thinking = 25;
	}
}

/* one step, before doUpdate(); returns 1 if the monster is found, -1 when */
/* the city is lost                                                         */

int updateHide(void)
{
    if (!hiding() || (disguise == NULL))
	return(0);
    if (result)
	return(result);
    spent += 1;
    if (reload > 0)
	reload -= 1;
    if (probe > 0)
	probe -= 1;
    if (seen > 0)
	seen -= 1;
    if (bite > 0)
	bite -= 1;
    if (falling && (--falling == 0))
	land();
    if (humanHides())
	drivePlayer();
    else
	driveComputer();
    wearLook();
    Googelon.energyRemaining = (float) maxEnergy() * lives / LIVES;

    if ((lives <= 0) || (spent * STEPTIME / 1000 >= HIDETIME))
	result = 1;
    else if (hideEaten() >= FEAST)
	result = -1;
    if (result)
	wearLook();
    if (lives <= 0)
	Googelon.energyRemaining = 1;
    return(result);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

float hideDistance(void)
{
    return(VIEWHIDE);
}

/* the middle of the image, in local coordinates */

void hideCenter(float * x, float * z)
{
    *x = centerX + globalxshift;
    *z = centerZ + globalzshift;
}

static void circle(float x, float z, float r, int points)
{
    int i;

    glBegin(GL_LINE_LOOP);
    for (i = 0; i < points; i++)
	glVertex3f(x + r * sin(i * TWOPI / points), PLANEY + 0.04, z + r * cos(i * TWOPI / points));
    glEnd();
}

void drawHide(float still)
{
    float x, z, y;

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_LIGHTING_BIT);
    glShadeModel(GL_FLAT);
    glLineWidth(2.51);
    glColor3f(1, 1, 1);
    circle(centerX + globalxshift + scrollX, centerZ + globalzshift + scrollZ, DISTRICT + 0.6, 80);

    cursorPlace(&x, &z);
    x += scrollX;
    z += scrollZ;
    signColor((reload || falling) ? SIGNFOE : SIGNITEM);
    circle(x, z, SHELLRANGE, 32);
    glBegin(GL_LINES);
	glVertex3f(x - 0.3, PLANEY + 0.04, z);
	glVertex3f(x + 0.3, PLANEY + 0.04, z);
	glVertex3f(x, PLANEY + 0.04, z - 0.3);
	glVertex3f(x, PLANEY + 0.04, z + 0.3);
	glVertex3f(x, PLANEY + 0.04, z);
	glVertex3f(x, PLANEY + 1.4, z);
    glEnd();
    if (falling)
	{
	x = shellX + globalxshift + scrollX;
	z = shellZ + globalzshift + scrollZ;
	y = PLANEY + 0.8 * (falling - still);
	glLineWidth(6);
	glBegin(GL_LINES);
	    glColor3f(1, 0.9, 0.3);
	    glVertex3f(x, y, z);
	    glColor3f(1, 0.3, 0);
	    glVertex3f(x, y + 0.7, z);
	glEnd();
	}
    glPopAttrib();
}

void showHide(void)
{
    char line[60];

    showPanel(-6.7, -1.9, -1.0, 2.6, lod);
    glColor3f(1, 0.9, 0.1);
    snprintf(line, sizeof(line), "%s: %d/%d", T(hidefound), LIVES - lives, LIVES);
    showSmall(-6.5, 2.15, line);
    snprintf(line, sizeof(line), "%s: %d/%d", T(hideeaten), hideEaten(), FEAST);
    showSmall(-6.5, 1.7, line);
    snprintf(line, sizeof(line), "%s: %d s", T(hidetime), HIDETIME - spent * STEPTIME / 1000);
    showSmall(-6.5, 1.25, line);
    if (reload)
	glColor3f(0.55, 0.55, 0.55);
    else
	glColor3f(1, 1, 1);
    showSmall(-6.5, 0.7, T(hideshell));
    if (probe)
	{
	glColor3f(0.55, 0.55, 0.55);
	snprintf(line, sizeof(line), "%s (%d)", T(hideprobe), 1 + probe * STEPTIME / 1000);
	}
    else
	{
	glColor3f(1, 1, 1);
	snprintf(line, sizeof(line), "%s", T(hideprobe));
	}
    showSmall(-6.5, 0.25, line);
    if (humanHides())
	{
	glColor3f(0.6, 0.9, 1);
	showSmall(-6.5, -0.3, T(hidekeys));
	showSmall(-6.5, -0.7, bite ? T(hidefull) : T(hidehungry));
	}
    glColor3f(1, 1, 1);
}

char * hideResult(void)
{
    static char line[80];

    snprintf(line, sizeof(line), "%s", (lives <= 0) ? T(hidewon) : (result > 0) ? T(hideheld) : T(hidelost));
    return(line);
}
