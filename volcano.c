/*
 * volcano.c
 * the volcano wakes up when the monster stays near it, or when a beam hits
 * it: it throws rocks, and the lava flows on the ground for a while. It hurts
 * everybody, and has its own random numbers
 */

#include "game.h"
#include "language.h"

#define ROCKS	    24
#define FLOWS	    4
#define NEARVOLCANO 5
#define PATIENCE    125	    /* steps near it before it wakes up */
#define ERUPTTIME   300
#define COOLTIME    250	    /* the lava stays on the ground */
#define SLEEPTIME   1500    /* before another eruption */
#define ROCKFALL    0.006
#define TOP	    2.3
#define BASE	    2.5	    /* radius of the volcano */
#define FLOWLENGTH  3.6
#define FLOWWIDTH   0.32

static struct
    {
    float x, y, z;	    /* relative to the ground */
    float xv, yv, zv;
    int flying;
    } rocks[ROCKS];

static float cx, cz;	    /* the crater, relative to the ground */
static int here;	    /* is there a volcano? */
static int anger, eruption, cooling, rest;
static unsigned int randomState = 1;

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

/* at the beginning of a city */

void findVolcano(int city)
{
    struct tree * t;

    memset(rocks, 0, sizeof(rocks));
    here = anger = eruption = cooling = rest = 0;
    randomState = 77 + city;
    for (t = treelist->next; (t != NULL) && !here; t = t->next)
	if ((t->type == 3) && (t->treeshape == VOLCANOSHAPE))
	    {
	    here = 1;
	    cx = t->x - globalxshift;
	    cz = t->z - globalzshift;
	    }
}

int volcanoHere(void)
{
    return(here);
}

int erupting(void)
{
    return(eruption);
}

void startEruption(void)
{
    if (!here || (eruption > 0))
	return;
    eruption = ERUPTTIME;
    cooling = COOLTIME;
    rest = SLEEPTIME;
    anger = 0;
    announce(T(eruption));
    smokeTank(cx + globalxshift, PLANEY + TOP, cz + globalzshift, 1);
#ifdef SOUND
    doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, cx + globalxshift, 0, cz + globalzshift);
#endif
}

/* where a flow is, at a distance r of the crater: the same places as on the */
/* slopes (landmarks.c)                                                      */

static float flowAngle(int i, float r)
{
    return(i * 1.7 + 0.12 * sin(5 * 1.9 + i) + 0.1 * sin((r - BASE) * 2 + i));
}

static float flowEnd(void)
{
    float part = (ERUPTTIME - eruption) / (0.6 * ERUPTTIME);

    return(BASE + FLOWLENGTH * ((part > 1) ? 1 : part));
}

static int inLava(float x, float z)
{
    float dx = x - cx - globalxshift, dz = z - cz - globalzshift, r = hypot(dx, dz), a;
    int i;

    if ((cooling == 0) || (r < BASE) || (r > flowEnd()))
	return(0);
    for (i = 0; i < FLOWS; i++)
	{
	a = flowAngle(i, r);
	if (hypot(dx - r * sin(a), dz - r * cos(a)) < FLOWWIDTH)
	    return(1);
	}
    return(0);
}

static void hurt(struct monsterInfo * m, float energy)
{
    if (!m->monsterIsDead && !isHidden(m))
	m->energyRemaining -= energy * rageWound(m) * plantWound(m);	/* the resistance does not help */
}

static void throwRock(void)
{
    float a = dice(628) * 0.01, d = BASE + 0.5 + dice(60) * 0.1, time, x, z;
    int i;

    for (i = 0; (i < ROCKS) && rocks[i].flying; i++)
	;
    if (i == ROCKS)
	return;
    x = cx + d * sin(a);
    z = cz + d * cos(a);
    /* some of them fall near the monster */
    if ((dice(4) == 0) && (hypot(cx + globalxshift, cz + globalzshift) < 10))
	{
	x = (dice(200) - 100) * 0.01 - globalxshift;
	z = (dice(200) - 100) * 0.01 - globalzshift;
	}
    rocks[i].flying = 1;
    rocks[i].x = cx;
    rocks[i].y = PLANEY + TOP;
    rocks[i].z = cz;
    rocks[i].yv = 0.14 + dice(60) * 0.001;
    /* y + yv t - fall t(t+1)/2 = 0 */
    time = (rocks[i].yv + sqrt(rocks[i].yv * rocks[i].yv + 2 * ROCKFALL * TOP)) / ROCKFALL;
    rocks[i].xv = (x - cx) / time;
    rocks[i].zv = (z - cz) / time;
}

static void rockFalls(float x, float z)
{
    struct tree * t;
    struct tank * tank;
    struct targetInfo * target;

    addBoom(x, PLANEY + 0.15, z, NULL);
    addCrater(x, z, 0.25);
    shakeGround(x, z, 0.5);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, x, 0, z);
#endif
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type <= 1) && (t->treeshape != 33) && (hypot(t->x - x, t->z - z) < 0.6))
	    hitTree(t, NULL, 2);
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if ((tank->y < PLANEY + 1.2) && (hypot(tank->x - x, tank->z - z) < 0.6))
	    hitTank(tank, 6, NULL);
    for (target = targets->next; target != NULL; target = target->next)
	if (hypot(target->x - x, target->z - z) < 0.6)
	    hurt(&target->monster, 5);
    if (hypot(x, z) < 0.6)
	hurt(&Googelon, 5);
}

/* the lava burns what walks, and what is built */

static void burn(void)
{
    struct tree * t;
    struct tank * tank;
    struct targetInfo * target;

    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if ((tank->y < PLANEY + 0.4) && inLava(tank->x, tank->z))
	    hitTank(tank, 1, NULL);
    for (target = targets->next; target != NULL; target = target->next)
	if ((target->monster.bottom < PLANEY + 0.3) && inLava(target->x, target->z))
	    hurt(&target->monster, 0.25);
    if ((Googelon.bottom < PLANEY + 0.3) && inLava(0, 0))
	hurt(&Googelon, 0.25);
    if (cooling % 10 == 0)
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type <= 1) && (t->treeshape != 33) && inLava(t->x, t->z))
		hitTree(t, NULL, 1);
}

static int provoked(void)
{
    float x = cx + globalxshift, z = cz + globalzshift, d = hypot(x, z), a = Googelon.headHorzRotate * BIG_DEG_TO_RAD, along;

    if (!Googelon.beamOn || !hasBeam(Googelon.monster) || (d > beamOf(&Googelon) + BASE))
	return(0);
    along = x * sin(a) + z * cos(a);
    return((along > 0) && (fabs(x * cos(a) - z * sin(a)) < 0.6 * BASE));
}

void updateVolcano(void)
{
    float d;
    int i;

    if (!here || (mode != PLAYMODE))
	return;

    d = hypot(cx + globalxshift, cz + globalzshift);
    if (rest > 0)
	rest -= 1;
    else if (!Googelon.monsterIsDead)
	{
	if (d < NEARVOLCANO)
	    anger += 1;
	else if (anger > 0)
	    anger -= 1;
	if (provoked())
	    anger += 6;
	/* it warns before */
	if (anger > PATIENCE / 2)
	    shakeGround(cx + globalxshift, cz + globalzshift, 0.25);
	if (anger > PATIENCE)
	    startEruption();
	}

    if (eruption > 0)
	{
	eruption -= 1;
	shakeGround(cx + globalxshift, cz + globalzshift, 0.35);
	if (eruption % 5 == 0)
	    throwRock();
	if (eruption % 4 == 0)
	    smokeTank(cx + globalxshift, PLANEY + TOP + 0.2, cz + globalzshift, 0);
	}
    else if (cooling > 0)
	cooling -= 1;
    if (cooling > 0)
	burn();

    for (i = 0; i < ROCKS; i++)
	if (rocks[i].flying)
	    {
	    rocks[i].x += rocks[i].xv;
	    rocks[i].z += rocks[i].zv;
	    rocks[i].yv -= ROCKFALL;
	    rocks[i].y += rocks[i].yv;
	    if (rocks[i].y < PLANEY + 0.1)
		{
		rocks[i].flying = 0;
		rockFalls(rocks[i].x + globalxshift, rocks[i].z + globalzshift);
		}
	    }
}

void drawVolcanoFire(float still)
{
    static float hot[4] = {1, 0.45, 0.05, 1}, stone[4] = {0.3, 0.2, 0.17, 1};
    float back = 1 - still, r, a, end = flowEnd(), x, z, heat, wide, t = mainCounter * 0.1;
    int i, j;

    if (!here)
	return;

    for (i = 0; i < ROCKS; i++)
	if (rocks[i].flying)
	    {
	    glPushMatrix();
	    glTranslatef(rocks[i].x - rocks[i].xv * back + globalxshift + scrollX, rocks[i].y - rocks[i].yv * back,
			 rocks[i].z - rocks[i].zv * back + globalzshift + scrollZ);
	    glRotatef((mainCounter + still) * 17 + i * 40, 1, 0.5, 0.2);
	    makercube(0, 0, 0, 0.12, 0.09, 0.1, stone);
	    makercube(0, 0, 0, 0.09, 0.1, 0.11, hot);
	    glPopMatrix();
	    }

    if (cooling == 0)
	return;
    heat = (float) cooling / COOLTIME;
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);
    for (i = 0; i < FLOWS; i++)
	{
	glBegin(GL_QUAD_STRIP);
	for (j = 0; j <= 12; j++)
	    {
	    r = BASE + (end - BASE) * j / 12;
	    a = flowAngle(i, r);
	    wide = FLOWWIDTH * (0.75 + 0.25 * sin(j * 1.3 + i)) * ((j == 12) ? 0.4 : 1);
	    x = cx + globalxshift + scrollX + r * sin(a);
	    z = cz + globalzshift + scrollZ + r * cos(a);
	    glColor3f(0.2 + 0.8 * heat, (0.35 + 0.2 * sin(t * 2 - j + i)) * heat + 0.12 * (1 - heat), 0.1 * (1 - heat));
	    glVertex3f(x - wide * cos(a), PLANEY + 0.03, z + wide * sin(a));
	    glVertex3f(x + wide * cos(a), PLANEY + 0.03, z - wide * sin(a));
	    }
	glEnd();
	}
    glPopAttrib();
}

/* called by drawLights(), at night */

void lightVolcano(void)
{
    float r, a, heat = (float) cooling / COOLTIME;
    int i;

    for (i = 0; (i < ROCKS) && here; i++)
	if (rocks[i].flying)
	    halo(rocks[i].x + globalxshift + scrollX, rocks[i].y, rocks[i].z + globalzshift + scrollZ, 0.35, 0.5, 0.2, 0.03);
    for (i = 0; (i < FLOWS) && (cooling > 0); i++)
	for (r = BASE; r < flowEnd(); r += 0.7)
	    {
	    a = flowAngle(i, r);
	    groundLight(cx + globalxshift + scrollX + r * sin(a), cz + globalzshift + scrollZ + r * cos(a), 0.9,
			0.6 * heat, 0.25 * heat, 0.03);
	    }
}
