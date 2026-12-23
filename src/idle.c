/*
 * idle.c
 * what a monster does when its player does nothing: it yawns, scratches
 * itself, juggles with a car... Drawn only: nothing here changes the game
 */

#include "game.h"

#define IDLETIME    200	    /* steps before the first one */
#define ACTTIME	    80	    /* each of them lasts */
#define ACTREST	    110
#define ACTS	    3	    /* for each monster */

enum act { YAWN, SCRATCH, JUGGLE, TURN, HOP };

/* same order as the monsters in battalion.h */
static const int acts[NUMMONSTERS][ACTS] = {
    [GOOGELON] = {YAWN, JUGGLE, SCRATCH}, [VAPOUR] = {TURN, YAWN, JUGGLE}, [TECHS] = {SCRATCH, JUGGLE, YAWN},
    [FLUTTER] = {YAWN, TURN, SCRATCH}, [MEKAGON] = {JUGGLE, TURN, YAWN}, [ARACHNA] = {HOP, SCRATCH, JUGGLE},
    [VERMIS] = {YAWN, SCRATCH, HOP}, [FLORAX] = {YAWN, JUGGLE, SCRATCH}, [KRAKEN] = {JUGGLE, YAWN, HOP},
    [HYDRAX] = {YAWN, SCRATCH, TURN}, [KONGAR] = {SCRATCH, JUGGLE, HOP}, [MORPHAX] = {HOP, YAWN, TURN},
    [MEDUSAR] = {TURN, HOP, JUGGLE}, [GRANITOR] = {SCRATCH, YAWN, JUGGLE}};

/* the player, and the second one */
static struct { int still, horz, vert; float energy; } waits[2];

void resetIdle(void)
{
    memset(waits, 0, sizeof(waits));
}

/* -1 = nothing; age: from 0 to ACTTIME */

static int actNow(int who, int monster, float now, float * age)
{
    int since = waits[who].still - IDLETIME, turn;

    if (since < 0)
	return(-1);
    turn = since / (ACTTIME + ACTREST);
    *age = since - turn * (ACTTIME + ACTREST) + now;
    if (*age >= ACTTIME)
	return(-1);
    return(acts[monster][turn % ACTS]);
}

int idleAct(void)
{
    float age;

    return(actNow(0, Googelon.monster, 0, &age) + 1);
}

static void watch(int who, struct monsterInfo * m, int busy)
{
    if (busy || m->monsterIsDead || m->monsterMoving || m->monsterGo || m->monsterBack || m->beamOn || isHidden(m) || (footOf(m) > 0.1) ||
	(m->headHorzRotate != waits[who].horz) || (m->headVertRotate != waits[who].vert) ||
	(m->energyRemaining < waits[who].energy - 0.3) || (strikeAngle(who, 0.5) != 0))
	waits[who].still = 0;
    else
	waits[who].still += 1;
    waits[who].horz = m->headHorzRotate;
    waits[who].vert = m->headVertRotate;
    waits[who].energy = m->energyRemaining;
}

/* one step, after everything has moved */

void updateIdle(void)
{
    struct targetInfo * t = secondPlayer();

    if ((mode != PLAYMODE) || editing || victory || onHold() || arenaGame || hiding())
	{
	resetIdle();
	return;
	}
    watch(0, &Googelon, keycontrol != 0);
    if ((t != NULL) && twoHumans())
	watch(1, &t->monster, 0);
}

static float smooth(float age)
{
    float up = age / 18, down = (ACTTIME - age) / 18;

    up = (up < down) ? up : down;
    if (up >= 1)
	return(1);
    return((up <= 0) ? 0 : up * up * (3 - 2 * up));
}

/* turns around the feet: forward is where the monster looks */

static void lean(float heading, float forward, float aside)
{
    glTranslatef(0, PLANEY, 0);
    glRotatef(heading, 0, 1, 0);
    glRotatef(forward, 1, 0, 0);
    glRotatef(aside, 0, 0, 1);
    glRotatef(-heading, 0, 1, 0);
    glTranslatef(0, -PLANEY, 0);
}

/* the pose, before the monster is drawn; m is a copy, whose head can turn */

void idlePose(struct monsterInfo * m, int isTarget, float still)
{
    float age = 0, k;
    int who = isTarget ? 1 : 0, act;

    if ((isTarget == 2) || (isTarget && !m->human) || (!isTarget && (view == MONSTERVIEW)))
	return;
    act = actNow(who, m->monster, still, &age);
    if (act < 0)
	return;
    k = smooth(age);
    switch (act)
	{
	case YAWN:	/* backwards, and stretched */
			lean(0.1 * m->headHorzRotate, -13 * k, 0);
			glTranslatef(0, PLANEY, 0);
			glScalef(1 - 0.04 * k, 1 + 0.1 * k, 1 - 0.04 * k);
			glTranslatef(0, -PLANEY, 0);
			m->headVertRotate -= 260 * k;
			break;
	case SCRATCH:	lean(0.1 * m->headHorzRotate, 5 * k, 11 * k + 4 * k * sin(age * 1.7));
			m->headVertRotate += 150 * k;
			break;
	case JUGGLE:	/* it follows the car with its head */
			m->headVertRotate -= 160 * k;
			lean(0.1 * m->headHorzRotate, -4 * k, 5 * k * sin(age * TWOPI / 20));
			break;
	case TURN:	m->headHorzRotate += 3600 * age / ACTTIME * k;
			break;
	case HOP:	glTranslatef(0, 0.28 * k * fabs(sin(age * TWOPI / 32)), 0);
			break;
	}
}

/* what goes with it, in the same place */

void drawIdle(struct monsterInfo * m, int isTarget, float still)
{
    float age = 0, k, a = m->headHorzRotate * BIG_DEG_TO_RAD, x, y, t;
    int who = isTarget ? 1 : 0, act, i;

    if ((lod < 0) || (isTarget == 2) || (isTarget && !m->human) || (!isTarget && (view == MONSTERVIEW)))
	return;
    act = actNow(who, m->monster, still, &age);
    if (act < 0)
	return;
    k = smooth(age);
    if (act == JUGGLE)
	{
	/* from one hand to the other, over the head */
	t = fmod(age, 20) / 20;
	x = 0.42 * cos(t * PI) * (((int) (age / 20) % 2) ? -1 : 1);
	y = 0.75 + 1.15 * k * 4 * t * (1 - t);
	glPushMatrix();
	glTranslatef(x * cos(a) + 0.25 * sin(a), PLANEY + y, -x * sin(a) + 0.25 * cos(a));
	glRotatef(age * 27, 0.4, 0.3, 1);
	drawToyCar(who);
	glPopMatrix();
	}
    if (act == SCRATCH)
	{
	/* dust falls */
	glPushAttrib(GL_ENABLE_BIT | GL_POINT_BIT);
	glDisable(GL_LIGHTING);
	glPointSize(3);
	glColor3f(0.75, 0.7, 0.6);
	glBegin(GL_POINTS);
	for (i = 0; i < 10; i++)
	    {
	    t = fmod(age * 0.045 + i * 0.37, 1);
	    glVertex3f(0.4 * sin(i * 2.4) * (1 + 0.4 * t), PLANEY + 0.95 * (1 - t), 0.4 * cos(i * 2.4) * (1 + 0.4 * t));
	    }
	glEnd();
	glPopAttrib();
	glColor3f(1, 1, 1);
	}
}
