/*
 * topple.c
 * a tall building does not vanish: it falls away from what has hit it, and
 * crushes what is there
 */

#include "game.h"

#define TOPPLES	    12
#define FIRSTTILT   0.02    /* radians */
#define GROWTH	    1.17    /* of its speed at each step */
#define LYING	    1.45    /* it is on the ground */
#define RESTTIME    20	    /* and stays there for a while */
#define WIDTH	    0.55
#define CRUSH	    12	    /* energy taken from the vehicles and the monsters */
#define CRUSHPLAYER 6

static struct
    {
    float x, z, angle;	    /* relative to the ground */
    float tilt, before, speed, length;
    int shape, floors, number, rest, mine;
    int used;
    } topples[TOPPLES];

static int chain;	    /* the building was hit by another one */
static float chainAngle;

void resetTopples(void)
{
    memset(topples, 0, sizeof(topples));
}

int toppleCount(void)
{
    int i, n = 0;

    for (i = 0; i < TOPPLES; i++)
	n += topples[i].used;
    return(n);
}

/* m has destroyed it, or nobody */

void topple(struct tree * t, struct monsterInfo * m)
{
    struct targetInfo * target;
    float x = 0, z = 0;
    int i;

    if ((t->type != 1) || (tallHeight(t) == 0))
	return;
    for (i = 0; (i < TOPPLES) && topples[i].used; i++)
	;
    if (i == TOPPLES)
	return;

    topples[i].used = 1;
    topples[i].shape = t->treeshape;
    topples[i].number = t->number;
    topples[i].floors = t->floors;
    topples[i].x = t->x - globalxshift;
    topples[i].z = t->z - globalzshift;
    topples[i].tilt = topples[i].before = 0;
    topples[i].speed = FIRSTTILT;
    topples[i].length = tallHeight(t) + 0.2;
    topples[i].rest = RESTTIME;
    topples[i].mine = (m == &Googelon);
    for (target = targets->next; target != NULL; target = target->next)
	if (&target->monster == m)
	    {
	    x = target->x;
	    z = target->z;
	    }
    if (topples[i].mine)
	slowTower(t->x, t->z);
    topples[i].angle = chain ? chainAngle : (m == NULL) ? t->number * 2.4 : atan2(t->x - x, t->z - z);
}

/* is a place under the building which lies there? */

static int under(int i, float x, float z)
{
    float dx = x - topples[i].x - globalxshift, dz = z - topples[i].z - globalzshift;
    float along = dx * sin(topples[i].angle) + dz * cos(topples[i].angle);
    float side = dx * cos(topples[i].angle) - dz * sin(topples[i].angle);

    return((along > 0.2) && (along < topples[i].length + 0.3) && (fabs(side) < WIDTH));
}

static void crash(int i)
{
    struct monsterInfo * m = topples[i].mine ? &Googelon : NULL;
    struct tree * t;
    struct tank * tank;
    struct targetInfo * target;
    float r, x, z;

    chain = 1;
    chainAngle = topples[i].angle;
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type <= 1) && (t->treeshape != 33) && under(i, t->x, t->z))
	    hitTree(t, m, 2);
    chain = 0;
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if ((tank->y < PLANEY + 0.8) && under(i, tank->x, tank->z))
	    hitTank(tank, CRUSH, m);
    for (target = targets->next; target != NULL; target = target->next)
	if (!target->monster.monsterIsDead && !isHidden(&target->monster) && under(i, target->x, target->z))
	    {
	    target->monster.energyRemaining -= woundOf(&target->monster, CRUSH);
	    if (topples[i].mine)
		target->monster.hitByPlayer = 1;
	    }
    if (!isHidden(&Googelon) && under(i, 0, 0))
	Googelon.energyRemaining -= woundOf(&Googelon, CRUSHPLAYER);

    for (r = 0.4; r < topples[i].length + 0.3; r += 0.35)
	{
	x = topples[i].x + globalxshift + r * sin(topples[i].angle);
	z = topples[i].z + globalzshift + r * cos(topples[i].angle);
	smokeTank(x, PLANEY + 0.1, z, 0);
	}
    shakeGround(topples[i].x + globalxshift, topples[i].z + globalzshift, 0.8);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, topples[i].x + globalxshift, 0, topples[i].z + globalzshift);
#endif
}

void updateTopples(void)
{
    int i;

    for (i = 0; i < TOPPLES; i++)
	{
	if (!topples[i].used)
	    continue;
	topples[i].before = topples[i].tilt;
	if (topples[i].tilt >= LYING)
	    {
	    if (--topples[i].rest <= 0)
		topples[i].used = 0;
	    continue;
	    }
	topples[i].tilt += topples[i].speed;
	topples[i].speed *= GROWTH;
	if (topples[i].tilt >= LYING)
	    {
	    topples[i].tilt = LYING;
	    crash(i);
	    }
	}
}

void drawTopples(float still)
{
    struct tree tree;
    float tilt, sink;
    int i;

    for (i = 0; i < TOPPLES; i++)
	{
	if (!topples[i].used)
	    continue;
	memset(&tree, 0, sizeof(tree));
	tree.type = 1;
	tree.treeshape = topples[i].shape;
	tree.number = topples[i].number;
	tree.floors = topples[i].floors;
	tree.intact = 1;
	tree.y = PLANEY + 0.2;
	tilt = topples[i].before + (topples[i].tilt - topples[i].before) * still;
	/* what lies on the ground goes down into its dust */
	sink = (topples[i].rest < RESTTIME) ? (RESTTIME - topples[i].rest + still) / RESTTIME * 0.7 : 0;
	glPushMatrix();
	glTranslatef(topples[i].x + globalxshift + scrollX, PLANEY - sink, topples[i].z + globalzshift + scrollZ);
	glRotatef(topples[i].angle * RAD_TO_SMALL_DEG, 0, 1, 0);
	/* around the bottom of the wall on which it falls */
	glTranslatef(0, 0, 0.2);
	glRotatef(tilt * RAD_TO_SMALL_DEG, 1, 0, 0);
	glTranslatef(0, 0, -0.2);
	glRotatef(-topples[i].angle * RAD_TO_SMALL_DEG, 0, 1, 0);
	glTranslatef(0, -PLANEY, 0);
	drawtrees(&tree, 1, mainCounter, (lod > 0) ? 0 : lod, itsChristmas, MAPVIEW);
	glPopMatrix();
	}
}
