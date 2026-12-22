/*
 * effects.c
 * what is only drawn to help or please the player: the mini-map
 */

#include "battalion.h"

extern struct tank * tanklist;
extern struct tree * treelist;
extern struct targetInfo * targets;
extern struct monsterInfo Googelon;
extern float colorwhite[], coloryellow[];

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* mini-map: what remains of the city and the enemies, turned like  */
/* the view. What is too far is drawn on the edge                   */

#define MAPX	    3.9
#define MAPY	    -3.9
#define MAPSIZE	    1.1
#define MAPRANGE    20	    /* size of the area, in the units of the world */

int miniMap = 1;	    /* chosen by the player */

static float mapSin, mapCos;	/* direction of the right of the screen */

/* called when the camera is ready to draw the world */

void aimMiniMap(void)
{
    GLfloat m[16];
    float length;

    glGetFloatv(GL_MODELVIEW_MATRIX, m);

    length = sqrt(m[0] * m[0] + m[8] * m[8]);
    if (length > 0)
	{
	mapCos = m[0] / length;
	mapSin = m[8] / length;
	}
}

static void mapPoint(float x, float z, float size)
{
    float mapx = (x * mapCos + z * mapSin) * MAPSIZE / MAPRANGE;
    float mapy = (x * mapSin - z * mapCos) * MAPSIZE / MAPRANGE;
    float radius = sqrt(mapx * mapx + mapy * mapy);

    if (radius > MAPSIZE)
	{
	mapx *= MAPSIZE / radius;
	mapy *= MAPSIZE / radius;
	}

    glVertex2f(MAPX + mapx - size, MAPY + mapy - size);
    glVertex2f(MAPX + mapx + size, MAPY + mapy - size);
    glVertex2f(MAPX + mapx + size, MAPY + mapy + size);
    glVertex2f(MAPX + mapx - size, MAPY + mapy + size);
}

void showMiniMap(void)
{
    struct tank * tank;
    struct tree * tree;
    struct targetInfo * target;
    float x, z, angle;
    int i, type, time;

    glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_BLEND);

    glColor4f(0, 0.1, 0, 0.55);
    glBegin(GL_POLYGON);
    for (i = 0; i < 32; i++)
	glVertex2f(MAPX + cos(i * TWOPI / 32) * (MAPSIZE + 0.08), MAPY + sin(i * TWOPI / 32) * (MAPSIZE + 0.08));
    glEnd();
    glDisable(GL_BLEND);

    glColor3fv(colorwhite);
    glBegin(GL_LINE_LOOP);
    for (i = 0; i < 32; i++)
	glVertex2f(MAPX + cos(i * TWOPI / 32) * (MAPSIZE + 0.08), MAPY + sin(i * TWOPI / 32) * (MAPSIZE + 0.08));
    glEnd();

    glBegin(GL_QUADS);

    glColor3f(0.8, 0.8, 0.8);
    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type == 1) && (tree->treeshape != 33) && tree->intact)
	    mapPoint(tree->x, tree->z, 0.022);

    for (i = 0; getItem(i, &x, &z, &type, &time); i++)
	if (time > 0)
	    {
	    glColor3f(0.2, 1, 0.3);
	    mapPoint(x, z, 0.035);
	    }

    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	{
	glColor3f(1, 0.25, 0.1);
	mapPoint(tank->x, tank->z, (tank->strength > 0) ? 0.08 : 0.03);
	}

    glColor3f(1, 0.3, 1);
    for (target = targets->next; target != NULL; target = target->next)
	mapPoint(target->x, target->z, 0.055);

    glEnd();

    /* the player's monster, pointed at where it looks */

    angle = Googelon.headHorzRotate * BIG_DEG_TO_RAD;
    x = sin(angle) * mapCos + cos(angle) * mapSin;
    z = sin(angle) * mapSin - cos(angle) * mapCos;
    glColor3fv(coloryellow);
    glBegin(GL_TRIANGLES);
	glVertex2f(MAPX + x * 0.18, MAPY + z * 0.18);
	glVertex2f(MAPX - x * 0.08 - z * 0.08, MAPY - z * 0.08 + x * 0.08);
	glVertex2f(MAPX - x * 0.08 + z * 0.08, MAPY - z * 0.08 - x * 0.08);
    glEnd();

    glColor3fv(colorwhite);
    glPopAttrib();
}
