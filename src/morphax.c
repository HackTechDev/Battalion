/*
 * morphax.c
 * Morphax: a slow caterpillar which bites and eats; when it has eaten
 * enough it spins a cocoon, then comes out as a giant butterfly, whose
 * powder stuns, until the end of the city. It flies as Hydrax does
 */

#include "game.h"
#include "language.h"

#define MEALS	    1000	    /* points of the city before the cocoon */
#define RIVALMEALS  1000    /* steps, for a rival */
#define COCOONTIME  110
#define SHORTTIME   40	    /* with the second special attack */
#define COCOONWOUND 0.2
#define COCOONFOOD  0.2	    /* energy at each step */
#define WINGPART    1.6	    /* the butterfly is faster than the caterpillar */
#define BITETIME    7
#define BITEREACH   2
#define BITEFOOD    0.5	    /* energy for each prey */
#define POWDERTIME  12
#define POWDERREACH 3.4
#define HATCHRANGE  2.5
#define BLOOMFOOD   30

/* the field regrown is the stage, and sprout what it has eaten, or the */
/* steps left in the cocoon                                              */

enum { LARVA, COCOON, BUTTERFLY };

static int lastScore;	    /* of the player */

static int isMorph(struct monsterInfo * m)
{
    return(m->monster == MORPHAX);
}

int inCocoon(struct monsterInfo * m)
{
    return(isMorph(m) && (m->regrown == COCOON) && !m->monsterIsDead);
}

int isButterfly(struct monsterInfo * m)
{
    return(isMorph(m) && (m->regrown == BUTTERFLY));
}

int morphStage(void)
{
    return(isMorph(&Googelon) ? Googelon.regrown : -1);
}

float cocoonWound(struct monsterInfo * m)
{
    return(inCocoon(m) ? COCOONWOUND : 1);
}

/* another city: a caterpillar again */

void resetMorphax(void)
{
    float up = flyHeight(&Googelon, 1);

    lastScore = Googelon.monsterScore;
    if (!isMorph(&Googelon))
	return;
    Googelon.height -= up;
    Googelon.bottom -= up;
    Googelon.dig = Googelon.oldDig = 0;
    Googelon.regrown = LARVA;
    Googelon.sprout = Googelon.burst = Googelon.vine = 0;
    Googelon.speed = playerTuning().speed;
}

static void say(struct monsterInfo * m, const char * text)
{
    if (m == &Googelon)
	announce(text);
}

static void spin(struct monsterInfo * m, int time)
{
    m->regrown = COCOON;
    m->sprout = time;
    say(m, T(cocoon));
}

static void hatch(struct monsterInfo * m, float x, float z)
{
    m->regrown = BUTTERFLY;
    m->sprout = 0;
    m->speed = ((m == &Googelon) ? playerTuning().speed : monsterTuning(MORPHAX)->speed) * WINGPART;
    sweep(x, z, 0, m, HATCHRANGE, PI, 3, 5, 1, 100);
    say(m, T(butterfly));
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + MORPHAX, AL_FALSE, x, 0, z);
#endif
}

/* nothing moves in a cocoon: called before the monsters are moved */

void holdCocoon(struct monsterInfo * m)
{
    if (inCocoon(m))
	m->monsterGo = m->monsterBack = m->beamOn = 0;
}

static void growOne(struct monsterInfo * m, float x, float z)
{
    float most = (m == &Googelon) ? maxEnergy() : MAXLIFE;
    int eaten;

    if (!isMorph(m) || m->monsterIsDead)
	return;
    if ((m->vine > 0) && !isButterfly(m))	/* flyOne() does it for the butterfly */
	m->vine -= 1;
    switch (m->regrown)
	{
	case LARVA:
	    eaten = (m == &Googelon) ? Googelon.monsterScore - lastScore : 1;
	    if (mode == PLAYMODE)
		m->sprout += (eaten > 0) ? eaten : 0;
	    if ((m->sprout >= ((m == &Googelon) ? MEALS : RIVALMEALS)) && !((m == &Googelon) && isSwimming()))
		spin(m, COCOONTIME);
	    break;

	case COCOON:
	    m->energyRemaining += COCOONFOOD;
	    if (m->energyRemaining > most)
		m->energyRemaining = most;
	    if (--m->sprout <= 0)
		hatch(m, x, z);
	    break;
	}
}

void updateMorphax(void)
{
    struct targetInfo * r;

    growOne(&Googelon, 0, 0);
    lastScore = Googelon.monsterScore;
    for (r = targets->next; r != NULL; r = r->next)
	growOne(&r->monster, r->x, r->z);
}

/* the usual attack: jaws, then powder */

void updateJaws(float x, float z, int horz, struct monsterInfo * m)
{
    float more = (m == &Googelon) ? upgradeRange() * mutantRange(m) : 1;
    int hits;

    if (m->vine > 0)
	return;
    m->vine = isButterfly(m) ? POWDERTIME : BITETIME;
#ifdef SOUND
    doSoundAt(getFreeSource(), isButterfly(m) ? FLAP : SWIPE, AL_FALSE, x, 0, z);
#endif
    if (isButterfly(m))
	sweep(x, z, horz, m, POWDERREACH * more, 0.65, 5, 3, 1, 35);
    else
	{
	hits = sweep(x, z, horz, m, BITEREACH * more, 0.8, 1.6, 4, 1, 25);
	m->energyRemaining += BITEFOOD * ((hits > 4) ? 4 : hits);
	}
}

/* the special attack: a cloud wider and wider, of silk or of powder */

void spreadCloud(int step)
{
    if (step % 8 == 0)
	sweep(0, 0, 0, &Googelon, 1.6 + 0.8 * (step / 8), PI, 5, 5, 2, 120);
}

/* the second one: the metamorphosis at once, or a new bloom */

void bloom(void)
{
    if (!isButterfly(&Googelon))
	{
	spin(&Googelon, SHORTTIME);
	return;
	}
    sweep(0, 0, 0, &Googelon, 4, PI, 5, 10, 2, 150);
    Googelon.energyRemaining += BLOOMFOOD;
    if (Googelon.energyRemaining > maxEnergy())
	Googelon.energyRemaining = maxEnergy();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static float green[4] = {0.45, 0.72, 0.15, 1}, lime[4] = {0.65, 0.85, 0.25, 1}, spot[4] = {1, 0.75, 0.1, 1},
    dark[4] = {0.12, 0.1, 0.14, 1}, horn[4] = {0.95, 0.4, 0.05, 1}, eye[4] = {1, 0.95, 0.8, 1},
    silk[4] = {0.93, 0.92, 0.85, 1}, shadeSilk[4] = {0.78, 0.77, 0.68, 1}, body[4] = {0.3, 0.2, 0.32, 1};

static void drawHead(float open)
{
    int side;

    makercube(0, 0, 0, 0.15, 0.13, 0.13, dark);
    for (side = -1; side < 2; side += 2)
	{
	makercube(side * 0.09, 0.05, 0.11, 0.05, 0.05, 0.04, eye);
	makercube(side * 0.09, 0.05, 0.15, 0.02, 0.025, 0.01, horn);
	makercube(side * (0.05 + open), -0.08, 0.17, 0.025, 0.03, 0.06, horn);
	}
}

static void drawLarva(struct monsterInfo * m, int counter)
{
    float walk = (m->monsterGo || m->monsterBack) ? 1 : 0.15, y, z, r;
    int i, side;

    /* seven rings, the first three of which stand up */
    for (i = 0; i < 7; i++)
	{
	r = 0.25 - 0.015 * abs(i - 3);
	z = 0.32 - 0.24 * i;
	y = PLANEY + 0.25 + 0.05 * walk * sin(counter * 0.45 - i * 0.9);
	if (i < 3)
	    {
	    y += 0.27 * (3 - i);
	    z -= 0.09 * (3 - i);
	    }
	makercube(0, y, z, r, 0.8 * r, 0.12, (i % 2) ? lime : green);
	makercube(0, y, z, 0.8 * r, r, 0.12, (i % 2) ? lime : green);
	makercube(0, y + r, z, 0.05, 0.05, 0.05, horn);
	for (side = -1; side < 2; side += 2)
	    {
	    makercube(side * r, y, z, 0.02, 0.06, 0.06, spot);
	    makercube(side * 0.15, y - r - 0.02, z + 0.03 * sin(counter * 0.45 - i), 0.04, 0.06, 0.04, dark);
	    }
	}
    glPushMatrix();
    glTranslatef(0, PLANEY + 1.27 + 0.05 * walk * sin(counter * 0.45), 0.2);
    glRotatef(0.06 * m->headVertRotate, 1, 0, 0);
    drawHead(m->beamOn ? 0.06 * fabs(sin(counter * 0.7)) : 0.02);
    makercube(0.08, 0.2, -0.02, 0.02, 0.1, 0.02, horn);
    makercube(-0.08, 0.2, -0.02, 0.02, 0.1, 0.02, horn);
    glPopMatrix();
}

static void drawCocoon(struct monsterInfo * m, int counter)
{
    static const float wide[7] = {0.2, 0.33, 0.4, 0.4, 0.35, 0.26, 0.13};
    float beat = 1 + 0.04 * sin(counter * (m->sprout < 30 ? 1.3 : 0.35)), a;
    int i;

    for (i = 0; i < 7; i++)
	{
	makercube(0, PLANEY + 0.12 + 0.2 * i, 0, wide[i] * beat, 0.1, 0.7 * wide[i] * beat, (i % 2) ? silk : shadeSilk);
	makercube(0, PLANEY + 0.12 + 0.2 * i, 0, 0.7 * wide[i] * beat, 0.1, wide[i] * beat, (i % 2) ? shadeSilk : silk);
	}
    glBegin(GL_LINES);
    glColor3fv(silk);
    for (i = 0; i < 8; i++)
	{
	a = i * TWOPI / 8;
	glVertex3f(0.2 * sin(a), PLANEY + 1.2, 0.2 * cos(a));
	glVertex3f(0.85 * sin(a), PLANEY, 0.85 * cos(a));
	}
    glEnd();
}

/* half of the wings, on the side of x > 0; flat, from the back of the body */

static void drawWing(void)
{
    static const float top[7][2] = {{0, 0.1}, {0.35, 0.55}, {0.8, 0.8}, {1.15, 0.72}, {1.12, 0.4}, {0.85, 0.05}, {0, -0.05}},
	low[6][2] = {{0, -0.02}, {0.75, 0.02}, {0.85, -0.3}, {0.62, -0.65}, {0.4, -0.95}, {0, -0.2}};
    float c, s;
    int i, k;

    for (k = 0; k < 2; k++)
	{
	/* a dark border, then the colors, on both sides of it */
	s = k ? 0.82 : 1;
	for (i = k ? -1 : 0; i <= k; i += 2)
	    {
	    glBegin(GL_TRIANGLE_FAN);
	    if (k)
		glColor3f(0.1, 0.75, 0.75);
	    else
		glColor3fv(dark);
	    glVertex3f(0.5 * s + 0.04 * k, 0.012 * i, 0.38);
	    for (c = 0; c <= 7; c++)
		{
		if (k)
		    glColor3f(0.95, 0.35 + 0.05 * c, 0.1);
		glVertex3f(0.5 + (top[(int) c % 7][0] - 0.5) * s, 0.012 * i, 0.38 + (top[(int) c % 7][1] - 0.38) * s);
		}
	    glEnd();
	    glBegin(GL_TRIANGLE_FAN);
	    if (k)
		glColor3f(1, 0.85, 0.2);
	    else
		glColor3fv(dark);
	    glVertex3f(0.45, 0.012 * i, -0.3);
	    for (c = 0; c <= 6; c++)
		{
		if (k)
		    glColor3f(0.75, 0.15 + 0.04 * c, 0.45);
		glVertex3f(0.45 + (low[(int) c % 6][0] - 0.45) * s, 0.012 * i, -0.3 + (low[(int) c % 6][1] + 0.3) * s);
		}
	    glEnd();
	    }
	}
    /* an eye which frightens */
    for (i = -1; i < 2; i += 2)
	for (k = 0; k < 2; k++)
	    {
	    glBegin(GL_TRIANGLE_FAN);
	    glColor3fv(k ? dark : eye);
	    glVertex3f(0.8, (0.016 + 0.004 * k) * i, 0.48);
	    for (c = 0; c <= 10; c++)
		glVertex3f(0.8 + (k ? 0.06 : 0.12) * sin(c * TWOPI / 10), (0.016 + 0.004 * k) * i, 0.48 + (k ? 0.06 : 0.12) * cos(c * TWOPI / 10));
	    glEnd();
	    }
}

static void drawButterfly(struct monsterInfo * m, int counter)
{
    float flap = isFlying(m) ? 38 * sin((counter + blend) * 0.55) - 8 : -28 + 14 * sin((counter + blend) * 0.12), t, a, r, x;
    int i;

    glPushMatrix();
    glTranslatef(0, PLANEY + 0.75, 0);
    glRotatef(isFlying(m) ? -8 : -38, 1, 0, 0);
    makercube(0, 0, 0.12, 0.13, 0.13, 0.18, body);
    makercube(0, 0.0, -0.18, 0.1, 0.1, 0.14, spot);
    makercube(0, 0.0, -0.42, 0.085, 0.085, 0.12, body);
    makercube(0, 0.0, -0.62, 0.06, 0.06, 0.1, spot);
    glPushMatrix();
    glTranslatef(0, 0.06, 0.4);
    glRotatef((isFlying(m) ? 8 : 38) + 0.06 * m->headVertRotate, 1, 0, 0);
    drawHead(0.01);
    glBegin(GL_LINES);
    glColor3fv(horn);
    glVertex3f(0.05, 0.1, 0);
    glVertex3f(0.25, 0.42, 0.12);
    glVertex3f(-0.05, 0.1, 0);
    glVertex3f(-0.25, 0.42, 0.12);
    glEnd();
    makercube(0.25, 0.42, 0.12, 0.03, 0.03, 0.03, horn);
    makercube(-0.25, 0.42, 0.12, 0.03, 0.03, 0.03, horn);
    glPopMatrix();
    for (i = 0; i < 6; i++)
	makercube(((i % 2) ? -1 : 1) * 0.13, -0.17, 0.22 - 0.1 * (i / 2), 0.015, 0.1, 0.015, dark);
    glPushMatrix();
    glTranslatef(0.06, 0.1, 0);
    glRotatef(flap, 0, 0, 1);
    drawWing();
    glPopMatrix();
    glPushMatrix();
    glScalef(-1, 1, 1);
    glTranslatef(0.06, 0.1, 0);
    glRotatef(flap, 0, 0, 1);
    drawWing();
    glPopMatrix();
    glPopMatrix();

    /* the powder which its wings throw forward */
    if (!m->beamOn || m->monsterIsDead)
	return;
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBegin(GL_QUADS);
    for (i = 0; i < 45; i++)
	{
	t = fmod((counter + blend) * 0.05 + i * 0.618, 1);
	a = 0.55 * sin(i * 12.9);
	r = 0.4 + POWDERREACH * t;
	x = 0.03 + 0.05 * t;
	glColor4f(1, 0.75 + 0.2 * sin(i), 0.25 + 0.3 * (i % 3), 0.9 * (1 - t));
	/* it falls to the ground from where it flies */
	a = r * sin(a);
	r = sqrt(r * r - a * a);
	glVertex3f(a - x, PLANEY + 0.9 - (0.5 + flyHeight(m, blend)) * t + 0.25 * sin(i * 5.3), r);
	glVertex3f(a, PLANEY + 0.9 - x - (0.5 + flyHeight(m, blend)) * t + 0.25 * sin(i * 5.3), r);
	glVertex3f(a + x, PLANEY + 0.9 - (0.5 + flyHeight(m, blend)) * t + 0.25 * sin(i * 5.3), r);
	glVertex3f(a, PLANEY + 0.9 + x - (0.5 + flyHeight(m, blend)) * t + 0.25 * sin(i * 5.3), r);
	}
    glEnd();
}

void drawMorphax(struct monsterInfo m, int counter, int detail)
{
    float r, a, t;
    int i;

    glPushMatrix();
    glRotatef(0.1 * m.headHorzRotate, 0, 1, 0);
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_DEPTH_BUFFER_BIT | GL_LINE_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel((detail > 0) ? GL_SMOOTH : GL_FLAT);
    if (m.regrown == BUTTERFLY)
	drawButterfly(&m, counter);
    else if (m.regrown == COCOON)
	drawCocoon(&m, counter);
    else
	drawLarva(&m, counter);

    /* the cloud of its special attack */
    if ((m.monsterID == Googelon.monsterID) && (specialTime() > 0) && !m.monsterIsDead)
	{
	t = 1 - specialTime() / 40.0;
	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	glPointSize(4);
	glBegin(GL_POINTS);
	for (i = 0; i < 160; i++)
	    {
	    a = i * 2.4 + 3 * t;
	    r = (0.4 + 4.4 * t) * sqrt(((i * 37) % 100) / 100.0);
	    glColor4f(1, 0.9, (m.regrown == BUTTERFLY) ? 0.3 : 0.85, 1 - 0.7 * t);
	    glVertex3f(r * sin(a), PLANEY + 0.1 + 0.9 * ((i * 53) % 100) / 100.0, r * cos(a));
	    }
	glEnd();
	}
    glPopAttrib();
    if (!m.monsterIsDead && (detail > 0) && !isFlying(&m))
	{
	glColor4fv(dark);
	drawShadow(0, (m.regrown == LARVA) ? -0.35 : 0, 0.32, (m.regrown == LARVA) ? 0.9 : 0.35);
	}
    glPopMatrix();
}
