/*
 * fusion.c
 * two monsters of the same team which are both weak become a giant, when they
 * launch their joint attack: the first one walks and crushes what is under
 * its feet, the second one fires from its shoulders
 */

#include "game.h"
#include "language.h"

#define WEAKENOUGH  40	    /* energy of both */
#define FUSIONTIME  500	    /* steps: 20 s */
#define GROWTIME    15
#define GIANT	    1.7	    /* its size */
#define SHOULDERS   1.05    /* of the first monster, where the second one stands */
#define STOMPTIME   6
#define STOMPRANGE  1.5
#define GIANTWOUND  0.35
#define AFTER	    45	    /* energy of each one at the end */

static int left;	    /* steps, 0 = they are two */
static float size = 1, oldSize = 1;
static float feet;	    /* of the second one, already in its height */
static float kept;	    /* its energy */
static int count;	    /* for the scenarios */

int fusionLeft(void)
{
    return(left);
}

int fusionsMade(void)
{
    return(count);
}

float fusionSize(void)
{
    return(size);
}

/* the second monster is above the ground by so much */

float rideHeight(struct monsterInfo * m, float now)
{
    if ((left == 0) || (m->human != 2))
	return(0);
    return(SHOULDERS * (oldSize + (size - oldSize) * now) * (size - 1) / (GIANT - 1));
}

float fusionWound(struct monsterInfo * m)
{
    return((left == 0) ? 1 : (m == &Googelon) ? GIANTWOUND : (m->human == 2) ? 0 : 1);
}

/* the first monster changes its size, around its feet */

static void setSize(float wanted)
{
    float foot = PLANEY + footOf(&Googelon), change = wanted / size;

    Googelon.height = foot + (Googelon.height - foot) * change;
    Googelon.width *= change;
    size = wanted;
}

static void stopRiding(void)
{
    struct targetInfo * t = secondPlayer();

    if (t != NULL)
	{
	t->monster.height -= feet;
	t->monster.bottom -= feet;
	}
    feet = 0;
}

/* another city: its size is the usual one again, with the monster itself */

void resetFusion(void)
{
    if (left > 0)
	stopRiding();
    if (size != 1)
	setSize(1);
    oldSize = 1;
    left = 0;
    feet = 0;
}

/* a new game: the monsters are new too */

void forgetFusion(void)
{
    left = count = 0;
    size = oldSize = 1;
    feet = 0;
}

/* the joint attack of these two; returns 0 if they are strong enough */

int startFusion(struct targetInfo * t)
{
    if ((left > 0) || (Googelon.energyRemaining >= WEAKENOUGH) || (t->monster.energyRemaining >= WEAKENOUGH) ||
	climbing() || isFlying(&Googelon) || isFlying(&t->monster) || isHidden(&Googelon) || isHidden(&t->monster))
	return(0);
    left = FUSIONTIME;
    count += 1;
    kept = (t->monster.energyRemaining > 1) ? t->monster.energyRemaining : 1;
    addShake(0, 0, 1);
    announce(T(fusion));
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
    doSoundAt(getFreeSource(), CRY + t->monster.monster, AL_FALSE, 0, 0, 0);
#endif
    return(1);
}

/* before doUpdate(): the second one does not walk any more */

void holdFusion(void)
{
    struct targetInfo * t = secondPlayer();

    if ((left > 0) && (t != NULL))
	t->monster.monsterGo = t->monster.monsterBack = 0;
}

static void separate(struct targetInfo * t)
{
    float a = Googelon.headHorzRotate * BIG_DEG_TO_RAD + PI / 2;

    stopRiding();
    left = 0;
    if (!Googelon.monsterIsDead && (Googelon.energyRemaining < AFTER))
	Googelon.energyRemaining = AFTER;
    if (t != NULL)
	{
	t->x = 1.4 * sin(a);
	t->z = 1.4 * cos(a);
	if (!t->monster.monsterIsDead && (t->monster.energyRemaining < AFTER))
	    t->monster.energyRemaining = AFTER;
	}
}

/* after everything has moved */

void updateFusion(void)
{
    struct targetInfo * t = secondPlayer();
    float wanted, change;

    oldSize = size;
    if (left == 0)
	{
	/* it becomes small again */
	if (size > 1)
	    setSize((size - 0.08 < 1) ? 1 : size - 0.08);
	return;
	}
    left -= 1;
    if ((t == NULL) || t->monster.monsterIsDead || Googelon.monsterIsDead || (left == 0))
	{
	separate(t);
	return;
	}
    if (size < GIANT)
	setSize((size + (GIANT - 1) / GROWTIME > GIANT) ? GIANT : size + (GIANT - 1) / GROWTIME);

    /* the second one goes up on the shoulders */
    t->x *= 0.7;
    t->z *= 0.7;
    wanted = rideHeight(&t->monster, 1);
    change = wanted - feet;
    t->monster.height += change;
    t->monster.bottom += change;
    feet = wanted;
    if (t->monster.energyRemaining < kept)
	t->monster.energyRemaining = kept;

    if ((Googelon.monsterGo || Googelon.monsterBack) && (left % STOMPTIME == 0))
	{
	sweep(0, 0, Googelon.headHorzRotate, &Googelon, STOMPRANGE, PI, 0.9, 4, 3, 0);
	addShake(0, 0, 0.35);
#ifdef SOUND
	doSoundAt(getFreeSource(), HEAVYSTEP, AL_FALSE, 0, 0, 0);
#endif
	}
}

/* a circle on the ground: the time which is left */

void drawFusion(float still)
{
    float part = (left - still) / FUSIONTIME, a, r = 1.15 * size;
    int i, n = 48 * part;

    if (left == 0)
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= n; i++)
	{
	a = i * TWOPI / 48;
	glColor3f(1, 0.85 - 0.3 * (i % 2), 0.15);
	glVertex3f(r * sin(a), PLANEY + 0.05 + footOf(&Googelon), r * cos(a));
	glVertex3f((r + 0.09) * sin(a), PLANEY + 0.05 + footOf(&Googelon), (r + 0.09) * cos(a));
	}
    glEnd();
    glPopAttrib();
}
