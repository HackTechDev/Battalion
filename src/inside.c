/*
 * inside.c
 * a damaged building has lost a piece of its wall: the floors, the furniture
 * and the lamps can be seen through the hole. Drawn only
 *
 * The buildings are closed boxes: the hole is marked in the stencil buffer
 * where it can be seen, the depth is erased there, then the rooms are drawn.
 */

#include "game.h"

#define DEEP	    0.5	    /* of the rooms */
#define SLAB	    0.022   /* half of the thickness of a floor */
#define EDGES	    14

static float wall;	    /* distance of the wall which is open */
static float halfWidth, bottom, top;
static float holeX[EDGES], holeY[EDGES];

/* the wall which receives the first hit is the one which opens: 1 to 4, */
/* in the order +z, +x, -z, -x                                            */

void openWall(struct tree * t, struct monsterInfo * m)
{
    struct targetInfo * target;
    float x = 0, z = 0;

    if (t->opened)
	return;
    for (target = targets->next; target != NULL; target = target->next)
	if (&target->monster == m)
	    {
	    x = target->x;
	    z = target->z;
	    }
    x -= t->x;
    z -= t->z;
    t->opened = (fabs(z) >= fabs(x)) ? ((z >= 0) ? 1 : 3) : ((x >= 0) ? 2 : 4);
}

static unsigned int chance(int number, int which)
{
    unsigned int n = number * 7919u + which * 104729u + 17;

    n = (n ^ (n >> 7)) * 2654435761u;
    return((n >> 13) & 0xffff);
}

/* a box without its back; the faces have not the same light */

static void block(float x, float y, float z, float w, float h, float d, float r, float g, float b)
{
    glBegin(GL_QUADS);
    glColor3f(r, g, b);
    glVertex3f(x - w, y - h, z + d);
    glVertex3f(x + w, y - h, z + d);
    glVertex3f(x + w, y + h, z + d);
    glVertex3f(x - w, y + h, z + d);
    glColor3f(1.15 * r, 1.15 * g, 1.15 * b);
    glVertex3f(x - w, y + h, z + d);
    glVertex3f(x + w, y + h, z + d);
    glVertex3f(x + w, y + h, z - d);
    glVertex3f(x - w, y + h, z - d);
    glColor3f(0.7 * r, 0.7 * g, 0.7 * b);
    glVertex3f(x + w, y - h, z + d);
    glVertex3f(x + w, y - h, z - d);
    glVertex3f(x + w, y + h, z - d);
    glVertex3f(x + w, y + h, z + d);
    glVertex3f(x - w, y - h, z - d);
    glVertex3f(x - w, y - h, z + d);
    glVertex3f(x - w, y + h, z + d);
    glVertex3f(x - w, y + h, z - d);
    glEnd();
}

static void drawHole(void)
{
    int i;

    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0, (bottom + top) / 2, wall + 0.015);
    for (i = 0; i <= EDGES; i++)
	glVertex3f(holeX[i % EDGES], holeY[i % EDGES], wall + 0.015);
    glEnd();
}

/* one storey, from this height to this one */

static void drawRoom(struct tree * t, int storey, float low, float high, int lit)
{
    static const float papers[6][3] = {{0.78, 0.7, 0.5}, {0.5, 0.65, 0.7}, {0.75, 0.55, 0.5}, {0.6, 0.7, 0.5}, {0.72, 0.72, 0.68}, {0.62, 0.55, 0.7}};
    static const float cloths[4][3] = {{0.65, 0.15, 0.12}, {0.15, 0.3, 0.6}, {0.2, 0.45, 0.2}, {0.75, 0.55, 0.15}};
    int n = chance(t->number, storey), side;
    const float * p = papers[n % 6], * c = cloths[(n >> 4) % 4];
    float light = lit ? 1 : 0.6, back = wall - DEEP, floor = low + SLAB, x, h = high - low;

    /* the walls */
    glBegin(GL_QUADS);
    glColor3f(light * p[0], light * p[1], light * p[2]);
    glVertex3f(-halfWidth, low, back);
    glVertex3f(halfWidth, low, back);
    glVertex3f(halfWidth, high, back);
    glVertex3f(-halfWidth, high, back);
    for (side = -1; side <= 1; side += 2)
	{
	light *= 0.85;
	glColor3f(light * p[0], light * p[1], light * p[2]);
	glVertex3f(side * halfWidth, low, back);
	glVertex3f(side * halfWidth, low, wall);
	glVertex3f(side * halfWidth, high, wall);
	glVertex3f(side * halfWidth, high, back);
	}
    glEnd();
    light = lit ? 1 : 0.6;
    block(0, low, wall - DEEP / 2, halfWidth, SLAB, DEEP / 2 - 0.01, 0.4 * light, 0.24 * light, 0.13 * light);
    /* its edge, broken */
    block(0, low, wall - 0.012, halfWidth, SLAB, 0.004, 0.75, 0.73, 0.68);

    /* what was in it */
    x = ((n >> 6) & 1) ? 0.11 : -0.11;
    switch ((n >> 8) % 4)
	{
	case 0:	/* a table and two chairs */
	    block(x, floor + 0.09, wall - 0.15, 0.09, 0.012, 0.075, 0.8 * light, 0.6 * light, 0.35 * light);
	    block(x, floor + 0.04, wall - 0.15, 0.012, 0.04, 0.012, 0.35 * light, 0.22 * light, 0.1 * light);
	    block(x - 0.12, floor + 0.05, wall - 0.15, 0.028, 0.055, 0.04, c[0] * light, c[1] * light, c[2] * light);
	    block(x + 0.12, floor + 0.05, wall - 0.15, 0.028, 0.055, 0.04, c[0] * light, c[1] * light, c[2] * light);
	    break;
	case 1:	/* a bed */
	    block(x, floor + 0.035, wall - 0.15, 0.07, 0.03, 0.12, c[0] * light, c[1] * light, c[2] * light);
	    block(x, floor + 0.075, wall - 0.24, 0.05, 0.012, 0.03, 0.95 * light, 0.95 * light, 0.9 * light);
	    block(x, floor + 0.08, wall - 0.28, 0.075, 0.08, 0.01, 0.4 * light, 0.25 * light, 0.12 * light);
	    break;
	case 2:	/* a sofa and a television */
	    block(x, floor + 0.03, wall - 0.2, 0.1, 0.03, 0.05, c[0] * light, c[1] * light, c[2] * light);
	    block(x, floor + 0.08, wall - 0.26, 0.1, 0.06, 0.015, 0.8 * c[0] * light, 0.8 * c[1] * light, 0.8 * c[2] * light);
	    block(-x, floor + 0.07, wall - 0.26, 0.055, 0.04, 0.01, 0.1, 0.1, 0.12);
	    if (lit)
		block(-x, floor + 0.07, wall - 0.25, 0.045, 0.03, 0.005, 0.45, 0.7, 0.95);
	    break;
	case 3:	/* offices */
	    block(x, floor + 0.05, wall - 0.15, 0.09, 0.05, 0.04, 0.7 * light, 0.7 * light, 0.72 * light);
	    block(x, floor + 0.13, wall - 0.17, 0.035, 0.028, 0.01, lit ? 0.6 : 0.15, lit ? 0.9 : 0.15, lit ? 0.7 : 0.18);
	    block(-x, floor + 0.1, wall - 0.25, 0.05, 0.1, 0.03, 0.4 * light, 0.42 * light, 0.45 * light);
	    break;
	}
    /* a shelf, a picture, and the lamp */
    block(-x, floor + 0.6 * h, back + 0.02, 0.05, 0.035, 0.01, c[2] * light, c[0] * light, c[1] * light);
    block(0, high - 0.05, wall - 0.22, 0.03, 0.015, 0.03, lit ? 1 : 0.4, lit ? 0.95 : 0.4, lit ? 0.6 : 0.35);
}

/* t is damaged, and its middle is in x, y, z */

void drawInside(struct tree * t, float x, float y, float z)
{
    static int bits = -1;
    float wallX, wallZ, storeyFrom, storeyStep, low, high, a, r, middle, tall;
    int storeys, i, lit;

    if ((lod < 1) || (t->opened == 0) || glIsEnabled(GL_STENCIL_TEST) || !buildingWalls(t->treeshape, &wallX, &wallZ, &storeys, &storeyFrom, &storeyStep))
	return;
    if (bits < 0)
	glGetIntegerv(GL_STENCIL_BITS, &bits);
    if (bits < 1)
	return;

    if (storeyStep == 0)
	storeyStep = storeyFrom + 0.1;
    wall = (t->opened % 2) ? wallZ : wallX;
    halfWidth = ((t->opened % 2) ? wallX : wallZ) - 0.02;
    /* it is wider after another hit, and lets the roof hold */
    tall = storeyFrom + (storeys - 0.5) * storeyStep;
    middle = 0.1 + 0.5 * (tall - 0.1);
    bottom = 0.06;
    top = tall;
    r = (t->wounds > 1) ? 1.1 : 0.9;
    for (i = 0; i < EDGES; i++)
	{
	float jag = 0.88 + 0.12 * (chance(t->number, 50 + i) % 100) / 100.0;

	a = i * TWOPI / EDGES;
	holeX[i] = 0.98 * halfWidth * r * jag * cos(a) * 1.15;
	holeY[i] = middle + (tall - 0.1) / 2 * r * jag * sin(a) * 1.15;
	if (fabs(holeX[i]) > halfWidth)
	    holeX[i] = (holeX[i] > 0) ? halfWidth : -halfWidth;
	if (holeY[i] < bottom)
	    holeY[i] = bottom;
	if (holeY[i] > top)
	    holeY[i] = top;
	}

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_LINE_BIT | GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(x, y, z);
    leanBuilding(t);
    glRotatef(90 * (t->opened - 1), 0, 1, 0);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glShadeModel(GL_FLAT);

    /* where can the hole be seen? */
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0x80);
    glStencilFunc(GL_ALWAYS, 0x80, 0x80);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    drawHole();

    /* nothing is there any more */
    glStencilFunc(GL_EQUAL, 0x80, 0x80);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_ALWAYS);
    glDepthRange(1, 1);
    glColor3f(0.12, 0.1, 0.09);
    drawHole();
    glDepthRange(0, 1);
    glDepthFunc(GL_LEQUAL);

    lit = hasPower(t->x, t->z);
    for (i = 0; i < storeys; i++)
	{
	low = (i == 0) ? 0.03 : storeyFrom + (i - 0.5) * storeyStep;
	high = storeyFrom + (i + 0.5) * storeyStep;
	drawRoom(t, i, low, high, lit && ((chance(t->number, 20 + i) % 100) < 100 / t->wounds));
	}

    /* the hole is not marked any more */
    glDepthFunc(GL_ALWAYS);
    glDepthMask(GL_FALSE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glStencilOp(GL_ZERO, GL_ZERO, GL_ZERO);
    drawHole();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_STENCIL_TEST);
    glStencilMask(0xff);

    /* the broken bricks around it */
    for (i = 0; i < EDGES; i++)
	block(holeX[i], holeY[i], wall, 0.018 + 0.008 * (i % 3), 0.014 + 0.007 * (i % 2), 0.02, 0.42, 0.3 + 0.03 * (i % 3), 0.24);

    glPopMatrix();
    glPopAttrib();
}
