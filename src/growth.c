/*
 * growth.c
 * the improvements of the player's monster can be seen on its body: plates
 * for the energy, fins for the speed, horns for the range and crystals for
 * the gauge; it also becomes a little bigger
 *
 * Drawn only: the size which counts in the fights does not change.
 */

#include "game.h"

#define GROWTH 0.0125	    /* for each improvement */

static float plate[4]	= {0.8, 0.82, 0.86, 1};
static float fin[4]	= {1, 0.45, 0.05, 1};
static float horn[4]	= {0.95, 0.85, 0.5, 1};
static float crystal[4]	= {0.2, 0.9, 1, 1};

/* where to put them on each monster, in the order of their numbers; the */
/* heights are above the ground, and the monster looks towards +z         */

static const struct
    {
    float backY, backZ, backStep;	/* plates, from the top to the bottom */
    float hipX, hipY, hipZ;		/* fins */
    float headX, headY, headZ;		/* horns */
    float chestX, chestY, chestZ;	/* crystals */
    } places[NUMMONSTERS] = {
	{1.05, -0.17, 0.2,   0.24, 0.45, -0.1,	 0.08, 1.28, 0.0,    0.17, 1.0, 0.0},	/* Googelon */
	{0, 0, 0,	     0, 0, 0,		 0, 0, 0,	     0, 0, 0},		/* Vapour: see drawMotes() */
	{1.0, -0.08, 0.17,   0.25, 0.5, -0.12,	 0.1, 1.34, 0.0,     0.2, 0.8, 0.0},	/* Techs */
	{1.2, -0.06, 0,	     0.12, 1.13, -0.12,	 0.05, 1.24, 0.14,   0.13, 1.2, 0.05},	/* Flutter */
	{1.0, -0.2, 0.2,     0.23, 0.5, -0.1,	 0.12, 1.26, 0.0,    0.29, 1.0, 0.0},	/* Mekagon */
	{1.27, -0.35, 0,     0.28, 1.05, -0.6,	 0.07, 1.15, 0.33,   0.12, 1.1, 0.05},	/* Arachna */
	{0.9, -0.24, 0.18,   0.24, 0.4, 0,	 0.1, 1.2, 0.25,     0.2, 0.75, -0.05}, /* Vermis */
	{0.95, -0.18, -0.08, 0.2, 0.4, 0,	 0.12, 1.32, 0.1,    0.14, 0.75, -0.08}, /* Florax */
	{1.05, -0.42, 0.16,  0.3, 0.45, -0.1,	 0.1, 1.2, -0.15,    0.12, 0.4, 0.2}, /* Kraken */
	{0.95, -0.25, 0.14,  0.28, 0.55, -0.05,	 0.05, 1.68, 0.1,    0.2, 1.02, 0.05}, /* Hydrax */
	{1.0, -0.2, 0.16,    0.24, 0.5, -0.1,	 0.1, 1.42, 0.05,    0.24, 1.0, 0.05}, /* Kongar */
	{0.6, -0.35, 0.05,   0.24, 0.35, -0.3,	 0.1, 1.4, 0.15,     0.2, 0.8, 0.05}, /* Morphax */
	{0.95, -0.12, -0.3,  0.45, 1.0, -0.1,	 0.08, 1.5, 0.05,    0.3, 1.25, 0.05}, /* Medusar */
	{0.95, -0.18, -0.24, 0.24, 0.45, -0.1,	 0.1, 1.38, 0.1,     0.44, 1.12, 0.0}}; /* Granitor */

static int count(void)
{
    int i, n = 0;

    for (i = 0; i < NUMUPGRADES; i++)
	n += upgrades[i];
    return(n);
}

/* does this monster have the improvements of the player? */

int hasUpgrades(struct monsterInfo * m, int isTarget)
{
    return((count() > 0) && (!isTarget || m->human));
}

/* before the monster is drawn: its feet stay on the ground */

void growMonster(void)
{
    float size = 1 + GROWTH * count();

    glTranslatef(0, PLANEY, 0);
    glScalef(size, size, size);
    glTranslatef(0, -PLANEY, 0);
}

/* a spike which points upwards, turned by lean around the x axis and by */
/* side around the z axis                                                 */

static void spike(float * color, float x, float y, float z, float width, float height,
		  float lean, float side)
{
    static const float corner[5][2] = {{1, 1}, {1, -1}, {-1, -1}, {-1, 1}, {1, 1}};
    static const float shade[4] = {0.8, 0.65, 0.8, 1};
    int i;

    glPushMatrix();
    glTranslatef(x, PLANEY + y, z);
    glRotatef(side, 0, 0, 1);
    glRotatef(lean, 1, 0, 0);
    glBegin(GL_TRIANGLES);
    for (i = 0; i < 4; i++)
	{
	glColor3f(color[0] * shade[i], color[1] * shade[i], color[2] * shade[i]);
	glVertex3f(corner[i][0] * width, 0, corner[i][1] * width);
	glVertex3f(corner[i + 1][0] * width, 0, corner[i + 1][1] * width);
	glVertex3f(0, height, 0);
	}
    glEnd();
    glPopMatrix();
}

/* The Vapour has no body: its improvements are sparks which turn around it */

static void drawMotes(int counter)
{
    static float * colors[NUMUPGRADES] = {plate, fin, horn, crystal};
    float angle, y;
    int i, j;

    for (i = 0; i < NUMUPGRADES; i++)
	for (j = 0; j < upgrades[i]; j++)
	    {
	    angle = counter * (0.05 + 0.01 * i) + j * TWOPI / 3 + i * 0.8;
	    y = 0.35 + 0.25 * i + 0.06 * sin(counter * 0.11 + i + j);
	    makercube(0.42 * sin(angle), PLANEY + y, 0.42 * cos(angle), 0.035, 0.035, 0.035, colors[i]);
	    }
}

/* after the monster, in the same place */

void drawGrowth(struct monsterInfo m, int counter)
{
    float glow, size, side;
    int i, s, k = m.monster;

    if (m.monster == VAPOUR)
	{
	if (!m.monsterIsDead)
	    drawMotes(counter);
	return;
	}

    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glPushMatrix();
    glRotatef(0.1 * m.headHorzRotate, 0, 1, 0);

    /* energy: a row of plates on the back, or side by side if it is flat */
    for (i = 0; i < upgrades[UPENERGY]; i++)
	if (places[k].backStep > 0)
	    spike(plate, 0, places[k].backY - i * places[k].backStep, places[k].backZ,
		  0.06, 0.24, -65, 0);
	else
	    spike(plate, 0, places[k].backY, places[k].backZ - i * 0.14, 0.05, 0.2, -25, 0);

    /* speed: fins on both sides, bent backwards */
    for (i = 0; i < upgrades[UPSPEED]; i++)
	for (s = -1; s < 2; s += 2)
	    spike(fin, s * places[k].hipX, places[k].hipY + 0.09 * (i - 1), places[k].hipZ,
		  0.03, 0.28, -80, -s * 35);

    /* gauge: crystals on the shoulders, which shine when it is full */
    glow = (powerGauge() >= FULLPOWER) ? 0.75 + 0.25 * sin(counter * 0.4) : 0.55;
    crystal[0] = 0.2 * glow;
    crystal[1] = 0.9 * glow;
    crystal[2] = glow;
    for (i = 0; i < upgrades[UPGAUGE]; i++)
	for (s = -1; s < 2; s += 2)
	    spike(crystal, s * (places[k].chestX + 0.02 * i), places[k].chestY,
		  places[k].chestZ + 0.09 * (i - 1), 0.03, 0.16 + 0.03 * (i == 1), 0, -s * 25);

    /* range: two horns, longer each time, which follow the head */
    if (upgrades[UPRANGE] > 0)
	{
	glRotatef(((k == FLUTTER) || (k == ARACHNA) ? 0.05 : 0.1) * m.headVertRotate, 1, 0, 0);
	size = 0.12 + 0.09 * upgrades[UPRANGE];
	for (s = -1; s < 2; s += 2)
	    {
	    side = -s * 28;
	    spike(horn, s * places[k].headX, places[k].headY, places[k].headZ, 0.035, size, 20, side);
	    }
	}

    glPopMatrix();
    glPopAttrib();
}
