/*
 * finish.c
 * the finishing move: a boss which is almost beaten is seized with the key
 * which grabs, lifted over the head and thrown on the ground, or torn to
 * pieces if it is too big. Nothing can hurt the monster meanwhile
 */

#include "game.h"
#include "language.h"

#define FINISHPART  0.15    /* of its strength, under which it can be finished */
#define FINISHLEAST 8
#define FINISHRANGE 2.4
#define LIFTED	    16	    /* steps */
#define THROWN	    30
#define LANDED	    37
#define FINISHBONUS 1000
#define LIFTTOP	    1.75

static int now;		    /* steps since its beginning, 0 = none */
static int offered;	    /* the player knows */
static int heavy;	    /* too big to be lifted */
static float energy;	    /* of the monster, which nothing hurts */
static float fromX, fromY, fromZ;
static int finished;	    /* for the scenarios */

void resetFinish(void)
{
    now = offered = finished = 0;
}

int finishing(void)
{
    return(now > 0);
}

int bossesFinished(void)
{
    return(finished);
}

static struct tank * boss(void)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->strength > 0) && (t->damage > 0))
	    return(t);
    return(NULL);
}

static int ready(struct tank * t)
{
    return((t != NULL) && (mode == PLAYMODE) && !defendGame && !Googelon.monsterIsDead && !climbing() && !isFlying(&Googelon) && !isHidden(&Googelon) &&
	   ((t->damage <= FINISHPART * t->strength) || (t->damage <= FINISHLEAST)) &&
	   (hypot(t->x, t->z) < FINISHRANGE + (isTitan(t) ? 0.8 : 0)) && (t->y < PLANEY + 2));
}

/* the key which grabs; returns 0 when there is no boss to finish */

int finishKey(void)
{
    struct tank * t = boss();

    if (now > 0)
	return(1);
    if (!ready(t))
	return(0);
    now = 1;
    heavy = isTitan(t) || (t->boss == BOSSTRAIN) || (t->boss == BOSSSHIP);
    energy = Googelon.energyRemaining;
    fromX = t->x;
    fromY = t->y;
    fromZ = t->z;
    Googelon.headHorzRotate = ((int) (atan2(t->x, t->z) * 1800 / PI) + 3600) % 3600;
    slowScene(0, 0, LANDED);
    announce(T(finishmove));
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
#endif
    return(1);
}

/* before doUpdate(): nobody moves */

void holdFinish(void)
{
    struct tank * t;

    if (now == 0)
	return;
    Googelon.monsterGo = Googelon.monsterBack = Googelon.beamOn = 0;
    if ((t = boss()) != NULL)
	t->dazed = 3;
}

static void land(struct tank * t)
{
    int i;

    for (i = 0; i < 10; i++)
	addBoom(t->x + randy(0.7), PLANEY + 0.3 + randy(0.5), t->z + randy(0.7), &Googelon);
    addCrater(t->x, t->z, 1);
    shakeGround(t->x, t->z, 1);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, t->x, 0, t->z);
    doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, t->x, 0, t->z);
#endif
    hitTank(t, 9999, &Googelon);
    Googelon.monsterScore += FINISHBONUS;
    finished += 1;
}

/* after everything has moved */

void updateFinish(void)
{
    struct tank * t = boss();
    float a = Googelon.headHorzRotate * BIG_DEG_TO_RAD, part, top = LIFTTOP * monsterSize(&Googelon) + footOf(&Googelon);

    if (now == 0)
	{
	if (!ready(t))
	    offered = 0;
	else if (!offered)
	    {
	    offered = 1;
	    announce(T(finishready));
	    }
	return;
	}
    if ((t == NULL) || Googelon.monsterIsDead)
	{
	now = 0;
	return;
	}
    if (Googelon.energyRemaining < energy)
	Googelon.energyRemaining = energy;

    now += 1;
    if (heavy)
	{
	/* piece after piece */
	t->x = fromX;
	t->y = fromY;
	t->z = fromZ;
	if (now % 7 == 0)
	    {
	    addBoom(0.6 * fromX + randy(0.6), PLANEY + 0.6 + randy(0.7), 0.6 * fromZ + randy(0.6), &Googelon);
	    addBoom(0.8 * fromX + randy(0.6), PLANEY + 0.6 + randy(0.7), 0.8 * fromZ + randy(0.6), &Googelon);
	    addShake(0, 0, 0.6);
#ifdef SOUND
	    doSoundAt(getFreeSource(), CRASH, AL_FALSE, fromX, 0, fromZ);
#endif
	    }
	}
    else if (now <= LIFTED)
	{
	part = (float) now / LIFTED;
	part = part * part * (3 - 2 * part);
	t->x = fromX * (1 - part);
	t->z = fromZ * (1 - part);
	t->y = fromY + (PLANEY + top - fromY) * part;
	}
    else if (now <= THROWN)
	{
	t->x = t->z = 0;
	t->y = PLANEY + top + 0.04 * sin(now * 2.0);
	}
    else
	{
	part = (float) (now - THROWN) / (LANDED - THROWN);
	t->x = 1.5 * part * sin(a);
	t->z = 1.5 * part * cos(a);
	t->y = PLANEY + top * (1 - part * part);
	}
    if (now >= LANDED)
	{
	now = 0;
	land(t);
	}
}

/* before the boss t is drawn: it lies over the head, then on the ground */

void finishPose(struct tank * t)
{
    float lift = t->y - fromY, part = (now < LIFTED) ? (float) now / LIFTED : 1, middle = PLANEY + 0.7;

    if ((now == 0) || heavy || (t->strength == 0))
	return;
    glTranslatef(t->x, middle + ((t->boss == BOSSUFO) ? 0 : lift - 0.45 * part), t->z);
    glRotatef(Googelon.headHorzRotate * 0.1, 0, 1, 0);
    glRotatef(85 * part, 0, 0, 1);
    glRotatef(-Googelon.headHorzRotate * 0.1, 0, 1, 0);
    glTranslatef(-t->x, -middle, -t->z);
}
