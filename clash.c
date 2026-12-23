/*
 * clash.c
 * the beams of two monsters which meet: who presses its key the fastest
 * pushes the other one back
 */

#include "game.h"
#include "language.h"

#define CLASHNEAR   1.5	    /* distance between the monsters */
#define CLASHFAR    7.0
#define CLASHANGLE  150	    /* how well they must look at each other */
#define CLASHTIME   200	    /* steps, then the one who is ahead wins */
#define CLASHREST   100	    /* steps before another one */
#define CLASHPUSH   0.1	    /* for each press */
#define WINENERGY   25	    /* lost by the rival */
#define LOSEENERGY  20	    /* lost by the player */
#define RECOILTIME  8
#define RECOILSPEED 0.3

#define ANGERTIME   100	    /* steps during which a rival answers */

/* what the computer pushes at each step, for each difficulty */
static const float pushes[MAXDIFFICULTY + 1] = {0.008, 0.012, 0.017};

static int clashTime;	    /* steps since the beginning, 0 = none */
static int rest;
static int rivalID;	    /* its monsterID */
static float balance;	    /* 1 = won by the player, -1 = lost */
static float distance, direction;

static struct
    {
    int time, player;
    float x, z;		    /* at each step */
    } recoil;

void resetClash(void)
{
    clashTime = rest = recoil.time = 0;
}

int clashing(void)
{
    return(clashTime > 0);
}

float clashBalance(void)
{
    return(balance);
}

/* a press of the key which fires: who is 0, or 1 for the second player */

void clashPush(int who)
{
    recordCall(CALLCLASH, who, 0, 0);
    if (clashTime == 0)
	return;
    balance += who ? -CLASHPUSH : CLASHPUSH;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a rival which is hit by the player turns towards it and fires    */

static int turnTo(int wanted, int now)
{
    int change = (wanted - now) % 3600;

    if (change > 1800)
	change -= 3600;
    if (change < -1800)
	change += 3600;
    return(change);
}

/* one step towards the direction x, z; returns the angle which was left */

int turnTowards(struct monsterInfo * m, float x, float z)
{
    int change = turnTo(atan2(x, z) * RAD_TO_BIG_DEG, m->headHorzRotate), most = 0.75 * m->xspeed;

    m->headHorzRotate += (change > most) ? most : (change < -most) ? -most : change;
    return(change);
}

void provoke(struct monsterInfo * m)
{
    if (!m->human)
	m->angry = ANGERTIME;
}

/* after its autopilot */

void retaliate(struct targetInfo * t)
{
    struct monsterInfo * m = &t->monster;
    float d = hypot(t->x, t->z);
    int change;

    if (m->angry <= 0)
	return;
    m->angry -= 1;
    if (m->monsterIsDead || Googelon.monsterIsDead || isHidden(&Googelon) || (mode != PLAYMODE) ||
	(d > CLASHFAR) || (d < 0.1) || (!hasBeam(m->monster) && (m->monster != TECHS)))
	return;

    change = turnTowards(m, -t->x, -t->z);
    m->headVertRotate = asin((d > 0.6) ? 0.55 / d : 0.9) * RAD_TO_BIG_DEG;
    m->monsterGo = (d > 3) && (abs(change) < 200);
    m->monsterBack = 0;
    m->beamOn = (abs(change) < 100) && (m->energyRemaining > 5);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static struct targetInfo * findRival(void)
{
    struct targetInfo * t;

    for (t = targets->next; t != NULL; t = t->next)
	if (t->monster.monsterID == rivalID)
	    return(t);
    return(NULL);
}

static int firing(struct monsterInfo * m)
{
    return(m->beamOn && hasBeam(m->monster) && !m->monsterIsDead && (m->energyRemaining > 0) && !isHidden(m));
}

static void lookForClash(void)
{
    struct targetInfo * t;
    float d;
    int heading;

    if ((mode != PLAYMODE) || climbing() || !firing(&Googelon))
	return;

    for (t = targets->next; t != NULL; t = t->next)
	{
	d = hypot(t->x, t->z);
	heading = atan2(t->x, t->z) * RAD_TO_BIG_DEG;
	if (!firing(&t->monster) || friends(&Googelon, &t->monster) || (d < CLASHNEAR) || (d > CLASHFAR) ||
	    (abs(turnTo(heading, Googelon.headHorzRotate)) > CLASHANGLE) ||
	    (abs(turnTo(heading + 1800, t->monster.headHorzRotate)) > CLASHANGLE))
	    continue;
	clashTime = 1;
	balance = 0;
	rivalID = t->monster.monsterID;
#ifdef SOUND
	doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, t->x / 2, 0, t->z / 2);
#endif
	return;
	}
}

/* one of them flies backwards */

static void endClash(struct targetInfo * t, int won)
{
    int i;

    clashTime = 0;
    rest = CLASHREST;
    recoil.time = RECOILTIME;
    recoil.player = !won;
    recoil.x = (won ? 1 : -1) * RECOILSPEED * sin(direction);
    recoil.z = (won ? 1 : -1) * RECOILSPEED * cos(direction);

    if (won)
	{
	t->monster.energyRemaining -= WINENERGY;
	t->monster.hitByPlayer = 1;
	achieve(ACHDUEL);
	for (i = 0; i < WINENERGY; i++)
	    addScore(MONSTER, &Googelon);
	}
    else
	{
	Googelon.energyRemaining -= LOSEENERGY;
	for (i = 0; (i < LOSEENERGY) && t->monster.human; i++)
	    addScore(MONSTER, &t->monster);
	}
    for (i = 0; i < 6; i++)
	addBoom((won ? t->x : 0) + randy(0.4), PLANEY + 0.7 + randy(0.4), (won ? t->z : 0) + randy(0.4), NULL);
#ifdef SOUND
    doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE, won ? t->x : 0, 0, won ? t->z : 0);
#endif
}

static int wall(float x, float z)
{
    struct tree * t;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type != 2) && !isBridge(t) && (hypot(t->x - x, t->z - z) < 0.7))
	    return(1);
    return(0);
}

static void moveBack(void)
{
    struct targetInfo * t = findRival();

    if (recoil.time == 0)
	return;
    recoil.time -= 1;
    if (recoil.player && !wall(recoil.x, recoil.z))
	scrollWorld(recoil.x, recoil.z);
    else if (!recoil.player && (t != NULL) && !wall(t->x + recoil.x, t->z + recoil.z))
	{
	t->x += recoil.x;
	t->z += recoil.z;
	}
}

static void hold(struct monsterInfo * m, float heading)
{
    m->beamOn = 1;
    m->monsterGo = m->monsterBack = 0;
    m->headVertRotate = 0;
    m->headHorzRotate = (int) (heading * RAD_TO_BIG_DEG + 7200) % 3600;
}

/* one step, once the keys and the autopilots have been read */

void updateClash(void)
{
    struct targetInfo * t;

    moveBack();
    if (rest > 0)
	rest -= 1;
    else if (clashTime == 0)
	lookForClash();
    if (clashTime == 0)
	return;

    t = findRival();
    if ((t == NULL) || t->monster.monsterIsDead || Googelon.monsterIsDead ||
	(t->monster.energyRemaining <= 1) || (Googelon.energyRemaining <= 1))
	{
	clashTime = 0;
	rest = CLASHREST;
	return;
	}

    clashTime += 1;
    distance = hypot(t->x, t->z);
    direction = atan2(t->x, t->z);
    hold(&Googelon, direction);
    hold(&t->monster, direction + PI);

    if (!t->monster.human)
	balance -= pushes[difficulty];
    if ((balance >= 1) || (balance <= -1) || (clashTime > CLASHTIME))
	endClash(t, balance >= 0);
}

/* length of the beam of a monster: each one has its part of the way */

float beamOf(struct monsterInfo * m)
{
    float part = distance * (0.5 + 0.35 * balance);

    if (clashTime > 0)
	{
	if (m == &Googelon)
	    return(part);
	if (m->monsterID == rivalID)
	    return(distance - part);
	}
    return(beamLength(m->headVertRotate, m));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a ball of sparks where they meet                                 */

void drawClash(void)
{
    float r, x, z, a, size;
    float ball[4] = {0, PLANEY + 1.2, 0, 0};
    int i;

    if (clashTime == 0)
	return;

    r = beamOf(&Googelon);
    x = r * sin(direction);
    z = r * cos(direction);
    ball[0] = x;
    ball[2] = z;
    ball[3] = 0.14 + 0.04 * sin(mainCounter * 1.3);
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_LIGHTING_BIT);
    glShadeModel(GL_FLAT);
    glColor3f(1, 1, 0.85);
    andysphdraw(ball, (lod > 0) ? 4 : 2);

    glLineWidth(2.01);
    glBegin(GL_LINES);
    for (i = 0; i < 24; i++)
	{
	a = i * 2.4 + mainCounter;
	size = 0.3 + 0.3 * ((i * 7 + mainCounter) % 10) / 10.0;
	glColor3f(1, 1, 0.8);
	glVertex3fv(ball);
	glColor3f(1, 0.6, 0.1);
	glVertex3f(x + size * sin(a) * cos(i), ball[1] + size * sin(i), z + size * cos(a) * cos(i));
	}
    glEnd();
    glPopAttrib();
}
