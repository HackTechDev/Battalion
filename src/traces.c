/*
 * traces.c
 * what stays behind: the steps of the monsters and the tracks of the vehicles
 * in the snow, the sand and the ash, and the soot of the fires on the walls
 * beside them. Drawn only: nothing here changes the game
 */

#include "game.h"

#define MAXPRINTS   500	    /* the oldest ones are then covered again */
#define MAXRUTS	    700
#define MAXSOOT	    80
#define STRIDE	    0.55    /* between two steps */
#define RUTTIME	    6	    /* steps between two pieces of a track */
#define SOOTRANGE   2.1	    /* from the fire to the wall */
#define SOOTTIME    0.012   /* it grows slowly */
#define WALKERS	    8	    /* the player, then the first rivals */

enum print { NOPRINT, FOOT, CLAW, POINTS, SMEAR };

/* same order as the monsters in battalion.h */
static const struct { int kind; float size, apart; } feet[NUMMONSTERS] = {
    [GOOGELON] = {CLAW, 0.2, 0.17}, [VAPOUR] = {NOPRINT, 0, 0}, [TECHS] = {FOOT, 0.13, 0.13}, [FLUTTER] = {NOPRINT, 0, 0},
    [MEKAGON] = {FOOT, 0.2, 0.18}, [ARACHNA] = {POINTS, 0.07, 0.45}, [VERMIS] = {SMEAR, 0.3, 0}, [FLORAX] = {POINTS, 0.07, 0.3},
    [KRAKEN] = {SMEAR, 0.42, 0}, [HYDRAX] = {CLAW, 0.2, 0.2}, [KONGAR] = {FOOT, 0.19, 0.2}, [MORPHAX] = {SMEAR, 0.24, 0},
    [MEDUSAR] = {NOPRINT, 0, 0}, [GRANITOR] = {FOOT, 0.24, 0.22}};

/* relative to the ground */
static struct { float x, z, angle, size; int kind; } prints[MAXPRINTS];
static struct { float x, z, dx, dz; } ruts[MAXRUTS];
static struct { float x, z; int side; float dark; } soot[MAXSOOT];
static int nextPrint, nextRut, printCount;
static struct { float x, z; int left; } walkers[WALKERS];

void resetTraces(void)
{
    memset(prints, 0, sizeof(prints));
    memset(ruts, 0, sizeof(ruts));
    memset(soot, 0, sizeof(soot));
    memset(walkers, 0, sizeof(walkers));
    nextPrint = nextRut = printCount = 0;
}

int tracesLeft(void)
{
    return(printCount);
}

int sootyWalls(void)
{
    int i, n = 0;

    for (i = 0; i < MAXSOOT; i++)
	n += soot[i].dark > 0.1;
    return(n);
}

/* the ground of this city keeps the steps */

static int isSoft(void)
{
    return((currentSky() == SKYSNOW) || (currentSky() == SKYSAND) || (currentSky() == SKYASH));
}

static int onWater(float x, float z)
{
    struct tree * t;

    for (t = treelist->next; t != NULL; t = t->next)
	if (((t->type >= 2) && (hypot(t->x - x, t->z - z) < 1.2)) || (isBridge(t) && (hypot(t->x - x, t->z - z) < 1)))
	    return(1);
    return(0);
}

static void addPrint(float x, float z, float angle, float size, int kind)
{
    prints[nextPrint].x = x - globalxshift;
    prints[nextPrint].z = z - globalzshift;
    prints[nextPrint].angle = angle;
    prints[nextPrint].size = size;
    prints[nextPrint].kind = kind;
    nextPrint = (nextPrint + 1) % MAXPRINTS;
    printCount += 1;
}

static void follow(int who, struct monsterInfo * m, float x, float z)
{
    float gx = x - globalxshift, gz = z - globalzshift, a, size, side;
    int kind = feet[m->monster].kind;

    if ((kind == NOPRINT) || m->monsterIsDead || (m->bottom > PLANEY + 0.3) || isHidden(m) || (footOf(m) > 0.1))
	{
	walkers[who].x = gx;
	walkers[who].z = gz;
	return;
	}
    if (hypot(gx - walkers[who].x, gz - walkers[who].z) < ((kind == SMEAR) ? 0.3 : STRIDE))
	return;
    /* where it really goes, forwards or backwards */
    a = atan2(gx - walkers[who].x, gz - walkers[who].z);
    if (hypot(gx - walkers[who].x, gz - walkers[who].z) > 3)
	a = m->headHorzRotate * BIG_DEG_TO_RAD;
    walkers[who].x = gx;
    walkers[who].z = gz;
    walkers[who].left = !walkers[who].left;
    if (onWater(x, z))
	return;
    size = feet[m->monster].size * ((m == &Googelon) ? monsterSize(m) : 1);
    side = (walkers[who].left ? 1 : -1) * feet[m->monster].apart;
    addPrint(x + side * cos(a), z - side * sin(a), a, size, kind);
    if (kind == POINTS)
	addPrint(x - side * cos(a + 0.6), z + side * sin(a + 0.6), a, size, kind);
}

static void followTanks(void)
{
    struct tank * t;
    int i = 0;
    float d;

    for (t = tanklist->next; t != NULL; t = t->next, i++)
	{
	if (((mainCounter + i) % RUTTIME) || ((t->type != TANK) && (t->type != MASERTANK) && (t->type != LAUNCHER)) || t->boat || (t->y > PLANEY + 0.4))
	    continue;
	d = hypot(t->xv, t->zv);
	if (d < 0.004)
	    continue;
	ruts[nextRut].x = t->x - globalxshift;
	ruts[nextRut].z = t->z - globalzshift;
	ruts[nextRut].dx = 0.5 * RUTTIME * t->xv;
	ruts[nextRut].dz = 0.5 * RUTTIME * t->zv;
	nextRut = (nextRut + 1) % MAXRUTS;
	}
}

/* the wall which looks at the fire becomes darker */

static void blacken(struct tree * t, float x, float z)
{
    float dx = x - t->x, dz = z - t->z;
    int i, free = -1, side = (fabs(dx) > fabs(dz)) ? ((dx > 0) ? 1 : 3) : ((dz > 0) ? 0 : 2);

    for (i = 0; i < MAXSOOT; i++)
	{
	if (soot[i].dark == 0)
	    free = i;
	else if ((soot[i].side == side) && (hypot(soot[i].x + globalxshift - t->x, soot[i].z + globalzshift - t->z) < 0.05))
	    {
	    soot[i].dark += SOOTTIME;
	    if (soot[i].dark > 1)
		soot[i].dark = 1;
	    return;
	    }
	}
    if (free < 0)
	return;
    soot[free].x = t->x - globalxshift;
    soot[free].z = t->z - globalzshift;
    soot[free].side = side;
    soot[free].dark = SOOTTIME;
}

/* one step, after everything has moved */

void updateTraces(void)
{
    struct targetInfo * t;
    struct tree * tree;
    float x, z;
    int i;

    if (editing || (lod < 0))
	return;
    if (isSoft())
	{
	follow(0, &Googelon, 0, 0);
	for (t = targets->next, i = 1; (t != NULL) && (i < WALKERS); t = t->next, i++)
	    follow(i, &t->monster, t->x, t->z);
	followTanks();
	}
    for (i = 0; i < MAXBLAZES; i++)
	if (blazePlace(i, &x, &z))
	    for (tree = treelist->next; tree != NULL; tree = tree->next)
		if ((tree->type == 1) && tree->intact && !isBridge(tree) &&
		    (fabs(tree->x - x) < SOOTRANGE) && (fabs(tree->z - z) < SOOTRANGE) && (hypot(tree->x - x, tree->z - z) > 0.2))
		    blacken(tree, x, z);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static int isFar(float x, float z)
{
    return((fabs(x - eyeX) > PLANESIZE) || (fabs(z - eyeZ) > PLANESIZE));
}

static void disc(float x, float z, float along, float across, float a)
{
    int i;

    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(x, PLANEY + 0.0025, z);
    for (i = 0; i <= 8; i++)
	glVertex3f(x + along * cos(i * TWOPI / 8) * sin(a) + across * sin(i * TWOPI / 8) * cos(a), PLANEY + 0.0025,
		   z + along * cos(i * TWOPI / 8) * cos(a) - across * sin(i * TWOPI / 8) * sin(a));
    glEnd();
}

/* on the ground, before what stands on it: there is no depth yet */

void drawTraces(void)
{
    float x, z, dx, dz, a, s, d;
    int i, k;

    if ((lod < 0) || !isSoft())
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (currentSky() == SKYSNOW)
	glColor4f(0.45, 0.5, 0.68, 0.6);
    else if (currentSky() == SKYSAND)
	glColor4f(0.5, 0.36, 0.18, 0.55);
    else
	glColor4f(0.1, 0.1, 0.1, 0.55);

    glBegin(GL_QUADS);
    for (i = 0; i < MAXRUTS; i++)
	{
	x = ruts[i].x + globalxshift + scrollX;
	z = ruts[i].z + globalzshift + scrollZ;
	dx = ruts[i].dx;
	dz = ruts[i].dz;
	d = hypot(dx, dz);
	if ((d == 0) || isFar(x, z))
	    continue;
	for (k = -1; k < 2; k += 2)
	    {
	    float cx = x + k * 0.13 * dz / d, cz = z - k * 0.13 * dx / d, wx = 0.035 * dz / d, wz = -0.035 * dx / d;

	    glVertex3f(cx - dx - wx, PLANEY + 0.002, cz - dz - wz);
	    glVertex3f(cx - dx + wx, PLANEY + 0.002, cz - dz + wz);
	    glVertex3f(cx + dx + wx, PLANEY + 0.002, cz + dz + wz);
	    glVertex3f(cx + dx - wx, PLANEY + 0.002, cz + dz - wz);
	    }
	}
    glEnd();

    for (i = 0; i < MAXPRINTS; i++)
	{
	x = prints[i].x + globalxshift + scrollX;
	z = prints[i].z + globalzshift + scrollZ;
	if ((prints[i].kind == NOPRINT) || isFar(x, z))
	    continue;
	a = prints[i].angle;
	s = prints[i].size;
	if (prints[i].kind == SMEAR)
	    disc(x, z, 0.26, s, a);
	else if (prints[i].kind == POINTS)
	    disc(x, z, s, s, a);
	else
	    disc(x, z, s, 0.6 * s, a);
	if (prints[i].kind == CLAW)
	    for (k = -1; k < 2; k++)
		disc(x + 1.25 * s * sin(a + 0.45 * k), z + 1.25 * s * cos(a + 0.45 * k), 0.35 * s, 0.14 * s, a + 0.3 * k);
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}

void drawSoot(void)
{
    struct tree * t = NULL;
    float wallX, wallZ, first, step, wide, deep, high, x;
    int i, j, k, rows;

    if (lod < 1)
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);
    for (i = 0; i < MAXSOOT; i++)
	{
	if (soot[i].dark < 0.02)
	    continue;
	for (j = 0; j < seenCount; j++)
	    {
	    t = &seenTrees[j];
	    if ((t->type == 1) && t->intact && (fabs(t->x - globalxshift - soot[i].x) < 0.05) && (fabs(t->z - globalzshift - soot[i].z) < 0.05))
		break;
	    }
	if ((j == seenCount) || !buildingWalls(t, &wallX, &wallZ, &rows, &first, &step))
	    continue;
	wide = (soot[i].side % 2) ? wallZ : wallX;
	deep = ((soot[i].side % 2) ? wallX : wallZ) + 0.012;
	high = first + rows * step;
	if (high > 1.6)
	    high = 1.6;
	glPushMatrix();
	glTranslatef(t->x + scrollX, PLANEY, t->z + scrollZ);
	glRotatef(90 * soot[i].side, 0, 1, 0);
	/* tongues, darker at the bottom */
	glBegin(GL_TRIANGLE_STRIP);
	for (k = 0; k <= 8; k++)
	    {
	    x = wide * (k / 4.0 - 1);
	    glColor4f(0.03, 0.025, 0.02, 0.85 * soot[i].dark);
	    glVertex3f(x, 0.01, deep);
	    glColor4f(0.03, 0.025, 0.02, 0);
	    glVertex3f(x, high * (0.55 + 0.45 * soot[i].dark) * (0.75 + 0.25 * sin(k * 2.3 + i)), deep);
	    }
	glEnd();
	glPopMatrix();
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}
