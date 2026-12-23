/*
 * egg.c
 * from the second city, the monster may find an egg of its kind: half of the
 * army looks for it. If it hatches, the little one follows the player from
 * city to city, and fights beside them
 */

#include "game.h"
#include "language.h"

#define EARLIEST    400	    /* steps before it is found */
#define LATEST	    1200
#define HATCHTIME   1250
#define EGGLIFE	    60
#define BABYLIFE    40
#define HEAL	    0.03    /* energy of the little one at each step */
#define BABYSPEED   0.08
#define SEES	    3.5	    /* it attacks what is nearer */
#define BITES	    1.1	    /* and stops at this distance */
#define LEASH	    5
#define REST	    25	    /* steps between two attacks */
#define SHOTWOUND   3	    /* a shell which hits one or the other */

enum { NOBODY, EGG, BABY };

static int what;
static float px, pz, oldx, oldz;    /* relative to the ground */
static int angle, oldAngle;	    /* tenths of a degree */
static int age, next, rest, walks;
static struct monsterInfo info;	    /* for the army, which fires at it */
static unsigned int randomState = 1;

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

static int allowed(void)
{
    return((mode == PLAYMODE) && !challengeGame && !defendGame && !arenaGame && !ownGame && !specialGame && !editing && (duoGame == ONEPLAYER));
}

static void setPlace(float x, float z)
{
    px = oldx = x - globalxshift;
    pz = oldz = z - globalzshift;
}

static void appear(int kind, float energy)
{
    what = kind;
    age = 0;
    rest = REST;
    memset(&info, 0, sizeof(info));
    info.monster = GOOGELON;
    info.monsterID = -1;
    info.energyRemaining = energy;
    info.height = PLANEY + 0.6;
    info.bottom = PLANEY;
    info.width = 0.3;
}

/* a new game */

void forgetEgg(void)
{
    what = NOBODY;
}

/* a city is loaded; the little one comes in it too */

void planEgg(int city)
{
    randomState = 31 + 7 * city + mainCounter;
    dice(2);
    next = 0;
    if (what == BABY)
	setPlace(0.9, -0.6);
    else
	what = NOBODY;
    if (allowed() && (what == NOBODY) && ((city > 0) || dailyGame) && (dailyGame || (dice(3) > 0)))
	next = EARLIEST + dice(LATEST - EARLIEST);
}

int babyEnergy(void)
{
    return((what == BABY) ? (int) ceil(info.energyRemaining) : 0);
}

int eggState(void)
{
    return(what);
}

/* also for a campaign which is continued */

void giveBaby(int energy)
{
    if (energy <= 0)
	return;
    appear(BABY, (energy > BABYLIFE) ? BABYLIFE : energy);
    setPlace(0.9, -0.6);
}

void giveEgg(void)
{
    float r, a, x, z;
    int i;

    for (r = 1.8; r < 6; r += 0.4)
	for (i = 0; i < 12; i++)
	    {
	    a = (i * 5 + dice(12)) * TWOPI / 12;
	    x = r * sin(a);
	    z = r * cos(a);
	    if (!freePlace(x, z, 0.8))
		continue;
	    appear(EGG, EGGLIFE);
	    setPlace(x, z);
	    announce(T(eggfound));
#ifdef SOUND
	    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, x, 0, z);
#endif
	    return;
	    }
}

/* for the tests */

void ageEgg(int steps)
{
    age += steps;
}

/* does this vehicle attack it instead of the monster, which is at the */
/* distance d? Half of them look for an egg wherever it is              */

struct monsterInfo * eggHunted(struct tank * t, float d, float * x, float * z)
{
    float ex = px + globalxshift, ez = pz + globalzshift, rad = hypot(t->x - ex, t->z - ez);

    if ((what == NOBODY) || (t->strength > 0) || (info.energyRemaining <= 0) || (mode != PLAYMODE))
	return(NULL);
    if ((rad > d) && ((what == BABY) || (t->number % 2) || (d < 2)))
	return(NULL);
    *x = ex;
    *z = ez;
    return(&info);
}

int eggPlace(float * x, float * z)
{
    *x = px + globalxshift;
    *z = pz + globalzshift;
    return(what);
}

/* shells and explosions */

static void takeShots(void)
{
    struct projectile * p;
    float x = px + globalxshift, z = pz + globalzshift;

    for (p = projectFlight->next; p != NULL; p = p->next)
	if ((p->mine == NULL) && (p->type != PROJWATER) && (p->type != PROJSCAR) && (p->type != PROJFIRE) &&
	    (p->y < info.height) && (hypot(p->x - x, p->z - z) < 0.35))
	    {
	    info.energyRemaining -= SHOTWOUND;
	    p->y = PLANEY - 1;		/* it falls */
	    }
}

static void turnBaby(float x, float z)
{
    int change = ((int) (atan2(x, z) * RAD_TO_BIG_DEG) - angle) % 3600;

    change = (change > 1800) ? change - 3600 : (change < -1800) ? change + 3600 : change;
    angle += (change > 200) ? 200 : (change < -200) ? -200 : change;
    walks = (abs(change) < 450);
}

static void moveBaby(void)
{
    struct tank * tank, * prey = NULL;
    struct tree * tree, * house = NULL;
    float x = px + globalxshift, z = pz + globalzshift, d = hypot(x, z), best = SEES, r, gx = 0, gz = 0, stop = 1.1;

    /* it does not follow what it cannot see */
    if (d > 2 * LEASH)
	{
	setPlace(0.9, -0.6);
	return;
	}

    if (d < LEASH)
	{
	for (tank = tanklist->next; tank != NULL; tank = tank->next)
	    if ((tank->y < PLANEY + 2) && (tank->damage > 0) && ((r = hypot(tank->x - x, tank->z - z)) < best))
		{
		best = r;
		prey = tank;
		}
	best = 2;
	for (tree = treelist->next; (tree != NULL) && (prey == NULL); tree = tree->next)
	    if ((tree->type == 1) && tree->intact && !isBridge(tree) && !isShielded(tree) &&
		((r = hypot(tree->x - x, tree->z - z)) < best))
		{
		best = r;
		house = tree;
		}
	}
    if (prey != NULL)
	{
	gx = prey->x;
	gz = prey->z;
	stop = BITES;
	}
    else if (house != NULL)
	{
	gx = house->x;
	gz = house->z;
	stop = 0.8;
	}

    r = hypot(gx - x, gz - z);
    walks = 0;
    if ((r > stop) || (prey != NULL) || (house != NULL))
	turnBaby(gx - x, gz - z);
    if (walks && (r > stop))
	{
	px += BABYSPEED * sin(angle * BIG_DEG_TO_RAD);
	pz += BABYSPEED * cos(angle * BIG_DEG_TO_RAD);
	return;
	}

    if (rest > 0)
	rest -= 1;
    if ((rest > 0) || (r > stop + 0.1) || ((prey == NULL) && (house == NULL)))
	return;
    rest = REST;
    addBoom(gx, (prey != NULL) ? prey->y : PLANEY + 0.3, gz, &Googelon);
    if (prey != NULL)
	hitTank(prey, 2, &Googelon);
    else
	hitTree(house, &Googelon, 1);
#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, x, 0, z);
#endif
}

void updateEgg(void)
{
    if (!allowed())
	{
	what = NOBODY;
	return;
	}
    if ((next > 0) && (levelStartCount == 0) && (--next == 0) && (what == NOBODY) && (buildingsToDestroy > 0))
	giveEgg();
    if (what == NOBODY)
	return;

    oldx = px;
    oldz = pz;
    oldAngle = angle;
    age += 1;
    takeShots();

    if (info.energyRemaining <= 0)
	{
	announce((what == EGG) ? T(egglost) : T(babylost));
	smokeTank(px + globalxshift, PLANEY + 0.3, pz + globalzshift, 0);
	what = NOBODY;
	return;
	}
    if (what == BABY)
	{
	info.energyRemaining += HEAL;
	if (info.energyRemaining > BABYLIFE)
	    info.energyRemaining = BABYLIFE;
	moveBaby();
	}
    else if (age >= HATCHTIME)
	{
	appear(BABY, BABYLIFE);
	announce(T(eggborn));
	achieve(ACHBABY);
#ifdef SOUND
	doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, px + globalxshift, 0, pz + globalzshift);
#endif
	}
}

/* what is written on the screen, or NULL */

char * eggText(void)
{
    static char line[60];
    int left = (HATCHTIME - age) / 25;

    if (what == EGG)
	snprintf(line, sizeof(line), "%s %d:%02d  %d%%", T(egg), left / 60, left % 60, (int) (100 * info.energyRemaining / EGGLIFE));
    else if (what == BABY)
	snprintf(line, sizeof(line), "%s %d%%", T(baby), (int) (100 * info.energyRemaining / BABYLIFE));
    else
	return(NULL);
    return(line);
}

static void drawShell(void)
{
    static const float pale[3] = {0.95, 0.9, 0.75}, spot[3] = {0.35, 0.6, 0.4};
    float a, y0, y1, r0, r1, light;
    int i, j;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_FLAT);
    for (j = 0; j < 7; j++)
	{
	y0 = j * PI / 7;
	y1 = (j + 1) * PI / 7;
	r0 = 0.24 * sin(y0) * (1 - 0.12 * cos(y0));
	r1 = 0.24 * sin(y1) * (1 - 0.12 * cos(y1));
	glBegin(GL_QUAD_STRIP);
	for (i = 0; i <= 12; i++)
	    {
	    const float * c = ((i * 5 + j * 3) % 7 < 2) ? spot : pale;

	    a = i * TWOPI / 12;
	    light = 0.75 + 0.25 * sin(a + 0.8);
	    glColor3f(c[0] * light, c[1] * light, c[2] * light);
	    glVertex3f(r0 * sin(a), 0.32 + 0.32 * cos(y0), r0 * cos(a));
	    glVertex3f(r1 * sin(a), 0.32 + 0.32 * cos(y1), r1 * cos(a));
	    }
	glEnd();
	}
    glPopAttrib();
}

void drawEgg(float still)
{
    static float straw[4] = {0.75, 0.6, 0.25, 1};
    struct monsterInfo m;
    float x = oldx + (px - oldx) * still + globalxshift + scrollX, z = oldz + (pz - oldz) * still + globalzshift + scrollZ, size;
    int i;

    if ((what == NOBODY) || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	return;

    glPushMatrix();
    glTranslatef(x, PLANEY, z);
    if (what == EGG)
	{
	for (i = 0; i < 8; i++)
	    makercube(0.27 * sin(i * TWOPI / 8), 0.04, 0.27 * cos(i * TWOPI / 8), 0.1, 0.04, 0.1, straw);
	/* it moves when it is about to hatch */
	if (HATCHTIME - age < 200)
	    glRotatef(8 * sin((mainCounter + still) * 0.7), 0, 0, 1);
	drawShell();
	}
    else
	{
	m = Googelon;
	m.energyRemaining = MAXLIFE;
	m.monsterIsDead = m.deadCount = m.timeDead = m.beamOn = m.human = 0;
	m.hill = m.oldHill = m.dig = m.oldDig = 0;
	m.headHorzRotate = oldAngle + (angle - oldAngle) * still;
	m.headVertRotate = 0;
	m.monsterMoving = walks;
	m.moveCount = walks ? mainCounter * 2 : 0;
	size = 0.38 + 0.12 * ((age > 3000) ? 1 : age / 3000.0);
	glScalef(size, size, size);
	glTranslatef(0, -PLANEY, 0);
	drawAMonster(0, m, 0, 1, OMNISCIENTVIEW);
	}
    glPopMatrix();
}
