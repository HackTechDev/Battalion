/*
 * crane.c
 * in survival mode, the cranes raise again the buildings which the monster
 * has destroyed, if it lets them work. A crane is a building of shape
 * CRANESHAPE which nobody has to destroy; it becomes the building in the end.
 * There are some too in a city of the campaign which has already been razed
 */

#include "game.h"
#include "language.h"

#define RUINS	    80
#define SITES	    2	    /* cranes at the same time; one more from the wave 6 */
#define REBUILT	    5	    /* those of a city which was razed once */
#define ALLSITES    (SITES + 1 + REBUILT)
#define LATER	    250	    /* steps between the end of two of them */
#define COOLRUIN    400	    /* steps before a ruin is built again */
#define EVERY	    225	    /* between two cranes */
#define WORKTIME    550
#define FARAWAY	    4	    /* no crane comes so near the monster */
#define TOONEAR	    1.8	    /* nobody works with the monster there */

static struct
    {
    float x, z;		    /* relative to the ground */
    int shape;
    int age;		    /* 0 = free */
    } ruins[RUINS];

static struct
    {
    struct tree * tree;	    /* NULL = free */
    int shape, work;
    } sites[ALLSITES];

static int nextCrane, told, again;

/* when a city is loaded */

void resetCranes(void)
{
    memset(ruins, 0, sizeof(ruins));
    memset(sites, 0, sizeof(sites));
    nextCrane = EVERY;
    told = again = 0;
}

/* a city which has given a medal has not forgotten: it is being built again,
   and better defended. After the buildings and the defenses */

int cityRemembers(int city)
{
    return((mode == PLAYMODE) && !dailyGame && !ownGame && !challengeGame && !specialGame && !arenaGame && !defendGame && !survivalGame &&
	   !editing && (city < MAXMEDALS) && (medals[city] != NOMEDAL));
}

void rebuildCity(int city)
{
    struct tree * t;
    int i = 0, n = 0;

    if (!cityRemembers(city))
	return;
    again = 1;
    for (t = treelist->next; (t != NULL) && (i < REBUILT); t = t->next)
	if ((t->type == 1) && t->intact && !isDefense(t) && !isBridge(t) && (t->treeshape != BASESHAPE) && (t->treeshape != 3) &&
	    ((t->treeshape < 31) || (t->treeshape > 33)) && (hypot(t->x, t->z) > 3) && (hypot(t->x, t->z) < 14) && (++n % 4 == 0))
	    {
	    sites[SITES + 1 + i].tree = t;
	    sites[SITES + 1 + i].shape = t->treeshape;
	    sites[SITES + 1 + i].work = WORKTIME / 2 - LATER * i;
	    t->treeshape = CRANESHAPE;
	    t->floors = 0;
	    t->height = buildingHeight(1, CRANESHAPE);
	    buildingsToDestroy -= 1;
	    i += 1;
	    }
    announce(T(remembers));
}

int craneCount(void)
{
    int i, n = 0;

    for (i = 0; i < ALLSITES; i++)
	n += (sites[i].tree != NULL);
    return(n);
}

/* a building has just been destroyed */

void rememberRuin(struct tree * t)
{
    int i, old = 0;

    if (!survivalGame || (mode != PLAYMODE) || (t->type != 1) || (t->treeshape == 3) || (t->treeshape == 33) ||
	(t->treeshape == BASESHAPE) || isDefense(t) || isBridge(t))
	return;
    for (i = 0; (i < RUINS) && ruins[i].age; i++)
	if (ruins[i].age > ruins[old].age)
	    old = i;
    if (i == RUINS)
	i = old;
    ruins[i].x = t->x - globalxshift;
    ruins[i].z = t->z - globalzshift;
    ruins[i].shape = t->treeshape;
    ruins[i].age = 1;
}

/* its tree is about to be freed */

void craneFalls(struct tree * t)
{
    int i;

    for (i = 0; i < ALLSITES; i++)
	if (sites[i].tree == t)
	    {
	    sites[i].tree = NULL;
	    announce(T(cranedown));
	    }
}

static int isFree(float x, float z)
{
    struct tree * t;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((fabs(t->x - x) < 0.45) && (fabs(t->z - z) < 0.45))
	    return(0);
    return(1);
}

static int addCrane(int site)
{
    int i, best = -1, before = buildingsToDestroy;
    float x, z, d, far = 1000;

    /* the nearest ruin, but not beside the monster: it can be seen */
    for (i = 0; i < RUINS; i++)
	{
	x = ruins[i].x + globalxshift;
	z = ruins[i].z + globalzshift;
	d = hypot(x, z);
	if ((ruins[i].age > COOLRUIN) && (d > FARAWAY) && (d < far) && isFree(x, z))
	    {
	    far = d;
	    best = i;
	    }
	}
    if (best < 0)
	return(0);
    addScenery(ruins[best].x + globalxshift, ruins[best].z + globalzshift, 1, CRANESHAPE);
    buildingsToDestroy = before;
    sites[site].tree = treelist->next;
    sites[site].shape = ruins[best].shape;
    sites[site].work = 0;
    ruins[best].age = 0;
    if (!told)
	announce(T(crane));
    told = 1;
    return(1);
}

void updateCranes(void)
{
    struct tree * t;
    int i;

    if ((!survivalGame && !again) || (mode != PLAYMODE) || Googelon.monsterIsDead)
	return;

    for (i = 0; i < RUINS; i++)
	if (ruins[i].age)
	    ruins[i].age += 1;

    if (survivalGame && (nextCrane > 0) && (--nextCrane == 0))
	{
	for (i = 0; (i < SITES + (wave > 5)) && (sites[i].tree != NULL); i++)
	    ;
	if ((buildingsToDestroy > 0) && (i < SITES + (wave > 5)))
	    addCrane(i);
	nextCrane = EVERY;
	}

    for (i = 0; i < ALLSITES; i++)
	{
	t = sites[i].tree;
	if ((t == NULL) || !t->intact || (hypot(t->x, t->z) < TOONEAR))
	    continue;
	sites[i].work += 1;
	if ((sites[i].work < WORKTIME) || (buildingsToDestroy <= 0))
	    continue;
	/* the crane goes away */
	t->treeshape = sites[i].shape;
	t->floors = chooseFloors(t->treeshape, t->x - globalxshift, t->z - globalzshift);
	t->height = buildingHeight(1, t->treeshape) + floorsHeight(t);
	t->wounds = 0;
	buildingsToDestroy += 1;
	sites[i].tree = NULL;
	announce(T(rebuilt));
	}
}

static float workOf(float x, float z)
{
    int i;

    for (i = 0; i < ALLSITES; i++)
	if ((sites[i].tree != NULL) && (fabs(sites[i].tree->x - x) < 0.2) && (fabs(sites[i].tree->z - z) < 0.2))
	    return((sites[i].work < 0) ? 0 : (sites[i].work > WORKTIME) ? 1 : (float) sites[i].work / WORKTIME);
    return(0);
}

/* the crane turns and lifts a beam; the walls grow under it */

void drawCrane(float x, float z, int counter)
{
    static float yellow[4] = {0.95, 0.7, 0.1, 1}, dark[4] = {0.2, 0.2, 0.22, 1}, wall[4] = {0.6, 0.58, 0.54, 1}, steel[4] = {0.6, 0.25, 0.15, 1};
    float part = workOf(x, z), top = 0.1 + 0.9 * part, hook = 0.4 + 0.35 * sin(counter * 0.06);
    int i;

    /* floors, and pillars which wait for the next one */
    for (i = 0; i * 0.25 < top; i++)
	makercube(-0.08, 0.02 + 0.25 * i, 0, 0.24, 0.02, 0.24, wall);
    for (i = 0; i < 4; i++)
	makercube(-0.08 + ((i & 1) ? 0.2 : -0.2), top / 2 + 0.06, (i & 2) ? 0.2 : -0.2, 0.025, top / 2 + 0.06, 0.025, steel);
    makercube(-0.08, top / 2, -0.21, 0.22, top / 2, 0.01, wall);

    makercube(0.33, 0.05, 0, 0.13, 0.05, 0.13, dark);
    makercube(0.33, 0.85, 0, 0.04, 0.8, 0.04, yellow);
    for (i = 1; i < 8; i++)
	makercube(0.33, 0.2 * i, 0, 0.045, 0.012, 0.045, dark);
    glPushMatrix();
    glTranslatef(0.33, 1.7, 0);
    glRotatef(-90 + 50 * sin(counter * 0.025), 0, 1, 0);
    makercube(0, 0, 0.28, 0.035, 0.035, 0.6, yellow);
    makercube(0, -0.02, -0.38, 0.08, 0.08, 0.08, dark);
    makercube(0, -0.1, 0.06, 0.05, 0.07, 0.06, dark);
    makercube(0, 0.17, 0, 0.02, 0.15, 0.02, yellow);
    makercube(0, -hook / 2, 0.7, 0.006, hook / 2, 0.006, dark);
    makercube(0, -hook, 0.7, 0.13, 0.02, 0.02, steel);
    glPopMatrix();
}
