/*
 * plant.c
 * Florax, a giant plant: it takes root when it does not move, lashes out with
 * its vines, and grows again once in each city if it dies on its roots
 */

#include "game.h"
#include "language.h"

#define ROOTSTEP    0.02    /* at each step, from 0 to 1 */
#define PULLSTEP    0.1	    /* when it walks away */
#define ROOTED	    0.6
#define ROOTFOOD    0.12    /* energy at each step */
#define ROOTGUARD   0.5	    /* part of the wounds which it does not feel */
#define VINETIME    8	    /* steps between two lashes */
#define VINEREACH   2.6
#define ROOTREACH   4.6	    /* the vines are longer when it is rooted */
#define VINEANGLE   0.8
#define VINEENERGY  6	    /* taken from a rival */
#define SPROUTTIME  50
#define NUMBRAMBLES 14
#define BRAMBLETIME 60
#define NUMFLOWERS  5
#define FLOWERPLACE 2.4
#define FLOWERREACH 2.6
#define FLOWERTIME  10	    /* steps between two bites */

/* relative to the ground */
static struct { float x, z; int time; } brambles[NUMBRAMBLES];
static struct { float x, z; int bite; } flowers[NUMFLOWERS];

static int isPlant(struct monsterInfo * m)
{
    return(m->monster == FLORAX);
}

int isRooted(struct monsterInfo * m)
{
    return(isPlant(m) && (m->root > ROOTED) && !m->monsterIsDead);
}

/* what it feels of a wound */

float plantWound(struct monsterInfo * m)
{
    if (!isPlant(m))
	return(1);
    return((m->sprout > 0) ? 0.2 : 1 - ROOTGUARD * m->root);
}

/* a new city */

void resetPlants(void)
{
    int i;

    Googelon.regrown = Googelon.sprout = Googelon.vine = 0;
    Googelon.root = Googelon.oldRoot = 0;
    for (i = 0; i < NUMBRAMBLES; i++)
	brambles[i].time = 0;
}

/* called before the player's monster dies */

void growAgain(void)
{
    struct monsterInfo * m = &Googelon;

    if ((m->energyRemaining > 0) || !isRooted(m) || m->regrown || (mode != PLAYMODE) || defendGame)
	return;
    m->regrown = 1;
    m->sprout = SPROUTTIME;
    m->energyRemaining = 0.4 * maxEnergy();
    announce(T(regrowth));
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + FLORAX, AL_FALSE, 0, 0, 0);
#endif
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the vines find their prey by themselves, in front of the plant   */

static float preyAt(float dx, float dz, int horz, float reach)
{
    float d = hypot(dx, dz), a = fabs(fmod(atan2(dx, dz) - horz * BIG_DEG_TO_RAD, TWOPI));

    if (a > PI)
	a = TWOPI - a;
    return(((d < reach) && ((a < VINEANGLE) || (d < 0.5))) ? d : 1e6);
}

void updateVines(float x, float z, int horz, struct monsterInfo * m)
{
    struct tank * t, * tank = NULL;
    struct tree * b, * tree = NULL;
    struct targetInfo * r, * rival = NULL;
    float reach = isRooted(m) ? ROOTREACH : VINEREACH, d, best = 1e5, aimX, aimY = 0.4, aimZ;
    int i, hitsPlayer = 0;

    if (m->vine > 0)
	return;
    m->vine = VINETIME;
    if (m == &Googelon)
	reach *= upgradeRange();
    aimX = x + reach * sin(horz * BIG_DEG_TO_RAD);
    aimZ = z + reach * cos(horz * BIG_DEG_TO_RAD);

    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->damage > 0) && (t->y < PLANEY + 1 + 0.5 * reach) && ((d = preyAt(t->x - x, t->z - z, horz, reach)) < best))
	    {
	    best = d;
	    tank = t;
	    }
    for (r = targets->next; r != NULL; r = r->next)
	if ((&r->monster != m) && !friends(m, &r->monster) && !r->monster.monsterIsDead && !isHidden(&r->monster) &&
	    ((d = preyAt(r->x - x, r->z - z, horz, reach)) < best))
	    {
	    best = d;
	    rival = r;
	    }
    if ((m != &Googelon) && !friends(m, &Googelon) && !Googelon.monsterIsDead && !isHidden(&Googelon) &&
	((d = preyAt(-x, -z, horz, reach)) < best))
	{
	best = d;
	hitsPlayer = 1;
	}

    /* the buildings when nothing moves, and the trees last */
    if (best > 1e4)
	for (b = treelist->next; b != NULL; b = b->next)
	    if ((b->type <= 1) && b->intact && !isShielded(b) &&
		((d = preyAt(b->x - x, b->z - z, horz, reach)) < 1e5) && ((d += (b->type == 0) ? 10 : 0) < best))
		{
		best = d;
		tree = b;
		}

    if (hitsPlayer)
	{
	aimX = aimZ = 0;
	aimY = 0.7;
	Googelon.energyRemaining -= VINEENERGY;
	}
    else if (rival != NULL)
	{
	aimX = rival->x;
	aimZ = rival->z;
	aimY = 0.7;
	rival->monster.energyRemaining -= VINEENERGY;
	if (m == &Googelon)
	    {
	    rival->monster.hitByPlayer = 1;
	    for (i = 0; i < VINEENERGY; i++)
		addScore(MONSTER, m);
	    }
	}
    else if (tank != NULL)
	{
	aimX = tank->x;
	aimZ = tank->z;
	aimY = tank->y - PLANEY + 0.15;
	hitTank(tank, (isRooted(m) ? 7 : 5) + hitWeak(tank, aimX, tank->y + 0.3, aimZ), m);
	}
    else if (tree != NULL)
	{
	aimX = tree->x;
	aimZ = tree->z;
	hitTree(tree, m, isRooted(m) ? 2 : 1);
	}

    m->vineX = aimX - x;
    m->vineY = aimY;
    m->vineZ = aimZ - z;
#ifdef SOUND
    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, x, 0, z);
#endif
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static void rootOne(struct monsterInfo * m, float most, int stands)
{
    if (!isPlant(m))
	return;

    m->oldRoot = m->root;
    if (m->vine > 0)
	m->vine -= 1;
    if (m->sprout > 0)
	m->sprout -= 1;
    if (m->monsterIsDead)
	return;

    if (m->monsterGo || m->monsterBack || !stands)
	m->root = (m->root < PULLSTEP) ? 0 : m->root - PULLSTEP;
    else
	m->root = (m->root + ROOTSTEP > 1) ? 1 : m->root + ROOTSTEP;
    if (isRooted(m) && (m->energyRemaining > 0) && (m->energyRemaining < most))
	{
	m->energyRemaining += ROOTFOOD;
	if (m->energyRemaining > most)
	    m->energyRemaining = most;
	}
}

/* one step */

void updatePlants(void)
{
    struct targetInfo * target;
    int i;

    rootOne(&Googelon, maxEnergy(), !climbing() && (swimSpeed() == 1));
    for (target = targets->next; target != NULL; target = target->next)
	rootOne(&target->monster, MAXLIFE, 1);
    for (i = 0; i < NUMBRAMBLES; i++)
	if (brambles[i].time > 0)
	    brambles[i].time -= 1;
}

/* the first special attack: brambles come out all around */

void addBramble(int number, float x, float z)
{
    if (number >= NUMBRAMBLES)
	return;
    brambles[number].x = x - globalxshift;
    brambles[number].z = z - globalzshift;
    brambles[number].time = BRAMBLETIME;
}

/* the second one: flowers which eat the vehicles */

void updateGarden(int step)
{
    struct tank * t, * prey;
    float x, z, d, best;
    int i;

    for (i = 0; i < NUMFLOWERS; i++)
	{
	if (step == 0)
	    {
	    flowers[i].x = FLOWERPLACE * sin(i * TWOPI / NUMFLOWERS) - globalxshift;
	    flowers[i].z = FLOWERPLACE * cos(i * TWOPI / NUMFLOWERS) - globalzshift;
	    flowers[i].bite = 0;
	    }
	if (flowers[i].bite > 0)
	    flowers[i].bite -= 1;
	if ((step + 2 * i) % FLOWERTIME)
	    continue;

	x = flowers[i].x + globalxshift;
	z = flowers[i].z + globalzshift;
	prey = NULL;
	best = FLOWERREACH;
	for (t = tanklist->next; t != NULL; t = t->next)
	    if ((t->damage > 0) && (t->y < PLANEY + 2) && ((d = hypot(t->x - x, t->z - z)) < best))
		{
		best = d;
		prey = t;
		}
	if (prey == NULL)
	    continue;
	hitTank(prey, 4, &Googelon);
	flowers[i].bite = FLOWERTIME / 2;
	Googelon.energyRemaining += 1;
	if (Googelon.energyRemaining > maxEnergy())
	    Googelon.energyRemaining = maxEnergy();
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static const float leaf[3] = {0.2, 0.55, 0.15}, stalk[3] = {0.3, 0.62, 0.2}, bark[3] = {0.4, 0.34, 0.16};
static const float skin[3] = {0.35, 0.7, 0.2}, flesh[3] = {0.85, 0.12, 0.25}, petal[3] = {0.95, 0.45, 0.75};

static void paint(const float * color, float shade)
{
    glColor3f(color[0] * shade, color[1] * shade, color[2] * shade);
}

/* a piece of a stem, from a to b */

static void tube(const float * a, float ra, const float * b, float rb, const float * color)
{
    float d[3], u[3], v[3], n;
    int i, k;

    for (k = 0; k < 3; k++)
	d[k] = b[k] - a[k];
    n = sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (n < 1e-5)
	return;
    for (k = 0; k < 3; k++)
	d[k] /= n;

    /* two directions across the stem */
    if (fabs(d[1]) < 0.9)
	{
	n = hypot(d[0], d[2]);
	u[0] = d[2] / n; u[1] = 0; u[2] = -d[0] / n;
	}
    else
	{
	n = hypot(d[1], d[2]);
	u[0] = 0; u[1] = d[2] / n; u[2] = -d[1] / n;
	}
    v[0] = d[1] * u[2] - d[2] * u[1];
    v[1] = d[2] * u[0] - d[0] * u[2];
    v[2] = d[0] * u[1] - d[1] * u[0];

    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= 6; i++)
	{
	float s = sin(i * TWOPI / 6), c = cos(i * TWOPI / 6);

	paint(color, 0.8 + 0.2 * s);
	glVertex3f(a[0] + ra * (s * u[0] + c * v[0]), a[1] + ra * (s * u[1] + c * v[1]), a[2] + ra * (s * u[2] + c * v[2]));
	glVertex3f(b[0] + rb * (s * u[0] + c * v[0]), b[1] + rb * (s * u[1] + c * v[1]), b[2] + rb * (s * u[2] + c * v[2]));
	}
    glEnd();
}

/* for the others, see kraken.c */

void drawStem(const float * a, float ra, const float * b, float rb, const float * color)
{
    tube(a, ra, b, rb, color);
}

/* half of the mouth: a hollow leaf with teeth, turned upside down for the other one */

static void jaw(void)
{
    int i;

    glBegin(GL_TRIANGLE_FAN);
    paint(flesh, 0.6);
    glVertex3f(0, 0.09, 0.2);
    paint(flesh, 1);
    for (i = 0; i <= 10; i++)
	glVertex3f(-0.24 * cos(i * PI / 10), 0, 0.4 * sin(i * PI / 10));
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    paint(skin, 1.1);
    glVertex3f(0, 0.15, 0.17);
    for (i = 0; i <= 10; i++)
	{
	paint(skin, 0.7 + 0.03 * i);
	glVertex3f(-0.25 * cos(i * PI / 10), 0.01, 0.41 * sin(i * PI / 10));
	}
    glEnd();
    glColor3f(1, 1, 0.85);
    glBegin(GL_TRIANGLES);
    for (i = 1; i < 10; i++)
	{
	float a = i * PI / 10;

	glVertex3f(-0.24 * cos(a - 0.1), 0, 0.4 * sin(a - 0.1));
	glVertex3f(-0.24 * cos(a + 0.1), 0, 0.4 * sin(a + 0.1));
	glVertex3f(-0.25 * cos(a), -0.09, 0.42 * sin(a));
	}
    glEnd();
}

/* the head, which looks towards +z; open is an angle in degrees */

static void trap(float open, int petals)
{
    int i;

    glBegin(GL_TRIANGLES);
    for (i = 0; i < petals; i++)
	{
	float a = i * TWOPI / petals;

	paint(petal, 0.75 + 0.25 * (i % 2));
	glVertex3f(0.04 * cos(a), -0.04 * sin(a), 0);
	glVertex3f(0.34 * sin(a - 0.3), 0.34 * cos(a - 0.3), -0.05);
	glVertex3f(0.34 * sin(a + 0.3), 0.34 * cos(a + 0.3), -0.05);
	glVertex3f(0.34 * sin(a - 0.3), 0.34 * cos(a - 0.3), -0.05);
	glVertex3f(0.34 * sin(a + 0.3), 0.34 * cos(a + 0.3), -0.05);
	glVertex3f(0.45 * sin(a), 0.45 * cos(a), 0.03);
	}
    glEnd();
    glPushMatrix();
	glRotatef(-open, 1, 0, 0);
	jaw();
    glPopMatrix();
    glRotatef(180, 0, 0, 1);
    glRotatef(-open, 1, 0, 0);
    jaw();
}

static void begin(int detail)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel((detail > 0) ? GL_SMOOTH : GL_FLAT);
}

/* a vine from the chest to what it hits; out goes from 0 to 1 */

static void drawVine(struct monsterInfo * m, float out)
{
    float a[3] = {0, PLANEY + 0.7, 0}, b[3], t, side = (m->vineX * m->vineX > m->vineZ * m->vineZ) ? 1 : -1;
    int i;

    for (i = 1; i <= 10; i++)
	{
	t = i / 10.0 * out;
	b[0] = m->vineX * t + side * 0.12 * sin(t * 9) * (1 - t);
	b[1] = PLANEY + 0.7 + (m->vineY - 0.7) * t + 0.5 * sin(t * PI);
	b[2] = m->vineZ * t + 0.12 * cos(t * 9) * (1 - t);
	tube(a, 0.092 - 0.006 * i, b, 0.086 - 0.006 * i, (i % 2) ? skin : stalk);
	a[0] = b[0];
	a[1] = b[1];
	a[2] = b[2];
	}
}

void drawFlorax(struct monsterInfo m, int counter, int detail, int body)
{
    float a[3], b[3], t, s, c, root = m.oldRoot + (m.root - m.oldRoot) * blend, sway = 0.05 * sin(counter * 0.08);
    float walk = (m.monsterGo || m.monsterBack) ? 1 : 0;
    int i, k;

    begin(detail);
    if (m.vine > 0)
	drawVine(&m, sin(PI * (0.15 + 0.7 * m.vine / VINETIME)));
    if (!body)
	{
	glPopAttrib();
	return;
	}

    glPushMatrix();
    if (m.sprout > 0)
	{
	/* it comes out of the ground again */
	t = 1 - 0.75 * m.sprout / SPROUTTIME;
	glTranslatef(0, PLANEY * (1 - t), 0);
	glScalef(t, t, t);
	}
    glRotatef(0.1 * m.headHorzRotate, 0, 1, 0);

    /* the roots walk, or spread out and go down into the ground */
    for (i = 0; i < 8; i++)
	{
	s = sin((i + 0.5) * TWOPI / 8);
	c = cos((i + 0.5) * TWOPI / 8);
	a[0] = 0.08 * s;
	a[1] = PLANEY + 0.28;
	a[2] = 0.08 * c;
	b[0] = (0.25 + 0.12 * root) * s;
	b[1] = PLANEY + 0.16 + 0.07 * walk * sin(counter * 0.7 + i * 2.4);
	b[2] = (0.25 + 0.12 * root) * c + 0.05 * walk * cos(counter * 0.7 + i * 2.4);
	tube(a, 0.08, b, 0.055, bark);
	a[0] = (0.4 + 0.6 * root) * s;
	a[1] = PLANEY - 0.01;
	a[2] = (0.4 + 0.6 * root) * c;
	tube(b, 0.055, a, 0.02, bark);
	}

    /* the stem bends, and the head follows the view of the player */
    a[0] = a[2] = 0;
    a[1] = PLANEY + 0.2;
    for (i = 1; i <= 7; i++)
	{
	t = i / 7.0;
	b[0] = sway * t * t * 2;
	b[1] = PLANEY + 0.2 + 0.9 * t;
	b[2] = -0.16 * sin(t * PI) + 0.03 * t;
	tube(a, 0.17 - 0.012 * i, b, 0.158 - 0.012 * i, (i % 2) ? stalk : leaf);
	for (k = 0; k < 3; k++)
	    a[k] = b[k];
	}

    /* two big leaves like arms, and four small ones */
    for (i = 0; i < 6; i++)
	{
	float size = (i < 2) ? 0.6 : 0.32, y = PLANEY + ((i < 2) ? 0.72 : 0.45);

	t = (i < 2) ? (i ? -1.2 : 1.2) : (i - 1.5) * TWOPI / 4 + 0.8;
	s = sin(t);
	c = cos(t);
	t = 0.05 * sin(counter * 0.1 + i);
	glBegin(GL_TRIANGLE_STRIP);
	paint(leaf, 0.7);
	glVertex3f(0, y, -0.05);
	paint(leaf, 1);
	glVertex3f(size * 0.5 * s + 0.12 * c, y + 0.2 + t, size * 0.5 * c - 0.12 * s);
	paint(stalk, 1);
	glVertex3f(size * 0.5 * s - 0.12 * c, y + 0.2 + t, size * 0.5 * c + 0.12 * s);
	paint(leaf, 1.3);
	glVertex3f(size * s, y + 0.05 + 2 * t, size * c);
	glEnd();
	}

    glTranslatef(b[0], b[1] + 0.06, b[2]);
    glRotatef(0.05 * m.headVertRotate, 1, 0, 0);
    glScalef(0.9, 0.9, 0.9);
    trap(m.beamOn ? 28 + 14 * sin(counter * 0.8) : 14 + 4 * sin(counter * 0.12), 8);

    glPopMatrix();
    glPopAttrib();
}

/* the brambles and the flowers; now is the part of the step which is over */

void drawPlants(float now)
{
    float a[3], b[3], x, z, up;
    int i, j;

    if (lod < 0)
	return;

    begin(lod);
    for (i = 0; i < NUMBRAMBLES; i++)
	if (brambles[i].time > 0)
	    {
	    x = brambles[i].x + globalxshift + scrollX;
	    z = brambles[i].z + globalzshift + scrollZ;
	    up = BRAMBLETIME - brambles[i].time + now;
	    up = (up < 8) ? up / 8 : (brambles[i].time < 15) ? brambles[i].time / 15.0 : 1;
	    for (j = 0; j < 7; j++)
		{
		a[0] = x + 0.25 * sin(j * 2.4 + i);
		a[1] = PLANEY - 0.02;
		a[2] = z + 0.25 * cos(j * 2.4 + i);
		b[0] = x + 0.55 * sin(j * 2.4 + i + 0.7);
		b[1] = PLANEY + up * (0.5 + 0.12 * (j % 3));
		b[2] = z + 0.55 * cos(j * 2.4 + i + 0.7);
		tube(a, 0.07, b, 0.0, (j % 2) ? bark : leaf);
		}
	    }

    if ((Googelon.monster == FLORAX) && (secondTime() > 0))
	for (i = 0; i < NUMFLOWERS; i++)
	    {
	    x = flowers[i].x + globalxshift + scrollX;
	    z = flowers[i].z + globalzshift + scrollZ;
	    a[0] = x;
	    a[1] = PLANEY;
	    a[2] = z;
	    b[0] = x + 0.05 * sin(mainCounter * 0.1 + i);
	    b[1] = PLANEY + 0.55;
	    b[2] = z;
	    tube(a, 0.06, b, 0.04, stalk);
	    glPushMatrix();
		glTranslatef(b[0], b[1], b[2]);
		glRotatef(i * 360.0 / NUMFLOWERS, 0, 1, 0);
		glRotatef(-25, 1, 0, 0);
		glScalef(0.8, 0.8, 0.8);
		trap((flowers[i].bite > 0) ? 4 : 30 + 8 * sin(mainCounter * 0.2 + i), 6);
	    glPopMatrix();
	    }
    glPopAttrib();
    glColor3f(1, 1, 1);
}
