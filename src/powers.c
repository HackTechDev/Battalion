/*
 * powers.c
 * what makes the player's monster stronger: combos, special attacks
 * and items left by the destroyed buildings
 */

#include "battalion.h"

extern struct monsterInfo Googelon;
extern struct tank * tanklist;
extern struct tree * treelist;
extern struct targetInfo * targets;
extern int mode, lod;
extern float scrollX, scrollZ;
extern float globalxshift, globalzshift;

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* combos: what is destroyed in a row is worth more and more        */

#define COMBOTIME   50	    /* steps before a combo is lost */
#define COMBOSIZE   4	    /* destructions to reach the next factor */
#define MAXCOMBO    5

static int comboCount, comboTime;

int comboFactor(void)
{
    int factor = 1 + comboCount / COMBOSIZE;

    return((factor > MAXCOMBO) ? MAXCOMBO : factor);
}

/* the player has destroyed something: give the points to add */

int comboPoints(int points)
{
    comboCount += 1;
    comboTime = COMBOTIME;
    noteMoment(MOMENTCOMBO, comboCount);

    return(points * (comboFactor() - 1));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* special attacks: each destruction fills a gauge, and a full      */
/* gauge gives one attack, which costs no energy                    */

#define BUILDINGPOWER	8
#define VEHICLEPOWER	4
#define SPLITDAMAGE	5	/* and energy lost at each opening */
#define SPLITRANGE	0.9	/* width of the fault of Vermis */
#define POWERTIME	40	/* steps of a special attack */
#define EMPTYTIME	100	/* steps before the gauge fills again */

static float power;		/* the gauge */
static int powerTime;		/* steps left to the current attack */
static int emptyTime;
static int powerAngle;		/* direction of the monster when it started */

/* the wave of Googelon spreads all around, and the gust of Flutter in */
/* front of it; the place is relative to the ground                    */
static struct
    {
    float x, z;
    float radius, speed, maxRadius;
    float direction, halfAngle;	/* radians */
    } wave;

float powerGauge(void)
{
    return(power);
}

/* the gauge of the second monster fills up in the same way */

void feedPower(struct monsterInfo * m, int building)
{
    feedSecond(m, (building ? BUILDINGPOWER : VEHICLEPOWER) * upgradeGauge());
}

void givePower(void)
{
    power = FULLPOWER;
}

void fillPower(int building)
{
    /* what a special attack destroys does not give another one, and its */
    /* projectiles are still flying after its end                         */
    if (emptyTime > 0)
	return;

    power += (building ? BUILDINGPOWER : VEHICLEPOWER) * upgradeGauge() * geneGauge();
    if (power > FULLPOWER)
	power = FULLPOWER;
}

static void startWave(float speed, float maxRadius, float halfAngle)
{
    wave.x = -globalxshift;
    wave.z = -globalzshift;
    wave.radius = 0.2;
    wave.speed = speed;
    wave.maxRadius = maxRadius;
    wave.direction = Googelon.headHorzRotate * BIG_DEG_TO_RAD;
    wave.halfAngle = halfAngle;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* Arachna's web: it holds the vehicles for some time, and pulls    */
/* down what is in its middle                                       */

#define WEBTIME	    200
#define WEBRADIUS   8.0
#define WEBMIDDLE   4.0

static struct
    {
    float x, z;
    int time;
    } web;

static void spinWeb(void)
{
    struct tank * t;
    struct tree * tree;

    web.x = -globalxshift;
    web.z = -globalzshift;
    web.time = WEBTIME;

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((hypot(t->x, t->z) < WEBRADIUS) && (t->strength <= 0) &&
	    (t->type != AIRPLANE) && (t->type != FIGHTER))
	    {
	    t->stuck = WEBTIME;
	    t->stuckx = t->x - globalxshift;
	    t->stuckz = t->z - globalzshift;
	    }

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type <= 1) && (hypot(tree->x, tree->z) < WEBMIDDLE))
	    hitTree(tree, &Googelon, weaponForce(&Googelon));
}

/* after the vehicles have moved: those of the web come back, and wait */
/* before they fire                                                      */

void updateGlue(void)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (t->stuck > 0)
	    {
	    t->stuck -= 1;
	    t->x = t->stuckx + globalxshift;
	    t->z = t->stuckz + globalzshift;
	    if (t->count < 10)
		t->count = 10;
	    }

    if (web.time > 0)
	web.time -= 1;
}

void drawWeb(float still)
{
    float x = web.x + globalxshift + scrollX, z = web.z + globalzshift + scrollZ;
    float a, r, size;
    int i, j;

    if (web.time <= 0)
	return;

    /* it spreads at the beginning, and vanishes at the end */
    size = (WEBTIME - web.time + still) / 10;
    if (size > 1)
	size = 1;

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_CURRENT_BIT);
    if (lod > 0)
	glEnable(GL_BLEND);
    glLineWidth(1.5);
    glColor4f(1, 1, 1, (web.time < 50) ? web.time * 0.016 : 0.8);

    glBegin(GL_LINES);
    for (i = 0; i < 16; i++)
	{
	a = i * TWOPI / 16;
	glVertex3f(x, PLANEY + 0.06, z);
	glVertex3f(x + size * WEBRADIUS * sin(a), PLANEY + 0.06, z + size * WEBRADIUS * cos(a));
	}
    glEnd();

    for (j = 1; j < 10; j++)
	{
	glBegin(GL_LINE_LOOP);
	for (i = 0; i < 32; i++)
	    {
	    /* the threads hang between the spokes */
	    a = i * TWOPI / 32;
	    r = size * WEBRADIUS * j / 9.5 * ((i % 2) ? 0.93 : 1);
	    glVertex3f(x + r * sin(a), PLANEY + 0.06, z + r * cos(a));
	    }
	glEnd();
	}
    glPopAttrib();
}

/* empty the gauge for an attack; returns 0 if it is not full */

int spendPower(void)
{
    if ((power < FULLPOWER) || (powerTime > 0) || Googelon.monsterIsDead)
	return(0);
    power = 0;
    emptyTime = EMPTYTIME;
    noteSpecial();
    feelShock(0.8, 350);
#ifdef SOUND
    doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, 0, 0, 0);
    doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
#endif
    return(1);
}

/* the player asks for the special attack; returns 0 if it is not ready */

int startPower(void)
{
    recordCall(CALLPOWER, 0, 0, 0);
    if ((secondTime() > 0) || !spendPower())
	return(0);

    powerTime = POWERTIME;
    golfStroke(3);
    noteDrill(DRILLPOWER);
    powerAngle = Googelon.headHorzRotate;

    if (Googelon.monster == GOOGELON)
	{
	startWave(0.2, 5, PI);
	addCrater(0, 0, 0.8);
	}
    else if (Googelon.monster == FLUTTER)
	startWave(0.35, 8, 0.7);
    else if (Googelon.monster == ARACHNA)
	spinWeb();
    return(1);
}

/* is this place reached by the front of the wave at this step? */

static int waveReaches(float x, float z)
{
    float dx = x - wave.x - globalxshift, dz = z - wave.z - globalzshift;
    float distance = sqrt(dx * dx + dz * dz), angle;

    if ((distance > wave.radius) || (distance <= wave.radius - wave.speed))
	return(0);

    angle = fabs(fmod(atan2(dx, dz) - wave.direction, TWOPI));
    if (angle > PI)
	angle = TWOPI - angle;
    return(angle <= wave.halfAngle);
}

/* the special attacks destroy a building at once */

int weaponForce(struct monsterInfo * m)
{
    return(((m == &Googelon) && (powerTime > 0)) ? 3 : 1);
}

void hitTank(struct tank * t, int damage, struct monsterInfo * m)
{
    int points = 0;

    if ((t->damage <= 0) || isUnder(t))
	return;

    switch (t->type)
	{
	case MECHAG:	points = PARTIALM;
			break;
	case HERO:	points = PARTIALH;
			break;
	case CHH:	points = PARTIALC;
			break;
	default:	addScore(t->type, m);
			t->damage = -99;
			return;
	}
    if (rageForce(m))
	damage *= 2;

    for (; (damage > 0) && (t->damage > 0); damage--)
	{
	t->damage -= 1;
	addScore(points, m);
	}

    if (t->damage <= 0)
	t->damage = -99;
}

static void updateWave(void)
{
    struct tank * tank;
    struct tree * tree;
    struct targetInfo * target;
    int i;

    wave.radius += wave.speed;
    if (wave.radius > wave.maxRadius)
	{
	wave.radius = 0;
	return;
	}

    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if (waveReaches(tank->x, tank->z))
	    hitTank(tank, WAVEDAMAGE, &Googelon);

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if (tree->intact && ((tree->type == 0) || (tree->type == 1)) &&
	    (tree->treeshape != 33) && waveReaches(tree->x, tree->z))
	    hitTree(tree, &Googelon, 3);

    for (target = targets->next; target != NULL; target = target->next)
	if (!friends(&Googelon, &target->monster) && !target->monster.monsterIsDead && waveReaches(target->x, target->z))
	    {
	    target->monster.energyRemaining -= WAVEDAMAGE;
	    target->monster.hitByPlayer = 1;
	    for (i = 0; i < WAVEDAMAGE; i++)
		addScore(MONSTER, &Googelon);
	    }
}

/* the attacks made of projectiles */

static void fireShell(float height, int horz, float slope)
{
    float x = sin(horz * BIG_DEG_TO_RAD), z = cos(horz * BIG_DEG_TO_RAD);

    addProjectile(x * 0.3, PLANEY + height, z * 0.3, PROJTECHS,
		  x * 0.2, slope, z * 0.2, 1000, &Googelon);
}

/* what is at this place is hit from below */

static void splitAt(float x, float z)
{
    struct tree * tree;
    struct tank * t;
    struct targetInfo * target;

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type <= 1) && (tree->treeshape != 33) && (hypot(tree->x - x, tree->z - z) < SPLITRANGE))
	    hitTree(tree, &Googelon, 3);
    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->y < PLANEY + 1.2) && (hypot(t->x - x, t->z - z) < SPLITRANGE))
	    hitTank(t, SPLITDAMAGE, &Googelon);
    for (target = targets->next; target != NULL; target = target->next)
	if (!friends(&Googelon, &target->monster) && (hypot(target->x - x, target->z - z) < SPLITRANGE))
	    {
	    target->monster.energyRemaining -= SPLITDAMAGE;
	    target->monster.hitByPlayer = 1;
	    }
    addBoom(x, PLANEY + 0.2, z, &Googelon);
}

static void splitGround(float r)
{
    float x = r * sin(powerAngle * BIG_DEG_TO_RAD), z = r * cos(powerAngle * BIG_DEG_TO_RAD);

    splitAt(x, z);
    addCrater(x, z, 0.6);
}

static void updatePower(void);

int specialTime(void)
{
    return(powerTime);
}

static void updatePower(void)
{
    int i, step = POWERTIME - powerTime;
    float angle, radius;

    switch (Googelon.monster)
	{
	case TECHS:	/* shells in every direction, near and far */
	    for (i = 0; i < 4; i++)
		fireShell(1.2, i * 900 + step * 70, -0.01 * (step % 5));
	    break;

	case MEKAGON:	/* volleys of missiles in a fan */
	    if ((step % 8) == 0)
		for (i = -4; i <= 4; i++)
		    fireShell(0.7, powerAngle + i * 150, -0.005 * (step / 8));
	    break;

	case VERMIS:	/* the ground splits open in front of it */
	    if ((step % 3) == 0)
		splitGround(0.8 + step * 0.17);
	    break;

	case FLORAX:	/* brambles in a spiral around it */
	    if ((step % 3) == 0)
		{
		angle = powerAngle * BIG_DEG_TO_RAD + step / 3 * 2.4;
		radius = 1 + 0.1 * step;
		splitAt(radius * sin(angle), radius * cos(angle));
		addBramble(step / 3, radius * sin(angle), radius * cos(angle));
		}
	    break;

	case HYDRAX:	/* a thunderstorm in a spiral */
	    if ((step % 3) == 0)
		{
		angle = powerAngle * BIG_DEG_TO_RAD + step / 3 * 2.4;
		radius = 0.9 + 0.1 * step;
		splitAt(radius * sin(angle), radius * cos(angle));
		skyBolt(radius * sin(angle), radius * cos(angle));
		}
	    break;

	case KONGAR:	beatChest(step);
	    break;

	case MORPHAX:	spreadCloud(step);
	    break;

	case MEDUSAR:	electricStorm(step);
	    break;

	case GRANITOR:	throwStones(step);
	    break;

	case KRAKEN:	/* tentacles in two circles */
	    for (i = 0; ((step % 5) == 0) && (i < 2); i++)
		{
		angle = powerAngle * BIG_DEG_TO_RAD + (step / 5 + 0.5 * i) * TWOPI / 8;
		radius = i ? 3.4 : 1.7;
		splitAt(radius * sin(angle), radius * cos(angle));
		riseArm(radius * sin(angle), radius * cos(angle));
		}
	    break;

	case VAPOUR:	/* spiral of fire */
	    radius = 0.4 + step * 0.1;
	    for (i = 0; i < 6; i++)
		{
		angle = step * 0.15 + i * TWOPI / 6;
		addProjectile(sin(angle) * radius, PLANEY + 0.12, cos(angle) * radius,
			      PROJFIRE, 0, -0.0005, 0, 10000, &Googelon);
		}
	    break;
	}
}

/* the wave to draw between two steps; returns 0 if there is none */

int getWave(float blend, float * x, float * z, float * radius, float * direction, float * halfAngle)
{
    if (wave.radius <= 0)
	return(0);

    *x = wave.x + globalxshift;
    *z = wave.z + globalzshift;
    *radius = wave.radius - wave.speed * (1 - blend);
    *direction = wave.direction;
    *halfAngle = wave.halfAngle;
    return(1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* items: some buildings leave one, taken by walking on it          */

#define MAXITEMS	20
#define ITEMCHANCE	12	/* percentage of the buildings */
#define ITEMTIME	750	/* steps before it disappears */
#define ITEMREACH	0.6
#define ITEMENERGY	25
#define EFFECTTIME	250	/* steps of the speed and of the shield */
#define SPEEDFACTOR	1.6

/* the places are relative to the ground */
static struct
    {
    float x, z;
    int type, time;
    } items[MAXITEMS];

static int effectTime[NUMITEMS];    /* steps left, not used for the energy */
static float shieldedEnergy;	    /* the shield does not let it decrease */

void addItem(float x, float z, int type)
{
    int i;

    for (i = 0; i < MAXITEMS; i++)
	if (items[i].time == 0)
	    {
	    items[i].x = x - globalxshift;
	    items[i].z = z - globalzshift;
	    items[i].type = type;
	    items[i].time = ITEMTIME;
	    return;
	    }
}

/* a building has been destroyed here */

void dropItem(float x, float z)
{
    if ((rand() % 100) < ITEMCHANCE)
	addItem(x, z, rand() % NUMITEMS);
}

/* the items to draw; returns 0 if there is none with this number */

int getItem(int i, float * x, float * z, int * type, int * time)
{
    if ((i < 0) || (i >= MAXITEMS))
	return(0);

    *x = items[i].x + globalxshift;
    *z = items[i].z + globalzshift;
    *type = items[i].type;
    *time = items[i].time;	/* 0 = no item here */
    return(1);
}

int itemEffect(int type)
{
    return(effectTime[type]);
}

float speedFactor(void)
{
    return((effectTime[ITEMSPEED] > 0) ? SPEEDFACTOR : 1) * upgradeSpeed() * rageSpeed() * wingSpeed() * mutantSpeed() * gloveSpeed() * slopeSpeed() * geneSpeed();
}

/* called before testing whether the monster dies */

float shieldEnergy(float energy)
{
    if ((effectTime[ITEMSHIELD] > 0) && (energy < shieldedEnergy))
	return(shieldedEnergy);
    return(energy);
}

static void updateItems(void)
{
    int i;

    for (i = 0; i < NUMITEMS; i++)
	if (effectTime[i] > 0)
	    effectTime[i] -= 1;

    for (i = 0; i < MAXITEMS; i++)
	{
	if (items[i].time == 0)
	    continue;

	items[i].time -= 1;

	if (!Googelon.monsterIsDead && (fabs(items[i].x + globalxshift) < ITEMREACH) &&
	    (fabs(items[i].z + globalzshift) < ITEMREACH))
	    {
	    items[i].time = 0;

	    if (items[i].type == ITEMENERGIZER)
		{
		Googelon.energyRemaining += ITEMENERGY;
		if (Googelon.energyRemaining > maxEnergy())
		    Googelon.energyRemaining = maxEnergy();
		}
	    else
		effectTime[items[i].type] = EFFECTTIME;

#ifdef SOUND
	    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
	    }
	}

    shieldedEnergy = Googelon.energyRemaining;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a new game starts                                                */

/* the effect of an item without the item */

void giveEffect(int item, int time)
{
    effectTime[item] = time;
}

/* a false tank was hit, see convoy.c */

void breakCombo(void)
{
    comboCount = comboTime = 0;
}

void resetPowers(void)
{
    comboCount = comboTime = 0;
    power = emptyTime = 0;
    memset(effectTime, 0, sizeof(effectTime));
    forgetPlaces();
}

/* another city is loaded: the attack and the items do not follow */

void forgetPlaces(void)
{
    wave.radius = 0;
    web.time = 0;
    powerTime = 0;
    memset(items, 0, sizeof(items));
}

/* called at each step of the simulation */

void updatePowers(void)
{
    if (comboTime > 0)
	comboTime -= 1;
    else
	comboCount = 0;

    /* the computer does not keep its attack */
    if (((mode == DEMOMODE) || defendGame) && (tanklist->next != NULL))
	startPower();

    if (Googelon.monsterIsDead)
	powerTime = 0;

    if (emptyTime > 0)
	emptyTime -= 1;

    if (powerTime > 0)
	{
	updatePower();
	powerTime -= 1;
	}

    if (wave.radius > 0)
	updateWave();

    updateItems();
}
