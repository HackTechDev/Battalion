/*
 * kongar.c
 * Kongar, the giant gorilla: it walks on its fists and pounds the ground
 * with them, beats its chest, and rolls boulders. On a tower it catches
 * what flies
 */

#include "game.h"
#include "language.h"

#define POUNDTIME   10	    /* between two blows of its fists */
#define POUNDREACH  2.4
#define POUNDANGLE  0.8
#define POUNDENERGY 4
#define TOWERREACH  3	    /* around the top of a tower */
#define LOWROOF     1.1	    /* from there it also reaches the ground */
#define GLOVEFORCE  2	    /* of the fist which wears the Glove */
#define GLOVEENERGY 8
#define GLOVESPEED  0.85
#define GLOVECOST   0.09    /* more energy at each step of the attack */
#define DRUMSTEP    8	    /* between two waves of its chest */
#define DRUMDAZE    75
#define BOULDERTIME 75
#define BOULDERSPEED 0.14
#define BOULDERSIZE 0.42
#define NUMRINGS    5
#define RINGTIME    12

static struct { float radius; int time; } rings[NUMRINGS];  /* only drawn, around the monster */
static int nextRing;
static struct { float x, z, dirX, dirZ; int time; } boulder;	/* relative to the ground */

void resetKongar(void)
{
    memset(rings, 0, sizeof(rings));
    memset(&boulder, 0, sizeof(boulder));
    nextRing = 0;
}

/* the Glove: a machine on its right hand and forearm. Its blows are twice */
/* as strong, but it is heavy, and it takes energy                          */

int hasGlove(struct monsterInfo * m)
{
    return((m->monster == KONGAR) && m->burst);
}

float gloveSpeed(void)
{
    return(hasGlove(&Googelon) ? GLOVESPEED : 1);
}

/* the key which makes Mekagon fly, see flyKey() */

void gloveKey(struct monsterInfo * m)
{
    m->burst = !m->burst;
    announce(m->burst ? T(gloveon) : T(gloveoff));
#ifdef SOUND
    doSoundAt(getFreeSource(), METALSTEP, AL_FALSE, 0, 0, 0);
#endif
}

int boulderTime(void)
{
    return(boulder.time);
}

static void ring(float radius)
{
    rings[nextRing].radius = radius;
    rings[nextRing].time = RINGTIME;
    nextRing = (nextRing + 1) % NUMRINGS;
}

/* is this place in front of the fists? */

static int underFists(float dx, float dz, int horz, float reach, float angle)
{
    float d = hypot(dx, dz), a;

    if ((d > reach) || (d < 0.5))
	return(d <= 0.5);
    a = fabs(fmod(atan2(dx, dz) - horz * BIG_DEG_TO_RAD, TWOPI));
    return(((a > PI) ? TWOPI - a : a) < angle);
}

static void hurtRival(struct targetInfo * r, int energy, struct monsterInfo * m)
{
    int i;

    r->monster.energyRemaining -= energy;
    if (m != &Googelon)
	return;
    r->monster.hitByPlayer = 1;
    for (i = 0; i < energy; i++)
	addScore(MONSTER, m);
}

/* hit all that is in front of the monster m, which is in x, z, up to this */
/* height; dazed: for how many steps. Returns how many were hit            */

int sweep(float x, float z, int horz, struct monsterInfo * m, float reach, float angle, float height, int energy, int force, int dazed)
{
    struct tank * t;
    struct tree * b;
    struct targetInfo * r;
    int hits = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && (t->y < PLANEY + height) && underFists(t->x - x, t->z - z, horz, reach, angle))
	    {
	    if ((t->strength == 0) && (t->dazed < dazed))
		t->dazed = dazed;
	    hitTank(t, energy + hitWeak(t, t->x, t->y + 0.3, t->z), m);
	    hits += 1;
	    }
    for (b = treelist->next; b != NULL; b = b->next)
	if ((b->type <= 1) && b->intact && (b->treeshape != 33) && !isBridge(b) && underFists(b->x - x, b->z - z, horz, reach, angle))
	    {
	    hitTree(b, m, force);
	    hits += 1;
	    }
    for (r = targets->next; r != NULL; r = r->next)
	if ((&r->monster != m) && !friends(m, &r->monster) && !r->monster.monsterIsDead && !isHidden(&r->monster) &&
	    underFists(r->x - x, r->z - z, horz, reach, angle))
	    {
	    hurtRival(r, energy, m);
	    hits += 1;
	    }
    if ((m != &Googelon) && !friends(m, &Googelon) && !Googelon.monsterIsDead && !isHidden(&Googelon) && underFists(-x, -z, horz, reach, angle))
	{
	Googelon.energyRemaining -= energy;
	hits += 1;
	}
    return(hits);
}

/* the usual attack, while the key is held; the monster m is in x, z */

void updatePound(float x, float z, int horz, struct monsterInfo * m)
{
    int onTower = (m == &Googelon) && climbing();
    float reach = POUNDREACH * ((m == &Googelon) ? upgradeRange() * mutantRange(m) : 1);
    int glove = hasGlove(m), energy = glove ? GLOVEENERGY : POUNDENERGY;
    struct tank * t;

    if (glove)
	m->energyRemaining -= GLOVECOST;
    if (m->vine > 0)
	return;
    m->vine = POUNDTIME;
#ifdef SOUND
    doSoundAt(getFreeSource(), HEAVYSTEP, AL_FALSE, x, 0, z);
#endif

    /* its hands catch what flies around the tower */
    if (onTower)
	{
	for (t = tanklist->next; t != NULL; t = t->next)
	    if ((t->damage > 0) && ((t->y > PLANEY + 0.3) || (Googelon.bottom < PLANEY + LOWROOF)) && (hypot(t->x, t->z) < TOWERREACH))
		hitTank(t, 2 * energy, m);
	return;
	}

    sweep(x, z, horz, m, reach, POUNDANGLE, 2.2, energy, glove ? GLOVEFORCE : 1, 0);
}

/* the special attack: each beat on its chest is a wave, wider and wider */

void beatChest(int step)
{
    float radius = 1.6 + 0.65 * (step / DRUMSTEP);
    struct tank * t;
    struct tree * b;
    struct targetInfo * r;

    if (step % DRUMSTEP != 0)
	return;
    ring(radius);
    addShake(0, 0, 0.5);
#ifdef SOUND
    doSoundAt(getFreeSource(), HEAVYSTEP, AL_FALSE, 0, 0, 0);
#endif
    for (b = treelist->next; b != NULL; b = b->next)
	if ((b->type <= 1) && b->intact && (b->treeshape != 33) && !isBridge(b) && (hypot(b->x, b->z) < radius))
	    hitTree(b, &Googelon, 2);
    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && (hypot(t->x, t->z) < radius))
	    {
	    if (t->strength == 0)
		t->dazed = DRUMDAZE;
	    hitTank(t, 5, &Googelon);
	    }
    for (r = targets->next; r != NULL; r = r->next)
	if (!r->monster.monsterIsDead && !friends(&Googelon, &r->monster) && !isHidden(&r->monster) && (hypot(r->x, r->z) < radius))
	    hurtRival(r, 3, &Googelon);
}

/* the second one: a boulder which rolls straight ahead */

void rollBoulder(void)
{
    float a = Googelon.headHorzRotate * BIG_DEG_TO_RAD;

    boulder.dirX = sin(a);
    boulder.dirZ = cos(a);
    boulder.x = 0.7 * boulder.dirX - globalxshift;
    boulder.z = 0.7 * boulder.dirZ - globalzshift;
    boulder.time = BOULDERTIME;
}

static void updateBoulder(void)
{
    struct tank * t;
    struct tree * b;
    struct targetInfo * r;
    float x, z;

    if (boulder.time == 0)
	return;
    boulder.time -= 1;
    boulder.x += BOULDERSPEED * boulder.dirX;
    boulder.z += BOULDERSPEED * boulder.dirZ;
    x = boulder.x + globalxshift;
    z = boulder.z + globalzshift;
    for (b = treelist->next; b != NULL; b = b->next)
	if ((b->type <= 1) && b->intact && (b->treeshape != 33) && !isBridge(b) && (hypot(b->x - x, b->z - z) < 0.8))
	    hitTree(b, &Googelon, 2);
    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && (t->y < PLANEY + 1) && (hypot(t->x - x, t->z - z) < 0.8))
	    hitTank(t, 3, &Googelon);
    for (r = targets->next; r != NULL; r = r->next)
	if (!r->monster.monsterIsDead && !friends(&Googelon, &r->monster) && !isHidden(&r->monster) && (hypot(r->x - x, r->z - z) < 0.8))
	    hurtRival(r, 2, &Googelon);
    if (boulder.time == 0)
	addBoom(x, PLANEY + 0.3, z, &Googelon);
}

/* it stands up when it does not walk, or when it uses its hands */

static void standUp(struct monsterInfo * m, int busy)
{
    float wanted = ((m->monsterGo || m->monsterBack) && !busy) ? 0 : 1;

    if (m->monster != KONGAR)
	return;
    if (m->vine > 0)
	m->vine -= 1;
    m->oldDig = m->dig;	    /* the Glove closes, or opens */
    if (hasGlove(m))
	m->dig = (m->dig > 0.9) ? 1 : m->dig + 0.1;
    else
	m->dig = (m->dig < 0.1) ? 0 : m->dig - 0.1;
    m->oldRoot = m->root;
    if (m->root < wanted)
	m->root = (m->root > 0.88) ? 1 : m->root + 0.12;
    else if (m->root > wanted)
	m->root = (m->root < 0.12) ? 0 : m->root - 0.12;
}

void updateKongar(void)
{
    struct targetInfo * r;
    int i;

    for (i = 0; i < NUMRINGS; i++)
	if (rings[i].time > 0)
	    rings[i].time -= 1;
    updateBoulder();
    standUp(&Googelon, Googelon.beamOn || climbing() || (specialTime() > 0));
    for (r = targets->next; r != NULL; r = r->next)
	standUp(&r->monster, r->monster.beamOn);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static float fur[4] = {0.25, 0.17, 0.12, 1}, darkFur[4] = {0.17, 0.11, 0.08, 1}, silver[4] = {0.5, 0.47, 0.44, 1},
    skin[4] = {0.45, 0.36, 0.31, 1}, black[4] = {0.06, 0.05, 0.05, 1}, eye[4] = {1, 0.7, 0.15, 1},
    tooth[4] = {0.95, 0.92, 0.8, 1}, stone[4] = {0.5, 0.46, 0.4, 1}, darkStone[4] = {0.38, 0.35, 0.3, 1};

/* from its shoulder; the angles are 0 when it hangs, negative forward */

static void drawArm(float shoulder, float elbow, float glove)
{
    static float yellow[4] = {0.93, 0.7, 0.1, 1}, gold[4] = {0.78, 0.55, 0.07, 1}, metal[4] = {0.3, 0.31, 0.34, 1}, light[4] = {0.5, 0.95, 1, 1};
    float s = 0.4 + 0.6 * glove;
    int i;

    glRotatef(shoulder, 1, 0, 0);
    makercube(0, -0.02, 0,  0.13, 0.12, 0.13, fur);
    makercube(0, -0.22, 0,  0.1, 0.18, 0.11, fur);
    glTranslatef(0, -0.38, 0);
    glRotatef(elbow, 1, 0, 0);
    makercube(0, -0.17, 0,  0.115, 0.2, 0.12, darkFur);
    makercube(0, -0.42, 0.01,  0.1, 0.085, 0.1, skin);
    if (glove <= 0)
	return;

    /* a ring under the elbow, with its joint */
    glScalef(s, 1, s);
    makercube(0, -0.02, 0,  0.165, 0.035, 0.17, yellow);
    makercube(0, -0.065, 0,  0.15, 0.015, 0.155, metal);
    makercube(-0.165, 0.02, 0,  0.025, 0.07, 0.07, gold);
    makercube(-0.19, 0.02, 0,  0.012, 0.04, 0.04, metal);
    /* overlapping plates outside the forearm, bars on the other side */
    makercube(-0.13, -0.15, 0,  0.05, 0.08, 0.15, yellow);
    makercube(-0.15, -0.28, 0,  0.05, 0.07, 0.165, yellow);
    makercube(-0.185, -0.21, 0,  0.03, 0.075, 0.07, gold);
    makercube(0, -0.16, 0.13,  0.12, 0.085, 0.03, gold);
    makercube(0, -0.28, 0.145,  0.13, 0.065, 0.035, yellow);
    makercube(0, -0.22, -0.13,  0.1, 0.12, 0.025, metal);
    makercube(0.125, -0.22, 0.05,  0.015, 0.13, 0.025, gold);
    makercube(0.125, -0.22, -0.05,  0.015, 0.13, 0.025, gold);
    makercube(-0.12, -0.22, 0.155,  0.02, 0.1, 0.02, light);
    /* the wrist and the hand */
    makercube(0, -0.355, 0,  0.135, 0.02, 0.14, metal);
    makercube(-0.1, -0.42, 0.01,  0.045, 0.075, 0.13, yellow);
    makercube(0, -0.42, 0.115,  0.12, 0.065, 0.025, gold);
    for (i = -1; i < 3; i++)
	makercube(-0.02 + 0.06 * (i - 0.5), -0.51, 0.03,  0.024, 0.035, 0.1, (i % 2) ? yellow : metal);
}

void drawKongar(struct monsterInfo m, int counter, int detail)
{
    float up = m.oldRoot + (m.root - m.oldRoot) * blend, lean, y, z, shoulder, elbow, step, t;
    int side, attacks = m.beamOn && !m.monsterIsDead, drums = (m.monsterID == Googelon.monsterID) && (specialTime() > 0) && !m.monsterIsDead;

    if (m.monsterIsDead)
	up = 1;
    up = up * up * (3 - 2 * up);
    lean = 52 * (1 - up) + 6;
    if (drums)
	lean = -6;

    glPushMatrix();
    glRotatef(0.1 * m.headHorzRotate, 0, 1, 0);

    /* short legs, bent */
    for (side = -1; side < 2; side += 2)
	{
	glPushMatrix();
	glTranslatef(side * 0.17, side * m.rot1, side * m.rot2 - 0.05 * (1 - up));
	makercube(0, PLANEY + 0.36, 0,  0.12, 0.15, 0.14, fur);
	makercube(0, PLANEY + 0.16, 0.01,  0.1, 0.14, 0.11, darkFur);
	makercube(side * 0.015, PLANEY + 0.045, 0.07,  0.1, 0.045, 0.18, skin);
	glPopMatrix();
	}

    /* the trunk leans from its hips */
    glPushMatrix();
	glTranslatef(0, PLANEY + 0.48, 0);
	glRotatef(lean, 1, 0, 0);
	makercube(0, 0, 0,  0.24, 0.14, 0.18, fur);
	makercube(0, 0.2, 0.01,  0.25, 0.15, 0.19, fur);
	makercube(0, 0.44, 0,  0.33, 0.17, 0.21, fur);
	makercube(0, 0.6, -0.02,  0.24, 0.07, 0.17, darkFur);
	/* silver back, and bare chest */
	makercube(0, 0.3, -0.185,  0.21, 0.22, 0.025, silver);
	makercube(0.13, 0.45, 0.2,  0.115, 0.1, 0.03, skin);
	makercube(-0.13, 0.45, 0.2,  0.115, 0.1, 0.03, skin);
	makercube(0, 0.22, 0.19,  0.15, 0.1, 0.025, skin);

	/* its head stays straight */
	glPushMatrix();
	    glTranslatef(0, 0.72, 0.08);
	    glRotatef(-lean + 0.06 * m.headVertRotate, 1, 0, 0);
	    makercube(0, 0.08, 0.02,  0.15, 0.15, 0.15, fur);
	    makercube(0, 0.25, -0.03,  0.08, 0.06, 0.12, darkFur);	/* crest */
	    makercube(0, 0.1, 0.17,  0.115, 0.09, 0.02, skin);
	    makercube(0, 0.165, 0.185,  0.13, 0.03, 0.035, darkFur);	/* brow */
	    makercube(0.055, 0.115, 0.19,  0.028, 0.02, 0.01, eye);
	    makercube(-0.055, 0.115, 0.19,  0.028, 0.02, 0.01, eye);
	    makercube(0, 0.0, 0.2,  0.1, 0.065, 0.06, skin);		/* muzzle */
	    makercube(0.03, 0.045, 0.255,  0.015, 0.012, 0.01, black);
	    makercube(-0.03, 0.045, 0.255,  0.015, 0.012, 0.01, black);
	    makercube(0.16, 0.09, 0.02,  0.02, 0.04, 0.03, skin);	/* ears */
	    makercube(-0.16, 0.09, 0.02,  0.02, 0.04, 0.03, skin);
	    makercube(0, -0.025 - ((attacks || drums) ? 0.02 : 0), 0.258,  0.075, (attacks || drums) ? 0.03 : 0.008, 0.008, black);
	    if (attacks || drums)
		{
		makercube(0.045, -0.025, 0.265,  0.012, 0.018, 0.006, tooth);
		makercube(-0.045, -0.025, 0.265,  0.012, 0.018, 0.006, tooth);
		}
	glPopMatrix();
    glPopMatrix();

    /* the arms: fists on the ground, pounding, or beating the chest */
    y = PLANEY + 0.48 + 0.52 * cos(lean * PI / 180);
    z = 0.52 * sin(lean * PI / 180);
    for (side = -1; side < 2; side += 2)
	{
	step = m.monsterMoving ? -side * m.rot2 * 260 : 0;
	shoulder = step * (1 - 0.5 * up) - 12 * up;
	elbow = -14 - 14 * up;
	if (attacks)
	    {
	    /* the fists have just fallen when vine is the highest */
	    t = 1 - (m.vine - blend) / POUNDTIME;
	    t = (t < 0) ? 0 : (t > 1) ? 1 : t;
	    t = (t < 0.75) ? t / 0.75 : 4 * (1 - t);
	    shoulder = -48 - 115 * t;
	    elbow = -10 - 45 * t;
	    }
	if (drums)
	    {
	    shoulder = -38 - 14 * sin(counter * 1.6 + side * PI / 2);
	    elbow = -112 + 24 * sin(counter * 1.6 + side * PI / 2);
	    }
	glPushMatrix();
	glTranslatef(side * 0.41, y, z);
	if (drums)
	    glRotatef(side * -22, 0, 1, 0);
	drawArm(shoulder, elbow, (side < 0) ? m.oldDig + (m.dig - m.oldDig) * blend : 0);
	glPopMatrix();
	}

    if (!m.monsterIsDead && (detail > 0))
	{
	glColor4fv(black);
	drawShadow(0, 0.1 * (1 - up), 0.38, 0.3 + 0.12 * (1 - up));
	}
    glPopMatrix();
}

/* the rings and the boulder, in the world */

void drawKongarThings(float still)
{
    float x, z, r, a, t;
    int i, j;

    if (boulder.time > 0)
	{
	x = boulder.x + globalxshift + scrollX;
	z = boulder.z + globalzshift + scrollZ;
	glPushMatrix();
	glTranslatef(x + BOULDERSPEED * boulder.dirX * (still - 1), PLANEY + BOULDERSIZE, z + BOULDERSPEED * boulder.dirZ * (still - 1));
	glRotatef(atan2(boulder.dirX, boulder.dirZ) * 180 / PI, 0, 1, 0);
	glRotatef((BOULDERTIME - boulder.time + still) * BOULDERSPEED / BOULDERSIZE * 180 / PI, 1, 0, 0);
	r = BOULDERSIZE * 0.72;
	makercube(0, 0, 0, r, r, r, stone);
	makercube(0, 0, 0, 1.3 * r, 0.6 * r, 0.6 * r, darkStone);
	makercube(0, 0, 0, 0.6 * r, 1.3 * r, 0.6 * r, stone);
	makercube(0, 0, 0, 0.6 * r, 0.6 * r, 1.3 * r, darkStone);
	glPopMatrix();
	}

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glEnable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);
    for (i = 0; i < NUMRINGS; i++)
	{
	if (rings[i].time == 0)
	    continue;
	t = (RINGTIME - rings[i].time + still) / RINGTIME;
	r = rings[i].radius * (0.35 + 0.65 * t);
	glBegin(GL_QUAD_STRIP);
	for (j = 0; j <= 32; j++)
	    {
	    a = j * TWOPI / 32;
	    glColor4f(1, 0.9, 0.7, 0);
	    glVertex3f(0.75 * r * sin(a), PLANEY + 0.25, 0.75 * r * cos(a));
	    glColor4f(1, 0.9, 0.7, 0.8 * (1 - t));
	    glVertex3f(r * sin(a), PLANEY + 0.25, r * cos(a));
	    }
	glEnd();
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}
