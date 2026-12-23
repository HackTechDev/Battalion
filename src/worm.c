/*
 * worm.c
 * Vermis, a giant worm: it moves under the ground, where nothing stops it
 * and nothing hurts it, and comes out under its enemies
 */

#include "game.h"

#define DIGSTEP	    0.08    /* at each step, from 0 to 1 */
#define HIDDEN	    0.7
#define BURSTRANGE  1.0	    /* damage of its arrival */
#define BURSTFORCE  3
#define BURSTENERGY 10	    /* taken from a rival */
#define SEGMENTS    11
#define SIDES	    8

static int isWorm(struct monsterInfo * m)
{
    return(m->monster == VERMIS);
}

/* nothing on the ground stops it, nor the Vapour */

int goesThrough(struct monsterInfo * m)
{
    return((m->monster == VAPOUR) || (m->monster == VERMIS) || isFlying(m));
}

int isBuried(struct monsterInfo * m)
{
    return(isWorm(m) && (m->dig > HIDDEN) && !m->monsterIsDead);
}

/* no weapon can hurt this monster */

int isHidden(struct monsterInfo * m)
{
    return(isDiving(m) || isBuried(m));
}

/* the ground opens under what is there */

static void burst(struct monsterInfo * m, float x, float z)
{
    struct tree * tree;
    struct tank * t;
    struct targetInfo * target;
    int i;

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type <= 1) && (tree->treeshape != 33) && (hypot(tree->x - x, tree->z - z) < BURSTRANGE))
	    hitTree(tree, m, BURSTFORCE);
    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->y < PLANEY + 1.2) && (hypot(t->x - x, t->z - z) < BURSTRANGE))
	    hitTank(t, 8, m);
    for (target = targets->next; target != NULL; target = target->next)
	if ((&target->monster != m) && !friends(m, &target->monster) && !isHidden(&target->monster) &&
	    (hypot(target->x - x, target->z - z) < BURSTRANGE))
	    {
	    target->monster.energyRemaining -= BURSTENERGY;
	    if (m == &Googelon)
		{
		target->monster.hitByPlayer = 1;
		for (i = 0; i < BURSTENERGY; i++)
		    addScore(MONSTER, m);
		}
	    }
    if ((m != &Googelon) && !friends(m, &Googelon) && !isHidden(&Googelon) && (hypot(x, z) < BURSTRANGE))
	Googelon.energyRemaining -= BURSTENERGY;

    addCrater(x, z, 0.5);
    for (i = 0; i < 10; i++)
	addProjectile(x + randy(0.3), PLANEY + 0.1, z + randy(0.3), PROJSCAR,
		      randy(0.03), 0.05 + randy(0.03), randy(0.03), 0, NULL);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, x, 0, z);
#endif
}

static void digOne(struct monsterInfo * m, float x, float z)
{
    if (!isWorm(m))
	return;

    m->oldDig = m->dig;
    if ((m->monsterGo || m->monsterBack) && !m->beamOn && !m->monsterIsDead)
	{
	m->dig = (m->dig + DIGSTEP > 1) ? 1 : m->dig + DIGSTEP;
	if (m->dig >= 1)
	    m->burst = 1;
	}
    else
	{
	m->dig = (m->dig - DIGSTEP < 0) ? 0 : m->dig - DIGSTEP;
	if (m->burst && (m->dig <= HIDDEN) && !m->monsterIsDead)
	    {
	    m->burst = 0;
	    burst(m, x, z);
	    }
	}
}

/* one step */

void updateWorms(void)
{
    struct targetInfo * target;

    digOne(&Googelon, 0, 0);
    for (target = targets->next; target != NULL; target = target->next)
	digOne(&target->monster, target->x, target->z);
}

float digDepth(struct monsterInfo * m, float now)
{
    return(isWorm(m) ? 1.6 * (m->oldDig + (m->dig - m->oldDig) * now) : 0);
}

/* it spits acid, in bursts of three */

void updateAcid(float x, float z, int horz, int vert, int counter, struct monsterInfo * m)
{
    float dx = sin(horz * BIG_DEG_TO_RAD), dz = cos(horz * BIG_DEG_TO_RAD);
    float speed = 0.19 * ((m == &Googelon) ? upgradeRange() : 1);

    if (counter % 12 > 5 || counter % 2)
	return;
    addProjectile(x + 0.3 * dx, PLANEY + 1.15, z + 0.3 * dz, PROJTECHS,
		  speed * dx, -0.19 * sin(vert * BIG_DEG_TO_RAD), speed * dz, 1000, m);
#ifdef SOUND
    doSoundAt(getFreeSource(), TECHSHOOT, AL_FALSE, x, 0, z);
#endif
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

/* a slice of its body, between two circles which lean forward */

static void slice(float * a, float ra, float leanA, float * b, float rb, float leanB, float * color)
{
    float s, c, shade;
    int i;

    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= SIDES; i++)
	{
	s = sin(i * TWOPI / SIDES);
	c = cos(i * TWOPI / SIDES);
	shade = 0.75 + 0.18 * c + 0.12 * s;
	glColor3f(color[0] * shade, color[1] * shade, color[2] * shade);
	glVertex3f(a[0] + ra * s, a[1] - ra * c * sin(leanA), a[2] + ra * c * cos(leanA));
	glVertex3f(b[0] + rb * s, b[1] - rb * c * sin(leanB), b[2] + rb * c * cos(leanB));
	}
    glEnd();
}

static void disc(float * p, float r, float lean, float red, float green, float blue)
{
    int i;

    glColor3f(red, green, blue);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3fv(p);
    for (i = 0; i <= SIDES; i++)
	glVertex3f(p[0] + r * sin(i * TWOPI / SIDES), p[1] - r * cos(i * TWOPI / SIDES) * sin(lean),
		   p[2] + r * cos(i * TWOPI / SIDES) * cos(lean));
    glEnd();
}

void drawVermis(struct monsterInfo m, int counter, int detail)
{
    static float light[4] = {0.8, 0.5, 0.42, 1}, dark[4] = {0.6, 0.3, 0.28, 1};
    float a[3] = {0, PLANEY, 0}, b[3], ra = 0.27, rb, lean = 0, next, t, open;
    int i, s;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_LINE_BIT);
    glDisable(GL_CULL_FACE);
    if (detail > 0)
	glShadeModel(GL_SMOOTH);

    glPushMatrix();
    glRotatef(0.1 * m.headHorzRotate, 0, 1, 0);

    /* it stands up like a snake, and its head bends forward */
    for (i = 1; i <= SEGMENTS; i++)
	{
	t = (float) i / SEGMENTS;
	next = (t < 0.55) ? -0.35 * sin(t * PI / 0.55) :
			    (t - 0.55) / 0.45 * (1.35 + 0.05 * m.headVertRotate * BIG_DEG_TO_RAD);
	b[0] = 0.06 * t * sin(counter * 0.12 + i * 0.6);
	b[1] = a[1] + 0.135 * cos(next);
	b[2] = a[2] + 0.135 * sin(next);
	rb = 0.27 - 0.09 * t + ((i % 2) ? 0.02 : 0);
	if (i >= SEGMENTS - 1)
	    rb += 0.035;
	slice(a, ra, lean, b, rb, next, (i % 2) ? light : dark);
	a[0] = b[0];
	a[1] = b[1];
	a[2] = b[2];
	ra = rb;
	lean = next;
	}

    /* a round mouth full of teeth, wide open when it spits */
    disc(a, ra, lean, 0.85, 0.35, 0.35);
    open = m.beamOn ? 0.85 : 0.55 + 0.1 * sin(counter * 0.15);
    b[0] = a[0];
    b[1] = a[1] + 0.01 * cos(lean);
    b[2] = a[2] + 0.01 * sin(lean);
    disc(b, ra * open, lean, 0.12, 0.02, 0.05);
    glColor3f(1, 0.95, 0.8);
    glBegin(GL_TRIANGLES);
    for (i = 0; i < 10; i++)
	for (s = -1; s < 2; s++)
	    {
	    float w = (i + 0.35 * s) * TWOPI / 10, r = ra * (s ? open * 1.1 : open * 0.45), up = s ? 0.015 : 0.05;

	    glVertex3f(b[0] + r * sin(w), b[1] + up * cos(lean) - r * cos(w) * sin(lean),
		       b[2] + up * sin(lean) + r * cos(w) * cos(lean));
	    }
    glEnd();

    glPopMatrix();
    glPopAttrib();
}

/* the earth moves above it */

void drawMound(float x, float z, struct monsterInfo * m, float now)
{
    float size = m->oldDig + (m->dig - m->oldDig) * now, a, r, h;
    int i, k;

    if (!isWorm(m) || (size <= 0) || (lod < 0) || m->monsterIsDead)
	return;

    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_FLAT);
    a = m->headHorzRotate * BIG_DEG_TO_RAD;
    for (k = 0; k < 3; k++)
	{
	/* its tail is behind it */
	float px = x - 0.42 * k * sin(a), pz = z - 0.42 * k * cos(a);

	r = (0.46 - 0.1 * k) * size;
	h = (0.3 - 0.08 * k) * size + 0.02 * sin(mainCounter * 0.9 + k);
	glBegin(GL_TRIANGLES);
	for (i = 0; i < SIDES; i++)
	    {
	    float shade = 0.7 + 0.3 * ((i * 3 + k) % SIDES) / SIDES;

	    glColor3f(0.5 * shade, 0.36 * shade, 0.2 * shade);
	    glVertex3f(px + r * sin(i * TWOPI / SIDES), PLANEY + 0.01, pz + r * cos(i * TWOPI / SIDES));
	    glVertex3f(px + r * sin((i + 1) * TWOPI / SIDES), PLANEY + 0.01, pz + r * cos((i + 1) * TWOPI / SIDES));
	    glVertex3f(px, PLANEY + h, pz);
	    }
	glEnd();
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}
