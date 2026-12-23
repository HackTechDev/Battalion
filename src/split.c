/*
 * split.c
 * two players on the same screen: when they are far from each other, each
 * one has a half of the window
 */

#include "game.h"

#define APART	    8.5	    /* distance from which the screen is shared */
#define TOGETHER    7	    /* and under which it is a single one again */
#define SEENAROUND  26

/* what the current image shows: usually what is around the player */
struct tree * seenTrees = allTreesOnPlane;
int seenCount;
float eyeX, eyeZ;	    /* middle of the image, relative to the player */

static struct tree around[MAXTREESONPLANE];
static int apart;
static int leftIsSecond;    /* on the side where it was when they parted */

/* called at each step */

void updateSplit(void)
{
    struct targetInfo * t = secondPlayer();
    float d, a = 0.1 * yrot * DEG_TO_RAD;

    if ((t == NULL) || !twoHumans() || (mode != PLAYMODE) || arenaGame || Googelon.monsterIsDead || t->monster.monsterIsDead)
	{
	apart = 0;
	return;
	}
    d = hypot(t->x, t->z);
    if (!apart && (d > APART))
	{
	apart = 1;
	leftIsSecond = (t->x * cos(a) + t->z * sin(a) < 0);
	}
    else if (apart && (d < TOGETHER))
	apart = 0;
}

int splitScreen(void)
{
    return(apart && (view == OMNISCIENTVIEW) && !mode3D && !watching() && (mode == PLAYMODE) && !onHold());
}

/* before the drawing of a half: 0 = left, 1 = right; -1 = the whole window */

void lookAt(int half)
{
    struct targetInfo * t = secondPlayer();
    int i;

    seenTrees = allTreesOnPlane;
    seenCount = numTreesOnPlane;
    eyeX = eyeZ = 0;
    if (hiding())
	hideCenter(&eyeX, &eyeZ);
    else if ((half < 0) || (t == NULL) || ((half == 0) != leftIsSecond))
	return;
    else
	{
	eyeX = t->x;
	eyeZ = t->z;
	}
    seenTrees = around;
    seenCount = 0;
    for (i = 0; (i < numTreesEverywhere) && (seenCount < MAXTREESONPLANE); i++)
	if (hypot(allTreesEverywhere[i].x - eyeX, allTreesEverywhere[i].z - eyeZ) < SEENAROUND)
	    around[seenCount++] = allTreesEverywhere[i];
}

void drawBorder(void)
{
    float half = 5.196, y = (viewW < viewH) ? half * viewH / viewW : half;

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT);
    glDisable(GL_DEPTH_TEST);
    glLineWidth(3);
    glColor3f(1, 1, 1);
    glBegin(GL_LINES);
    glVertex2f(0, -y);
    glVertex2f(0, y * 0.6);
    glEnd();
    glPopAttrib();
}
