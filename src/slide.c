/*
 * slide.c
 * A strike on a hill sends its rocks, or its snow, rolling on what is below
 */

#include "game.h"
#include "language.h"

#define MAXROCKS    24
#define NUMROCKS    8	    /* by slide */
#define SLIDEREACH  1.5	    /* between the monster and the middle of the slope */
#define SLIDEREST   250	    /* steps before the next one */
#define ROCKSPEED   0.11
#define ROCKTIME    50
#define ROCKHIT	    0.4
#define FAN	    0.7	    /* on each side */
#define ROCKFORCE   3
#define BURIED	    120	    /* steps under the snow */

static struct
    {
    float x, z, xv, zv;	    /* relative to the ground */
    int left, snow;
    struct monsterInfo * from;
    } rocks[MAXROCKS];

static int rest;
static float white[] = {0.95, 0.96, 1, 1}, whiteShade[] = {0.78, 0.82, 0.92, 1};
static float stone[] = {0.45, 0.42, 0.38, 1}, stoneShade[] = {0.32, 0.3, 0.27, 1};

void resetSlides(void)
{
    memset(rocks, 0, sizeof(rocks));
    rest = 0;
}

int rocksRolling(void)
{
    int i, count = 0;

    for (i = 0; i < MAXROCKS; i++)
	count += rocks[i].left > 0;
    return(count);
}

/* the monster m, which is in x, z, has just struck: from the top, the slide
   goes where it looks; from below, it falls on the other side */

void startSlide(struct monsterInfo * m, float x, float z)
{
    struct tree * t, * hill = NULL;
    float d, best = SLIDEREACH, angle = m->headHorzRotate * BIG_DEG_TO_RAD;
    int i, n = 0;

    if ((rest > 0) || ((m == &Googelon) && climbing()))
	return;
    for (t = treelist->next; t != NULL; t = t->next)
	if (isHill(t) && ((d = hypot(t->x - x, t->z - z)) < best))
	    {
	    best = d;
	    hill = t;
	    }
    if (hill == NULL)
	return;
    if ((m->hill < 0.15) && (best > 0.1))
	angle = atan2(hill->x - x, hill->z - z);

    for (i = 0; (i < MAXROCKS) && (n < NUMROCKS); i++)
	if (rocks[i].left == 0)
	    {
	    d = angle + FAN * (2.0 * n / (NUMROCKS - 1) - 1);
	    rocks[i].x = hill->x + 0.3 * sin(d) - globalxshift;
	    rocks[i].z = hill->z + 0.3 * cos(d) - globalzshift;
	    rocks[i].xv = ROCKSPEED * (0.8 + 0.1 * (n % 3)) * sin(d);
	    rocks[i].zv = ROCKSPEED * (0.8 + 0.1 * (n % 3)) * cos(d);
	    rocks[i].left = ROCKTIME;
	    rocks[i].snow = (currentSky() == SKYSNOW);
	    rocks[i].from = m;
	    n += 1;
	    }
    rest = SLIDEREST;
    throwDown(hill->x, hill->z, m);
    if (m == &Googelon)
	announce((currentSky() == SKYSNOW) ? T(avalanche) : T(rockslide));
    shakeGround(hill->x, hill->z, 1);
    for (i = 0; i < 6; i++)
	smokeFeet(hill->x + 0.5 * sin(i), hill->z + 0.5 * cos(i));
#ifdef SOUND
    doSoundAt(getFreeSource(), HEAVYSTEP, AL_FALSE, hill->x, 0, hill->z);
#endif
}

/* one step */

void updateSlides(void)
{
    struct tree * b;
    struct tank * t;
    struct targetInfo * r;
    float x, z;
    int i;

    if (rest > 0)
	rest -= 1;
    for (i = 0; i < MAXROCKS; i++)
	{
	if (rocks[i].left == 0)
	    continue;
	rocks[i].left -= 1;
	rocks[i].x += rocks[i].xv;
	rocks[i].z += rocks[i].zv;
	x = rocks[i].x + globalxshift;
	z = rocks[i].z + globalzshift;
	if (rocks[i].left % 6 == i % 6)
	    smokeFeet(x, z);

	/* a building stops it, a vehicle or a tree does not */
	for (b = treelist->next; b != NULL; b = b->next)
	    if ((b->type <= 1) && b->intact && (b->treeshape != 33) && !isBridge(b) && (hypot(b->x - x, b->z - z) < ROCKHIT))
		{
		hitTree(b, rocks[i].from, 1);
		if (b->type == 1)
		    rocks[i].left = 0;
		}
	for (t = tanklist->next; t != NULL; t = t->next)
	    if ((t->damage > 0) && (t->y < PLANEY + 0.6) && (hypot(t->x - x, t->z - z) < ROCKHIT))
		{
		if (rocks[i].snow && (t->strength == 0) && (t->dazed < BURIED))
		    t->dazed = BURIED;
		hitTank(t, ROCKFORCE, rocks[i].from);
		if (t->strength > 0)
		    rocks[i].left = 0;
		}
	for (r = targets->next; r != NULL; r = r->next)
	    if ((rocks[i].left > 0) && (&r->monster != rocks[i].from) && !r->monster.monsterIsDead && !friends(rocks[i].from, &r->monster) &&
		!isHidden(&r->monster) && (r->monster.bottom < PLANEY + 0.6) && (hypot(r->x - x, r->z - z) < ROCKHIT))
		{
		hurtRival(r, ROCKFORCE, rocks[i].from);
		rocks[i].left = 0;
		}
	if ((rocks[i].left > 0) && (rocks[i].from != &Googelon) && !friends(rocks[i].from, &Googelon) && !Googelon.monsterIsDead &&
	    !isHidden(&Googelon) && (Googelon.bottom < PLANEY + 0.6) && (hypot(x, z) < ROCKHIT))
	    {
	    Googelon.energyRemaining -= ROCKFORCE;
	    rocks[i].left = 0;
	    }
	}
}

void drawSlides(float still)
{
    float x, z, s, high, * a, * b;
    int i, age;

    for (i = 0; i < MAXROCKS; i++)
	{
	if (rocks[i].left == 0)
	    continue;
	x = rocks[i].x + rocks[i].xv * (still - 1) + globalxshift + scrollX;
	z = rocks[i].z + rocks[i].zv * (still - 1) + globalzshift + scrollZ;
	if ((fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;
	age = ROCKTIME - rocks[i].left;
	/* it comes down the slope first, and sinks at the end */
	high = 0.5 - (age + still) * ROCKSPEED;
	s = (0.11 + 0.03 * (i % 3)) * ((rocks[i].snow) ? 1.3 : 1);
	if (rocks[i].left < 8)
	    s *= rocks[i].left / 8.0;
	a = rocks[i].snow ? white : stone;
	b = rocks[i].snow ? whiteShade : stoneShade;
	glPushMatrix();
	glTranslatef(x, PLANEY + s + ((high > 0) ? high : 0), z);
	glRotatef(atan2(rocks[i].xv, rocks[i].zv) * 180 / PI, 0, 1, 0);
	glRotatef((age + still) * 25, 1, 0.3 * (i % 3), 0);
	makercube(0, 0, 0, s, s, s, a);
	makercube(0, 0, 0, 1.3 * s, 0.6 * s, 0.6 * s, b);
	makercube(0, 0, 0, 0.6 * s, 1.3 * s, 0.6 * s, a);
	makercube(0, 0, 0, 0.6 * s, 0.6 * s, 1.3 * s, b);
	glPopMatrix();
	}
}
