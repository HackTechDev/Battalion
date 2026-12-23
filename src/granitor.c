/*
 * granitor.c
 * Granitor: a slow giant of stone. It picks up the ruins of the buildings,
 * which make it bigger, stronger and harder; the blows of the army break
 * these pieces off, and they fall on what is around it
 */

#include "game.h"
#include "language.h"

#define SMASHTIME   12	    /* steps between two blows */
#define SMASHREACH  1.8
#define SMASHPOWER  5
#define MAXSTONES   8
#define STONESIZE   0.055   /* each one makes it bigger by so much */
#define STONEWOUND  0.05    /* and protects it */
#define STONEFOOD   2.5	    /* energy */
#define STONEHITS   7	    /* energy lost before one falls */
#define MAXRUBBLE   30
#define RUBBLELIFE  2000
#define PICKRANGE   0.95
#define GATHERED    4	    /* with the second special attack */

/* relative to the ground */
static struct { int life; float x, z; } rubble[MAXRUBBLE];
static int nextRubble;
static int stones, thrown;  /* thrown: those of the special attack */
static float size = 1, lost, lastEnergy;

int isStone(struct monsterInfo * m)
{
    return(m->monster == GRANITOR);
}

int stoneCount(void)
{
    return(isStone(&Googelon) ? stones : 0);
}

int rubbleCount(void)
{
    int i, n = 0;

    for (i = 0; i < MAXRUBBLE; i++)
	n += (rubble[i].life > 0);
    return(n);
}

float stoneSize(void)
{
    return(isStone(&Googelon) ? size : 1);
}

float stoneWound(struct monsterInfo * m)
{
    return(((m == &Googelon) && isStone(m)) ? 1 - STONEWOUND * stones : 1);
}

/* around its feet */

static void setSize(float wanted)
{
    float foot = PLANEY + footOf(&Googelon), change = wanted / size;

    Googelon.height = foot + (Googelon.height - foot) * change;
    Googelon.width *= change;
    size = wanted;
}

/* another city: it leaves its stones behind */

void resetGranitor(void)
{
    if (isStone(&Googelon) && (size != 1))
	setSize(1);
    forgetGranitor();
}

/* another monster, with its usual size */

void forgetGranitor(void)
{
    memset(rubble, 0, sizeof(rubble));
    nextRubble = stones = thrown = 0;
    lost = 0;
    size = 1;
    lastEnergy = Googelon.energyRemaining;
}

/* a building falls: what is left of it */

void leaveRubble(struct tree * t)
{
    if (!isStone(&Googelon) || (mode != PLAYMODE) || (t->type != 1) || (t->treeshape == 33))
	return;
    rubble[nextRubble].life = RUBBLELIFE;
    rubble[nextRubble].x = t->x - globalxshift;
    rubble[nextRubble].z = t->z - globalzshift;
    nextRubble = (nextRubble + 1) % MAXRUBBLE;
}

static void addStones(int n)
{
    stones += n;
    if (stones > MAXSTONES)
	stones = MAXSTONES;
}

static void pickUp(void)
{
    int i;

    for (i = 0; i < MAXRUBBLE; i++)
	{
	if (rubble[i].life == 0)
	    continue;
	rubble[i].life -= 1;
	if ((RUBBLELIFE - rubble[i].life < 20) || (stones == MAXSTONES) ||
	    (hypot(rubble[i].x + globalxshift, rubble[i].z + globalzshift) > PICKRANGE + 0.3 * size))
	    continue;
	rubble[i].life = 0;
	addStones(1);
	if (stones == 1)
	    announce(T(stonetaken));
	Googelon.energyRemaining += STONEFOOD;
	if (Googelon.energyRemaining > maxEnergy())
	    Googelon.energyRemaining = maxEnergy();
	smokeTank(0.4, PLANEY + 0.4, 0.4, 0);
#ifdef SOUND
	doSoundAt(getFreeSource(), SLAG, AL_FALSE, 0, 0, 0);
#endif
	}
}

/* a piece falls on this side */

static void dropStone(void)
{
    float a = (mainCounter * 137 % 360) * PI / 180, x = 0.9 * sin(a), z = 0.9 * cos(a);
    int i;

    stones -= 1;
    lost = 0;
    sweep(x, z, 0, &Googelon, 0.7, PI, 1, 5, 0, 30);
    for (i = 0; i < 3; i++)
	addBoom(x + randy(0.2), PLANEY + 0.2, z + randy(0.2), &Googelon);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, x, 0, z);
#endif
}

void updateGranitor(void)
{
    struct targetInfo * r;
    float wanted;

    for (r = targets->next; r != NULL; r = r->next)
	if (isStone(&r->monster) && (r->monster.vine > 0))
	    r->monster.vine -= 1;
    if (!isStone(&Googelon))
	return;
    if (Googelon.vine > 0)
	Googelon.vine -= 1;
    if ((mode != PLAYMODE) || Googelon.monsterIsDead)
	return;
    pickUp();

    /* only the blows count, not what it costs to walk or to strike */
    if (lastEnergy - Googelon.energyRemaining > 0.35)
	lost += lastEnergy - Googelon.energyRemaining;
    lastEnergy = Googelon.energyRemaining;
    if (stones == 0)
	lost = 0;
    else if (lost > STONEHITS)
	dropStone();

    wanted = 1 + STONESIZE * stones;
    if (fabs(wanted - size) > 0.001)
	setSize((fabs(wanted - size) < 0.012) ? wanted : size + ((wanted > size) ? 0.012 : -0.012));
}

/* the usual attack: its two fists */

void updateSmash(float x, float z, int horz, struct monsterInfo * m)
{
    float bigger = (m == &Googelon) ? size * upgradeRange() * mutantRange(m) : 1, a = horz * BIG_DEG_TO_RAD;

    if (m->vine > 0)
	return;
    m->vine = SMASHTIME;
#ifdef SOUND
    doSoundAt(getFreeSource(), HEAVYSTEP, AL_FALSE, x, 0, z);
#endif
    sweep(x, z, horz, m, SMASHREACH * bigger, 0.75, 1.5 * bigger, SMASHPOWER + ((m == &Googelon) ? stones / 2 : 0), 2, 30);
    addShake(x, z, 0.35);
    smokeTank(x + 0.9 * sin(a), PLANEY + 0.1, z + 0.9 * cos(a), 0);
}

/* the special attack: it throws all its stones around */

void throwStones(int step)
{
    float reach;

    if (step == 0)
	{
	thrown = stones;
	stones = 0;
	}
    if (step % 8)
	return;
    reach = 1.7 + (0.45 + 0.05 * thrown) * (step / 8);
    sweep(0, 0, 0, &Googelon, reach, PI, 3, 5 + thrown / 2, 3, 60);
    addShake(0, 0, 0.7);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, 0, 0, 0);
#endif
}

/* the second one: the ground opens, and gives it new ones */

void gatherStones(void)
{
    int i;

    addStones(GATHERED);
    sweep(0, 0, 0, &Googelon, 2.6, PI, 1.5, 10, 3, 120);
    addCrater(0, 0, 0.7);
    for (i = 0; i < 8; i++)
	addBoom(1.5 * sin(i * PI / 4), PLANEY + 0.2, 1.5 * cos(i * PI / 4), &Googelon);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static float rock[4] = {0.5, 0.47, 0.43, 1}, dark[4] = {0.33, 0.31, 0.29, 1}, light[4] = {0.66, 0.62, 0.55, 1},
    moss[4] = {0.3, 0.45, 0.18, 1}, ember[4] = {1, 0.6, 0.1, 1}, brick[4] = {0.6, 0.28, 0.2, 1}, glass[4] = {0.4, 0.55, 0.65, 1};

/* a rock which is not quite straight */

static void boulder(float x, float y, float z, float w, float h, float d, float turn, float * color)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(turn, 0.4, 1, 0.3);
    makercube(0, 0, 0, w, h, d, color);
    glPopMatrix();
}

void drawGranitor(struct monsterInfo m, int counter, int detail)
{
    static const float where[MAXSTONES][4] = {{0.34, 1.12, -0.12, 25}, {-0.36, 1.08, -0.1, -20}, {0, 1.0, -0.33, 40}, {0.2, 0.62, -0.28, 10},
	{-0.22, 0.6, -0.27, -35}, {0.45, 0.95, 0.12, 60}, {-0.46, 0.92, 0.1, -50}, {0, 1.3, -0.16, 15}};
    float walk = (m.monsterGo || m.monsterBack) ? sin(counter * 0.17) : 0, raise, a, t;
    int s, i, mine = (m.monsterID == Googelon.monsterID), n = mine ? stones : 0;

    /* the fists go up, then fall */
    raise = (m.beamOn || (m.vine > 0)) ? (float) m.vine / SMASHTIME : 0;
    raise = (raise > 0) ? 100 * (1 - raise) + 10 : 0;

    glPushMatrix();
    glRotatef(0.1 * m.headHorzRotate, 0, 1, 0);
    glPushMatrix();
    glTranslatef(0, PLANEY + 0.02 * fabs(walk), 0);
    glRotatef(3 * walk, 0, 0, 1);

    for (s = -1; s < 2; s += 2)
	{
	glPushMatrix();
	glTranslatef(0.17 * s, 0.42, 0);
	glRotatef(18 * walk * s, 1, 0, 0);
	boulder(0, -0.1, 0, 0.12, 0.13, 0.13, 8 * s, dark);
	boulder(0, -0.31, 0.03, 0.15, 0.1, 0.18, -5 * s, rock);
	glPopMatrix();
	}
    boulder(0, 0.52, 0, 0.27, 0.12, 0.18, 6, dark);
    boulder(0, 0.8, 0, 0.36, 0.22, 0.25, -5, rock);
    boulder(0.1, 0.96, 0.05, 0.22, 0.12, 0.23, 15, light);
    boulder(-0.12, 0.72, 0.13, 0.14, 0.1, 0.14, 30, light);
    boulder(-0.16, 1.02, -0.04, 0.2, 0.03, 0.18, 12, moss);
    /* what burns inside */
    makercube(0.02, 0.78, 0.255, 0.018, 0.13, 0.012, ember);
    makercube(0.07, 0.85, 0.258, 0.05, 0.015, 0.012, ember);
    makercube(-0.04, 0.72, 0.262, 0.05, 0.015, 0.012, ember);

    glPushMatrix();
    glTranslatef(0, 1.17, 0.1);
    glRotatef(0.04 * m.headVertRotate, 1, 0, 0);
    boulder(0, 0, 0, 0.15, 0.13, 0.15, 5, rock);
    boulder(0, 0.08, 0.06, 0.17, 0.04, 0.13, -4, dark);
    for (s = -1; s < 2; s += 2)
	makercube(0.065 * s, 0.015, 0.155, 0.03, 0.018, 0.012, ember);
    makercube(0, -0.085, 0.14, 0.09, 0.03, 0.03, dark);
    glPopMatrix();

    for (s = -1; s < 2; s += 2)
	{
	glPushMatrix();
	glTranslatef(0.44 * s, 0.98, 0);
	boulder(0, 0.02, 0, 0.14, 0.13, 0.15, 20 * s, light);
	glRotatef(-raise - 14 * walk * s, 1, 0, 0);
	glRotatef(6 * s, 0, 0, 1);
	boulder(0.03 * s, -0.22, 0, 0.09, 0.15, 0.09, 5, dark);
	boulder(0.04 * s, -0.48, 0.02, 0.12, 0.13, 0.12, -8 * s, rock);
	boulder(0.04 * s, -0.66, 0.05, 0.15, 0.11, 0.16, 12 * s, light);
	glPopMatrix();
	}

    /* the ruins which it wears */
    for (i = 0; i < n; i++)
	{
	glPushMatrix();
	glTranslatef(where[i][0], where[i][1], where[i][2]);
	glRotatef(where[i][3], 0.3, 1, 0.5);
	makercube(0, 0, 0, 0.13, 0.11, 0.12, (i % 2) ? brick : light);
	makercube(0, 0.01, 0.122, 0.05, 0.05, 0.004, glass);
	makercube(0, 0.01, -0.122, 0.05, 0.05, 0.004, glass);
	glPopMatrix();
	}
    glPopMatrix();

    /* the stones of its special attack */
    if (mine && (specialTime() > 0) && !m.monsterIsDead)
	{
	t = 1 - specialTime() / 40.0;
	for (i = 0; i < 10 + thrown; i++)
	    {
	    a = i * 2.4;
	    glPushMatrix();
	    glTranslatef((0.5 + 3.4 * t) * sin(a), PLANEY + 0.2 + 2.6 * t * (1 - t) + 0.1 * (i % 3), (0.5 + 3.4 * t) * cos(a));
	    glRotatef(400 * t + 50 * i, 1, 0.6, 0.2);
	    makercube(0, 0, 0, 0.12, 0.1, 0.11, (i % 3) ? rock : brick);
	    glPopMatrix();
	    }
	}
    if (!m.monsterIsDead && (detail > 0))
	{
	glColor3f(0.1, 0.1, 0.1);
	drawShadow(0, 0, 0.45, 0.35);
	}
    glPopMatrix();
}

void drawRubble(void)
{
    float x, z;
    int i, k;

    for (i = 0; i < MAXRUBBLE; i++)
	{
	x = rubble[i].x + globalxshift + scrollX;
	z = rubble[i].z + globalzshift + scrollZ;
	if ((rubble[i].life == 0) || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	glPushMatrix();
	glTranslatef(x, PLANEY, z);
	for (k = 0; k < 6; k++)
	    boulder(0.24 * sin(k * 2.1 + i), 0.05 + 0.03 * (k % 3), 0.24 * cos(k * 2.1 + i), 0.09, 0.06 + 0.015 * (k % 3), 0.08, 47 * k + 13 * i, (k % 3) ? light : brick);
	/* it shines a little: it can be taken */
	if ((stones < MAXSTONES) && ((mainCounter / 8 + i) % 4 == 0))
	    makercube(0, 0.2, 0, 0.03, 0.03, 0.03, ember);
	glPopMatrix();
	}
}
