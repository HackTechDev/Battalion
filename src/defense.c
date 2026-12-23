/*
 * defense.c
 * the fixed defenses of the cities: turrets which fire at the monsters, and
 * generators whose shield protects the buildings around until they fall
 */

#include "game.h"
#include "language.h"

#define MAXGENERATORS	2
#define SHIELDRADIUS	3.5
#define DEFENSEROOM	0.9	    /* around a turret or a generator */
#define TURRETSPACE	5	    /* between two of them */
#define TURRETRANGE	6
#define TURRETNEAR	0.8	    /* it cannot fire at what is under it */
#define TURRETTIME	50	    /* steps between two shots */
#define FLASHTIME	8
#define TELLTIME	150	    /* between two announcements */

/* for each city; nothing in the first one, where the game is learnt */
static const struct { int turrets, generators; } defenses[] = {
    {0, 0}, {2, 1}, {3, 1}, {3, 2}, {4, 2}, {3, 1}, {4, 2}, {6, 2}, {4, 2}, {5, 2}, {6, 2}, {5, 2}, {6, 2}, {4, 1}, {7, 2}};
#define NUMDEFENSES ((int) (sizeof(defenses) / sizeof(defenses[0])))

/* the places are relative to the ground */
static struct
    {
    struct tree * tree;	    /* NULL = destroyed, or none */
    float x, z;		    /* middle of what it protects */
    int flash;
    } generators[MAXGENERATORS];

static int tellTime;

static int is(struct tree * t, int shape)
{
    return((t->type == 1) && (t->treeshape == shape));
}

/* these buildings do not have to be destroyed */

int isDefense(struct tree * t)
{
    return(is(t, TURRETSHAPE) || is(t, GENERATORSHAPE) || is(t, RADARSHAPE) || is(t, CRANESHAPE) || is(t, SITESHAPE) || is(t, DAMSHAPE) || is(t, TOWERSHAPE) || isMonument(t) || isPowerPlant(t));
}

static int counts(struct tree * t)
{
    return((t->type == 1) && t->intact && (t->treeshape != 33) && (t->treeshape != BASESHAPE) &&
	   !isBridge(t) && !isDefense(t));
}

static int buildingsNear(float x, float z, float range)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	n += counts(t) && (hypot(t->x - x, t->z - z) < range);
    return(n);
}

/* no other defense near, nor the place where the monster starts */

static int isAlone(float x, float z)
{
    struct tree * t;

    if (hypot(x, z) < 4)
	return(0);
    for (t = treelist->next; t != NULL; t = t->next)
	if (isDefense(t) && (hypot(t->x - x, t->z - z) < TURRETSPACE))
	    return(0);
    return(1);
}

static struct tree * build(float x, float z, int shape)
{
    int before = buildingsToDestroy;

    addScenery(x, z, 1, shape);
    buildingsToDestroy = before;
    return(treelist->next);
}

/* the shield covers the place where the buildings are the most numerous, */
/* and the generator is outside, on the side of the monster if possible   */

static void addGenerator(int i)
{
    struct tree * t, * middle = NULL;
    int n, best = 3, j, other;
    float a, start;

    for (t = treelist->next; t != NULL; t = t->next)
	{
	if (!counts(t) || (hypot(t->x, t->z) < SHIELDRADIUS + 1.5))
	    continue;
	for (other = 0; other < i; other++)
	    if ((generators[other].tree != NULL) &&
		(hypot(t->x - generators[other].x, t->z - generators[other].z) < 2.5 * SHIELDRADIUS))
		break;
	if (other < i)
	    continue;
	n = buildingsNear(t->x, t->z, SHIELDRADIUS);
	if (n > best)
	    {
	    best = n;
	    middle = t;
	    }
	}
    if (middle == NULL)
	return;

    start = atan2(-middle->x, -middle->z);
    for (j = 0; j < 48; j++)
	{
	a = start + ((j % 2) ? 1 : -1) * ((j % 24 + 1) / 2) * TWOPI / 24;
	if (freePlace(middle->x + (SHIELDRADIUS + 1 + j / 24) * sin(a),
		      middle->z + (SHIELDRADIUS + 1 + j / 24) * cos(a), DEFENSEROOM))
	    {
	    generators[i].x = middle->x;
	    generators[i].z = middle->z;
	    generators[i].tree = build(middle->x + (SHIELDRADIUS + 1 + j / 24) * sin(a),
				       middle->z + (SHIELDRADIUS + 1 + j / 24) * cos(a), GENERATORSHAPE);
	    return;
	    }
	}
}

static void addTurret(int i)
{
    float r, a, x, z;
    int j;

    for (r = 5; r < 20; r += 0.5)
	for (j = 0; j < 24; j++)
	    {
	    a = (j * 7 + i * 5) * TWOPI / 24;
	    x = r * sin(a);
	    z = r * cos(a);
	    if (freePlace(x, z, DEFENSEROOM) && isAlone(x, z) && (buildingsNear(x, z, 3) > 2))
		{
		build(x, z, TURRETSHAPE);
		return;
		}
	    }
}

/* one more, placed by the player */

void buildTurret(float x, float z)
{
    build(x, z, TURRETSHAPE);
}

/* in the city of the player: the generator is in the middle of its shield */

void buildDefense(float x, float z, int shape)
{
    int i;

    if (shape != GENERATORSHAPE)
	{
	build(x, z, shape);
	return;
	}
    for (i = 0; i < MAXGENERATORS; i++)
	if (generators[i].tree == NULL)
	    {
	    generators[i].x = x;
	    generators[i].z = z;
	    generators[i].tree = build(x, z, shape);
	    return;
	    }
}

/* at the beginning of a city, always in the same places */

#define MORETURRETS 2	    /* in a city which remembers, see crane.c */

void placeDefenses(int city)
{
    int i;

    memset(generators, 0, sizeof(generators));
    tellTime = 0;
    if ((mode != PLAYMODE) || challengeGame || editing || arenaGame || (specialGame && withoutArmy()))
	return;
    if (ownGame && placeOwnDefenses())
	return;
    if (city >= NUMDEFENSES)
	city = NUMDEFENSES - 1;

    for (i = 0; i < defenses[city].generators; i++)
	addGenerator(i);
    for (i = 0; i < defenses[city].turrets + (cityRemembers(city) ? MORETURRETS : 0); i++)
	addTurret(i);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static int shieldOver(struct tree * t)
{
    int i;

    if (!counts(t))
	return(-1);
    for (i = 0; i < MAXGENERATORS; i++)
	if ((generators[i].tree != NULL) && (hypot(t->x - globalxshift - generators[i].x,
						   t->z - globalzshift - generators[i].z) < SHIELDRADIUS))
	    return(i);
    return(-1);
}

int isShielded(struct tree * t)
{
    return(shieldOver(t) >= 0);
}

/* a weapon hits a tree or a building: returns 1 if the shield stops it */

int shieldStops(struct tree * t, struct monsterInfo * m)
{
    int i = shieldOver(t);

    if (i < 0)
	return(0);
    if (generators[i].flash == 0)
	generators[i].flash = FLASHTIME;
    if ((m == &Googelon) && (tellTime == 0))
	{
	announce(T(shielded));
	tellTime = TELLTIME;
	}
    return(1);
}

/* its tree is about to be freed */

void defenseFalls(struct tree * t)
{
    int i;

    radarFalls(t);
    craneFalls(t);
    siteFalls(t);
    towerFalls(t);
    plantFalls(t);
    for (i = 0; i < MAXGENERATORS; i++)
	if (generators[i].tree == t)
	    {
	    generators[i].tree = NULL;
	    announce(T(shielddown));
	    }
}

static void fireTurret(struct tree * t)
{
    struct targetInfo * target;
    struct monsterInfo * m = NULL;
    float d = hypot(t->x, t->z), x = 0, z = 0, r, y;

    if (!Googelon.monsterIsDead && !isHidden(&Googelon) && !inMist(&Googelon))
	m = &Googelon;
    else
	d = TURRETRANGE;
    for (target = targets->next; target != NULL; target = target->next)
	if (!target->monster.monsterIsDead && !isHidden(&target->monster) &&
	    ((r = hypot(target->x - t->x, target->z - t->z)) < d))
	    {
	    d = r;
	    m = &target->monster;
	    x = target->x;
	    z = target->z;
	    }
    if ((m == NULL) || (d >= TURRETRANGE) || (d < TURRETNEAR))
	return;

    /* from the end of its guns */
    r = 0.4 / d;
    y = PLANEY + 0.6;
    addProjectile(t->x + (x - t->x) * r, y, t->z + (z - t->z) * r, PROJROCKET, (x - t->x) / 15,
		  ((m->height + m->bottom) * 0.5 - y) / 15, (z - t->z) / 15, accuracy * lightAccuracy(), NULL);
    /* heavy shells: the resistance of the monsters does not help much */
    projectFlight->next->strong = 1;
#ifdef SOUND
    doSoundAt(getFreeSource(), TANKFIRE, AL_FALSE, t->x, 0, t->z);
#endif
}

void updateDefenses(void)
{
    struct tree * t;
    int i;

    if (tellTime > 0)
	tellTime -= 1;
    for (i = 0; i < MAXGENERATORS; i++)
	if (generators[i].flash > 0)
	    generators[i].flash -= 1;

    if (mode != PLAYMODE)
	return;
    for (t = treelist->next, i = 0; t != NULL; t = t->next)
	if (is(t, TURRETSHAPE) && t->intact && hasPower(t->x, t->z) && ((mainCounter + 17 * i++) % TURRETTIME == 0))
	    fireTurret(t);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static float concrete[4] = {0.58, 0.58, 0.55, 1}, steel[4] = {0.3, 0.34, 0.38, 1};
static float dark[4] = {0.12, 0.12, 0.14, 1};

/* two guns which follow the player; x, z: its place; down: without power */

void drawTurret(float x, float z, int down)
{
    makercube(0, 0.06, 0, 0.34, 0.06, 0.34, concrete);
    makercube(0, 0.27, 0, 0.2, 0.16, 0.2, concrete);

    glPushMatrix();
    glTranslatef(0, 0.55, 0);
    glRotatef(down ? 30 : atan2(-x, -z) * 180 / PI, 0, 1, 0);
    if (down)
	glRotatef(25, 1, 0, 0);
    makercube(0, 0, 0, 0.24, 0.12, 0.22, steel);
    makercube(0, 0.02, 0.23, 0.12, 0.03, 0.01, dark);
    makercube(-0.13, 0.02, 0.4, 0.035, 0.035, 0.2, dark);
    makercube(0.13, 0.02, 0.4, 0.035, 0.035, 0.2, dark);
    glPopMatrix();
}

/* a coil whose rings go up */

void drawGenerator(int counter)
{
    static float glow[4] = {0.3, 0.9, 1, 1};
    int i;

    makercube(0, 0.07, 0, 0.36, 0.07, 0.36, concrete);
    makercube(0, 0.45, 0, 0.09, 0.34, 0.09, steel);
    for (i = 0; i < 4; i++)
	makercube((i % 2) ? 0.27 : -0.27, 0.22, (i < 2) ? 0.27 : -0.27, 0.05, 0.15, 0.05, steel);
    for (i = 0; i < 3; i++)
	makercube(0, 0.22 + fmod(i * 0.18 + counter * 0.008, 0.54), 0, 0.16, 0.02, 0.16, glow);
    makercube(0, 0.86, 0, 0.13, 0.07, 0.13, glow);
}

static void drawDome(int i, float now)
{
    float x = generators[i].x + globalxshift + scrollX, z = generators[i].z + globalzshift + scrollZ;
    float light = generators[i].flash * 0.06 * flashLight(), up, a, r, y;
    struct tree * t = generators[i].tree;
    int row, j, k;

    glPushMatrix();
    glTranslatef(x, PLANEY, z);
    for (row = 0; row < 5; row++)
	{
	glBegin(GL_QUAD_STRIP);
	for (j = 0; j <= 24; j++)
	    for (k = 1; k >= 0; k--)
		{
		up = (row + k) * PI / 10;
		a = j * TWOPI / 24;
		r = SHIELDRADIUS * cos(up);
		y = 0.6 * SHIELDRADIUS * sin(up);
		glColor4f(0.3, 0.8, 1, 0.16 - 0.02 * row + light);
		glVertex3f(r * sin(a), y, r * cos(a));
		}
	glEnd();
	}

    /* its foot, and a wave which goes up */
    for (k = 0; k < 2; k++)
	{
	up = k ? fmod((mainCounter + now) * 0.01, 1) * PI / 2 : 0;
	glColor4f(0.6, 0.95, 1, k ? 0.5 * cos(up) : 0.8);
	glBegin(GL_LINE_LOOP);
	for (j = 0; j < 40; j++)
	    {
	    a = j * TWOPI / 40;
	    glVertex3f(SHIELDRADIUS * cos(up) * sin(a), 0.6 * SHIELDRADIUS * sin(up) + 0.01, SHIELDRADIUS * cos(up) * cos(a));
	    }
	glEnd();
	}
    glPopMatrix();

    /* what feeds it */
    glColor4f(0.6, 0.95, 1, 0.6 + 0.3 * sin(mainCounter * 0.9));
    glBegin(GL_LINES);
	glVertex3f(t->x + scrollX, PLANEY + 0.86, t->z + scrollZ);
	glVertex3f(x, PLANEY + 0.6 * SHIELDRADIUS, z);
    glEnd();
}

void drawShields(float now)
{
    int i;

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    if (lod > 0)
	glEnable(GL_BLEND);
    glLineWidth(1.5);
    for (i = 0; i < MAXGENERATORS; i++)
	if ((generators[i].tree != NULL) && ((lod > 0) || (view == MAPVIEW)))
	    drawDome(i, now);
    glPopAttrib();
}
