/*
 * melee.c
 * what the player's monster does with its body: striking around it
 */

#include "game.h"

#define STRIKETIME  12	    /* steps of a turn */
#define STRIKEREST  14	    /* then steps before another one */
#define STRIKEHIT   5	    /* step when it hits */
#define STRIKERANGE 1.2

static int strikeTime;	    /* steps since the start of the strike, 0 = none */

void forgetMelee(void)
{
    strikeTime = 0;
}

/* a turn on itself, tail, wings or claws forward: it costs no energy */

void startStrike(void)
{
    if ((strikeTime > 0) || Googelon.monsterIsDead)
	return;

    strikeTime = 1;
#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, 0, 0, 0);
#endif
}

static void strike(void)
{
    struct tree * tree;
    struct tank * tank;
    struct targetInfo * target;
    int i, force;

    /* the heavy ones hit harder */
    force = ((Googelon.monster == GOOGELON) || (Googelon.monster == MEKAGON)) ? 2 : 1;

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type <= 1) && (tree->treeshape != 33) && (hypot(tree->x, tree->z) < STRIKERANGE))
	    hitTree(tree, &Googelon, force);

    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if ((hypot(tank->x, tank->z) < STRIKERANGE) && (tank->y < PLANEY + 1.6))
	    hitTank(tank, 3 * force, &Googelon);

    for (target = targets->next; target != NULL; target = target->next)
	if (!target->monster.monsterIsDead && (hypot(target->x, target->z) < STRIKERANGE))
	    {
	    target->monster.energyRemaining -= 3 * force;
	    target->monster.hitByPlayer = 1;
	    for (i = 0; i < 3 * force; i++)
		addScore(MONSTER, &Googelon);
	    }
}

void updateMelee(void)
{
    if (strikeTime == 0)
	return;

    strikeTime += 1;
    if (strikeTime == STRIKEHIT)
	strike();
    if (strikeTime > STRIKETIME + STRIKEREST)
	strikeTime = 0;
}

/* how much the monster has turned on itself, in degrees; still is the */
/* part of the current step                                            */

float strikeAngle(float still)
{
    float t = strikeTime - 1 + still;

    if ((strikeTime == 0) || (t >= STRIKETIME))
	return(0);
    return(360 * t / STRIKETIME);
}

/* the trail of its tail */

void drawStrike(float still)
{
    float angle = (strikeAngle(still) + 180) * PI / 180 + Googelon.headHorzRotate * BIG_DEG_TO_RAD;
    float a;
    int i;

    if ((strikeAngle(still) == 0) || (lod < 0))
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
	glVertex3f(STRIKERANGE * sin(a), PLANEY + 0.3, STRIKERANGE * cos(a));
	glColor4f(1, 1, 0.8, 0);
	glVertex3f(0.6 * sin(a), PLANEY + 0.35, 0.6 * cos(a));
	}
    glEnd();

    glPopAttrib();
}
