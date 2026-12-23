/*
 * hydrax.c
 * Hydrax, a golden dragon with three heads: it takes off when it walks for
 * a while, flies over everything, and shakes the ground when it lands. Each
 * head throws its lightning at its own prey. Mekagon flies here too, with
 * the jets which a key turns on and off
 */

#include "game.h"
#include "language.h"

#define TAKEOFF	    12	    /* steps on the ground before it flies */
#define WINGSTEP    0.07    /* at each step, from 0 to 1 */
#define ABOVE	    0.4	    /* nothing stops it from here */
#define FLYHEIGHT   1.9
#define WINGSPEED   0.5	    /* faster in the air */
#define WINGENERGY  0.05    /* for each step in the air */
#define LANDRANGE   1.1
#define LANDFORCE   2

#define JETSPEED    0.4	    /* the same for Mekagon */
#define JETENERGY   0.1
#define DIVESTEP    0.2	    /* a dive goes down faster, */
#define DIVERANGE   1.8	    /* and hits harder and farther */
#define DIVEFORCE   4

#define NOFUEL	    5	    /* it comes down with less energy */

#define HEADS	    3
#define BOLTTIME    9	    /* steps between two shots */
#define BOLTREACH   3.4
#define BOLTANGLE   0.9
#define BOLTFORCE   3
#define SPINRANGE   6
#define SPINTURN    (TWOPI * 2 / 3) /* each place sees two rays go through */

#define NUMBOLTS    16
#define SHOWTIME    6	    /* steps of a bolt on the screen */

/* what is only drawn: from where to where, relative to the ground */
static struct { float x, y, z, toX, toY, toZ; int time; } bolts[NUMBOLTS];
static int nextBolt;
static float spinAngle;
static int dives[2];	    /* the player, or the second one, falls on what is under */

static int isDragon(struct monsterInfo * m)
{
    return((m->monster == HYDRAX) || isButterfly(m));	/* they fly when they walk */
}

static int canFly(struct monsterInfo * m)
{
    return(isDragon(m) || (m->monster == MEKAGON));
}

void resetHydrax(void)
{
    memset(bolts, 0, sizeof(bolts));
    nextBolt = dives[0] = dives[1] = 0;
    spinAngle = 0;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* its wings: dig is 0 on the ground and 1 in the air               */

static float smooth(float t)
{
    return(t * t * (3 - 2 * t));
}

/* height of its feet, between the previous step and this one */

float flyHeight(struct monsterInfo * m, float now)
{
    return(canFly(m) ? FLYHEIGHT * smooth(m->oldDig + (m->dig - m->oldDig) * now) : 0);
}

/* Mekagon flies on its belly: from 0, standing, to 1; drawn only */

float lyingPart(struct monsterInfo * m)
{
    return(((m->monster == MEKAGON) && !m->monsterIsDead) ? smooth(m->oldDig + (m->dig - m->oldDig) * blend) : 0);
}

int isFlying(struct monsterInfo * m)
{
    return(canFly(m) && (m->dig > ABOVE));
}

float wingSpeed(void)
{
    return(canFly(&Googelon) ? 1 + (isDragon(&Googelon) ? WINGSPEED : JETSPEED) * Googelon.dig : 1);
}

/* the key of the jets: up, then down; who is 1 for the second player */

void flyKey(int who)
{
    struct targetInfo * second = secondPlayer();
    struct monsterInfo * m = &Googelon;

    recordCall(CALLFLY, who, 0, 0);
    if (who == 1)
	{
	if (second == NULL)
	    return;
	m = &second->monster;
	}
    if ((mode != PLAYMODE) || m->monsterIsDead || (!who && (climbing() || clashing())))
	return;
    if (m->monster == KONGAR)
	{
	gloveKey(m);
	return;
	}
    if (m->monster != MEKAGON)
	{
	/* the dragon needs no key */
	if (!isDragon(m))
	    announce(T(nojets));
	return;
	}
    if (!m->burst && (m->energyRemaining <= NOFUEL))
	return;
    m->burst = !m->burst;
#ifdef SOUND
    doSoundAt(getFreeSource(), HELOROCKET, AL_FALSE, 0, 0, 0);
#endif
}

/* the key which strikes, in the air */

void startDive(int who)
{
    struct monsterInfo * m = who ? &secondPlayer()->monster : &Googelon;

    if (!isFlying(m) || overWater(who ? secondPlayer()->x : 0, who ? secondPlayer()->z : 0))
	return;
    dives[who] = 1;
    if (who == 0)
	golfStroke(1);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + m->monster, AL_FALSE, 0, 0, 0);
#endif
}

static int * diveOf(struct monsterInfo * m)
{
    static int none;

    none = 0;
    return((m == &Googelon) ? &dives[0] : m->human ? &dives[1] : &none);
}

static void land(struct monsterInfo * m, float x, float z)
{
    float range = *diveOf(m) ? DIVERANGE : LANDRANGE;
    struct tree * tree;
    struct tank * t;
    int i;

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type <= 1) && (tree->treeshape != 33) && !isBridge(tree) && (hypot(tree->x - x, tree->z - z) < range))
	    hitTree(tree, m, *diveOf(m) ? DIVEFORCE : LANDFORCE);
    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->y < PLANEY + 0.9) && (hypot(t->x - x, t->z - z) < range))
	    hitTank(t, *diveOf(m) ? 15 : 6, m);
    if (*diveOf(m))
	addCrater(x, z, 0.8);
    for (i = 0; i < 6; i++)
	addProjectile(x + randy(0.3), PLANEY + 0.1, z + randy(0.3), PROJSCAR,
		      randy(0.03), 0.04 + randy(0.02), randy(0.03), 0, NULL);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, x, 0, z);
#endif
}

static void flyOne(struct monsterInfo * m, float x, float z)
{
    float before, up;
    int on, dives;

    if (!canFly(m))
	return;

    if (m->vine > 0)
	m->vine -= 1;
    before = flyHeight(m, 1);
    m->oldDig = m->dig;
    if (isDragon(m))
	{
	on = !m->monsterIsDead && (m->monsterGo || m->monsterBack);
	if (on && (m->burst < TAKEOFF))
	    m->burst += 1;
	/* it does not land on the water */
	if (!on && !m->monsterIsDead && (m->dig > 0) && overWater(x, z))
	    on = 1;
	}
    else
	{
	if (m->monsterIsDead || (m->energyRemaining <= NOFUEL))
	    m->burst = 0;
	on = m->burst;
	}
    dives = *diveOf(m) && !m->monsterIsDead;
    if (dives)
	on = 0;

    if (on)
	{
	if (!isDragon(m) || (m->burst >= TAKEOFF) || (m->dig > 0))
	    m->dig = (m->dig + WINGSTEP > 1) ? 1 : m->dig + WINGSTEP;
	}
    else
	{
	m->dig = (m->dig - (dives ? DIVESTEP : WINGSTEP) < 0) ? 0 : m->dig - (dives ? DIVESTEP : WINGSTEP);
	if (m->dig == 0)
	    {
	    if ((m->oldDig > 0) && !m->monsterIsDead && !overWater(x, z))
		land(m, x, z);
	    m->burst = 0;
	    *diveOf(m) = 0;
	    }
	}
    if (m->dig > 0)
	m->energyRemaining -= isDragon(m) ? WINGENERGY : JETENERGY;

    /* what touches it depends on its height */
    up = flyHeight(m, 1) - before;
    m->height += up;
    m->bottom += up;
}

/* one step */

void updateHydrax(void)
{
    struct targetInfo * r;
    int i;

    for (i = 0; i < NUMBOLTS; i++)
	if (bolts[i].time > 0)
	    bolts[i].time -= 1;
    flyOne(&Googelon, 0, 0);
    for (r = targets->next; r != NULL; r = r->next)
	flyOne(&r->monster, r->x, r->z);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* its lightning                                                    */

static void addBolt(float x, float y, float z, float toX, float toY, float toZ)
{
    bolts[nextBolt].x = x - globalxshift;
    bolts[nextBolt].y = y;
    bolts[nextBolt].z = z - globalzshift;
    bolts[nextBolt].toX = toX - globalxshift;
    bolts[nextBolt].toY = toY;
    bolts[nextBolt].toZ = toZ - globalzshift;
    bolts[nextBolt].time = SHOWTIME;
    nextBolt = (nextBolt + 1) % NUMBOLTS;
}

int boltsOut(void)
{
    int i, count = 0;

    for (i = 0; i < NUMBOLTS; i++)
	count += bolts[i].time > 0;
    return(count);
}

/* the distance of a prey, or a big number if it is out of reach */

static float preyAt(float dx, float dz, int horz, float reach)
{
    float d = hypot(dx, dz), a = fabs(fmod(atan2(dx, dz) - horz * BIG_DEG_TO_RAD, TWOPI));

    if (a > PI)
	a = TWOPI - a;
    return(((d < reach) && ((a < BOLTANGLE) || (d < 0.6))) ? d : 1e6);
}

/* the preys of the heads which have already fired, only to be compared */

static int isTaken(void ** taken, int count, void * prey)
{
    int i;

    for (i = 0; i < count; i++)
	if (taken[i] == prey)
	    return(1);
    return(0);
}

/* the attack of the key which fires */

void updateBolts(float x, float z, int horz, struct monsterInfo * m)
{
    void * taken[HEADS];
    struct tank * t, * tank;
    struct tree * b, * tree;
    struct targetInfo * r, * rival;
    float s = sin(horz * BIG_DEG_TO_RAD), c = cos(horz * BIG_DEG_TO_RAD), size = monsterSize(m);
    float reach = BOLTREACH, d, best, side, fromX, fromY, fromZ;
    int head, i;

    if (m->vine > 0)
	return;
    m->vine = BOLTTIME;
    if (m == &Googelon)
	reach *= upgradeRange();
#ifdef SOUND
    doSoundAt(getFreeSource(), ELECTRIC, AL_FALSE, x, 0, z);
#endif

    for (head = 0; head < HEADS; head++)
	{
	side = (head == 0) ? 0 : (head == 1) ? 0.45 : -0.45;
	fromX = x + size * (side * c + 0.45 * s);
	fromY = PLANEY + size * ((head == 0) ? 1.62 : 1.45) + footOf(m);
	fromZ = z + size * (-side * s + 0.45 * c);

	best = 1e5;
	tank = NULL;
	tree = NULL;
	rival = NULL;
	taken[head] = NULL;
	for (t = tanklist->next; t != NULL; t = t->next)
	    if ((t->damage > 0) && !isTaken(taken, head, t) && ((d = preyAt(t->x - x, t->z - z, horz, reach)) < best))
		{
		best = d;
		tank = t;
		}
	/* the three heads can bite the same rival */
	for (r = targets->next; r != NULL; r = r->next)
	    if ((&r->monster != m) && !friends(m, &r->monster) && !r->monster.monsterIsDead && !isHidden(&r->monster) &&
		((d = preyAt(r->x - x, r->z - z, horz, reach)) < best))
		{
		best = d;
		rival = r;
		}
	if ((m != &Googelon) && !friends(m, &Googelon) && !Googelon.monsterIsDead && !isHidden(&Googelon) &&
	    (preyAt(-x, -z, horz, reach) < best))
	    {
	    addBolt(fromX, fromY, fromZ, 0, PLANEY + 0.7 + footOf(&Googelon), 0);
	    Googelon.energyRemaining -= BOLTFORCE;
	    continue;
	    }
	/* the buildings when nothing moves, and the trees last */
	if (best > 1e4)
	    for (b = treelist->next; b != NULL; b = b->next)
		if ((b->type <= 1) && b->intact && (b->treeshape != 33) && !isShielded(b) && !isTaken(taken, head, b) &&
		    ((d = preyAt(b->x - x, b->z - z, horz, reach)) < 1e5) && ((d += (b->type == 0) ? 20 : 0) < best))
		    {
		    best = d;
		    tree = b;
		    }

	if (tree != NULL)
	    {
	    taken[head] = tree;
	    addBolt(fromX, fromY, fromZ, tree->x, PLANEY + 0.4, tree->z);
	    hitTree(tree, m, 1);
	    }
	else if (rival != NULL)
	    {
	    addBolt(fromX, fromY, fromZ, rival->x, PLANEY + 0.7 + footOf(&rival->monster), rival->z);
	    rival->monster.energyRemaining -= BOLTFORCE;
	    if (m == &Googelon)
		{
		rival->monster.hitByPlayer = 1;
		provoke(&rival->monster);
		for (i = 0; i < BOLTFORCE; i++)
		    addScore(MONSTER, m);
		}
	    }
	else if (tank != NULL)
	    {
	    taken[head] = tank;
	    addBolt(fromX, fromY, fromZ, tank->x, tank->y + 0.15, tank->z);
	    hitTank(tank, BOLTFORCE + 1 + hitWeak(tank, tank->x, tank->y + 0.3, tank->z), m);
	    }
	else if (head == 0)
	    addBolt(fromX, fromY, fromZ, x + 0.8 * reach * s, PLANEY + 0.05, z + 0.8 * reach * c);
	}
}

/* lightning straight from the sky, for the special attack */

void skyBolt(float x, float z)
{
    addBolt(x + 0.8 * sin(x * 7), PLANEY + 6, z + 0.8 * cos(z * 7), x, PLANEY, z);
}

/* the second special attack: a ray from each head, which turn together */

void updateSpin(int step, int length)
{
    float wide = SPINTURN / length, now;
    struct tree * t;
    struct tank * tank;

    if (step == 0)
	spinAngle = Googelon.headHorzRotate * BIG_DEG_TO_RAD;
    now = spinAngle + step * wide;

    /* what the rays touch between this step and the next one */
#define TOUCHED(x, z)	((hypot(x, z) < SPINRANGE) && \
			 (fmod(atan2(x, z) - now + 8 * TWOPI, TWOPI / HEADS) < wide))
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type <= 1) && t->intact && (t->treeshape != 33) && !isBridge(t) && TOUCHED(t->x, t->z))
	    hitTree(t, &Googelon, 2);
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if ((tank->damage > 0) && TOUCHED(tank->x, tank->z))
	    hitTank(tank, 6, &Googelon);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static const float gold[3] = {0.92, 0.7, 0.14}, shade[3] = {0.74, 0.5, 0.08}, belly[3] = {0.98, 0.86, 0.45};

static void begin(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_LINE_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel((lod > 0) ? GL_SMOOTH : GL_FLAT);
}

/* the bolts which are visible, everywhere: broken lines which change */

void drawBolts(float still)
{
    float x, y, z, dx, dy, dz, t, size;
    int i, j, k;

    if (lod < 0)
	return;
    begin();
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    for (i = 0; i < NUMBOLTS; i++)
	{
	if (bolts[i].time == 0)
	    continue;
	x = bolts[i].x + globalxshift + scrollX;
	y = bolts[i].y;
	z = bolts[i].z + globalzshift + scrollZ;
	dx = bolts[i].toX - bolts[i].x;
	dy = bolts[i].toY - y;
	dz = bolts[i].toZ - bolts[i].z;
	size = 0.06 * sqrt(dx * dx + dy * dy + dz * dz);
	for (k = 0; k < 2; k++)
	    {
	    glLineWidth(k ? 2 : 6);
	    if (k)
		glColor4f(1, 1, 0.9, flashLight() * bolts[i].time / SHOWTIME);
	    else
		glColor4f(1, 0.8, 0.15, 0.6 * flashLight() * bolts[i].time / SHOWTIME);
	    glBegin(GL_LINE_STRIP);
	    for (j = 0; j <= 10; j++)
		{
		float w = ((j == 0) || (j == 10)) ? 0 : size;

		t = j / 10.0;
		glVertex3f(x + dx * t + w * sin(j * 5.1 + i + flashTime(bolts[i].time) * 2.3), y + dy * t + w * sin(j * 3.7 + 2 * i + flashTime(bolts[i].time) * 1.7),
			   z + dz * t + w * cos(j * 4.3 + i + flashTime(bolts[i].time) * 2.9));
		}
	    glEnd();
	    }
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}

/* the flames under the feet and behind the back of Mekagon */

void drawJets(struct monsterInfo * m, int counter)
{
    static const float places[4][3] = {{0.18, 0.02, 0}, {-0.18, 0.02, 0}, {0.12, 0.7, -0.26}, {-0.12, 0.7, -0.26}};
    float r, l, a, y;
    int i, j, k;

    if ((m->dig <= 0) || m->monsterIsDead)
	return;
    begin();
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glPushMatrix();
    glRotatef(0.1 * m->headHorzRotate, 0, 1, 0);
    for (i = 0; i < 4; i++)
	for (k = 0; k < 2; k++)
	    {
	    r = (k ? 0.04 : 0.09) * (i < 2 ? 1 : 0.8);
	    l = (k ? 0.28 : 0.55) * (1 + 0.2 * sin(counter * 2.1 + i * 1.7)) * (0.4 + 0.6 * m->dig);
	    /* from under its stretched feet */
	    y = places[i][1] - ((i < 2) ? 0.36 * lyingPart(m) : 0);
	    glBegin(GL_TRIANGLE_FAN);
	    glColor4f(1, k ? 0.8 : 0.35, 0.1, 0);
	    glVertex3f(places[i][0], PLANEY + y - l, places[i][2] - ((i < 2) ? 0.1 : 0.25) * l);
	    if (k)
		glColor4f(1, 1, 0.8, 0.95);
	    else
		glColor4f(1, 0.55, 0.1, 0.8);
	    for (j = 0; j <= 8; j++)
		{
		a = j * TWOPI / 8;
		glVertex3f(places[i][0] + r * sin(a), PLANEY + y, places[i][2] + r * cos(a));
		}
	    glEnd();
	    }
    glPopMatrix();
    glPopAttrib();
    glColor3f(1, 1, 1);
}

/* called between the settings of drawSecond() */

void drawSpin(float t, int length)
{
    float a, s, c, y = PLANEY + 1.4 + flyHeight(&Googelon, 1), w;
    int i, k;

    for (i = 0; i < HEADS; i++)
	{
	a = spinAngle + SPINTURN * t / length + i * TWOPI / HEADS;
	s = sin(a);
	c = cos(a);
	for (k = 0; k < 2; k++)
	    {
	    w = (k ? 0.05 : 0.16) * (1 + 0.2 * sin(t * 2));
	    glBegin(GL_QUADS);
	    if (k)
		glColor4f(1, 1, 0.9, 0.95);
	    else
		glColor4f(1, 0.8, 0.1, 0.45);
	    /* flat, then upright */
	    glVertex3f(0.3 * s - w * c, y, 0.3 * c + w * s);
	    glVertex3f(0.3 * s + w * c, y, 0.3 * c - w * s);
	    glVertex3f(SPINRANGE * s + 2 * w * c, PLANEY + 0.1, SPINRANGE * c - 2 * w * s);
	    glVertex3f(SPINRANGE * s - 2 * w * c, PLANEY + 0.1, SPINRANGE * c + 2 * w * s);
	    glVertex3f(0.3 * s, y - w, 0.3 * c);
	    glVertex3f(0.3 * s, y + w, 0.3 * c);
	    glVertex3f(SPINRANGE * s, PLANEY + 0.1 + 2 * w, SPINRANGE * c);
	    glVertex3f(SPINRANGE * s, PLANEY, SPINRANGE * c);
	    glEnd();
	    }
	}
}

static void place(float * p, float x, float y, float z)
{
    p[0] = x;
    p[1] = PLANEY + y;
    p[2] = z;
}

/* a membrane between bones, which goes up and down from the shoulder; */
/* wide is 1 when it is spread and less when it is folded              */

static void drawWing(int s, float up, float wide)
{
    /* the ends of the bones: along the wing, and behind the shoulder */
    static const float ends[6][2] = {{1.5, 0.28}, {1.62, -0.1}, {1.4, -0.45}, {1.08, -0.68}, {0.66, -0.78}, {0.12, -0.6}};
    float bone[6][3], wrist[3], shoulder[3];
    float out = cos(up), high = sin(up);
    int i;

    place(shoulder, 0.17 * s, 1.0, -0.12);
    place(wrist, s * (0.17 + 0.62 * wide * out), 1.05 + 0.62 * high + 0.12, 0.05);
    for (i = 0; i < 6; i++)
	/* the ends follow a little lower than the wrist */
	place(bone[i], s * (0.17 + ends[i][0] * wide * out), 1.0 + ends[i][0] * high * (0.85 - 0.04 * i),
	      -0.12 + ends[i][1] * (0.6 + 0.4 * wide));

    glBegin(GL_TRIANGLES);
    for (i = 0; i < 5; i++)
	{
	const float * from = (i < 4) ? wrist : shoulder;

	glColor3f(0.85, 0.4, 0.08);
	glVertex3fv(from);
	glColor3f(0.95, 0.62 - 0.04 * i, 0.15);
	glVertex3fv(bone[i]);
	/* the edge is hollow between two bones */
	glColor3f(0.7, 0.28, 0.05);
	glVertex3f(0.42 * (bone[i][0] + bone[i + 1][0]) + 0.16 * from[0], 0.42 * (bone[i][1] + bone[i + 1][1]) + 0.16 * from[1],
		   0.42 * (bone[i][2] + bone[i + 1][2]) + 0.16 * from[2]);
	glColor3f(0.85, 0.4, 0.08);
	glVertex3fv(from);
	glColor3f(0.7, 0.28, 0.05);
	glVertex3f(0.42 * (bone[i][0] + bone[i + 1][0]) + 0.16 * from[0], 0.42 * (bone[i][1] + bone[i + 1][1]) + 0.16 * from[1],
		   0.42 * (bone[i][2] + bone[i + 1][2]) + 0.16 * from[2]);
	glColor3f(0.95, 0.58 - 0.04 * i, 0.15);
	glVertex3fv(bone[i + 1]);
	}
    /* what is between the arm and the body */
    glColor3f(0.85, 0.4, 0.08);
    glVertex3fv(shoulder);
    glVertex3fv(wrist);
    glColor3f(0.95, 0.46, 0.15);
    glVertex3fv(bone[4]);
    glEnd();

    drawStem(shoulder, 0.07, wrist, 0.045, gold);
    for (i = 0; i < 5; i++)
	drawStem(wrist, 0.032, bone[i], 0.008, shade);
}

static void drawHead(float * neck, float yaw, float pitch, int open)
{
    static float skin[4] = {0.95, 0.74, 0.18, 1}, jaw[4] = {0.78, 0.54, 0.1, 1}, eye[4] = {0.9, 0.08, 0.05, 1},
		 tongue[4] = {0.75, 0.1, 0.1, 1};
    int s;

    glPushMatrix();
    glTranslatef(neck[0], neck[1], neck[2]);
    glRotatef(yaw, 0, 1, 0);
    glRotatef(pitch, 1, 0, 0);
    makercube(0, 0.03, 0.05, 0.085, 0.07, 0.1, skin);
    makercube(0, 0.03, 0.2, 0.055, 0.035, 0.09, skin);
    glPushMatrix();
    glTranslatef(0, -0.02, 0.06);
    glRotatef(open ? 28 : 6, 1, 0, 0);
    makercube(0, -0.02, 0.11, 0.05, 0.02, 0.11, jaw);
    if (open)
	makercube(0, 0.005, 0.1, 0.025, 0.008, 0.09, tongue);
    glPopMatrix();
    for (s = -1; s < 2; s += 2)
	{
	makercube(0.075 * s, 0.065, 0.1, 0.016, 0.02, 0.025, eye);
	/* two horns backwards, and the crest */
	glBegin(GL_TRIANGLES);
	glColor3f(0.98, 0.92, 0.7);
	glVertex3f(0.05 * s, 0.09, 0.02);
	glVertex3f(0.08 * s, 0.05, -0.02);
	glVertex3f(0.13 * s, 0.26, -0.2);
	glColor3f(0.6, 0.35, 0.05);
	glVertex3f(0, 0.1, 0.06);
	glVertex3f(0.03 * s, 0.05, -0.05);
	glVertex3f(0, 0.2, -0.16);
	glEnd();
	}
    glPopMatrix();
}

void drawHydrax(struct monsterInfo m, int counter, int detail)
{
    static const float trunk[6][3] = {{0.34, -0.2, 0.12}, {0.48, -0.16, 0.24}, {0.66, -0.1, 0.27}, {0.85, -0.05, 0.25}, {1.0, 0, 0.19}, {1.08, 0.04, 0.1}};
    float a[3], b[3], t, air = smooth(m.dig), walk, wave, up;
    int i, s, k, walking = (m.monsterGo || m.monsterBack);

    begin();
    glPushMatrix();
    glRotatef(0.1 * m.headHorzRotate, 0, 1, 0);
    /* it leans forward in the air */
    glTranslatef(0, PLANEY + 0.8, 0);
    glRotatef(22 * air, 1, 0, 0);
    glTranslatef(0, -PLANEY - 0.8, 0);

    for (i = 0; i < 5; i++)
	{
	place(a, 0, trunk[i][0], trunk[i][1]);
	place(b, 0, trunk[i + 1][0], trunk[i + 1][1]);
	drawStem(a, trunk[i][2], b, trunk[i + 1][2], (i % 2) ? shade : gold);
	/* pale plates in front of it */
	a[2] += 0.07;
	b[2] += 0.07;
	drawStem(a, 0.8 * trunk[i][2], b, 0.8 * trunk[i + 1][2], belly);
	}

    for (s = -1; s < 2; s += 2)
	{
	/* the legs hang when it flies */
	walk = (walking && (air < 0.5)) ? 0.16 * s * sin(counter * 0.45) : 0;
	place(a, 0.15 * s, 0.5, -0.12);
	place(b, 0.24 * s, 0.27 - 0.04 * air, 0.06 + 0.5 * walk - 0.1 * air);
	drawStem(a, 0.15, b, 0.11, gold);
	place(a, 0.24 * s, 0.06 + ((walk > 0) ? 0.4 * walk : 0) - 0.05 * air, walk - 0.02 - 0.24 * air);
	drawStem(b, 0.1, a, 0.075, shade);
	for (k = -1; k < 2; k++)
	    {
	    place(b, 0.24 * s + 0.07 * k, a[1] - PLANEY - 0.035, a[2] + 0.19 - 0.14 * air);
	    drawStem(a, 0.05, b, 0.015, belly);
	    }

	/* two tails, with thorns at their ends */
	place(a, 0.07 * s, 0.4, -0.24);
	for (i = 1; i <= 7; i++)
	    {
	    t = i / 7.0;
	    wave = sin(counter * 0.13 + s - i * 0.6);
	    place(b, s * (0.07 + 0.3 * t) + 0.12 * t * wave, 0.4 - 0.3 * sin(t * PI / 2) + 0.35 * t * t * t + 0.25 * air * t, -0.24 - 0.85 * t);
	    drawStem(a, 0.13 - 0.016 * (i - 1), b, 0.13 - 0.016 * i, (i % 2) ? gold : shade);
	    memcpy(a, b, sizeof(a));
	    }
	if (detail > 0)
	    for (i = 0; i < 4; i++)
		{
		place(b, a[0] + 0.11 * sin(i * PI / 2), a[1] - PLANEY + 0.11 * cos(i * PI / 2), a[2] - 0.05);
		drawStem(a, 0.03, b, 0.004, belly);
		}

	/* wings half folded on the ground, wide open in the air */
	up = 0.75 + 0.05 * sin(counter * 0.1);
	if (m.monsterIsDead)
	    up = 0.2;
	else if (m.dig > 0)
	    up = 0.75 + (0.15 + 0.65 * sin(counter * 0.42) - 0.75) * air;
	drawWing(s, up, 0.62 + 0.38 * air);
	}

    /* three necks, each with its own movement */
    for (k = -1; k < 2; k++)
	{
	float side = 0, high = k ? 1.45 : 1.62, sway = sin(counter * 0.09 + k * 2.1), nod = 0.05 * sin(counter * 0.13 + k * 1.3);

	place(a, 0.1 * k, 1.0, 0.02);
	for (i = 1; i <= 7; i++)
	    {
	    t = i / 7.0;
	    side = 0.1 * k + 0.36 * k * sin(t * PI / 2) + 0.05 * sway * t;
	    /* like an S: backwards, then towards the prey */
	    place(b, side, 1.0 + (high - 1.0 + nod) * t, 0.02 - 0.12 * sin(t * PI) + 0.24 * t * t + 0.12 * air * t);
	    drawStem(a, 0.115 - 0.007 * (i - 1), b, 0.115 - 0.007 * i, (i % 2) ? gold : shade);
	    memcpy(a, b, sizeof(a));
	    }
	drawHead(a, 14 * k + 10 * sway, 0.07 * m.headVertRotate - 22 * air + 60 * nod, m.beamOn);
	}

    glPopMatrix();
    glPopAttrib();
    glColor3f(1, 1, 1);
}
