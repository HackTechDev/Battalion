/*
 * joint.c
 * two monsters in the same team: the second one has its own gauge and its
 * own special attack, and two attacks launched together make a bigger one
 */

#include "game.h"
#include "language.h"

#define SECONDTIME  25	    /* steps during which the other one can answer: 1 s */
#define JOINRANGE   6	    /* between the two monsters */
#define SOLORANGE   4.5	    /* of the wave of the second monster alone */
#define JOINTRANGE  9
#define RINGSPEED   0.22
#define SOLODAMAGE  12
#define JOINTDAMAGE 30

static float gauge;	    /* of the second monster */
static int lastFirst, lastSecond;   /* steps since the attack of each one, large = none */
static int jointCount;	    /* for the scenarios */
static int bond;	    /* steps left to the light between them */

static struct
    {
    float x, z;		    /* relative to the ground */
    float radius, limit;    /* 0 = none */
    int joint;
    } ring;

/* a new city; the gauge is kept, as the one of the first monster */

void resetJoint(void)
{
    ring.radius = 0;
    lastFirst = lastSecond = 1000;
    bond = 0;
    if (currentLevel == startCity)
	gauge = jointCount = 0;
}

int jointsMade(void)
{
    return(jointCount);
}

static int inTeam(void)
{
    return((mode == PLAYMODE) && ((duoGame == COOPERATION) || (duoGame == ALLY)) && (secondPlayer() != NULL));
}

float secondGauge(void)
{
    return(inTeam() ? gauge : -1);
}

void fillSecond(void)
{
    gauge = FULLPOWER;
}

/* called by addScore() for the other monsters than the first one */

void feedSecond(struct monsterInfo * m, float value)
{
    if (!inTeam() || (m != &secondPlayer()->monster))
	return;
    gauge += value;
    if (gauge > FULLPOWER)
	gauge = FULLPOWER;
}

static void startRing(float x, float z, int joint)
{
    ring.x = x - globalxshift;
    ring.z = z - globalzshift;
    ring.radius = 0.2;
    ring.limit = joint ? JOINTRANGE : SOLORANGE;
    ring.joint = joint;
}

/* both have attacked: the ring starts between them */

static void tryJoint(void)
{
    struct targetInfo * t = secondPlayer();

    if ((lastFirst > SECONDTIME) || (lastSecond > SECONDTIME) || (hypot(t->x, t->z) > JOINRANGE))
	return;
    lastFirst = lastSecond = 1000;
    bond = 40;
    if (startFusion(t))
	return;
    startRing(t->x / 2, t->z / 2, 1);
    addCrater(t->x / 2, t->z / 2, 1);
    addShake(t->x / 2, t->z / 2, 2);
    jointCount += 1;
    announce(T(jointattack));
#ifdef SOUND
    doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, t->x / 2, 0, t->z / 2);
#endif
}

/* the first monster has just emptied its gauge */

void noteSpecial(void)
{
    if (!inTeam())
	return;
    lastFirst = 0;
    tryJoint();
}

/* the key of the second player, or the ally by itself */

void startSecondSpecial(void)
{
    struct targetInfo * t = secondPlayer();

    recordCall(CALLJOINT, 0, 0, 0);
    if (!inTeam() || (gauge < FULLPOWER) || t->monster.monsterIsDead)
	return;
    gauge = 0;
    lastSecond = 0;
    startRing(t->x, t->z, 0);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + t->monster.monster, AL_FALSE, t->x, 0, t->z);
#endif
    tryJoint();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static int reached(float x, float z)
{
    float d = hypot(x - ring.x - globalxshift, z - ring.z - globalzshift);

    return((d <= ring.radius) && (d > ring.radius - RINGSPEED));
}

static void updateRing(void)
{
    /* a joint attack counts for the first one, whose combo goes on */
    struct monsterInfo * m = ring.joint ? &Googelon : &secondPlayer()->monster;
    struct tank * tank;
    struct tree * tree;
    struct targetInfo * target;
    int i, damage = ring.joint ? JOINTDAMAGE : SOLODAMAGE;

    ring.radius += RINGSPEED;
    if (ring.radius > ring.limit)
	{
	ring.radius = 0;
	return;
	}
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if (reached(tank->x, tank->z))
	    hitTank(tank, damage, m);
    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if (tree->intact && (tree->type <= 1) && (tree->treeshape != 33) && reached(tree->x, tree->z))
	    hitTree(tree, m, ring.joint ? 4 : 2);
    for (target = targets->next; target != NULL; target = target->next)
	if (!friends(m, &target->monster) && !target->monster.monsterIsDead && reached(target->x, target->z))
	    {
	    target->monster.energyRemaining -= damage;
	    target->monster.hitByPlayer = 1;
	    for (i = 0; i < damage; i++)
		addScore(MONSTER, m);
	    }
}

void updateJoint(void)
{
    if (!inTeam())
	{
	ring.radius = 0;
	bond = 0;
	return;
	}
    if (lastFirst < 1000)
	lastFirst += 1;
    if (lastSecond < 1000)
	lastSecond += 1;
    if (bond > 0)
	bond -= 1;

    /* the ally answers the attack of the player, a little later */
    if ((duoGame == ALLY) && (gauge >= FULLPOWER) && (lastFirst == 8))
	startSecondSpecial();
    if (ring.radius > 0)
	updateRing();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void drawJoint(float still)
{
    float x, z, r, t;
    struct targetInfo * second = secondPlayer();
    int i, j;

    if (ring.radius > 0)
	{
	x = ring.x + globalxshift + scrollX;
	z = ring.z + globalzshift + scrollZ;
	r = ring.radius - RINGSPEED * (1 - still);
	drawWave(x, z, (r > 0.1) ? r : 0.1, 0, PI, lod);
	if (ring.joint && (r > 1))
	    {
	    drawWave(x, z, r - 0.5, 0, PI, lod);
	    drawWave(x, z, r - 0.9, 0, PI, lod);
	    }
	}
    if ((bond == 0) || (second == NULL))
	return;

    /* lightnings between the two monsters */
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2.5);
    for (j = 0; j < 3; j++)
	{
	glColor3f(1, 1, 0.4 + 0.3 * j);
	glBegin(GL_LINE_STRIP);
	for (i = 0; i <= 10; i++)
	    {
	    t = i / 10.0;
	    r = (i % 10) ? 0.18 : 0;
	    glVertex3f(second->x * t + r * sin(flashTime(mainCounter) * 1.7 + i * 2.3 + j), PLANEY + 0.9 + r * sin(flashTime(mainCounter) * 2.9 + i * 1.3 + 2 * j),
		       second->z * t + r * cos(flashTime(mainCounter) * 1.3 + i * 3.1 + j));
	    }
	glEnd();
	}
    glPopAttrib();
}
