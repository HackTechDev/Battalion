/*
 * hurt.c
 * a monster which has lost most of its energy limps, loses pieces and
 * smokes: its state is seen without reading the bar. Drawn only
 */

#include "game.h"

#define HURTPART    0.45    /* of its energy, under which it begins */
#define PIECES	    7
#define PUFFS	    6

/* the monster may be a copy, so isTarget tells whether it is the player's: */
/* from 0, not hurt, to 1, almost dead */

float hurtLevel(struct monsterInfo * m, int isTarget)
{
    /* a rival comes with half of the energy */
    float full = !isTarget ? maxEnergy() : m->human ? MAXLIFE : MAXLIFE / 2, part = m->energyRemaining / full;

    if (m->monsterIsDead || (part <= 0) || (part >= HURTPART))
	return(0);
    return((HURTPART - part) / HURTPART);
}

/* the angle, in degrees, to which it leans when it walks */

float limpAngle(struct monsterInfo * m, int isTarget, float now)
{
    if (!m->monsterMoving && !m->monsterGo && !m->monsterBack)
	return(0);
    return(-9 * hurtLevel(m, isTarget) * fabs(sin(now * 0.22)));
}

/* what falls from it: scales, petals, drops or sparks */

static void pieceColor(int monster, float * color)
{
    static const float colors[NUMMONSTERS][3] = {
	{0.75, 0.1, 0.05}, {1, 0.85, 0.3}, {0.9, 0.9, 0.95}, {0.9, 0.8, 0.2},
	{1, 0.8, 0.2}, {0.3, 0.15, 0.4}, {0.75, 0.5, 0.35}, {0.95, 0.5, 0.8}, {0.2, 0.5, 0.6}, {0.95, 0.72, 0.15}, {0.3, 0.2, 0.14}, {0.6, 0.85, 0.3}, {0.7, 0.55, 1}, {0.5, 0.47, 0.42}};

    memcpy(color, colors[monster], 3 * sizeof(float));
}

/* at the place of the monster, before its rotation */

void drawHurt(struct monsterInfo * m, int isTarget, float now)
{
    float level = hurtLevel(m, isTarget), age, a, r, y, size, color[3], top = m->height - PLANEY;
    int i, sparks = (m->monster == TECHS) || (m->monster == MEKAGON);

    if (level <= 0)
	return;

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    pieceColor(m->monster, color);
    glBegin(GL_TRIANGLES);
    for (i = 0; i < 1 + (PIECES - 1) * level; i++)
	{
	age = fmod(now * (sparks ? 0.09 : 0.045) + i * 0.618, 1);
	a = i * 2.4 + floor(now * (sparks ? 0.09 : 0.045) + i * 0.618);
	r = 0.22 + (sparks ? 0.35 : 0.15) * age;
	y = PLANEY + top * 0.65 * (1 - age * age);
	size = sparks ? 0.02 : 0.04;
	glColor3f(color[0], color[1], color[2]);
	glVertex3f(r * sin(a) - size * cos(6 * age), y - size, r * cos(a));
	glVertex3f(r * sin(a) + size * cos(6 * age), y - size, r * cos(a) + size * sin(6 * age));
	glColor3f(0.7 * color[0], 0.7 * color[1], 0.7 * color[2]);
	glVertex3f(r * sin(a), y + size, r * cos(a));
	}
    glEnd();

    if ((level > 0.4) && (lod > 0))
	{
	glShadeModel(GL_SMOOTH);
	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	glPushMatrix();
	glRotatef(-0.1 * yrot, 0, 1, 0);
	for (i = 0; i < PUFFS; i++)
	    {
	    age = fmod(now * 0.022 + (float) i / PUFFS, 1);
	    size = 0.08 + 0.2 * age;
	    glPushMatrix();
	    glTranslatef(0.12 * sin(i * 2.1) + 0.2 * age, PLANEY + top * 0.7 + 0.9 * age, 0);
	    glBegin(GL_TRIANGLE_FAN);
	    glColor4f(0.15, 0.15, 0.15, 0.55 * level * (1 - age));
	    glVertex3f(0, 0, 0);
	    glColor4f(0.2, 0.2, 0.2, 0);
	    for (a = 0; a < 6.5; a += PI / 4)
		glVertex3f(size * cos(a), size * sin(a), 0);
	    glEnd();
	    glPopMatrix();
	    }
	glPopMatrix();
	}
    glPopAttrib();
}
