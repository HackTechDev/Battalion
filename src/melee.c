/*
 * melee.c
 * what the player's monster does with its body: striking around it
 */

#include "game.h"
#include "language.h"

static void dropClub(void);

#define STRIKETIME  12	    /* steps of a turn */
#define STRIKEREST  14	    /* then steps before another one */
#define STRIKEHIT   5	    /* step when it hits */
#define TOPRANGE    2.2	    /* reach of a monster which is on a tower */
#define STRIKERANGE 1.2
#define FLUTTERRANGE 1.8

#define PYLONSHAPE  3
#define CLUBHITS    6	    /* strikes before the pylon breaks */
#define CLUBRANGE   2.3

#define GUNSHOTS    6	    /* of the cannon of a turret */
#define DISHSHOTS   4	    /* of the dish of a radar */
#define DISHRANGE   5
#define DISHDAZE    100
#define SHELLSPEED  0.55
#define GUNRANGE    8
#define GUNANGLE    0.5

static int shots;	    /* left to the weapon which is torn off, 0 = none */
static int fireGun(void);

static int club;	    /* strikes left to the pylon which is held, 0 = none */

static int strikeTime[2];   /* steps since the start of the strike of each player, 0 = none */

/* since its start, 0 = no strike */

int strikeStep(int who)
{
    return(strikeTime[who]);
}

void forgetMelee(void)
{
    strikeTime[0] = strikeTime[1] = 0;
}

/* a turn on itself, tail, wings or claws forward: it costs no energy; */
/* who is 0, or 1 for the second player                                */

void startStrike(int who)
{
    struct targetInfo * second = secondPlayer();
    struct monsterInfo * m = &Googelon;

    recordCall(CALLSTRIKE, who, 0, 0);
    if (who == 0)
	noteMove(MOVESTRIKE);
    if (who == 1)
	{
	if (second == NULL)
	    return;
	m = &second->monster;
	}
    if ((strikeTime[who] > 0) || m->monsterIsDead)
	return;
    if (isFlying(m))
	{
	startDive(who);
	return;
	}
    if ((who == 0) && fireGun())
	return;

    strikeTime[who] = 1;
    noteStrike();
    if (who == 0)
	golfStroke(1);
#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, who ? second->x : 0, 0, who ? second->z : 0);
#endif
}

/* the monster m, which is in x, z, strikes what is around it */

static void strike(struct monsterInfo * m, float x, float z)
{
    struct tree * tree;
    struct tank * tank;
    struct targetInfo * target;
    int i, force;
    float range = STRIKERANGE;

    /* on a tower, only what flies around it */
    if ((m == &Googelon) && climbing())
	{
	for (tank = tanklist->next; tank != NULL; tank = tank->next)
	    if ((hypot(tank->x, tank->z) < TOPRANGE) && (tank->y > PLANEY + 0.3))
		hitTank(tank, 3, m);
	return;
	}

    /* the heavy ones hit harder */
    if (m->monster == FLUTTER)	/* it dives with its claws forward */
	range = FLUTTERRANGE;
    force = hasGlove(m) ? 3 : ((m->monster == GOOGELON) || (m->monster == MEKAGON) || (m->monster == KONGAR)) ? 2 : 1;
    if ((m == &Googelon) && (club > 0))
	{
	force += 1;
	range = CLUBRANGE;
	}

    startSlide(m, x, z);
    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type <= 1) && (tree->treeshape != 33) && (hypot(tree->x - x, tree->z - z) < range))
	    hitTree(tree, m, force);

    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if ((hypot(tank->x - x, tank->z - z) < range) && (tank->y < PLANEY + 1.6))
	    hitTank(tank, 3 * force, m);

    for (target = targets->next; target != NULL; target = target->next)
	if ((&target->monster != m) && !friends(m, &target->monster) && !target->monster.monsterIsDead &&
	    (hypot(target->x - x, target->z - z) < range))
	    {
	    target->monster.energyRemaining -= 3 * force;
	    if (m == &Googelon)
		target->monster.hitByPlayer = 1;
	    for (i = 0; i < 3 * force; i++)
		addScore(MONSTER, m);
	    }

    /* a duel */
    if ((m != &Googelon) && !friends(m, &Googelon) && !Googelon.monsterIsDead && (hypot(x, z) < range))
	{
	Googelon.energyRemaining -= 3 * force;
	for (i = 0; i < 3 * force; i++)
	    addScore(MONSTER, m);
	}
}

/* the pylon bends a little more each time */

static void wearClub(void)
{
    if ((club == 0) || (--club > 0))
	return;
    dropClub();
    smokeTank(0, PLANEY + 1, 0, 0);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, 0, 0, 0);
#endif
}

void updateMelee(void)
{
    struct targetInfo * second = secondPlayer();
    int who;

    for (who = 0; who < 2; who++)
	{
	if (strikeTime[who] == 0)
	    continue;

	strikeTime[who] += 1;
	if ((strikeTime[who] == STRIKEHIT) && (who == 0))
	    {
	    strike(&Googelon, 0, 0);
	    wearClub();
	    }
	if ((strikeTime[who] == STRIKEHIT) && (who == 1) && (second != NULL))
	    strike(&second->monster, second->x, second->z);
	if (strikeTime[who] > STRIKETIME + STRIKEREST)
	    strikeTime[who] = 0;
	}
}

/* how much the monster has turned on itself, in degrees; still is the */
/* part of the current step                                            */

float strikeAngle(int who, float still)
{
    float t = strikeTime[who] - 1 + still;

    if ((strikeTime[who] == 0) || (t >= STRIKETIME))
	return(0);
    return(360 * t / STRIKETIME);
}

/* the trail of its tail */

void drawStrike(int who, float x, float z, int heading, float still)
{
    float angle = (strikeAngle(who, still) + 180) * PI / 180 + heading * BIG_DEG_TO_RAD;
    float a;
    int i;

    if ((strikeAngle(who, still) == 0) || (lod < 0))
	return;

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glEnable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);

    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= 12; i++)
	{
	a = angle - i * 0.17;
	glColor4f(1, 1, 0.8, 0.75 * (1 - i / 12.0));
	glVertex3f(x + STRIKERANGE * sin(a), PLANEY + 0.3, z + STRIKERANGE * cos(a));
	glColor4f(1, 1, 0.8, 0);
	glVertex3f(x + 0.6 * sin(a), PLANEY + 0.35, z + 0.6 * cos(a));
	}
    glEnd();

    glPopAttrib();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* grabbing a tree or a vehicle, then throwing it                   */

#define GRABRANGE   1.4
#define PLANERANGE  1.9	    /* for an airliner, which is longer */
#define PLANEPOINTS 100
#define PLANEBLAST  2.1
#define THROWSPEED  0.32
#define THROWBLAST  1.3
#define THROWPOWER  20	    /* energy taken from what it hits */

#define EATTIME	    18	    /* steps of a meal */
#define COWFOOD	    20	    /* energy which it gives */
#define VEHICLEFOOD 12

enum { NOTHING, HELDTREE, HELDVEHICLE, HELDCOW, HELDPYLON, HELDGUN, HELDDISH, SHELL, HELDWALL, HELDPLANE, HELDBOX };

static int held;	    /* what is in its hands */
static int heldShape;	    /* shape of the tree, or type of the vehicle */
static int cowMeals;	    /* cows eaten in this city */
static int eatTime;	    /* steps left to the meal */

static struct
    {
    int what, shape;
    float x, y, z;	    /* relative to the ground */
    float xv, yv, zv;
    int age;
    } thrown;

/* the tanks of gas which it has pushed: they roll until they meet */
/* something hard; the places are relative to the ground           */

#define MAXROLLING  4
#define ROLLSPEED   0.13
#define ROLLTIME    110
#define ROLLHIT	    0.55

static struct
    {
    float x, z, xv, zv;
    int left;		    /* steps, 0 = free */
    } rolling[MAXROLLING];

int clubLeft(void)
{
    return(club);
}

int tanksRolling(void)
{
    int i, n = 0;

    for (i = 0; i < MAXROLLING; i++)
	n += rolling[i].left > 0;
    return(n);
}

int gunShots(void)
{
    return(shots);
}

static void dropClub(void)
{
    club = shots = 0;
    held = NOTHING;
    forgetWall();
}

/* what it held has just been broken */

void loseHeld(void)
{
    held = NOTHING;
}

static void push(float x, float z)
{
    float angle = Googelon.headHorzRotate * BIG_DEG_TO_RAD;
    int i;

    for (i = 0; i < MAXROLLING; i++)
	if (rolling[i].left == 0)
	    {
	    rolling[i].x = x - globalxshift;
	    rolling[i].z = z - globalzshift;
	    rolling[i].xv = ROLLSPEED * sin(angle);
	    rolling[i].zv = ROLLSPEED * cos(angle);
	    rolling[i].left = ROLLTIME;
	    return;
	    }
}

static void updateRolling(void)
{
    struct tree * t;
    struct tank * tank;
    float x, z;
    int i, stops;

    for (i = 0; i < MAXROLLING; i++)
	{
	if (rolling[i].left == 0)
	    continue;
	rolling[i].left -= 1;
	rolling[i].x += rolling[i].xv;
	rolling[i].z += rolling[i].zv;
	x = rolling[i].x + globalxshift;
	z = rolling[i].z + globalzshift;
	stops = (rolling[i].left == 0);

	for (t = treelist->next; t != NULL; t = t->next)
	    if (((t->type == 1) && t->intact && (t->treeshape != 33) && !isBridge(t) &&
		 (hypot(t->x - x, t->z - z) < ((t->treeshape == BASESHAPE) ? 1 : ROLLHIT))) ||
		((t->type == 3) && (hypot(t->x - x, t->z - z) < 1)))
		stops = 1;
	    else if ((t->type == 0) && t->intact && (hypot(t->x - x, t->z - z) < 0.4))
		hitTree(t, &Googelon, 2);

	/* the light vehicles are crushed, a boss stops it */
	for (tank = tanklist->next; tank != NULL; tank = tank->next)
	    if ((tank->damage > 0) && (tank->y < PLANEY + 0.8) && (hypot(tank->x - x, tank->z - z) < ROLLHIT))
		{
		if (tank->strength > 0)
		    stops = 1;
		hitTank(tank, 5, &Googelon);
		}
	if (stops)
	    {
	    rolling[i].left = 0;
	    bigBlast(x, z);
	    }
	}
}

void forgetThrow(void)
{
    held = thrown.what = NOTHING;
    club = shots = 0;
    forgetWall();
    memset(rolling, 0, sizeof(rolling));
    eatTime = cowMeals = 0;
}

int holding(void)
{
    return(held != NOTHING);
}

static void grab(void)
{
    struct tree * tree, * bestTree = NULL;
    struct tank * tank, * bestTank = NULL;
    int cow = -1, flies = isFlying(&Googelon), high = climbing() || flies;
    int ape = (Googelon.monster == KONGAR) && onTop();	/* it catches the planes from there */
    float planeX, planeY, planeZ;
    float d, best = ape ? 3 : high ? TOPRANGE : GRABRANGE;

    /* the pointers are those which precede what is grabbed */
    for (tank = tanklist; tank->next != NULL; tank = tank->next)
	{
	d = hypot(tank->next->x, tank->next->z);
	if ((d < best) && (tank->next->damage > 0) && ((climbing() && !ape) ? onTop() && (tank->next->type == HELO) && !tank->next->kind :
	    ((flies || ape || (Googelon.monster == FLUTTER)) && !tank->next->kind &&
	     ((tank->next->type == HELO) || (tank->next->type == AIRPLANE) || (tank->next->type == FIGHTER))) ? 1 : (flies || ape) ? 0 :
	    (tank->next->type == TANK) || (tank->next->type == LAUNCHER) || (tank->next->type == MASERTANK)))
	    {
	    best = d;
	    bestTank = tank;
	    }
	}

    for (tree = treelist; (tree->next != NULL) && !climbing(); tree = tree->next)
	{
	d = hypot(tree->next->x, tree->next->z);
	if ((d < best) && !high && (tree->next->type == 0) && tree->next->intact)
	    {
	    best = d;
	    bestTree = tree;
	    }
	}

    /* a pylon or a tank of gas, unless something else is nearer */
    for (tree = treelist; (tree->next != NULL) && !climbing(); tree = tree->next)
	{
	d = hypot(tree->next->x, tree->next->z);
	if ((d < best) && !high && (tree->next->type == 1) && tree->next->intact && !isShielded(tree->next) &&
	    ((tree->next->treeshape == PYLONSHAPE) || (tree->next->treeshape == GASTANK) ||
	     (tree->next->treeshape == TURRETSHAPE) || (tree->next->treeshape == RADARSHAPE)))
	    {
	    best = d;
	    bestTree = tree;
	    bestTank = NULL;
	    }
	}

    if (planePlace(&planeX, &planeY, &planeZ) && (hypot(planeX, planeZ) < ((flies || onTop()) ? 2.4 : PLANERANGE)) &&
	((flies || onTop()) ? fabs(planeY - Googelon.bottom) < 1.5 : !climbing() && (planeY < PLANEY + 1.2)))
	{
	held = HELDPLANE;
	heldShape = 0;
	takePlane();
	Googelon.monsterScore += PLANEPOINTS;
	announce(T(planetaken));
	}
    else if (!high && ((d = nearestCow(&cow)) < best))
	{
	held = HELDCOW;
	heldShape = cow % 3;
	takeCow(cow);
	}
    else if (bestTree != NULL)
	{
	tree = bestTree->next;
	if (tree->type == 0)
	    held = HELDTREE;
	else if ((tree->treeshape == TURRETSHAPE) || (tree->treeshape == RADARSHAPE))
	    {
	    /* these do not count among the buildings of the city */
	    held = (tree->treeshape == TURRETSHAPE) ? HELDGUN : HELDDISH;
	    shots = (held == HELDGUN) ? GUNSHOTS : DISHSHOTS;
	    announce((held == HELDGUN) ? T(guntaken) : T(dishtaken));
	    addScore(BUILDING, &Googelon);
	    defenseFalls(tree);
	    }
	else
	    {
	    /* the city has one building less */
	    buildingsToDestroy -= 1;
	    rememberDestroyed(tree->number);
	    addScore(BUILDING, &Googelon);
	    claimLand(tree, &Googelon);
	    if (tree->treeshape == GASTANK)
		push(tree->x, tree->z);
	    else
		{
		held = HELDPYLON;
		club = CLUBHITS;
		announce(T(clubtaken));
		}
	    }
	heldShape = tree->treeshape;
	bestTree->next = tree->next;
	free(tree);
	}
    else if (bestTank != NULL)
	{
	tank = bestTank->next;
	held = HELDVEHICLE;
	heldShape = tank->type;
	bestTank->next = tank->next;
#ifdef SOUND
	if ((tank->type == MASERTANK) && (tank->maserCount > 0))
	    stopSound(tank->source);
#endif
	forgetTank(tank);
	free(tank);
	}
    else if (!high)
	{
	for (tree = treelist->next; tree != NULL; tree = tree->next)
	    if ((tree->type == 1) && tree->intact && (hypot(tree->x, tree->z) < GRABRANGE) &&
		((tree->treeshape == CARGOSHAPE) || (tree->treeshape == GANTRYSHAPE) || (tree->treeshape == STACKSHAPE)))
		{
		held = HELDBOX;
		heldShape = rand() % 3;
		announce((heldShape == 0) ? T(boxred) : T(boxtaken));
		return;
		}
	for (tree = treelist->next; tree != NULL; tree = tree->next)
	    if (givesWall(tree) && (hypot(tree->x, tree->z) < GRABRANGE))
		break;
	if (tree == NULL)
	    return;
	held = HELDWALL;
	heldShape = 0;
	takeWall();
	announce(T(walltaken));
	}
    else
	return;

#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, 0, 0, 0);
#endif
}

/* the same key grabs, then throws in front of the monster */

void grabOrThrow(void)
{
    float angle = Googelon.headHorzRotate * BIG_DEG_TO_RAD;

    recordCall(CALLGRAB, 0, 0, 0);
    noteMove(MOVEGRAB);
    if (Googelon.monsterIsDead || (eatTime > 0))
	return;

    if (finishKey())
	return;
    if ((held == NOTHING) && gripKey())
	return;
    if (held == NOTHING)
	{
	grab();
	return;
	}

    if (thrown.what != NOTHING)
	return;

    golfStroke(1);
    noteDrill(DRILLTHROW);
    thrown.what = held;
    thrown.shape = (held == HELDWALL) ? wallLeft() : heldShape;
    dropClub();
    thrown.x = 0.4 * sin(angle) - globalxshift;
    thrown.y = PLANEY + 1.3 * monsterSize(&Googelon) + footOf(&Googelon);
    thrown.z = 0.4 * cos(angle) - globalzshift;
    thrown.xv = THROWSPEED * upgradeRange() * sin(angle);
    thrown.zv = THROWSPEED * upgradeRange() * cos(angle);
    thrown.yv = 0.05;
    thrown.age = 0;

#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, 0, 0, 0);
#endif
}

/* towards the nearest vehicle which is in front of the monster */

static void aimGun(float angle)
{
    struct tank * t;
    float d, a, near = GUNRANGE, steps;

    for (t = tanklist->next; t != NULL; t = t->next)
	{
	d = hypot(t->x, t->z);
	a = fabs(fmod(atan2(t->x, t->z) - angle, TWOPI));
	if ((d < 0.8) || (d > near) || (((a > PI) ? TWOPI - a : a) > GUNANGLE))
	    continue;
	near = d;
	steps = (d - 0.6) / SHELLSPEED;
	if (steps < 1)
	    steps = 1;
	thrown.xv = (t->x - globalxshift - thrown.x) / steps;
	thrown.zv = (t->z - globalzshift - thrown.z) / steps;
	thrown.yv = (t->y + 0.15 - thrown.y) / steps + GRAVITY * steps / 2;
	}
}

/* instead of a strike: the cannon fires a shell, which flies as what is */
/* thrown; the dish silences the vehicles and brings down what flies     */

static int fireGun(void)
{
    float angle = Googelon.headHorzRotate * BIG_DEG_TO_RAD;
    struct tank * t;

    if (((held != HELDGUN) && (held != HELDDISH)) || (shots == 0))
	return(0);
    if (held == HELDGUN)
	{
	if (thrown.what != NOTHING)
	    return(1);
	thrown.what = SHELL;
	thrown.shape = 0;
	thrown.x = 0.6 * sin(angle) - globalxshift;
	thrown.y = PLANEY + 1.3 * monsterSize(&Googelon) + footOf(&Googelon);
	thrown.z = 0.6 * cos(angle) - globalzshift;
	thrown.xv = SHELLSPEED * sin(angle);
	thrown.zv = SHELLSPEED * cos(angle);
	thrown.yv = -0.05;
	aimGun(angle);
	thrown.age = 0;
#ifdef SOUND
	doSoundAt(getFreeSource(), TANKFIRE, AL_FALSE, 0, 0, 0);
#endif
	}
    else
	{
	strikeTime[0] = STRIKEHIT + 1;	/* a rest, without a strike */
	for (t = tanklist->next; t != NULL; t = t->next)
	    if (hypot(t->x, t->z) < DISHRANGE)
		{
		if (t->strength == 0)
		    t->dazed = DISHDAZE;
		if ((t->type == HELO) || (t->type == AIRPLANE) || (t->type == FIGHTER))
		    hitTank(t, 3, &Googelon);
		}
	waveOfDish();
	}
    if (--shots == 0)
	{
	held = NOTHING;
	announce(T(gunempty));
	smokeTank(0, PLANEY + 1.4, 0, 0);
	}
    return(1);
}

/* a cow or a vehicle, not a tree: this gives energy at the end */

void eatHeld(void)
{
    recordCall(CALLEAT, 0, 0, 0);
    if ((held == NOTHING) && !Googelon.monsterIsDead && !isFlying(&Googelon) && eatWaste())
	return;
    if (((held != HELDCOW) && (held != HELDVEHICLE)) || (eatTime > 0) || Googelon.monsterIsDead)
	return;
    eatTime = EATTIME;
#ifdef SOUND
    doSoundAt(getFreeSource(), (held == HELDCOW) ? SWIPE : CRASH, AL_FALSE, 0, 0, 0);
#endif
}

int cowsEaten(void)
{
    return(cowMeals);
}

int eating(void)
{
    return(eatTime);
}

static void updateMeal(void)
{
    if (eatTime == 0)
	return;
    if (Googelon.monsterIsDead)
	{
	eatTime = 0;
	return;
	}
    eatTime -= 1;
    if (eatTime > 0)
	return;

    Googelon.energyRemaining += (held == HELDCOW) ? COWFOOD : VEHICLEFOOD;
    if (Googelon.energyRemaining > maxEnergy())
	Googelon.energyRemaining = maxEnergy();
    if (held == HELDCOW)
	cowMeals += 1;
    else
	addScore(heldShape, &Googelon);
    held = NOTHING;
}

static int hitsSomething(float x, float y, float z)
{
    struct tree * tree;
    struct tank * tank;
    struct targetInfo * target;

    if (y <= PLANEY + 0.1)
	return(1);

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type == 1) && tree->intact && (hypot(tree->x - x, tree->z - z) < 0.5) &&
	    (y < tree->y + tree->height + 0.8))
	    return(1);

    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if (tankHit(tank, x, y, z))
	    return(1);

    for (target = targets->next; target != NULL; target = target->next)
	if (!friends(&Googelon, &target->monster) && !target->monster.monsterIsDead && (hypot(target->x - x, target->z - z) < 0.5) &&
	    (y < target->monster.height))
	    return(1);
    return(0);
}

static void crash(float x, float y, float z)
{
    struct tree * tree;
    struct tank * tank;
    struct targetInfo * target;
    int i;

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type <= 1) && (tree->treeshape != 33) && (hypot(tree->x - x, tree->z - z) < THROWBLAST))
	    hitTree(tree, &Googelon, 2);

    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if (tankHit(tank, x, y, z) || (hypot(tank->x - x, tank->z - z) < THROWBLAST))
	    hitTank(tank, THROWPOWER, &Googelon);

    for (target = targets->next; target != NULL; target = target->next)
	if (!friends(&Googelon, &target->monster) && !target->monster.monsterIsDead && (hypot(target->x - x, target->z - z) < THROWBLAST))
	    {
	    target->monster.energyRemaining -= THROWPOWER;
	    target->monster.hitByPlayer = 1;
	    for (i = 0; i < THROWPOWER; i++)
		addScore(MONSTER, &Googelon);
	    }

    /* the red containers too are dangerous */
    if ((thrown.what == HELDBOX) && (thrown.shape == 0))
	bigBlast(x, z);

    /* an airliner is full of fuel */
    if (thrown.what == HELDPLANE)
	{
	sweep(x, z, 0, &Googelon, PLANEBLAST, PI, 3, THROWPOWER, 3, 25);
	addCrater(x, z, 0.8);
	addShake(x, z, 1);
	for (i = 0; i < 8; i++)
	    addBoom(x + PLANEBLAST * 0.6 * sin(i * PI / 4), y + 0.2, z + PLANEBLAST * 0.6 * cos(i * PI / 4), &Googelon);
	}

    /* the vehicle which was thrown is destroyed too */
    if (thrown.what == HELDVEHICLE)
	addScore(thrown.shape, &Googelon);

    for (i = 0; i < 5; i++)
	addBoom(x + randy(0.4), y + randy(0.2), z + randy(0.4), &Googelon);
    smokeTank(x, y, z, 0);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, x, y, z);
#endif
}

void updateThrow(void)
{
    updateRolling();
    updateMeal();
    if (thrown.what == NOTHING)
	return;

    thrown.x += thrown.xv;
    thrown.y += thrown.yv;
    thrown.z += thrown.zv;
    thrown.yv -= GRAVITY;
    thrown.age += 1;

    if (hitsSomething(thrown.x + globalxshift, thrown.y, thrown.z + globalzshift))
	{
	crash(thrown.x + globalxshift, thrown.y, thrown.z + globalzshift);
	thrown.what = NOTHING;
	}
}

static void drawThing(int what, int shape)
{
    static struct tree tree;

    if (what == SHELL)
	{
	float ball[4] = {0, 0, 0, 0.09};

	glColor3f(1, 0.75, 0.2);
	andysphdraw(ball, 3);
	return;
	}
    if (what == HELDBOX)
	{
	drawContainer(shape);
	return;
	}
    if (what == HELDPLANE)
	{
	drawAirliner();
	return;
	}
    if (what == HELDWALL)
	{
	drawWall(shape);
	return;
	}
    if ((what == HELDGUN) || (what == HELDDISH))
	glScalef(0.7, 0.7, 0.7);
    glTranslatef(0, -PLANEY, 0);
    if (what == HELDVEHICLE)
	drawVehicle(shape);
    else if (what == HELDCOW)
	drawCow(shape);
    else
	{
	tree.y = PLANEY;
	tree.type = (what != HELDTREE);
	tree.treeshape = shape;
	tree.intact = 1;
	drawtrees(&tree, 1, mainCounter, (lod > 0) ? 0 : lod, itsChristmas, MAPVIEW);
	}
}

/* what is held over the head, and what flies */

void drawThrow(float still)
{
    float back = 1 - still, left = 1, x, z;
    int i;

    for (i = 0; i < MAXROLLING; i++)
	if (rolling[i].left > 0)
	    {
	    x = rolling[i].x - rolling[i].xv * back + globalxshift + scrollX;
	    z = rolling[i].z - rolling[i].zv * back + globalzshift + scrollZ;
	    glPushMatrix();
	    glTranslatef(x, PLANEY + 0.33, z);
	    glRotatef(atan2(rolling[i].xv, rolling[i].zv) * 180 / PI, 0, 1, 0);
	    glRotatef((ROLLTIME - rolling[i].left + still) * ROLLSPEED / 0.33 * 180 / PI, 1, 0, 0);
	    glTranslatef(0, -0.48, 0);
	    drawBuilding35(lod);
	    glPopMatrix();
	    }

    if ((held != NOTHING) && (view != MONSTERVIEW))
	{
	glPushMatrix();
	glRotatef(0.1 * Googelon.headHorzRotate + strikeAngle(0, still), 0, 1, 0);
	/* the pylon becomes horizontal to strike */
	if ((held == HELDPYLON) && (strikeAngle(0, still) > 0))
	    {
	    glTranslatef(0, PLANEY + 0.6, 0.4);
	    glRotatef(90, 1, 0, 0);
	    }
	else
	    if (held == HELDWALL)
		glTranslatef(0, PLANEY + 0.72 * monsterSize(&Googelon) + climbHeight(still), 0.62);
	    else
		glTranslatef(0, PLANEY + ((held == HELDPYLON) ? 1.2 : 1.75) + climbHeight(still), (held == HELDTREE) ? -0.5 : (held == HELDPYLON) ? 0.35 : 0);
	if (held == HELDTREE)
	    glRotatef(90, 1, 0, 0);

	/* it goes down in front of the mouth, by mouthfuls */
	if (eatTime > 0)
	    {
	    left = (eatTime - still) / EATTIME;
	    glTranslatef(0, -0.55 * (1 - left), 0.45);
	    left = 0.25 + 0.75 * ceil(left * 4) / 4;
	    glScalef(left, left, left);
	    }
	if (held == HELDCOW)
	    glTranslatef(0, PLANEY, 0);
	drawThing(held, (held == HELDWALL) ? wallLeft() : heldShape);
	glPopMatrix();
	}

    if (thrown.what != NOTHING)
	{
	glPushMatrix();
	glTranslatef(thrown.x - thrown.xv * back + globalxshift + scrollX, thrown.y - thrown.yv * back,
		     thrown.z - thrown.zv * back + globalzshift + scrollZ);
	glRotatef((thrown.age - back) * 35, 1, 0.3, 0);
	drawThing(thrown.what, thrown.shape);
	glPopMatrix();
	}
}
