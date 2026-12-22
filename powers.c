/*
 * powers.c
 * what makes the player's monster stronger: combos and special attacks
 */

#include "battalion.h"

extern struct monsterInfo Googelon;
extern struct tank * tanklist;
extern struct tree * treelist;
extern struct targetInfo * targets;
extern int mode;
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

    return(points * (comboFactor() - 1));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* special attacks: each destruction fills a gauge, and a full      */
/* gauge gives one attack, which costs no energy                    */

#define BUILDINGPOWER	8
#define VEHICLEPOWER	4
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

void fillPower(int building)
{
    /* what a special attack destroys does not give another one, and its */
    /* projectiles are still flying after its end                         */
    if (emptyTime > 0)
	return;

    power += building ? BUILDINGPOWER : VEHICLEPOWER;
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

/* the player asks for the special attack; returns 0 if it is not ready */

int startPower(void)
{
    if ((power < FULLPOWER) || (powerTime > 0) || Googelon.monsterIsDead)
	return(0);

    power = 0;
    powerTime = POWERTIME;
    emptyTime = EMPTYTIME;
    powerAngle = Googelon.headHorzRotate;

    if (Googelon.monster == GOOGELON)
	startWave(0.2, 5, PI);
    else if (Googelon.monster == FLUTTER)
	startWave(0.35, 8, 0.7);

#ifdef SOUND
    doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE, 0, 0, 0);
#endif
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

static void hitTank(struct tank * t, int damage)
{
    int points = 0;

    if (t->damage <= 0)
	return;

    switch (t->type)
	{
	case MECHAG:	points = PARTIALM;
			break;
	case HERO:	points = PARTIALH;
			break;
	case CHH:	points = PARTIALC;
			break;
	default:	addScore(t->type, &Googelon);
			t->damage = -99;
			return;
	}

    for (; (damage > 0) && (t->damage > 0); damage--)
	{
	t->damage -= 1;
	addScore(points, &Googelon);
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
	    hitTank(tank, WAVEDAMAGE);

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if (tree->intact && ((tree->type == 0) || (tree->type == 1)) &&
	    (tree->treeshape != 33) && waveReaches(tree->x, tree->z))
	    {
	    if (tree->type == 1)
		addScore(BUILDING, &Googelon);
	    tree->intact = 0;
	    }

    for (target = targets->next; target != NULL; target = target->next)
	if (!target->monster.monsterIsDead && waveReaches(target->x, target->z))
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

	case VAPOUR:	/* spiral of fire */
	    radius = 0.4 + step * 0.09;
	    for (i = 0; i < 3; i++)
		{
		angle = step * 0.35 + i * TWOPI / 3;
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
/* a new game starts                                                */

void resetPowers(void)
{
    comboCount = comboTime = 0;
    power = emptyTime = 0;
    forgetPlaces();
}

/* another city is loaded: nothing remains of the attack */

void forgetPlaces(void)
{
    wave.radius = 0;
    powerTime = 0;
}

/* called at each step of the simulation */

void updatePowers(void)
{
    if (comboTime > 0)
	comboTime -= 1;
    else
	comboCount = 0;

    /* the computer does not keep its attack */
    if ((mode == DEMOMODE) && (tanklist->next != NULL))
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
}
