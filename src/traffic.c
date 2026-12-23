/*
 * traffic.c
 * cars, passers-by and trains, which run away from the monster
 *
 * They are only a decoration, with a few points for the cars and the trains.
 * They have their own random numbers, so that they do not change the rest of
 * the game. Their places are relative to the ground, like those of the roads.
 */

#include "game.h"
#include "language.h"

static unsigned int randomState = 1;

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

#define MAXCARS	    24
#define CARSPEED    0.03
#define CARSCORE    5
#define CARDELAY    250	    /* steps before another car replaces a destroyed one */
#define TILE	    0.5	    /* between two pieces of road */
#define FEAR	    4.5	    /* distance from which the monster is seen */

static struct
    {
    float x, z, oldx, oldz;
    int dirx, dirz;	    /* direction, -1, 0 or 1 */
    float left;		    /* before the next piece of road */
    int waiting;	    /* steps before it comes back, 0 = here */
    int color;
    } cars[MAXCARS];

static int carCount;
static int roadCount;

static float fear(void)
{
    return(frightened() ? 2 * FEAR : FEAR);
}

/* a piece of road where the cars can go in this direction */

int roadGoes(float x, float z, int dirx, int dirz)
{
    int i;

    for (i = 0; i < roadCount; i++)
	if ((fabs(roadSystem[i].x - x) < 0.1) && (fabs(roadSystem[i].y - z) < 0.1))
	    {
	    if ((roadSystem[i].type == 2) || (dirx && (roadSystem[i].type == 0)) ||
		(dirz && (roadSystem[i].type == 1)))
		return(1);
	    }
    return(0);
}

static float distanceFromMonster(float x, float z)
{
    return(hypot(x + globalxshift, z + globalzshift));
}

/* put a car on a road, far from the monster */

static void placeCar(int i)
{
    int try, r;

    cars[i].waiting = CARDELAY;

    for (try = 0; (try < 20) && (roadCount > 0); try++)
	{
	r = dice(roadCount);
	if ((roadSystem[r].type > 1) || (distanceFromMonster(roadSystem[r].x, roadSystem[r].y) < 3))
	    continue;
	cars[i].x = cars[i].oldx = roadSystem[r].x;
	cars[i].z = cars[i].oldz = roadSystem[r].y;
	cars[i].dirx = (roadSystem[r].type == 0) ? (dice(2) ? 1 : -1) : 0;
	cars[i].dirz = (roadSystem[r].type == 1) ? (dice(2) ? 1 : -1) : 0;
	cars[i].left = 0;
	cars[i].color = dice(6);
	cars[i].waiting = 0;
	return;
	}
}

/* on a piece of road: go straight on, turn, or go back; a frightened */
/* driver chooses the way which leads the farthest from the monster   */

static void chooseWay(int i)
{
    static const int ways[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    float x = cars[i].x, z = cars[i].z, value, best = -1000;
    int k, dx, dz, afraid = distanceFromMonster(x, z) < fear(), choice = -1;

    for (k = 0; k < 4; k++)
	{
	dx = ways[k][0];
	dz = ways[k][1];
	if (!roadGoes(x + dx * TILE, z + dz * TILE, dx, dz))
	    continue;

	if (afraid)
	    value = distanceFromMonster(x + dx * TILE, z + dz * TILE);
	else if ((dx == cars[i].dirx) && (dz == cars[i].dirz))
	    value = 10 + dice(6);
	else if ((dx == -cars[i].dirx) && (dz == -cars[i].dirz))
	    value = -100;
	else
	    value = 5 + dice(8);

	if (value > best)
	    {
	    best = value;
	    choice = k;
	    }
	}

    if (choice == -1)
	{
	cars[i].waiting = CARDELAY;
	return;
	}
    cars[i].dirx = ways[choice][0];
    cars[i].dirz = ways[choice][1];
    cars[i].left = TILE;
}

/* is this place crushed, burnt or hit? */

int hurtAt(float x, float z, float size)
{
    struct projectile * p;
    struct boom * b;

    x += globalxshift;
    z += globalzshift;

    if ((fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	return(0);

    if ((hypot(x, z) < Googelon.width + size) && (Googelon.bottom < PLANEY + 0.5) &&
	!Googelon.monsterIsDead)
	return(1);

    for (p = projectFlight->next; p != NULL; p = p->next)
	if ((p->type != PROJWATER) && (p->type != PROJTANK) && (p->y < PLANEY + 0.5) &&
	    (hypot(p->x - x, p->z - z) < 0.2 + size))
	    return(1);

    for (b = projectboom->next; b != NULL; b = b->next)
	if ((b->y < PLANEY + 0.6) && (hypot(b->x - x, b->z - z) < 0.3 + size))
	    return(1);
    return(0);
}

static void updateCars(void)
{
    float speed;
    int i;

    for (i = 0; i < carCount; i++)
	{
	if (cars[i].waiting > 0)
	    {
	    cars[i].waiting -= 1;
	    if ((cars[i].waiting == 0) && (buildingsToDestroy > 0))
		placeCar(i);
	    else if (cars[i].waiting == 0)
		cars[i].waiting = CARDELAY;
	    continue;
	    }

	cars[i].oldx = cars[i].x;
	cars[i].oldz = cars[i].z;

	if (cars[i].left <= 0.001)
	    {
	    chooseWay(i);
	    if (cars[i].waiting)
		continue;
	    }

	speed = CARSPEED * ((distanceFromMonster(cars[i].x, cars[i].z) < fear()) ? 2 : 1);
	if (speed > cars[i].left)
	    speed = cars[i].left;
	cars[i].x += cars[i].dirx * speed;
	cars[i].z += cars[i].dirz * speed;
	cars[i].left -= speed;

	if (hurtAt(cars[i].x, cars[i].z, 0.05))
	    {
	    addBoom(cars[i].x + globalxshift, PLANEY + 0.1, cars[i].z + globalzshift, NULL);
	    smokeTank(cars[i].x + globalxshift, PLANEY + 0.1, cars[i].z + globalzshift, 0);
	    if (mode == PLAYMODE)
		{
		Googelon.monsterScore += CARSCORE;
		countStat(STATCARS, 1);
		}
#ifdef SOUND
	    doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE,
		      cars[i].x + globalxshift, 0, cars[i].z + globalzshift);
#endif
	    cars[i].waiting = CARDELAY;
	    }
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* passers-by: nothing happens to them, they run too fast           */

#define MAXPEOPLE   60
#define WALKTIME    300

static struct
    {
    float x, z, xv, zv;
    int life;		    /* steps before it is home, 0 = free */
    int color;
    } people[MAXPEOPLE];

static void addPerson(float x, float z, int life)
{
    int i;
    float angle = dice(628) * 0.01;

    for (i = 0; i < MAXPEOPLE; i++)
	if (people[i].life == 0)
	    {
	    people[i].x = x;
	    people[i].z = z;
	    people[i].xv = 0.008 * sin(angle);
	    people[i].zv = 0.008 * cos(angle);
	    people[i].life = life;
	    people[i].color = dice(6);
	    return;
	    }
}

/* the inhabitants leave a building which is hit, in local coordinates */

void leaveBuilding(float x, float z)
{
    int i;

    for (i = 0; i < 4; i++)
	addPerson(x - globalxshift + (dice(80) - 40) * 0.01,
		  z - globalzshift + (dice(80) - 40) * 0.01, 90 + dice(60));
}

static void updatePeople(void)
{
    struct tree * t;
    float d, x, z, speed;
    int i;

    /* somebody comes out of a building from time to time */
    if (dice(12) == 0)
	{
	i = dice(40);
	for (t = treelist->next; (t != NULL) && (i > 0); t = t->next)
	    if ((t->type == 1) && t->intact && (fabs(t->x) < 9) && (fabs(t->z) < 9))
		i -= 1;
	if ((t != NULL) && (t->type == 1) && inAir(t->x, t->z) && (hypot(t->x, t->z) < 9) && (t->treeshape != 33))
	    addPerson(t->x - globalxshift + 0.45, t->z - globalzshift + 0.45, WALKTIME);
	}

    for (i = 0; i < MAXPEOPLE; i++)
	{
	if (people[i].life == 0)
	    continue;

	x = people[i].x + globalxshift;
	z = people[i].z + globalzshift;
	d = hypot(x, z);
	if (!inAir(x, z))
	    {
	    people[i].life = 0;
	    continue;
	    }

	/* they run straight away from the monster */
	if ((d < fear()) && (d > 0.01))
	    {
	    speed = 0.04 + 0.002 * (i % 8);
	    people[i].xv = 0.7 * people[i].xv + 0.3 * (x / d * speed + (dice(20) - 10) * 0.002);
	    people[i].zv = 0.7 * people[i].zv + 0.3 * (z / d * speed + (dice(20) - 10) * 0.002);
	    }
	people[i].x += people[i].xv;
	people[i].z += people[i].zv;
	people[i].life -= 1;
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a railway crosses the city from west to east, where nothing is   */
/* built; a train goes by regularly                                 */

#define RAILEND	    26
#define TRAINCARS   4
#define CARLENGTH   0.95
#define RAILSPEED   0.12
#define RAILDELAY   300
#define TRAINSCORE  100

/* once the army is worried, a train out of two is armoured */
#define ARMOURSPEED 0.06
#define ARMOURSCORE 300
#define ARMOURLIFE  6
#define ARMOURREST  10	    /* steps between two wounds */
#define TRAINRANGE  6
#define TRAINFIRE   28	    /* steps between two shells */

static int railway;	    /* is there one in this city? */
static float railZ;
static float trainX;	    /* the engine */
static int trainWait;	    /* steps before the next one */
static int armour, armourRest, trainFire, trainCount;

static void findRailway(void)
{
    struct tree * t;
    float z;
    int i, j, k, along, clear;

    railway = 0;
    if (training() || underSea())
	return;
    for (i = 6; (i < 40) && !railway; i++)
	for (k = -1; (k < 2) && !railway; k += 2)
	    {
	    z = k * i * 0.5 + 0.25;
	    clear = 1;
	    for (t = treelist->next; (t != NULL) && clear; t = t->next)
		if ((fabs(t->z - z) < ((t->type == 3) ? 1.3 : 0.75)) && (fabs(t->x) < RAILEND))
		    clear = 0;
	    /* it may cross a road, but not run along it */
	    if (clear)
		{
		along = 0;
		for (j = 0; j < roadCount; j++)
		    if ((fabs(roadSystem[j].y - z) < 0.55) && (roadSystem[j].type != 1))
			along += 1;
		if (along <= 8)
		    {
		    railway = 1;
		    railZ = z;
		    }
		}
	    }
}

/* far away if there is none */

float railwayPlace(void)
{
    return(railway ? railZ : 1e6);
}

static float trainSpeed(void)
{
    return((armour > 0) ? ARMOURSPEED : RAILSPEED);
}

int armouredTrain(void)
{
    return((railway && (trainWait == 0)) ? armour : 0);
}

/* the next one comes at once, and it is an armoured one */

void sendTrain(void)
{
    trainWait = 1;
    trainCount = 1;
}

static void trainFires(void)
{
    float x, z = railZ + globalzshift, d, best = TRAINRANGE, from = 0, v;
    int i;

    if ((--trainFire > 0) || Googelon.monsterIsDead || isHidden(&Googelon))
	return;
    trainFire = TRAINFIRE;
    for (i = 1; i < TRAINCARS; i++)
	{
	x = trainX - i * CARLENGTH + globalxshift;
	if ((d = hypot(x, z)) < best)
	    {
	    best = d;
	    from = x;
	    }
	}
    if ((best >= TRAINRANGE) || (best < 0.8))
	return;
    v = sqrt(GRAVITY * best) * 0.7071;
    addProjectile(from, PLANEY + 0.75, z, PROJTANK, -from / best * v, v, -z / best * v, accuracy, NULL);
#ifdef SOUND
    doSoundAt(getFreeSource(), TANKFIRE, AL_FALSE, from, 0, z);
#endif
}

static void updateTrain(void)
{
    int i;
    float x = 0;

    if (!railway)
	return;

    if (trainWait > 0)
	{
	trainWait -= 1;
	if (trainWait == 0)
	    trainX = -RAILEND;
	if ((trainWait == 0) && (buildingsToDestroy <= 0))
	    trainWait = RAILDELAY;
	if (trainWait == 0)
	    {
	    armour = 0;
	    if ((mode == PLAYMODE) && !withoutArmy() && !defendGame && !arenaGame && (alertLevel() >= 2 || trainCount) &&
		(++trainCount % 2 == 0))
		{
		armour = ARMOURLIFE;
		armourRest = 0;
		trainFire = TRAINFIRE;
		announce(T(armoured));
		}
	    }
	return;
	}

    trainX += trainSpeed();
    if (armour > 0)
	trainFires();
    if (armourRest > 0)
	{
	armourRest -= 1;
	return;
	}
    if (trainX - TRAINCARS * CARLENGTH > RAILEND)
	{
	trainWait = RAILDELAY;
	return;
	}

    for (i = 0; i < TRAINCARS; i++)
	if (hurtAt(trainX - i * CARLENGTH, railZ, 0.25))
	    break;
    if (i == TRAINCARS)
	return;

    /* the armoured one resists for some time */
    if (armour > 1)
	{
	armour -= 1;
	armourRest = ARMOURREST;
	x = trainX - i * CARLENGTH + globalxshift;
	smokeTank(x, PLANEY + 0.5, railZ + globalzshift, 0);
#ifdef SOUND
	doSoundAt(getFreeSource(), EXPLOSION, AL_FALSE, x, 0, railZ + globalzshift);
#endif
	return;
	}

    /* one car is hit: the whole train derails */
    for (i = 0; i < TRAINCARS; i++)
	{
	x = trainX - i * CARLENGTH + globalxshift;
	addBoom(x, PLANEY + 0.3, railZ + globalzshift, NULL);
	addBoom(x + 0.3, PLANEY + 0.2, railZ + globalzshift, NULL);
	smokeTank(x, PLANEY + 0.3, railZ + globalzshift, 0);
	}
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, x, 0, railZ + globalzshift);
#endif
    if (mode == PLAYMODE)
	{
	Googelon.monsterScore += (armour > 0) ? ARMOURSCORE : TRAINSCORE;
	countStat(STATTRAINS, 1);
	}
    trainWait = RAILDELAY * 2;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void startTraffic(int city)
{
    int i;

    randomState = 77 + city;
    memset(people, 0, sizeof(people));

    for (roadCount = 0; (roadSystem != NULL) && (roadSystem[roadCount].type != NULLROAD); roadCount++);

    carCount = roadCount / 8;
    if (carCount > MAXCARS)
	carCount = MAXCARS;
    for (i = 0; i < carCount; i++)
	placeCar(i);

    findRailway();
    trainWait = 60;
    armour = armourRest = trainCount = 0;
}

void updateTraffic(void)
{
    updateCars();
    updatePeople();
    updateTrain();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* what is in the streets: kind 0 = cars, 1 = passers-by, 2 = train. */
/* Returns their number, and the place of one of those on the plane  */

int trafficCount(int kind, float * x, float * z)
{
    int i, count = 0, size = (kind == 0) ? carCount : (kind == 1) ? MAXPEOPLE : 1;
    float px, pz;

    for (i = 0; i < size; i++)
	{
	if ((kind == 0) ? (cars[i].waiting > 0) : (kind == 1) ? (people[i].life == 0) :
	    (!railway || (trainWait > 0)))
	    continue;
	count += 1;
	px = ((kind == 0) ? cars[i].x : (kind == 1) ? people[i].x : trainX - CARLENGTH) + globalxshift;
	pz = ((kind == 0) ? cars[i].z : (kind == 1) ? people[i].z : railZ) + globalzshift;
	if ((fabs(px) < PLANESIZE) && (fabs(pz) < PLANESIZE))
	    {
	    *x = px;
	    *z = pz;
	    }
	}
    return(count);
}

static float paint[6][4] = {{0.8, 0.15, 0.1, 1}, {0.15, 0.3, 0.8, 1}, {0.9, 0.9, 0.9, 1},
			    {0.95, 0.8, 0.1, 1}, {0.1, 0.5, 0.3, 1}, {0.5, 0.5, 0.55, 1}};
static float windshield[4] = {0.15, 0.2, 0.3, 1};
static float skin[4] = {0.9, 0.7, 0.55, 1};

/* cars drive on the right */

static void carPlace(int i, float still, float * x, float * z)
{
    *x = cars[i].oldx + (cars[i].x - cars[i].oldx) * still - 0.1 * cars[i].dirz + globalxshift + scrollX;
    *z = cars[i].oldz + (cars[i].z - cars[i].oldz) * still + 0.1 * cars[i].dirx + globalzshift + scrollZ;
}

static int seen(float x, float z)
{
    return((fabs(x) < PLANESIZE) && (fabs(z) < PLANESIZE));
}

static void drawRailway(void)
{
    float x, z = railZ + globalzshift + scrollZ, left = globalxshift + scrollX;
    int i;

    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glColor3f(0.3, 0.2, 0.12);
    glBegin(GL_QUADS);
    for (i = -RAILEND * 5 / 2; i < RAILEND * 5 / 2; i++)
	{
	x = i * 0.4 + left;
	if (!seen(x, z))
	    continue;
	glVertex3f(x - 0.05, SHADOWS + 0.002, z - 0.34);
	glVertex3f(x + 0.05, SHADOWS + 0.002, z - 0.34);
	glVertex3f(x + 0.05, SHADOWS + 0.002, z + 0.34);
	glVertex3f(x - 0.05, SHADOWS + 0.002, z + 0.34);
	}
    glEnd();
    glColor3f(0.7, 0.7, 0.72);
    glBegin(GL_LINES);
    for (i = -1; i < 2; i += 2)
	{
	glVertex3f(left - RAILEND, SHADOWS + 0.02, z + 0.24 * i);
	glVertex3f(left + RAILEND, SHADOWS + 0.02, z + 0.24 * i);
	}
    glEnd();
    glPopAttrib();
}

/* the one with which a monster plays, see idle.c */

void drawToyCar(int color)
{
    makercube(0, 0, 0, 0.09, 0.055, 0.19, paint[color]);
    makercube(0, 0.08, -0.03, 0.07, 0.04, 0.1, windshield);
}

void drawTraffic(float still)
{
    float x, z, run, back = 1 - still;
    int i;

    for (i = 0; i < carCount; i++)
	{
	if (cars[i].waiting > 0)
	    continue;
	carPlace(i, still, &x, &z);
	if (!seen(x, z))
	    continue;
	glPushMatrix();
	glTranslatef(x, PLANEY, z);
	glRotatef(cars[i].dirx ? cars[i].dirx * 90 : (cars[i].dirz > 0) ? 0 : 180, 0, 1, 0);
	makercubenobtm(0, 0.05, 0, 0.055, 0.035, 0.12, paint[cars[i].color]);
	makercubenobtm(0, 0.1, -0.02, 0.045, 0.025, 0.06, windshield);
	glPopMatrix();
	}

    for (i = 0; i < MAXPEOPLE; i++)
	{
	if (people[i].life == 0)
	    continue;
	x = people[i].x - people[i].xv * back + globalxshift + scrollX;
	z = people[i].z - people[i].zv * back + globalzshift + scrollZ;
	if (!seen(x, z))
	    continue;
	run = 0.02 * fabs(sin((people[i].life - still) * 0.9 + i));
	makercubenobtm(x, PLANEY + 0.05 + run, z, 0.018, 0.05, 0.018, paint[people[i].color]);
	makercubenobtm(x, PLANEY + 0.12 + run, z, 0.015, 0.02, 0.015, skin);
	}

    if (!railway)
	return;

    drawRailway();
    if (trainWait == 0)
	for (i = 0; i < TRAINCARS; i++)
	    {
	    x = trainX - trainSpeed() * back - i * CARLENGTH + globalxshift + scrollX;
	    z = railZ + globalzshift + scrollZ;
	    if (!seen(x, z))
		continue;
	    glPushMatrix();
	    glTranslatef(x, PLANEY, z);
	    glRotatef(90, 0, 1, 0);
	    drawTrainPart(i, armour == 0);
	    glPopMatrix();
	    }
}

/* at night, see lights.c */

void lightTraffic(float still)
{
    float x, z;
    int i;

    for (i = 0; i < carCount; i++)
	{
	if (cars[i].waiting > 0)
	    continue;
	carPlace(i, still, &x, &z);
	if (!seen(x, z))
	    continue;
	groundLight(x + 0.3 * cars[i].dirx, z + 0.3 * cars[i].dirz, 0.25, 0.4, 0.4, 0.25);
	halo(x + 0.13 * cars[i].dirx, PLANEY + 0.06, z + 0.13 * cars[i].dirz, 0.07, 0.9, 0.9, 0.6);
	halo(x - 0.13 * cars[i].dirx, PLANEY + 0.06, z - 0.13 * cars[i].dirz, 0.05, 0.8, 0.05, 0.02);
	}

    if (railway && (trainWait == 0))
	{
	x = trainX + globalxshift + scrollX;
	z = railZ + globalzshift + scrollZ;
	if (seen(x, z))
	    {
	    groundLight(x + 1.1, z, 0.7, 0.5, 0.5, 0.35);
	    halo(x + 0.5, PLANEY + 0.4, z, 0.3, 1, 1, 0.7);
	    }
	}
}
