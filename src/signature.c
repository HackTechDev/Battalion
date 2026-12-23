/*
 * signature.c
 * strike, grab and fire, quickly and in the right order: each monster has
 * its own sequence of three keys, and its own blow at the end
 */

#include "game.h"
#include "language.h"

#define BETWEEN	    22	    /* steps at most between two keys */
#define RESTTIME    200	    /* before another blow */
#define COST	    6	    /* energy */
#define SHOWTIME    12

enum shape { AROUND, AHEAD, LINE };
enum effect { NONE, HEALS, DAZES, PULLS };

/* the order of the monsters is the one of battalion.h */
static const struct
    {
    int moves[3];
    int shape, effect;
    float reach, wide;	    /* of the angle, or of the line */
    int force;
    float color[3];
    } blows[NUMMONSTERS] = {
    [GOOGELON] = {{MOVESTRIKE, MOVESTRIKE, MOVEFIRE}, AHEAD, NONE, 3.5, 0.7, 4, {1, 0.6, 0.1}},
    [VAPOUR] = {{MOVESTRIKE, MOVEFIRE, MOVEFIRE}, AROUND, HEALS, 2.6, 0, 2, {1, 0.35, 0.1}},
    [TECHS] = {{MOVEFIRE, MOVESTRIKE, MOVEFIRE}, LINE, NONE, 8, 0.5, 3, {1, 1, 0.3}},
    [FLUTTER] = {{MOVEFIRE, MOVEFIRE, MOVESTRIKE}, AHEAD, DAZES, 4.5, 1.0, 2, {0.8, 0.9, 1}},
    [MEKAGON] = {{MOVESTRIKE, MOVEFIRE, MOVESTRIKE}, LINE, NONE, 6, 0.7, 5, {0.4, 0.8, 1}},
    [ARACHNA] = {{MOVESTRIKE, MOVEGRAB, MOVEFIRE}, AROUND, DAZES, 5, 0, 1, {0.9, 0.9, 1}},
    [VERMIS] = {{MOVEFIRE, MOVESTRIKE, MOVESTRIKE}, AHEAD, HEALS, 2.2, 1.0, 5, {0.8, 0.6, 0.3}},
    [FLORAX] = {{MOVEGRAB, MOVEFIRE, MOVESTRIKE}, AROUND, HEALS, 3, 0, 2, {0.4, 1, 0.3}},
    [KRAKEN] = {{MOVEGRAB, MOVESTRIKE, MOVEFIRE}, AROUND, PULLS, 5, 0, 1, {0.2, 0.6, 1}},
    [HYDRAX] = {{MOVEFIRE, MOVEGRAB, MOVESTRIKE}, LINE, DAZES, 7, 1.1, 3, {1, 0.9, 0.3}},
    [KONGAR] = {{MOVESTRIKE, MOVESTRIKE, MOVEGRAB}, AHEAD, NONE, 3, 1.1, 5, {1, 0.75, 0.4}},
    [MORPHAX] = {{MOVEFIRE, MOVEFIRE, MOVEGRAB}, AROUND, DAZES, 4.5, 0, 1, {1, 0.9, 0.5}},
    [MEDUSAR] = {{MOVEGRAB, MOVEFIRE, MOVEFIRE}, AROUND, DAZES, 5, 0, 2, {0.7, 0.8, 1}},
    [GRANITOR] = {{MOVESTRIKE, MOVEFIRE, MOVEGRAB}, LINE, NONE, 6, 0.9, 5, {0.8, 0.7, 0.5}}};

static int last[3], since;  /* the last keys, and the steps since the last one */
static int rest, fired, made;
static float heading;	    /* of the last blow */

void resetSignature(void)
{
    last[0] = last[1] = last[2] = -1;
    since = rest = fired = made = 0;
}

int signaturesMade(void)
{
    return(made);
}

/* the sequence of the player's monster, and how many of its keys are right */

int signatureMove(int i)
{
    return(blows[Googelon.monster].moves[i]);
}

int signatureProgress(void)
{
    const int * moves = blows[Googelon.monster].moves;

    if (since > BETWEEN)
	return(0);
    if ((last[1] == moves[0]) && (last[2] == moves[1]))
	return(2);
    return(last[2] == moves[0]);
}

static int touched(float x, float z)
{
    float d = hypot(x, z), a, reach = blows[Googelon.monster].reach, wide = blows[Googelon.monster].wide;

    if (d > reach)
	return(0);
    if ((blows[Googelon.monster].shape == AROUND) || (d < 0.6))
	return(1);
    a = fmod(atan2(x, z) - heading, TWOPI);
    if (a > PI)
	a -= TWOPI;
    if (a < -PI)
	a += TWOPI;
    if (blows[Googelon.monster].shape == AHEAD)
	return(fabs(a) < wide);
    return((fabs(a) < PI / 2) && (fabs(d * sin(a)) < wide));
}

static void blow(void)
{
    const int force = blows[Googelon.monster].force, effect = blows[Googelon.monster].effect;
    struct tree * tree;
    struct tank * tank;
    struct targetInfo * t;
    float d;
    int i, hits = 0;

    rest = RESTTIME;
    made += 1;
    heading = Googelon.headHorzRotate * BIG_DEG_TO_RAD;
    Googelon.energyRemaining -= COST;
    announce(texts[TEXT_blow1 + Googelon.monster][language]);

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type <= 1) && (tree->treeshape != 33) && !isBridge(tree) && tree->intact && touched(tree->x, tree->z))
	    {
	    hitTree(tree, &Googelon, force);
	    hits += tree->type;
	    }
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	{
	if ((tank->damage <= 0) || !touched(tank->x, tank->z))
	    continue;
	hits += 1;
	d = hypot(tank->x, tank->z);
	if ((effect == PULLS) && (tank->strength == 0) && (d > 1))
	    {
	    tank->x *= 1 / d;
	    tank->z *= 1 / d;
	    }
	if (((effect == PULLS) || (effect == DAZES)) && (tank->strength == 0))
	    tank->dazed = 90;
	if (force > 1)
	    hitTank(tank, 4 * force, &Googelon);
	}
    for (t = targets->next; t != NULL; t = t->next)
	if (!t->monster.monsterIsDead && !friends(&Googelon, &t->monster) && !isHidden(&t->monster) && touched(t->x, t->z))
	    {
	    t->monster.energyRemaining -= 4 * force;
	    t->monster.hitByPlayer = 1;
	    for (i = 0; i < 4 * force; i++)
		addScore(MONSTER, &Googelon);
	    hits += 1;
	    }
    if (effect == HEALS)
	{
	Googelon.energyRemaining += (hits > 8) ? 24 : 3 * hits;
	if (Googelon.energyRemaining > maxEnergy())
	    Googelon.energyRemaining = maxEnergy();
	}
    addShake(0, 0, 0.6);
#ifdef SOUND
    doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, 0, 0, 0);
#endif
}

/* a key of the player */

void noteMove(int move)
{
    int i;

    if ((mode != PLAYMODE) || defendGame || Googelon.monsterIsDead)
	return;
    if (since > BETWEEN)
	last[1] = last[2] = -1;
    last[0] = last[1];
    last[1] = last[2];
    last[2] = move;
    since = 0;
    for (i = 0; i < 3; i++)
	if (last[i] != blows[Googelon.monster].moves[i])
	    return;
    last[2] = -1;
    if ((rest == 0) && (Googelon.energyRemaining > 2 * COST) && !climbing() && !isHidden(&Googelon) && !clashing())
	blow();
}

/* one step */

void updateSignature(void)
{
    int fire = (keycontrol & KEY_FIRE) != 0;

    since += 1;
    if (rest > 0)
	rest -= 1;
    if (fire && !fired)
	noteMove(MOVEFIRE);
    fired = fire;
}

/* what the blow sweeps, for a moment */

void drawSignature(float still)
{
    const float * c = blows[Googelon.monster].color;
    float age = (RESTTIME - rest + still) / SHOWTIME, r, a, from, to, y = PLANEY + 0.35 + footOf(&Googelon);
    int i;

    if ((rest == 0) || (age >= 1) || (age < 0))
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glEnable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);
    r = blows[Googelon.monster].reach * (0.3 + 0.7 * age);
    glBegin(GL_QUAD_STRIP);
    if (blows[Googelon.monster].shape == LINE)
	for (i = 0; i <= 1; i++)
	    {
	    a = (i ? 1 : -1) * blows[Googelon.monster].wide;
	    glColor4f(c[0], c[1], c[2], 0.15 * (1 - age));
	    glVertex3f(a * cos(heading), y, -a * sin(heading));
	    glColor4f(c[0], c[1], c[2], 0.85 * (1 - age));
	    glVertex3f(a * cos(heading) + r * sin(heading), y, -a * sin(heading) + r * cos(heading));
	    }
    else
	{
	from = (blows[Googelon.monster].shape == AROUND) ? -PI : -blows[Googelon.monster].wide;
	to = -from;
	for (i = 0; i <= 28; i++)
	    {
	    a = heading + from + (to - from) * i / 28;
	    glColor4f(c[0], c[1], c[2], 0);
	    glVertex3f(0.45 * r * sin(a), y, 0.45 * r * cos(a));
	    glColor4f(c[0], c[1], c[2], 0.85 * (1 - age));
	    glVertex3f(r * sin(a), y, r * cos(a));
	    }
	}
    glEnd();
    glPopAttrib();
}
