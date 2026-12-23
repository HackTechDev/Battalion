/*
 * landmarks.c
 * the buildings of the volcanic island, of the polar base, of Neopolis, of
 * Lacustria, of Sablonia and of Luna-Park,
 * the palm trees and the volcano
 */

#include "game.h"

#define SIDES 16

/* a slice of a cone, lit from one side; from the bottom to the top */

static void cone(float x, float z, float y1, float r1, float y2, float r2, const float * color)
{
    float s, c, shade;
    int i;

    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= SIDES; i++)
	{
	s = sin(i * TWOPI / SIDES);
	c = cos(i * TWOPI / SIDES);
	shade = 0.78 + 0.14 * s + 0.1 * c;
	glColor3f(color[0] * shade, color[1] * shade, color[2] * shade);
	glVertex3f(x + r1 * s, y1, z + r1 * c);
	glVertex3f(x + r2 * s, y2, z + r2 * c);
	}
    glEnd();
}

/* half of a sphere */

static void dome(float x, float y, float z, float r, float h, const float * color)
{
    int i;

    for (i = 0; i < 5; i++)
	cone(x, z, y + h * sin(i * PI / 10), r * cos(i * PI / 10),
	     y + h * sin((i + 1) * PI / 10), r * cos((i + 1) * PI / 10), color);
}

static void begin(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel((lod > 0) ? GL_SMOOTH : GL_FLAT);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the island                                                       */

static void hut(void)
{
    static float wood[4] = {0.5, 0.32, 0.16, 1}, wall[4] = {0.78, 0.6, 0.36, 1};
    static float straw[4] = {0.82, 0.7, 0.3, 1}, dark[4] = {0.12, 0.08, 0.05, 1};
    int i, j;

    for (i = -1; i < 2; i += 2)
	for (j = -1; j < 2; j += 2)
	    makercube(0.2 * i, 0.08, 0.2 * j, 0.025, 0.08, 0.025, wood);
    makercube(0, 0.18, 0, 0.3, 0.02, 0.3, wood);
    makercube(0, 0.32, 0, 0.22, 0.13, 0.22, wall);
    makercube(0, 0.29, 0.225, 0.06, 0.09, 0.005, dark);
    begin();
    cone(0, 0, 0.42, 0.4, 0.75, 0.0, straw);
    glPopAttrib();
}

/* a pyramid with steps, and a fire on the top */

static void temple(int counter)
{
    static float stone[4] = {0.62, 0.56, 0.44, 1}, light[4] = {0.72, 0.66, 0.52, 1};
    static float dark[4] = {0.1, 0.08, 0.07, 1}, fire[4] = {1, 0.55, 0.05, 1};
    int i;

    for (i = 0; i < 4; i++)
	makercube(0, 0.12 + 0.24 * i, 0, 0.46 - 0.1 * i, 0.12, 0.46 - 0.1 * i, (i % 2) ? light : stone);
    makercube(0, 0.48, 0.3, 0.07, 0.48, 0.17, light);
    makercube(0, 1.06, 0, 0.12, 0.1, 0.12, stone);
    makercube(0, 1.05, 0.12, 0.05, 0.07, 0.005, dark);
    fire[1] = 0.45 + 0.2 * sin(counter * 0.4);
    makercube(0, 1.2, 0, 0.05, 0.05 + 0.02 * sin(counter * 0.7), 0.05, fire);
}

void drawPalm(float x, float y, float z)
{
    static float trunk[4] = {0.5, 0.36, 0.2, 1};
    float a, bend = 0.05 * sin(x * 7 + z * 3);
    int i;

    for (i = 0; i < 4; i++)
	makercube(x + bend * i, y + 0.12 + 0.24 * i, z, 0.045 - 0.005 * i, 0.12, 0.045 - 0.005 * i, trunk);
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    x += bend * 3;
    glBegin(GL_TRIANGLES);
    for (i = 0; i < 7; i++)
	{
	a = i * TWOPI / 7 + z;
	glColor3f(0.1, 0.42 + 0.05 * (i % 3), 0.1);
	glVertex3f(x + 0.03 * cos(a), y + 0.95, z - 0.03 * sin(a));
	glVertex3f(x + 0.3 * sin(a) + 0.08 * cos(a), y + 1.02, z + 0.3 * cos(a) - 0.08 * sin(a));
	glVertex3f(x + 0.3 * sin(a) - 0.08 * cos(a), y + 1.02, z + 0.3 * cos(a) + 0.08 * sin(a));
	glVertex3f(x + 0.3 * sin(a) + 0.08 * cos(a), y + 1.02, z + 0.3 * cos(a) - 0.08 * sin(a));
	glVertex3f(x + 0.3 * sin(a) - 0.08 * cos(a), y + 1.02, z + 0.3 * cos(a) + 0.08 * sin(a));
	glVertex3f(x + 0.52 * sin(a), y + 0.82, z + 0.52 * cos(a));
	}
    glEnd();
    glPopAttrib();
}

/* the middle of the volcano; the pieces around only stop the walkers */

void drawVolcano(void)
{
    static const float ash[3] = {0.3, 0.26, 0.25}, rock[3] = {0.4, 0.3, 0.26}, red[3] = {0.55, 0.22, 0.12};
    float a, r, t = mainCounter * 0.06;
    int i, j;

    begin();
    cone(0, 0, 0, 2.6, 0.7, 1.75, ash);
    cone(0, 0, 0.7, 1.75, 1.7, 0.95, rock);
    cone(0, 0, 1.7, 0.95, 2.3, 0.6, red);
    cone(0, 0, 2.3, 0.6, 2.05, 0.42, red);

    /* the lava in the crater, and on the slopes */
    glBegin(GL_TRIANGLE_FAN);
    glColor3f(1, 0.75 + 0.15 * sin(t), 0.1);
    glVertex3f(0, 2.06, 0);
    glColor3f(1, 0.3, 0.02);
    for (i = 0; i <= SIDES; i++)
	glVertex3f(0.45 * sin(i * TWOPI / SIDES), 2.06, 0.45 * cos(i * TWOPI / SIDES));
    glEnd();
    for (i = 0; i < 4; i++)
	{
	static const float radius[6] = {0.6, 0.95, 1.35, 1.75, 2.1, 2.5};
	static const float height[6] = {2.31, 1.71, 1.21, 0.71, 0.42, 0.09};

	glBegin(GL_QUAD_STRIP);
	for (j = 0; j < 6; j++)
	    {
	    a = i * 1.7 + 0.12 * sin(j * 1.9 + i);
	    r = radius[j] + 0.015;
	    glColor3f(1, 0.35 + 0.25 * sin(t * 2 - j + i), 0.03);
	    glVertex3f(r * sin(a - 0.07), height[j] + 0.02, r * cos(a - 0.07));
	    glVertex3f(r * sin(a + 0.07), height[j] + 0.02, r * cos(a + 0.07));
	    }
	glEnd();
	}
    glPopAttrib();
}

/* the volcano smokes all the time */

void updateLandmarks(void)
{
    struct tree * t;

    if (mainCounter % 12)
	return;
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 3) && (t->treeshape == VOLCANOSHAPE) && (fabs(t->x) < PLANESIZE) && (fabs(t->z) < PLANESIZE))
	    smokeTank(t->x, PLANEY + 2.4, t->z, 0);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the polar base                                                   */

static void igloo(void)
{
    static const float snow[3] = {0.92, 0.95, 1}, ice[3] = {0.7, 0.82, 0.95};
    static float dark[4] = {0.12, 0.16, 0.25, 1}, white[4] = {0.85, 0.9, 0.97, 1};

    begin();
    cone(0, 0, 0, 0.4, 0.1, 0.4, ice);
    dome(0, 0.1, 0, 0.4, 0.34, snow);
    glPopAttrib();
    makercube(0, 0.12, 0.42, 0.11, 0.12, 0.12, white);
    makercube(0, 0.1, 0.545, 0.07, 0.09, 0.005, dark);
}

/* a laboratory on stilts, above the snow */

static void station(int counter)
{
    static float red[4] = {0.82, 0.16, 0.1, 1}, white[4] = {0.9, 0.92, 0.95, 1};
    static float steel[4] = {0.5, 0.54, 0.6, 1}, glass[4] = {0.95, 0.85, 0.4, 1};
    int i, j;

    for (i = -1; i < 2; i += 2)
	for (j = -1; j < 2; j += 2)
	    makercube(0.24 * i, 0.15, 0.2 * j, 0.03, 0.15, 0.03, steel);
    makercube(0, 0.44, 0, 0.36, 0.14, 0.3, red);
    makercube(0, 0.6, 0, 0.32, 0.03, 0.26, white);
    for (i = -1; i < 2; i++)
	for (j = -1; j < 2; j += 2)
	    makercube(0.2 * i, 0.46, 0.302 * j, 0.06, 0.05, 0.004, glass);
    makercube(-0.2, 0.85, 0, 0.012, 0.25, 0.012, steel);
    glPushMatrix();
    glTranslatef(0.12, 0.63, 0);
    glRotatef(counter * 3, 0, 1, 0);
    makercube(0, 0.05, 0, 0.02, 0.06, 0.02, steel);
    makercube(0, 0.18, 0.03, 0.16, 0.08, 0.015, white);
    glPopMatrix();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* Neopolis                                                         */

/* a glass tower with bright edges */

static void neonTower(int counter, int floors)
{
    static float glass[4] = {0.12, 0.2, 0.38, 1}, dark[4] = {0.07, 0.1, 0.2, 1};
    static float neonOn[4] = {0.1, 0.95, 1, 1}, pinkOn[4] = {1, 0.2, 0.75, 1}, off[4] = {0.25, 0.27, 0.3, 1};
    float * neon = (counter < 0) ? off : neonOn, * pink = (counter < 0) ? off : pinkOn;
    float half = 0.6 + 0.2 * floors;
    int i, j;

    makercube(0, half, 0, 0.3, half, 0.3, glass);
    makercube(0, 2 * half + 0.15, 0, 0.2, 0.15, 0.2, dark);
    for (i = -1; i < 2; i += 2)
	for (j = -1; j < 2; j += 2)
	    makercube(0.3 * i, half, 0.3 * j, 0.018, half + 0.01, 0.018, neon);
    for (i = 0; i < 3 + floors; i++)
	makercube(0, 0.3 + 0.4 * i, 0, 0.306, 0.015, 0.306, (i == counter / 10 % (3 + floors)) ? neon : pink);
    makercube(0, 2 * half + 0.45, 0, 0.012, 0.15, 0.012, neon);
}

/* a needle, with a ring which turns around it */

static void spire(int counter)
{
    static const float steel[3] = {0.75, 0.8, 0.88}, blue[3] = {0.15, 0.75, 1};
    float a;
    int i;

    begin();
    cone(0, 0, 0, 0.32, 0.5, 0.12, steel);
    cone(0, 0, 0.5, 0.12, 1.2, 0.07, steel);
    cone(0, 0, 1.2, 0.07, 1.3, 0.24, blue);
    cone(0, 0, 1.3, 0.24, 1.42, 0.05, steel);
    cone(0, 0, 1.42, 0.05, 2, 0, steel);
    glPopAttrib();
    for (i = 0; i < 10; i++)
	{
	static float light[4] = {1, 0.85, 0.2, 1}, metal[4] = {0.55, 0.6, 0.7, 1};

	a = i * TWOPI / 10 + counter * 0.03;
	makercube(0.42 * sin(a), 0.85, 0.42 * cos(a), 0.05, 0.025, 0.05, ((i % 2) && (counter >= 0)) ? light : metal);
	}
}

/* a garden under glass */

static void biodome(void)
{
    static const float green[3] = {0.2, 0.7, 0.3}, white[3] = {0.8, 0.85, 0.9}, glass[3] = {0.55, 0.85, 0.95};
    int i;

    begin();
    cone(0, 0, 0, 0.46, 0.12, 0.46, white);
    for (i = 0; i < 5; i++)
	cone(0.22 * sin(i * 1.3), 0.22 * cos(i * 1.3), 0.1, 0.12, 0.42, 0, green);
    if (lod > 0)
	{
	glEnable(GL_BLEND);
	for (i = 0; i < 5; i++)
	    {
	    float a, y1 = 0.12 + 0.42 * sin(i * PI / 10), y2 = 0.12 + 0.42 * sin((i + 1) * PI / 10);
	    float r1 = 0.44 * cos(i * PI / 10), r2 = 0.44 * cos((i + 1) * PI / 10);
	    int j;

	    glBegin(GL_QUAD_STRIP);
	    for (j = 0; j <= SIDES; j++)
		{
		a = j * TWOPI / SIDES;
		glColor4f(glass[0], glass[1], glass[2], (j % 4) ? 0.25 : 0.7);
		glVertex3f(r1 * sin(a), y1, r1 * cos(a));
		glVertex3f(r2 * sin(a), y2, r2 * cos(a));
		}
	    glEnd();
	    }
	}
    glPopAttrib();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* Lacustria, on its piles                                          */

static void stilts(void)
{
    static float wood[4] = {0.42, 0.29, 0.18, 1}, deck[4] = {0.62, 0.46, 0.28, 1};
    static float wall[4] = {0.75, 0.3, 0.22, 1}, white[4] = {0.93, 0.92, 0.86, 1};
    static float roof[4] = {0.3, 0.33, 0.38, 1}, glass[4] = {0.55, 0.75, 0.85, 1};
    int i, j;

    for (i = -1; i < 2; i += 2)
	for (j = -1; j < 2; j += 2)
	    makercube(0.27 * i, 0.16, 0.27 * j, 0.022, 0.16, 0.022, wood);
    makercube(0, 0.33, 0, 0.36, 0.02, 0.36, deck);
    makercube(0, 0.5, -0.04, 0.24, 0.16, 0.22, wall);
    makercube(0, 0.44, 0.19, 0.05, 0.1, 0.012, white);
    for (i = -1; i < 2; i += 2)
	{
	makercube(0.15 * i, 0.53, 0.185, 0.045, 0.045, 0.012, glass);
	makercube(0.33 * i, 0.42, 0.33, 0.012, 0.08, 0.012, white);
	}
    makercube(0, 0.47, 0.34, 0.34, 0.01, 0.01, white);
    /* a ladder down to the water */
    for (i = 0; i < 4; i++)
	makercube(0.2, 0.05 + 0.08 * i, 0.37, 0.05, 0.008, 0.008, wood);
    glColor3f(roof[0], roof[1], roof[2]);
    glBegin(GL_QUADS);
	glVertex3f(-0.28, 0.64, 0.24);	glVertex3f(0.28, 0.64, 0.24);
	glVertex3f(0.28, 0.86, -0.04);	glVertex3f(-0.28, 0.86, -0.04);
	glColor3f(roof[0] * 0.7, roof[1] * 0.7, roof[2] * 0.7);
	glVertex3f(-0.28, 0.64, -0.32);	glVertex3f(0.28, 0.64, -0.32);
	glVertex3f(0.28, 0.86, -0.04);	glVertex3f(-0.28, 0.86, -0.04);
    glEnd();
    glColor3f(0.65, 0.26, 0.19);
    glBegin(GL_TRIANGLES);
    for (i = -1; i < 2; i += 2)
	{
	glVertex3f(0.24 * i, 0.64, 0.2);
	glVertex3f(0.24 * i, 0.64, -0.28);
	glVertex3f(0.24 * i, 0.84, -0.04);
	}
    glEnd();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* Sablonia, in the desert                                          */

static void pyramid(void)
{
    static float stone[4] = {0.86, 0.72, 0.42, 1}, dark[4] = {0.2, 0.14, 0.08, 1}, gold[4] = {1, 0.85, 0.3, 1};
    float r;
    int i;

    for (i = 0; i < 8; i++)
	{
	r = 0.56 - 0.066 * i;
	stone[0] = 0.86 - 0.05 * (i % 2);
	stone[1] = 0.72 - 0.05 * (i % 2);
	makercube(0, 0.06 + 0.12 * i, 0, r, 0.062, r, stone);
	}
    makercube(0, 1.0, 0, 0.045, 0.045, 0.045, gold);
    makercube(0, 0.1, 0.56, 0.08, 0.1, 0.012, dark);
}

static void adobe(void)
{
    static float mud[4] = {0.8, 0.58, 0.36, 1}, light[4] = {0.88, 0.7, 0.48, 1}, wood[4] = {0.4, 0.26, 0.14, 1};
    static float cloth[4] = {0.75, 0.2, 0.18, 1}, blue[4] = {0.2, 0.4, 0.65, 1};
    int i;

    makercube(0, 0.18, 0, 0.32, 0.18, 0.3, mud);
    makercube(-0.1, 0.47, -0.06, 0.2, 0.12, 0.2, light);
    makercube(0, 0.37, 0, 0.33, 0.015, 0.31, light);
    dome(0.2, 0.37, 0.12, 0.1, 0.12, light);
    for (i = -2; i < 3; i++)
	makercube(0.12 * i, 0.3, 0.32, 0.012, 0.012, 0.05, wood);
    makercube(0.06, 0.11, 0.302, 0.05, 0.11, 0.01, blue);
    makercube(-0.2, 0.2, 0.302, 0.035, 0.035, 0.01, wood);
    makercube(-0.1, 0.48, 0.142, 0.03, 0.04, 0.01, wood);
    /* a stall in front of the wall */
    makercube(-0.18, 0.13, 0.38, 0.1, 0.008, 0.08, cloth);
    makercube(-0.27, 0.06, 0.45, 0.008, 0.07, 0.008, wood);
    makercube(-0.09, 0.06, 0.45, 0.008, 0.07, 0.008, wood);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* Luna-Park                                                        */

/* around its axis, along z */

void drawWheel(float angle)
{
    static float steel[4] = {0.9, 0.9, 0.95, 1};
    static float cabins[4][4] = {{0.9, 0.2, 0.2, 1}, {0.95, 0.8, 0.15, 1}, {0.2, 0.6, 0.9, 1}, {0.3, 0.75, 0.3, 1}};
    float a, s, c;
    int i, side;

    for (i = 0; i < 12; i++)
	{
	a = angle * PI / 180 + i * TWOPI / 12;
	s = sin(a);
	c = cos(a);
	glPushMatrix();
	glRotatef(-a * 180 / PI, 0, 0, 1);
	for (side = -1; side < 2; side += 2)
	    {
	    makercube(0, 0.33, 0.07 * side, 0.009, 0.33, 0.009, steel);
	    makercube(0.17, 0.635, 0.07 * side, 0.18, 0.013, 0.01, steel);
	    }
	glPopMatrix();
	/* the cabins hang */
	makercube(0.66 * s, 0.66 * c - 0.05, 0, 0.05, 0.05, 0.055, cabins[i % 4]);
	}
    makercube(0, 0, 0, 0.05, 0.05, 0.12, steel);
}

static void bigWheel(int counter)
{
    static float blue[4] = {0.25, 0.35, 0.6, 1}, base[4] = {0.55, 0.55, 0.6, 1};
    int side, leg;

    makercube(0, 0.03, 0, 0.42, 0.03, 0.26, base);
    for (side = -1; side < 2; side += 2)
	for (leg = -1; leg < 2; leg += 2)
	    {
	    glPushMatrix();
	    glTranslatef(0.17 * leg, 0.45, 0.15 * side);
	    glRotatef(20 * leg, 0, 0, 1);
	    makercube(0, 0, 0, 0.022, 0.46, 0.018, blue);
	    glPopMatrix();
	    }
    glPushMatrix();
    glTranslatef(0, 0.88, 0);
    drawWheel((counter < 0) ? 0 : counter % 720 * 0.5);
    glPopMatrix();
}

static void tent(void)
{
    static const float stripes[2][3] = {{0.85, 0.15, 0.15}, {0.95, 0.93, 0.88}};
    static float gold[4] = {1, 0.8, 0.2, 1};
    float a, b, shade;
    const float * color;
    int i;

    for (i = 0; i < 16; i++)
	{
	a = i * TWOPI / 16;
	b = (i + 1) * TWOPI / 16;
	color = stripes[i % 2];
	shade = 0.82 + 0.18 * cos(a);
	glColor3f(color[0] * shade, color[1] * shade, color[2] * shade);
	glBegin(GL_QUADS);
	    glVertex3f(0.45 * sin(a), 0, 0.45 * cos(a));    glVertex3f(0.45 * sin(b), 0, 0.45 * cos(b));
	    glVertex3f(0.48 * sin(b), 0.32, 0.48 * cos(b)); glVertex3f(0.48 * sin(a), 0.32, 0.48 * cos(a));
	glEnd();
	glBegin(GL_TRIANGLES);
	    glVertex3f(0.5 * sin(a), 0.3, 0.5 * cos(a));    glVertex3f(0.5 * sin(b), 0.3, 0.5 * cos(b));
	    glVertex3f(0, 0.85, 0);
	glEnd();
	}
    makercube(0, 0.92, 0, 0.01, 0.1, 0.01, gold);
    makercube(0.06, 0.98, 0, 0.06, 0.03, 0.005, gold);
}

static void carousel(int counter)
{
    static const float roof[2][3] = {{0.2, 0.45, 0.8}, {0.97, 0.85, 0.35}};
    static float base[4] = {0.8, 0.3, 0.35, 1}, pole[4] = {0.95, 0.85, 0.4, 1}, horse[4] = {0.95, 0.95, 0.95, 1};
    static float saddle[4] = {0.8, 0.2, 0.3, 1};
    float a, b, turn = (counter < 0) ? 0 : counter * 0.03, up;
    int i;

    cone(0, 0, 0, 0.42, 0.06, 0.4, base);
    cone(0, 0, 0.05, 0.08, 0.5, 0.08, pole);
    for (i = 0; i < 6; i++)
	{
	a = turn + i * TWOPI / 6;
	up = 0.18 + ((counter < 0) ? 0 : 0.04 * sin(counter * 0.12 + i * 2));
	glPushMatrix();
	glRotatef(a * 180 / PI, 0, 1, 0);
	glTranslatef(0.3, 0, 0);
	makercube(0, 0.28, 0, 0.007, 0.23, 0.007, pole);
	makercube(0, up, 0, 0.025, 0.03, 0.065, horse);
	makercube(0, up + 0.05, -0.065, 0.018, 0.04, 0.02, horse);
	makercube(0, up + 0.03, 0.01, 0.027, 0.008, 0.025, saddle);
	glPopMatrix();
	}
    for (i = 0; i < 12; i++)
	{
	a = turn + i * TWOPI / 12;
	b = a + TWOPI / 12;
	glColor3fv(roof[i % 2]);
	glBegin(GL_TRIANGLES);
	    glVertex3f(0.45 * sin(a), 0.5, 0.45 * cos(a));  glVertex3f(0.45 * sin(b), 0.5, 0.45 * cos(b));
	    glVertex3f(0, 0.72, 0);
	glEnd();
	}
}

/* counter is -1 without electricity */

void drawLandmark(int shape, int counter, int floors)
{
    switch (shape)
	{
	case HUTSHAPE:	    hut();
			    break;
	case TEMPLESHAPE:   temple(counter);
			    break;
	case IGLOOSHAPE:    igloo();
			    break;
	case STATIONSHAPE:  station(counter);
			    break;
	case NEONSHAPE:	    neonTower(counter, floors);
			    break;
	case SPIRESHAPE:    spire(counter);
			    break;
	case BIODOMESHAPE:  biodome();
			    break;
	case STILTSHAPE:    stilts();
			    break;
	case PYRAMIDSHAPE:  pyramid();
			    break;
	case ADOBESHAPE:    adobe();
			    break;
	case WHEELSHAPE:    bigWheel(counter);
			    break;
	case TENTSHAPE:	    tent();
			    break;
	case CAROUSELSHAPE: carousel(counter);
			    break;
	}
}

/* the lights of Neopolis at night, added to the darkness */

void lightLandmark(struct tree * t, float x, float z)
{
    if ((t->type == 3) || !hasPower(t->x, t->z))
	return;
    if (t->treeshape == NEONSHAPE)
	{
	groundLight(x, z, 1, 0.05, 0.3, 0.35);
	halo(x, PLANEY + 1.75 + floorsHeight(t), z, 0.3, 0.1, 0.7, 0.8);
	}
    else if (t->treeshape == SPIRESHAPE)
	{
	groundLight(x, z, 0.9, 0.3, 0.25, 0.05);
	halo(x, PLANEY + 1.25, z, 0.55, 0.15, 0.5, 0.8);
	}
    else if (t->treeshape == BIODOMESHAPE)
	halo(x, PLANEY + 0.3, z, 0.7, 0.1, 0.35, 0.15);
    else if (t->treeshape == WHEELSHAPE)
	{
	static const float bulbs[3][3] = {{0.9, 0.2, 0.3}, {0.9, 0.7, 0.1}, {0.15, 0.5, 0.9}};
	float a;
	int i;

	groundLight(x, z, 1.1, 0.35, 0.2, 0.3);
	for (i = 0; i < 12; i++)
	    {
	    a = i * TWOPI / 12 + (mainCounter % 720) * 0.5 * PI / 180;
	    halo(x + 0.66 * sin(a), PLANEY + 0.88 + 0.66 * cos(a), z, 0.13,
		 bulbs[(i + mainCounter / 12) % 3][0], bulbs[(i + mainCounter / 12) % 3][1], bulbs[(i + mainCounter / 12) % 3][2]);
	    }
	}
    else if (t->treeshape == CAROUSELSHAPE)
	{
	groundLight(x, z, 0.9, 0.4, 0.3, 0.1);
	halo(x, PLANEY + 0.45, z, 0.4, 0.6, 0.4, 0.15);
	}
    else if (t->treeshape == TENTSHAPE)
	halo(x, PLANEY + 0.35, z, 0.6, 0.35, 0.15, 0.1);
}
