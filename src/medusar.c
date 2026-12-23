/*
 * medusar.c
 * Medusar: a giant jellyfish, which floats over the ground and the water. Its
 * tentacles electrify what is around, and take control of the vehicles: they
 * follow it and fire at the army, until their engine burns
 */

#include "game.h"
#include "language.h"

#define SHOCKTIME   9	    /* steps between two discharges */
#define SHOCKREACH  2
#define SHOCKPOWER  4
#define SHOCKDAZE   35
#define MAXPUPPETS  5
#define PUPPETLIFE  600
#define PUPPETSPEED 0.055
#define PUPPETRANGE 4.5
#define PUPPETDELAY 32
#define STORMDAZE   140
#define MAXBABIES   8
#define BABYLIFE    75
#define BABYFOOD    12	    /* energy, for the second special attack */

/* their places are relative to the ground */
static struct { int life, type, delay; float x, z, oldX, oldZ, angle; } puppets[MAXPUPPETS];
static struct { int life; float x, z, xv, zv; } babies[MAXBABIES];
static int taken;	    /* for the scenarios */

static int isJelly(struct monsterInfo * m)
{
    return(m->monster == MEDUSAR);
}

void resetMedusar(void)
{
    memset(puppets, 0, sizeof(puppets));
    memset(babies, 0, sizeof(babies));
    taken = 0;
}

int puppetCount(void)
{
    int i, n = 0;

    for (i = 0; i < MAXPUPPETS; i++)
	n += (puppets[i].life > 0);
    return(n);
}

int puppetsTaken(void)
{
    return(taken);
}

/* the nearest vehicle at less than reach obeys from now on */

static int takeControl(float reach)
{
    struct tank * t, * best = NULL;
    float d, near = reach;
    int i;

    for (i = 0; (i < MAXPUPPETS) && (puppets[i].life > 0); i++)
	;
    if ((i == MAXPUPPETS) || (mode != PLAYMODE))
	return(0);
    for (t = tanklist; t->next != NULL; t = t->next)
	{
	d = hypot(t->next->x, t->next->z);
	if ((d < near) && (t->next->damage > 0) && (t->next->strength == 0) && !t->next->boat && !t->next->kind &&
	    ((t->next->type == TANK) || (t->next->type == LAUNCHER) || (t->next->type == MASERTANK)))
	    {
	    near = d;
	    best = t;
	    }
	}
    if (best == NULL)
	return(0);
    t = best->next;
    puppets[i].life = PUPPETLIFE;
    puppets[i].type = t->type;
    puppets[i].delay = PUPPETDELAY / 2 + 5 * i;
    puppets[i].x = puppets[i].oldX = t->x - globalxshift;
    puppets[i].z = puppets[i].oldZ = t->z - globalzshift;
    puppets[i].angle = t->theta;
#ifdef SOUND
    if ((t->type == MASERTANK) && (t->maserCount > 0))
	stopSound(t->source);
#endif
    addScore(t->type, &Googelon);
    best->next = t->next;
    forgetTank(t);
    free(t);
    if (taken++ == 0)
	announce(T(puppet));
    return(1);
}

/* the usual attack */

void updateShock(float x, float z, struct monsterInfo * m)
{
    float reach = SHOCKREACH * ((m == &Googelon) ? upgradeRange() * mutantRange(m) : 1);

    if (m->vine > 0)
	return;
    m->vine = SHOCKTIME;
#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, x, 0, z);
#endif
    /* two of them each time, before the current destroys the others */
    if ((m == &Googelon) && takeControl(reach))
	takeControl(reach);
    sweep(x, z, 0, m, reach, PI, 2, SHOCKPOWER, 1, SHOCKDAZE);
}

/* the special attack: farther and farther, and it takes what it reaches */

void electricStorm(int step)
{
    float reach = 1.8 + 0.7 * (step / 8);

    if (step % 8)
	return;
    while (takeControl(reach + 0.5))
	;
    sweep(0, 0, 0, &Googelon, reach, PI, 4, 6, 2, STORMDAZE);
    addShake(0, 0, 0.4);
}

/* the second one: small jellyfish, which burst on what they meet */

void releaseBabies(void)
{
    int i;

    for (i = 0; i < MAXBABIES; i++)
	{
	babies[i].life = BABYLIFE;
	babies[i].x = -globalxshift;
	babies[i].z = -globalzshift;
	babies[i].xv = 0.055 * sin(i * TWOPI / MAXBABIES);
	babies[i].zv = 0.055 * cos(i * TWOPI / MAXBABIES);
	}
    Googelon.energyRemaining += BABYFOOD;
    if (Googelon.energyRemaining > maxEnergy())
	Googelon.energyRemaining = maxEnergy();
}

static int touches(float x, float z)
{
    struct tree * t;
    struct tank * v;
    struct targetInfo * r;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && t->intact && (t->treeshape != 33) && !isBridge(t) && (hypot(t->x - x, t->z - z) < 0.55))
	    return(1);
    for (v = tanklist->next; v != NULL; v = v->next)
	if ((v->damage > 0) && (v->y < PLANEY + 1.5) && (hypot(v->x - x, v->z - z) < 0.5))
	    return(1);
    for (r = targets->next; r != NULL; r = r->next)
	if (!r->monster.monsterIsDead && !friends(&Googelon, &r->monster) && (hypot(r->x - x, r->z - z) < 0.6))
	    return(1);
    return(0);
}

static void updateBabies(void)
{
    float x, z;
    int i, k;

    for (i = 0; i < MAXBABIES; i++)
	{
	if (babies[i].life == 0)
	    continue;
	babies[i].life -= 1;
	babies[i].x += babies[i].xv;
	babies[i].z += babies[i].zv;
	x = babies[i].x + globalxshift;
	z = babies[i].z + globalzshift;
	if ((babies[i].life > 0) && ((babies[i].life > BABYLIFE - 12) || !touches(x, z)))
	    continue;
	babies[i].life = 0;
	sweep(x, z, 0, &Googelon, 1.1, PI, 2, 8, 3, 60);
	for (k = 0; k < 3; k++)
	    addBoom(x + randy(0.3), PLANEY + 0.4, z + randy(0.3), &Googelon);
#ifdef SOUND
	doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE, x, 0, z);
#endif
	}
}

/* they go around the monster, and fire at the army, then at the city */

static void updatePuppet(int i)
{
    float x = puppets[i].x + globalxshift, z = puppets[i].z + globalzshift, d, near = PUPPETRANGE, aimX = 0, aimZ = 0, aimY = 0;
    float a = i * TWOPI / MAXPUPPETS + Googelon.headHorzRotate * BIG_DEG_TO_RAD, goX, goZ;
    struct tank * t;
    struct tree * b;
    struct targetInfo * r;

    puppets[i].oldX = puppets[i].x;
    puppets[i].oldZ = puppets[i].z;
    if (--puppets[i].life <= 0)
	{
	addBoom(x, PLANEY + 0.2, z, &Googelon);
	smokeTank(x, PLANEY + 0.2, z, 0);
	return;
	}
    goX = 1.5 * sin(a) - x;
    goZ = 1.5 * cos(a) - z;
    d = hypot(goX, goZ);
    if (d > 0.25)
	{
	puppets[i].x += goX / d * PUPPETSPEED;
	puppets[i].z += goZ / d * PUPPETSPEED;
	puppets[i].angle = atan2(goX, goZ);
	}
    if (--puppets[i].delay > 0)
	return;

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && !isUnder(t) && ((d = hypot(t->x - x, t->z - z)) < near))
	    {
	    near = d;
	    aimX = t->x;
	    aimZ = t->z;
	    aimY = t->y + 0.1;
	    }
    for (r = targets->next; r != NULL; r = r->next)
	if (!r->monster.monsterIsDead && !friends(&Googelon, &r->monster) && !isHidden(&r->monster) && ((d = hypot(r->x - x, r->z - z)) < near))
	    {
	    near = d;
	    aimX = r->x;
	    aimZ = r->z;
	    aimY = PLANEY + 0.7;
	    }
    if (near == PUPPETRANGE)
	for (b = treelist->next; b != NULL; b = b->next)
	    if ((b->type == 1) && b->intact && (b->treeshape != 33) && !isBridge(b) && !isShielded(b) && ((d = hypot(b->x - x, b->z - z)) < near))
		{
		near = d;
		aimX = b->x;
		aimZ = b->z;
		aimY = PLANEY + 0.3;
		}
    if (near == PUPPETRANGE)
	return;
    puppets[i].delay = PUPPETDELAY;
    puppets[i].angle = atan2(aimX - x, aimZ - z);
    d = near / 0.22 + 1;    /* steps of the shell */
    addProjectile(x, PLANEY + 0.3, z, PROJTECHS, (aimX - x) / d, (aimY - PLANEY - 0.3) / d, (aimZ - z) / d, 1000, &Googelon);
#ifdef SOUND
    doSoundAt(getFreeSource(), TANKFIRE, AL_FALSE, x, 0, z);
#endif
}

void updateMedusar(void)
{
    struct targetInfo * r;
    int i;

    if (isJelly(&Googelon) && (Googelon.vine > 0))
	Googelon.vine -= 1;
    for (r = targets->next; r != NULL; r = r->next)
	if (isJelly(&r->monster) && (r->monster.vine > 0))
	    r->monster.vine -= 1;
    updateBabies();
    for (i = 0; i < MAXPUPPETS; i++)
	if (puppets[i].life > 0)
	    updatePuppet(i);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

/* a ring of its umbrella, with a wave on its edge */

static void slice(float y1, float r1, float y2, float r2, const float * c1, const float * c2, float wave)
{
    float a, w;
    int i;

    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= 16; i++)
	{
	a = i * TWOPI / 16;
	w = wave * ((i % 2) ? 1 : -1);
	glColor4f(c1[0] * (0.9 + 0.1 * sin(a)), c1[1] * (0.9 + 0.1 * sin(a)), c1[2], c1[3]);
	glVertex3f(r1 * sin(a), y1 + w, r1 * cos(a));
	glColor4f(c2[0] * (0.9 + 0.1 * sin(a)), c2[1] * (0.9 + 0.1 * sin(a)), c2[2], c2[3]);
	glVertex3f(r2 * sin(a), y2, r2 * cos(a));
	}
    glEnd();
}

static void jelly(float time, int active, int small)
{
    static const float edge[4] = {0.35, 0.25, 0.75, 1}, middle[4] = {0.55, 0.45, 0.95, 1}, top[4] = {0.8, 0.75, 1, 1};
    static float heart[4] = {1, 0.45, 0.75, 1}, eye[4] = {0.95, 1, 1, 1}, dark[4] = {0.1, 0.05, 0.2, 1};
    float beat = sin(time * 0.16), open = 1 + 0.07 * beat, y = 0.85 + 0.06 * sin(time * 0.16 - 1), a, r, x1, z1, y1, x2, z2, y2;
    int i, k, parts = small ? 4 : 7, arms = small ? 5 : 10;

    slice(y, 0.5 * open, y + 0.16, 0.52 * open, edge, middle, 0.035);
    slice(y + 0.16, 0.52 * open, y + 0.34, 0.4 * open, middle, middle, 0);
    slice(y + 0.34, 0.4 * open, y + 0.46, 0.2, middle, top, 0);
    slice(y + 0.46, 0.2, y + 0.5, 0.0, top, top, 0);
    slice(y + 0.02, 0.48 * open, y + 0.1, 0.1, edge, dark, 0.03);
    makercube(0, y + 0.02, 0, 0.13, 0.1, 0.13, heart);
    if (!small)
	for (i = -1; i < 2; i += 2)
	    {
	    makercube(0.17 * i, y + 0.21, 0.44 * open, 0.06, 0.055, 0.05, eye);
	    makercube(0.17 * i, y + 0.2, 0.49 * open, 0.025, 0.035, 0.02, dark);
	    }

    /* tentacles, which wave, and shine when they discharge */
    for (i = 0; i < arms; i++)
	{
	a = i * TWOPI / arms;
	r = (i % 2) ? 0.4 : 0.2;
	x1 = r * sin(a);
	z1 = r * cos(a);
	y1 = y + 0.03;
	glBegin(GL_QUAD_STRIP);
	for (k = 0; k <= parts; k++)
	    {
	    float w = 0.035 * (1 - 0.8 * k / parts), out = active ? 0.13 * k : 0.012 * k;

	    x2 = x1 + (out + 0.05 * sin(time * 0.14 + k * 0.9 + i)) * sin(a);
	    z2 = z1 + (out + 0.05 * sin(time * 0.14 + k * 0.9 + i)) * cos(a);
	    y2 = y1 - 0.9 * k / parts * (active ? 0.8 : 1);
	    if (active && ((k + (int) time) % 3 == 0))
		glColor3f(0.85, 1, 1);
	    else
		glColor3f(0.5 + 0.4 * k / parts, 0.35 + 0.1 * (i % 2), 0.9);
	    glVertex3f(x2 - w * cos(a), y2, z2 + w * sin(a));
	    glVertex3f(x2 + w * cos(a), y2, z2 - w * sin(a));
	    }
	glEnd();
	}
}

/* sparks from the tentacles to the ground around */

static void sparks(float time, float reach, int count)
{
    float a, x, z, px, py, pz;
    int i, k, n = time;

    glLineWidth(2);
    for (i = 0; i < count; i++)
	{
	a = ((i * 137 + n * 53) % 360) * PI / 180;
	x = reach * sin(a);
	z = reach * cos(a);
	glBegin(GL_LINE_STRIP);
	for (k = 0; k <= 5; k++)
	    {
	    px = 0.25 * sin(a) + (x - 0.25 * sin(a)) * k / 5 + ((k % 5) ? 0.09 * sin(n * 1.7 + k * 5 + i) : 0);
	    pz = 0.25 * cos(a) + (z - 0.25 * cos(a)) * k / 5 + ((k % 5) ? 0.09 * cos(n * 2.3 + k * 3 + i) : 0);
	    py = PLANEY + 0.75 * (1 - k / 5.0) + 0.04;
	    glColor3f(0.6 + 0.08 * k, 0.9, 1);
	    glVertex3f(px, py, pz);
	    }
	glEnd();
	}
}

void drawMedusar(struct monsterInfo m, int counter, int detail)
{
    static const float dark[4] = {0.1, 0.1, 0.15, 1};
    float time = counter + ((m.monsterID == Googelon.monsterID) ? blend : 0);
    int active = m.beamOn && !m.monsterIsDead;

    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_LINE_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel((detail > 0) ? GL_SMOOTH : GL_FLAT);
    glRotatef(0.1 * m.headHorzRotate, 0, 1, 0);
    glPushMatrix();
    glTranslatef(0, PLANEY + 0.15 + 0.05 * sin(time * 0.08), 0);
    /* it leans where it goes */
    glRotatef(m.monsterGo ? 12 : m.monsterBack ? -12 : 0, 1, 0, 0);
    jelly(time, active, detail < 0);
    glPopMatrix();
    if (active)
	sparks(time, SHOCKREACH * 0.9, 7);
    if ((m.monsterID == Googelon.monsterID) && (specialTime() > 0) && !m.monsterIsDead)
	sparks(time, 1.8 + 3.2 * (1 - specialTime() / 40.0), 16);
    glPopAttrib();
    if (!m.monsterIsDead && (detail > 0))
	{
	glColor4fv(dark);
	drawShadow(0, 0, 0.45, 0.45);
	}
    glPopMatrix();
}

/* what obeys it, and its babies */

void drawPuppets(float still)
{
    float x, z;
    int i;

    for (i = 0; i < MAXPUPPETS; i++)
	{
	if (puppets[i].life <= 0)
	    continue;
	x = puppets[i].oldX + (puppets[i].x - puppets[i].oldX) * still + globalxshift + scrollX;
	z = puppets[i].oldZ + (puppets[i].z - puppets[i].oldZ) * still + globalzshift + scrollZ;
	if ((fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	glPushMatrix();
	glTranslatef(x, 0, z);
	glPushMatrix();
	glRotatef(puppets[i].angle * 180 / PI, 0, 1, 0);
	drawVehicle(puppets[i].type);
	glPopMatrix();
	/* a small crown of sparks tells whose it is */
	glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT);
	glTranslatef(0, PLANEY + 0.08, 0);
	glScalef(0.28, 0.4, 0.28);
	glTranslatef(0, -PLANEY, 0);
	sparks(mainCounter + still + 7 * i, 1, (puppets[i].life > 75) ? 5 : (mainCounter % 6 < 3) ? 8 : 0);
	glPopAttrib();
	glPopMatrix();
	}
    for (i = 0; i < MAXBABIES; i++)
	if (babies[i].life > 0)
	    {
	    glPushMatrix();
	    glPushAttrib(GL_ENABLE_BIT);
	    glDisable(GL_CULL_FACE);
	    glTranslatef(babies[i].x - babies[i].xv * (1 - still) + globalxshift + scrollX, PLANEY + 0.1,
			 babies[i].z - babies[i].zv * (1 - still) + globalzshift + scrollZ);
	    glScalef(0.4, 0.4, 0.4);
	    jelly(mainCounter + still + 9 * i, 0, 1);
	    glPopAttrib();
	    glPopMatrix();
	    }
}
