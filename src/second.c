/*
 * second.c
 * another special attack for each monster, which its evolution gives after
 * a few improvements; it uses the same gauge as the first one
 */

#include "game.h"
#include "language.h"

#define NEEDED	    2	    /* improvements */
#define BREATHTIME  45	    /* fire breath of Googelon */
#define MISTTIME    200	    /* the Vapour cannot be seen any more */
#define MISTENERGY  40
#define ORBITTIME   60	    /* strikes from the sky of Techs */
#define ORBITSTEP   6	    /* between two of them */
#define ORBITRANGE  9
#define CYCLONETIME 50	    /* of Flutter */
#define CYCLONERANGE 6
#define ARMORTIME   200	    /* of Mekagon */
#define ARMORRANGE  1.6
#define VENOMTIME   150	    /* of Arachna */
#define VENOMSTEP   6
#define VENOMRANGE  8

#define GARDENTIME  200	    /* of Florax, see plant.c */
#define TIDETIME    72	    /* of the Kraken, see kraken.c */
#define SPINTIME    60	    /* of Hydrax, see hydrax.c */
#define SANDTIME    100	    /* of Vermis */
#define SANDRANGE   6
#define SANDFOOD    3	    /* energy for each vehicle */

static int timeLeft2;	    /* steps left to the attack */
static int announced;
static float strikeX, strikeZ;	/* last strike of Techs, relative to the ground */

static const int durations[NUMMONSTERS] = {
    BREATHTIME, MISTTIME, ORBITTIME, CYCLONETIME, ARMORTIME, VENOMTIME, SANDTIME,
    GARDENTIME, TIDETIME, SPINTIME, 1, 1, 1, 1};	/* the last ones: at once */

void resetSecond(void)
{
    timeLeft2 = announced = 0;
    strikeX = strikeZ = 1e6;
}

int secondReady(void)
{
    int i, n = 0;

    for (i = 0; i < NUMUPGRADES; i++)
	n += upgrades[i];
    return((mode == PLAYMODE) && (n >= NEEDED));
}

int secondTime(void)
{
    return(timeLeft2);
}

/* the army has lost sight of the Vapour */

int inMist(struct monsterInfo * m)
{
    return((m == &Googelon) && (m->monster == VAPOUR) && (timeLeft2 > 0));
}

void startSecond(void)
{
    recordCall(CALLSECONDPOWER, 0, 0, 0);
    if (!secondReady() || (timeLeft2 > 0) || !spendPower())
	return;
    golfStroke(3);
    noteDrill(DRILLSECOND);

    timeLeft2 = durations[Googelon.monster];
    if (Googelon.monster == VAPOUR)
	{
	Googelon.energyRemaining += MISTENERGY;
	if (Googelon.energyRemaining > maxEnergy())
	    Googelon.energyRemaining = maxEnergy();
	}
    else if (Googelon.monster == MEKAGON)
	giveEffect(ITEMSHIELD, ARMORTIME);
    else if (Googelon.monster == KONGAR)
	rollBoulder();
    else if (Googelon.monster == MORPHAX)
	bloom();
    else if (Googelon.monster == MEDUSAR)
	releaseBabies();
    else if (Googelon.monster == GRANITOR)
	gatherStones();
}

/* flames farther and farther in front of it, which follow its head */

static void breathe(int step)
{
    float a = Googelon.headHorzRotate * BIG_DEG_TO_RAD, r;
    int i;

    r = 0.6 + (step % 15) * 0.32;
    for (i = -1; i < 2; i++)
	addProjectile(r * sin(a + i * 0.22), PLANEY + 0.12, r * cos(a + i * 0.22),
		      PROJFIRE, 0, -0.0005, 0, 10000, &Googelon);
}

/* the nearest enemy which has not been destroyed, or else a building */

static void strikeFromSky(void)
{
    struct tank * t, * target = NULL;
    struct tree * tree, * building = NULL;
    float d, best = ORBITRANGE;

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && ((d = hypot(t->x, t->z)) < best))
	    {
	    best = d;
	    target = t;
	    }
    if (target == NULL)
	for (tree = treelist->next; tree != NULL; tree = tree->next)
	    if ((tree->type == 1) && tree->intact && !isBridge(tree) && (tree->treeshape != 33) &&
		((d = hypot(tree->x, tree->z)) < best))
		{
		best = d;
		building = tree;
		}
    if ((target == NULL) && (building == NULL))
	return;

    strikeX = (target ? target->x : building->x) - globalxshift;
    strikeZ = (target ? target->z : building->z) - globalzshift;
    addBoom(strikeX + globalxshift, PLANEY + 0.3, strikeZ + globalzshift, &Googelon);
    addCrater(strikeX + globalxshift, strikeZ + globalzshift, 0.4);
    if (target != NULL)
	hitTank(target, 15, &Googelon);
    else
	hitTree(building, &Googelon, 3);
#ifdef SOUND
    doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE, strikeX + globalxshift, 0, strikeZ + globalzshift);
#endif
}

/* every vehicle around; the shells of the others are blown away */

static void hitAround(float range, int damage)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (hypot(t->x, t->z) < range)
	    hitTank(t, damage, &Googelon);
}

static void blowAway(void)
{
    struct projectile * p;
    float d;

    for (p = projectFlight->next; p != NULL; p = p->next)
	if ((p->mine != &Googelon) && (p->type != PROJFIRE) && (p->type != PROJWATER) &&
	    ((d = hypot(p->x, p->z)) < CYCLONERANGE) && (d > 0.1))
	    {
	    p->xv = 0.25 * p->x / d;
	    p->zv = 0.25 * p->z / d;
	    }
}

static void poison(void)
{
    struct tank * t, * nearest = NULL;
    float d, best = VENOMRANGE;

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && ((d = hypot(t->x, t->z)) < best))
	    {
	    best = d;
	    nearest = t;
	    }
    if (nearest != NULL)
	hitTank(nearest, 2, &Googelon);
}

/* the ground slides towards its mouth */

static void swallow(void)
{
    struct tank * t;
    float d;

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && (t->strength == 0) && !t->boat && (t->y < PLANEY + 1) &&
	    ((d = hypot(t->x, t->z)) < SANDRANGE))
	    {
	    if (d < 0.6)
		{
		hitTank(t, 100, &Googelon);
		Googelon.energyRemaining += SANDFOOD;
		if (Googelon.energyRemaining > maxEnergy())
		    Googelon.energyRemaining = maxEnergy();
		}
	    else
		{
		t->x -= 0.09 * t->x / d;
		t->z -= 0.09 * t->z / d;
		}
	    }
}

/* one step */

void updateSecond(void)
{
    static char news[80];
    int step;

    if (secondReady() && !announced && (choicesLeft == 0) && (levelStartCount == 0) && (currentNews() == NULL))
	{
	announced = 1;
	snprintf(news, sizeof(news), "%s: %s", keyName(ACTSECOND),
		 texts[TEXT_second_googelon + Googelon.monster][language]);
	announce(news);
	}

    if (Googelon.monsterIsDead)
	timeLeft2 = 0;
    if (timeLeft2 == 0)
	return;

    step = durations[Googelon.monster] - timeLeft2;
    timeLeft2 -= 1;

    switch (Googelon.monster)
	{
	case GOOGELON:	breathe(step);
			break;

	case TECHS:	if (step % ORBITSTEP == 0)
			    strikeFromSky();
			break;

	case FLUTTER:	blowAway();
			if (step % 10 == 5)
			    hitAround(CYCLONERANGE * (step + 10.0) / CYCLONETIME, 4);
			break;

	case MEKAGON:	if (step % 10 == 0)
			    hitAround(ARMORRANGE, 5);
			break;

	case ARACHNA:	if (step % VENOMSTEP == 0)
			    poison();
			break;

	case VERMIS:	swallow();
			break;

	case FLORAX:	updateGarden(step);
			break;

	case HYDRAX:	updateSpin(step, SPINTIME);
			break;

	case KRAKEN:	updateTide(step, TIDETIME);
			break;
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

void drawSecond(float now)
{
    float a, r, y, t = durations[Googelon.monster] - timeLeft2 - 1 + now, x, z;
    int i, j;

    if ((timeLeft2 == 0) || (lod < 0))
	return;

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LINE_BIT | GL_LIGHTING_BIT);
    glEnable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);

    switch (Googelon.monster)
	{
	case VAPOUR:	/* mist on the ground */
	    for (i = 0; i < 10; i++)
		{
		a = i * 2.4 + t * 0.01;
		r = 0.4 + 0.22 * i;
		glBegin(GL_TRIANGLE_FAN);
		glColor4f(0.9, 0.92, 1, 0.4);
		glVertex3f(r * sin(a), PLANEY + 0.35, r * cos(a));
		glColor4f(0.9, 0.92, 1, 0);
		for (j = 0; j <= 12; j++)
		    glVertex3f(r * sin(a) + 0.9 * sin(j * TWOPI / 12), PLANEY + 0.05,
			       r * cos(a) + 0.9 * cos(j * TWOPI / 12));
		glEnd();
		}
	    break;

	case HYDRAX:	drawSpin(t, SPINTIME);
			break;

	case KRAKEN:	/* a circle of water, higher in the middle of its front */
	    for (j = 0; j < 2; j++)
		{
		glBegin(GL_QUAD_STRIP);
		for (i = 0; i <= 40; i++)
		    {
		    a = i * TWOPI / 40;
		    r = 0.4 + 6.5 * t / TIDETIME;
		    y = 0.55 * (1 - 0.6 * t / TIDETIME) + 0.05 * sin(i * 3 + t * 0.4);
		    if (j == 0)
			glColor4f(0.15, 0.4, 0.75, 0.15);
		    else
			glColor4f(0.9, 0.95, 1, 0.9);
		    glVertex3f((j ? r : r - 0.9) * sin(a), PLANEY + (j ? y : 0.02), (j ? r : r - 0.9) * cos(a));
		    glColor4f(0.2, 0.5, 0.85, 0.75);
		    glVertex3f((j ? r + 0.25 : r) * sin(a), PLANEY + (j ? 0.02 : y), (j ? r + 0.25 : r) * cos(a));
		    }
		glEnd();
		}
	    break;

	case TECHS:	/* a column of light */
	    x = strikeX + globalxshift + scrollX;
	    z = strikeZ + globalzshift + scrollZ;
	    glBegin(GL_QUADS);
	    for (i = 0; i < 6; i++)
		{
		a = i * TWOPI / 6;
		glColor4f(0.5, 0.9, 1, 0.7);
		glVertex3f(x + 0.12 * sin(a), PLANEY, z + 0.12 * cos(a));
		glVertex3f(x + 0.12 * sin(a + 1.05), PLANEY, z + 0.12 * cos(a + 1.05));
		glColor4f(0.9, 1, 1, 0);
		glVertex3f(x + 0.12 * sin(a + 1.05), PLANEY + 6, z + 0.12 * cos(a + 1.05));
		glVertex3f(x + 0.12 * sin(a), PLANEY + 6, z + 0.12 * cos(a));
		}
	    glEnd();
	    break;

	case FLUTTER:	/* turning wind */
	    glLineWidth(2);
	    for (i = 0; i < 8; i++)
		{
		glBegin(GL_LINE_STRIP);
		for (j = 0; j < 16; j++)
		    {
		    r = (0.3 + 0.35 * j) * (0.3 + 0.7 * t / CYCLONETIME);
		    a = i * TWOPI / 8 + j * 0.22 - t * 0.35;
		    glColor4f(1, 0.85, 0.6, 0.8 * (1 - j / 16.0));
		    glVertex3f(r * sin(a), PLANEY + 0.15 + 0.06 * j, r * cos(a));
		    }
		glEnd();
		}
	    break;

	case MEKAGON:	/* a dome with sparks */
	    for (i = 0; i < 6; i++)
		{
		glBegin(GL_TRIANGLE_STRIP);
		for (j = 0; j <= 20; j++)
		    {
		    a = j * TWOPI / 20;
		    glColor4f(0.3, 0.75, 1, 0.16 + 0.1 * sin(t * 0.3 + i));
		    y = i * PI / 12;
		    glVertex3f(ARMORRANGE * cos(y) * sin(a), PLANEY + ARMORRANGE * sin(y), ARMORRANGE * cos(y) * cos(a));
		    y = (i + 1) * PI / 12;
		    glVertex3f(ARMORRANGE * cos(y) * sin(a), PLANEY + ARMORRANGE * sin(y), ARMORRANGE * cos(y) * cos(a));
		    }
		glEnd();
		}
	    break;

	case VERMIS:	/* sand which turns towards the middle */
	    glLineWidth(3);
	    for (i = 0; i < 10; i++)
		{
		glBegin(GL_LINE_STRIP);
		for (j = 0; j < 14; j++)
		    {
		    r = SANDRANGE * (j + 1 - fmod(t * 0.1, 1)) / 14;
		    a = i * TWOPI / 10 + j * 0.25 + t * 0.1;
		    glColor4f(0.85, 0.7, 0.4, 0.75 * (1 - j / 14.0));
		    glVertex3f(r * sin(a), PLANEY + 0.02, r * cos(a));
		    }
		glEnd();
		}
	    break;

	case ARACHNA:	/* green vapours */
	    for (i = 0; i < 16; i++)
		{
		a = i * 2.4 + t * 0.006;
		r = VENOMRANGE * sqrt((i + 1) / 16.0) * ((t < 20) ? t / 20 : 1);
		glBegin(GL_TRIANGLE_FAN);
		glColor4f(0.45, 0.95, 0.15, 0.35);
		glVertex3f(r * sin(a), PLANEY + 0.3 + 0.1 * sin(t * 0.1 + i), r * cos(a));
		glColor4f(0.45, 0.95, 0.15, 0);
		for (j = 0; j <= 12; j++)
		    glVertex3f(r * sin(a) + 1.1 * sin(j * TWOPI / 12), PLANEY + 0.02,
			       r * cos(a) + 1.1 * cos(j * TWOPI / 12));
		glEnd();
		}
	    break;
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}
