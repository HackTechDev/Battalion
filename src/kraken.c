/*
 * kraken.c
 * the Kraken: at home in the water, where it swims fast, heals and reaches
 * far; slow on the land, where its tentacles are short, unless a lake is near
 * what it aims at: they come out of any water
 */

#include "game.h"

#define LASHTIME    10	    /* steps between two lashes */
#define LANDREACH   2.2
#define SEAREACH    4.8
#define LAKEREACH   7	    /* of what stands near the water */
#define SHORE	    1.6	    /* how far from it the tentacles reach */
#define LASHANGLE   0.75
#define LASHENERGY  7	    /* taken from a rival */
#define SEALASHES   2	    /* what it hits at once in the water */
#define SEAFOOD	    0.14    /* energy at each step in the water */
#define BOATFOOD    8	    /* for each boat which it drowns */
#define SEASPEED    1.7
#define NUMARMS	    16
#define ARMTIME	    16	    /* steps of a tentacle out of the ground */
#define TIDERANGE   6.5

/* what is only drawn: from where to where, relative to the ground */
static struct { float x, z, toX, toY, toZ; int time, fromBody; } arms[NUMARMS];
static int nextArm;

void resetKraken(void)
{
    memset(arms, 0, sizeof(arms));
    nextArm = 0;
}

static void addArm(float x, float z, float toX, float toY, float toZ, int fromBody)
{
    arms[nextArm].x = x - globalxshift;
    arms[nextArm].z = z - globalzshift;
    arms[nextArm].toX = toX - globalxshift;
    arms[nextArm].toY = toY;
    arms[nextArm].toZ = toZ - globalzshift;
    arms[nextArm].time = ARMTIME;
    arms[nextArm].fromBody = fromBody;
    nextArm = (nextArm + 1) % NUMARMS;
}

int armsOut(void)
{
    int i, count = 0;

    for (i = 0; i < NUMARMS; i++)
	count += arms[i].time > 0;
    return(count);
}

/* its speed in the water, instead of that of the others */

float krakenSwim(float usual)
{
    return((Googelon.monster == KRAKEN) ? SEASPEED : usual);
}

/* the piece of water from which a tentacle can reach this place, or NULL */

static struct tree * lakeBy(float x, float z)
{
    struct tree * t, * found = NULL;
    float d, best = SHORE;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 2) && ((d = hypot(t->x - x, t->z - z)) < best))
	    {
	    best = d;
	    found = t;
	    }
    return(found);
}

/* the distance of a prey, or a big number if it is out of reach; what a */
/* lake can reach comes after what the body can                           */

static float preyAt(float x, float z, float preyX, float preyZ, int horz, float reach)
{
    float dx = preyX - x, dz = preyZ - z, d = hypot(dx, dz);
    float a = fabs(fmod(atan2(dx, dz) - horz * BIG_DEG_TO_RAD, TWOPI));

    if (a > PI)
	a = TWOPI - a;
    if ((a > LASHANGLE) && (d > 0.6))
	return(1e6);
    if (d < reach)
	return(d);
    return(((d < LAKEREACH) && (lakeBy(preyX, preyZ) != NULL)) ? d + 10 : 1e6);
}

static void lash(float x, float z, float toX, float toY, float toZ, float reach)
{
    struct tree * water = NULL;

    if (hypot(toX - x, toZ - z) >= reach)
	water = lakeBy(toX, toZ);
    if (water != NULL)
	addArm(water->x, water->z, toX, toY, toZ, 0);
    else
	addArm(x, z, toX, toY, toZ, 1);
}

/* the attack of the key which fires */

void updateTentacles(float x, float z, int horz, struct monsterInfo * m)
{
    struct tank * t, * tank;
    struct tree * b, * tree;
    struct targetInfo * r, * rival;
    int wet = (m == &Googelon) && isSwimming(), n, i, hitsPlayer;
    float reach = wet ? SEAREACH : LANDREACH, d, best;

    if (m->vine > 0)
	return;
    m->vine = LASHTIME;
    if (m == &Googelon)
	reach *= upgradeRange();
#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, x, 0, z);
#endif

    for (n = 0; n < (wet ? SEALASHES : 1); n++)
	{
	best = 1e5;
	tank = NULL;
	tree = NULL;
	rival = NULL;
	hitsPlayer = 0;
	for (t = tanklist->next; t != NULL; t = t->next)
	    if ((t->damage > 0) && (t->y < PLANEY + 1.8) && ((d = preyAt(x, z, t->x, t->z, horz, reach)) < best))
		{
		best = d;
		tank = t;
		}
	for (r = targets->next; r != NULL; r = r->next)
	    if ((&r->monster != m) && !friends(m, &r->monster) && !r->monster.monsterIsDead && !isHidden(&r->monster) &&
		((d = preyAt(x, z, r->x, r->z, horz, reach)) < best))
		{
		best = d;
		rival = r;
		}
	if ((m != &Googelon) && !friends(m, &Googelon) && !Googelon.monsterIsDead && !isHidden(&Googelon) &&
	    ((d = preyAt(x, z, 0, 0, horz, reach)) < best))
	    {
	    best = d;
	    hitsPlayer = 1;
	    }
	/* the buildings when nothing moves, and the trees last */
	if (best > 1e4)
	    for (b = treelist->next; b != NULL; b = b->next)
		if ((b->type <= 1) && b->intact && (b->treeshape != 33) && !isShielded(b) && (hypot(b->x - x, b->z - z) < LAKEREACH) &&
		    ((d = preyAt(x, z, b->x, b->z, horz, reach)) < 1e5) && ((d += (b->type == 0) ? 20 : 0) < best))
		    {
		    best = d;
		    tree = b;
		    }

	if (hitsPlayer)
	    {
	    lash(x, z, 0, 0.7, 0, reach);
	    Googelon.energyRemaining -= LASHENERGY;
	    }
	else if (rival != NULL)
	    {
	    lash(x, z, rival->x, 0.7, rival->z, reach);
	    rival->monster.energyRemaining -= LASHENERGY;
	    if (m == &Googelon)
		{
		rival->monster.hitByPlayer = 1;
		for (i = 0; i < LASHENERGY; i++)
		    addScore(MONSTER, m);
		}
	    }
	else if (tank != NULL)
	    {
	    lash(x, z, tank->x, tank->y - PLANEY + 0.15, tank->z, reach);
	    /* a boat goes down at once, and it is a meal */
	    if (tank->boat && (m == &Googelon))
		{
		m->energyRemaining += BOATFOOD;
		if (m->energyRemaining > maxEnergy())
		    m->energyRemaining = maxEnergy();
		}
	    hitTank(tank, (tank->boat ? 20 : wet ? 8 : 5) + hitWeak(tank, tank->x, tank->y + 0.3, tank->z), m);
	    }
	else if (tree != NULL)
	    {
	    lash(x, z, tree->x, 0.4, tree->z, reach);
	    hitTree(tree, m, wet ? 2 : 1);
	    }
	else
	    {
	    if (n == 0)
		addArm(x, z, x + 0.8 * reach * sin(horz * BIG_DEG_TO_RAD), 0.3, z + 0.8 * reach * cos(horz * BIG_DEG_TO_RAD), 1);
	    break;
	    }
	}
}

/* a tentacle straight out of the ground, for the special attack */

void riseArm(float x, float z)
{
    addArm(x, z, x + 0.25 * sin(x * 7), 1.3, z + 0.25 * cos(z * 7), 0);
}

/* the second special attack: a wave which grows around it. Every weapon  */
/* touches a place once, when the front goes through                        */

void updateTide(int step, int length)
{
    float r = 0.4 + TIDERANGE * step / length, d;
    struct tree * t;
    struct tank * tank;

    if (step % 6)
	return;
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type <= 1) && t->intact && (t->treeshape != 33) && !isBridge(t) &&
	    ((d = hypot(t->x, t->z)) < r + 0.6) && (d > r - 0.4))
	    hitTree(t, &Googelon, 2);
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if ((tank->damage > 0) && (tank->y < PLANEY + 0.9) && ((d = hypot(tank->x, tank->z)) < r + 0.7) && (d > r - 0.5))
	    hitTank(tank, 6, &Googelon);
}

/* one step */

void updateKraken(void)
{
    struct targetInfo * r;
    int i;

    for (i = 0; i < NUMARMS; i++)
	if (arms[i].time > 0)
	    arms[i].time -= 1;
    for (r = targets->next; r != NULL; r = r->next)
	if ((r->monster.monster == KRAKEN) && (r->monster.vine > 0))
	    r->monster.vine -= 1;
    if (Googelon.monster != KRAKEN)
	return;
    if (Googelon.vine > 0)
	Googelon.vine -= 1;
    if (isSwimming() && !Googelon.monsterIsDead && (Googelon.energyRemaining > 0) && (Googelon.energyRemaining < maxEnergy()))
	{
	Googelon.energyRemaining += SEAFOOD;
	if (Googelon.energyRemaining > maxEnergy())
	    Googelon.energyRemaining = maxEnergy();
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static const float skin[3] = {0.16, 0.42, 0.5}, dark[3] = {0.11, 0.3, 0.4}, pale[3] = {0.75, 0.6, 0.62};

static void begin(int detail)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel((detail > 0) ? GL_SMOOTH : GL_FLAT);
}

/* from a place on the ground to its prey, with a loop upwards; out is the */
/* part which is visible, from 0 to 1                                       */

static void drawArm(float x, float y, float z, float toX, float toY, float toZ, float up, float out, float twist)
{
    float a[3] = {x, y, z}, b[3], t;
    int i;

    for (i = 1; i <= 12; i++)
	{
	t = i / 12.0 * out;
	b[0] = x + (toX - x) * t + 0.1 * sin(t * 8 + twist) * (1 - t) * t * 4;
	b[1] = y + (toY - y) * t + up * sin(t * PI);
	b[2] = z + (toZ - z) * t + 0.1 * cos(t * 8 + twist) * (1 - t) * t * 4;
	drawStem(a, 0.125 - 0.009 * (i - 1), b, 0.125 - 0.009 * i, (i % 3) ? skin : pale);
	a[0] = b[0];
	a[1] = b[1];
	a[2] = b[2];
	}
}

/* the tentacles which are out, everywhere */

void drawKrakenArms(float still)
{
    float t, x, z;
    int i;

    if (lod < 0)
	return;
    begin(lod);
    for (i = 0; i < NUMARMS; i++)
	{
	if (arms[i].time == 0)
	    continue;
	t = (ARMTIME - arms[i].time + still) / ARMTIME;
	t = sin(PI * ((t < 0) ? 0 : (t > 1) ? 1 : t));
	x = arms[i].x + globalxshift + scrollX;
	z = arms[i].z + globalzshift + scrollZ;
	drawArm(x, PLANEY + (arms[i].fromBody ? 0.4 : 0), z, arms[i].toX + globalxshift + scrollX, PLANEY + arms[i].toY,
		arms[i].toZ + globalzshift + scrollZ, arms[i].fromBody ? 0.65 : 0.9, 0.1 + 0.9 * t, i);
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}

void drawKraken(struct monsterInfo m, int counter, int detail)
{
    static const float mantle[8][2] = {{0.24, 0.13}, {0.36, 0.22}, {0.55, 0.27}, {0.78, 0.31}, {1.0, 0.28}, {1.2, 0.19}, {1.32, 0.09}, {1.4, 0}};
    static float white[4] = {0.98, 0.9, 0.55, 1}, black[4] = {0.05, 0.05, 0.08, 1}, beak[4] = {0.85, 0.45, 0.1, 1};
    float a[3], b[3], angle, walk = (m.monsterGo || m.monsterBack) ? 1 : 0, breathe = 1 + 0.03 * sin(counter * 0.12), t, wave;
    int i, j;

    begin(detail);
    glPushMatrix();
    glRotatef(0.1 * m.headHorzRotate, 0, 1, 0);

    /* eight arms on the ground, whose ends curl up */
    for (i = 0; i < 8; i++)
	{
	angle = (i + 0.5) * TWOPI / 8;
	a[0] = 0.12 * sin(angle);
	a[1] = PLANEY + 0.3;
	a[2] = 0.12 * cos(angle);
	for (j = 1; j <= 6; j++)
	    {
	    t = j / 6.0;
	    wave = sin(counter * (0.1 + 0.35 * walk) + i * 2.4 - j * 0.7);
	    b[0] = (0.12 + 0.62 * t) * sin(angle + 0.16 * wave * t);
	    b[1] = PLANEY + 0.3 * (1 - t) * (1 - t) + 0.05 + 0.22 * t * t * t + 0.04 * walk * wave;
	    b[2] = (0.12 + 0.62 * t) * cos(angle + 0.16 * wave * t);
	    drawStem(a, 0.1 - 0.014 * (j - 1), b, 0.1 - 0.014 * j, (j % 2) ? skin : dark);
	    a[0] = b[0];
	    a[1] = b[1];
	    a[2] = b[2];
	    }
	}

    /* the head, which leans backwards */
    for (i = 0; i < 7; i++)
	{
	for (j = 0; j < 2; j++)
	    {
	    t = mantle[i + j][0];
	    a[0] = b[0];
	    a[1] = b[1];
	    a[2] = b[2];
	    b[0] = 0.03 * sin(counter * 0.07) * t * t;
	    b[1] = PLANEY + t;
	    b[2] = -0.2 * t * t;
	    }
	drawStem(a, mantle[i][1] * breathe, b, mantle[i + 1][1] * breathe, (i % 2) ? dark : skin);
	}
    /* two fins on its top */
    glBegin(GL_TRIANGLES);
    for (i = -1; i < 2; i += 2)
	{
	glColor3f(0.1, 0.33, 0.42);
	glVertex3f(0.12 * i, PLANEY + 1.0, -0.2);
	glColor3f(0.35, 0.65, 0.7);
	glVertex3f(0.45 * i, PLANEY + 1.18 + 0.03 * sin(counter * 0.15), -0.32);
	glColor3f(0.1, 0.33, 0.42);
	glVertex3f(0.06 * i, PLANEY + 1.34, -0.34);
	}
    glEnd();

    glTranslatef(0, PLANEY + 0.6, 0.02);
    glRotatef(0.03 * m.headVertRotate, 1, 0, 0);
    for (i = -1; i < 2; i += 2)
	{
	makercube(0.19 * i, 0, 0.17, 0.065, 0.065, 0.05, white);
	makercube(0.19 * i, 0, 0.222, 0.018, 0.05, 0.006, black);
	}
    /* the beak opens when it attacks */
    t = m.beamOn ? 0.05 + 0.03 * sin(counter * 0.9) : 0.012;
    makercube(0, -0.2 + t, 0.25, 0.05, 0.03, 0.04, beak);
    makercube(0, -0.24 - t, 0.24, 0.04, 0.025, 0.035, beak);

    glPopMatrix();
    glPopAttrib();
}
