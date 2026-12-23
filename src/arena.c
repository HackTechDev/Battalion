/*
 * arena.c
 * a fight of two monsters without any army, in the best of three rounds,
 * against a friend or the computer. The opponent is the second player of
 * duo.c; the ring is round, with a few things to hide behind
 */

#include "game.h"
#include "language.h"

#define RING	    7.0	    /* radius of the ring */
#define RESTTIME    70	    /* steps between a fall and the next round */
#define NEEDEDWINS  2
#define FOETIRED    15	    /* energy under which the computer rests */
#define FOERESTED   40

int arenaGame;

static int wins[2];
static int rounds;	    /* the current one, from 1 */
static int fallen;	    /* steps since the end of the round */
static int rests, walks, stuck, detour, side = 1;
static float lastX, lastZ;

/* in the arena, only the players of the menu who are two against each other */

int arenaDuo(void)
{
    if (touring())
	return(tourneyDuo());
    return(((players == COOPERATION) || (players == DUEL)) ? DUEL : VERSUS);
}

void startArena(void)
{
    arenaGame = ((gameMode == GAMEARENA) || (gameMode == GAMETOURNEY)) && (mode == PLAYMODE);
    wins[0] = wins[1] = fallen = 0;
    rests = walks = stuck = detour = 0;
    side = 1;
    lastX = lastZ = 0;
    rounds = 1;
}

int arenaWins(int who)
{
    return(wins[who]);
}

char * roundName(void)
{
    static char line[40];

    snprintf(line, sizeof(line), "%s %d", T(round), rounds);
    return(line);
}

/* instead of the files of a city; the first monster is at the place 0, 0 */
/* and the center is in front of it                                        */

void buildArena(void)
{
    static const struct { float x, z; int type, shape; } things[] = {
	{-3, 0, 1, 1}, {3, 0, 1, 1}, {0, 0, 1, 5}, {-4.5, 3, 1, 0}, {4.5, 3, 1, 0}, {-4.5, -3, 1, 0}, {4.5, -3, 1, 0},
	{-1.8, 2.6, 0, 0}, {1.8, 2.6, 0, 1}, {-1.8, -2.6, 0, 1}, {1.8, -2.6, 0, 0}};
    unsigned int i;

    roadSystem = (struct road *) calloc(1, sizeof(struct road));
    if (roadSystem != NULL)
	roadSystem[0].type = NULLROAD;
    for (i = 0; i < sizeof(things) / sizeof(things[0]); i++)
	addScenery(things[i].x, things[i].z + ARENAHALF, things[i].type, things[i].shape);
}

/* nobody leaves the ring */

static void keepInside(void)
{
    struct targetInfo * t = secondPlayer();
    float x = -globalxshift, z = -globalzshift - ARENAHALF, d;

    d = hypot(x, z);
    if (d > RING)
	scrollWorld(x * (RING / d - 1), z * (RING / d - 1));
    if (t == NULL)
	return;
    x = t->x - globalxshift;
    z = t->z - globalzshift - ARENAHALF;
    d = hypot(x, z);
    if (d > RING)
	{
	t->x += x * (RING / d - 1);
	t->z += z * (RING / d - 1);
	}
}

static void nextRound(void)
{
    int score = Googelon.monsterScore;

    rounds += 1;
    keycontrol = 0;
    Googelon = resetMonsterParameters(Googelon);
    Googelon.human = 1;
    Googelon.monsterScore = score;
    rests = stuck = detour = 0;
    resetPowers();
    resetSecond();
    resetPlants();
    resetKraken();
    resetHydrax();
    resetKongar();
    resetMorphax();
    resetMedusar();
    resetGranitor();
    loadLevel(currentLevel);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
#endif
}

/* one step, after everything has moved */

void updateArena(void)
{
    struct targetInfo * t = secondPlayer();
    int lost, beaten, needed = touring() ? tourneyWins() : NEEDEDWINS;

    if (!arenaGame || (mode != PLAYMODE) || victory)
	return;

    keepInside();
    lost = Googelon.monsterIsDead;
    beaten = (t == NULL) || t->monster.monsterIsDead;
    if (!lost && !beaten)
	return;

    /* the first which falls has lost, even if the other one falls later */
    if (fallen == 0)
	wins[lost ? 1 : 0] += 1;
    if (++fallen < RESTTIME)
	return;
    fallen = 0;

    if ((wins[0] < needed) && (wins[1] < needed))
	{
	nextRound();
	return;
	}
    if (tourneyGoesOn((wins[0] > wins[1]) ? 1 : 2))
	{
	wins[0] = wins[1] = rounds = 0;
	duoGame = tourneyDuo();
	nextRound();
	return;
	}
    winner = (wins[0] > wins[1]) ? 1 : 2;
    victory = 1;
    mode = DEMOMODE;
    view = OMNISCIENTVIEW;
    Googelon.beamOn = 0;
}

/* the computer drives the opponent                                 */

void driveFoe(struct targetInfo * t)
{
    static const float ranges[NUMMONSTERS] = {
	[GOOGELON] = 3.6, [VAPOUR] = 1.5, [TECHS] = 5, [FLUTTER] = 3.6, [MEKAGON] = 3.6, [ARACHNA] = 3.6, [VERMIS] = 3, [FLORAX] = 2.3, [KRAKEN] = 2, [HYDRAX] = 3, [KONGAR] = 1.9, [MORPHAX] = 1.6, [MEDUSAR] = 1.8, [GRANITOR] = 1.7};
    struct monsterInfo * m = &t->monster;
    float d = hypot(t->x, t->z), range = ranges[m->monster], x = t->x - globalxshift, z = t->z - globalzshift, aim;
    int change, contact = (m->monster == VAPOUR);

    m->monsterGo = m->monsterBack = m->beamOn = 0;
    if (paused || m->monsterIsDead || (mode != PLAYMODE) || (levelStartCount > 0))
	return;

    if (m->energyRemaining < FOETIRED)
	rests = 1;
    else if (m->energyRemaining > FOERESTED)
	rests = 0;

    /* it goes round what stops it, or destroys it */
    stuck = !walks ? 0 : (hypot(x - lastX, z - lastZ) < 0.01) ? stuck + 1 : 0;
    lastX = x;
    lastZ = z;
    if (detour > 0)
	{
	detour -= 1;
	change = turnTowards(m, side * t->z - 0.2 * t->x, -side * t->x - 0.2 * t->z);
	m->monsterGo = (abs(change) < 300);
	/* nor this way */
	if (stuck > 25)
	    {
	    side = -side;
	    stuck = 0;
	    }
	return;
	}

    /* it sees neither what is under the ground nor in the water */
    if (isHidden(&Googelon) && !contact)
	return;

    change = turnTowards(m, -t->x, -t->z);
    aim = asin((d > 1) ? 0.7 / d : 0.7) * RAD_TO_BIG_DEG;
    /* it breaks what is in its way */
    m->headVertRotate = (stuck > 5) ? 400 : aim;

    if (rests && (d < 5))
	{
	/* it goes away to get its energy back */
	m->monsterBack = (mainCounter % 60) < 30;
	}
    else
	m->monsterGo = (abs(change) < 300) && (d > (contact ? 0.2 : 0.7 * range));

    walks = m->monsterGo;
    if (walks && (stuck > 25))
	{
	detour = 60;
	stuck = 0;
	}

    /* it does not always fire: the player can come nearer */
    if (!rests && (abs(change) < 120) && (d < range) && ((mainCounter % 90) < 30 + 15 * difficulty))
	m->beamOn = 1;
    if (stuck > 5)
	m->beamOn = !rests;
    if (d < 1.1)
	startStrike(1);
}

/* the wall, with torches                                           */

void drawArena(void)
{
    static const float dark[3] = {0.42, 0.35, 0.28}, light[3] = {0.62, 0.53, 0.42};
    static float post[4] = {0.35, 0.25, 0.18, 1}, flame[4] = {1, 0.6, 0.1, 1};
    float a, x, z, cx, cz, r = RING + 0.7;
    int i;

    if (!arenaGame)
	return;
    cx = globalxshift + scrollX;
    cz = globalzshift + scrollZ + ARENAHALF;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_FLAT);
    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= 48; i++)
	{
	a = i * TWOPI / 48;
	glColor3fv((i % 2) ? dark : light);
	glVertex3f(cx + r * sin(a), PLANEY, cz + r * cos(a));
	glVertex3f(cx + r * sin(a), PLANEY + 0.4, cz + r * cos(a));
	}
    glEnd();
    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= 48; i++)
	{
	a = i * TWOPI / 48;
	glColor3fv((i % 2) ? light : dark);
	glVertex3f(cx + r * sin(a), PLANEY + 0.4, cz + r * cos(a));
	glVertex3f(cx + (r + 0.35) * sin(a), PLANEY + 0.4, cz + (r + 0.35) * cos(a));
	}
    glEnd();
    glPopAttrib();

    for (i = 0; i < 12; i++)
	{
	a = i * TWOPI / 12;
	x = cx + (r + 0.17) * sin(a);
	z = cz + (r + 0.17) * cos(a);
	makercube(x, PLANEY + 0.7, z, 0.06, 0.35, 0.06, post);
	makercube(x, PLANEY + 1.12 + 0.03 * sin(mainCounter * 0.7 + i), z, 0.07, 0.1, 0.07, flame);
	}
}
