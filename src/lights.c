/*
 * lights.c
 * the lights of the night: windows, headlights, fires and explosions
 * they are only drawn: they never change the game
 */

#include "game.h"

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* windows of the buildings, the same on the four walls             */

static const struct
    {
    int shape;
    float wallX, wallZ;		/* distance of the walls from the center */
    int rows, columns;
    float first, step;		/* height of the first row, and between two rows */
    float width, height;	/* half size of a window */
    } windows[] = {
	{0,  0.31, 0.31, 1, 3, 0.55, 0,	  0.05, 0.1},
	{1,  0.31, 0.31, 4, 3, 0.3,  0.3, 0.05, 0.1},
	{2,  0.31, 0.31, 1, 3, 0.6,  0,	  0.05, 0.15},
	{5,  0.31, 0.36, 1, 2, 0.25, 0,	  0.05, 0.05},
	{6,  0.31, 0.36, 1, 2, 0.2,  0,	  0.07, 0.07},
	{13, 0.31, 0.36, 1, 2, 0.25, 0,	  0.05, 0.05},
	{18, 0.31, 0.31, 1, 3, 0.55, 0,	  0.05, 0.1},
	{22, 0.315, 0.315, 3, 4, 0.4, 0.4, 0.055, 0.08},
	{23, 0.315, 0.315, 3, 4, 0.4, 0.4, 0.055, 0.08},
	{24, 0.315, 0.315, 3, 4, 0.4, 0.4, 0.055, 0.08},
	{28, 0.36, 0.31, 1, 2, 0.2,  0,	  0.07, 0.07},
	{34, 0.315, 0.315, 1, 4, 0.4, 0,   0.055, 0.08},
	{36, 0.315, 0.315, 2, 4, 0.4, 0.4, 0.055, 0.08},
	{BASESHAPE, 0.61, 0.6, 1, 2, 0.2, 0, 0.07, 0.05},
	{37, 0.315, 0.315, 3, 4, 0.4, 0.4, 0.055, 0.08},
	{STATIONSHAPE, 0.365, 0.306, 1, 3, 0.46, 0, 0.05, 0.05},
	{STILTSHAPE, 0.245, 0.19, 1, 2, 0.53, 0, 0.045, 0.045},
	{ADOBESHAPE, 0.325, 0.31, 1, 2, 0.2, 0, 0.035, 0.035},
	{SKYSHAPE, 0.366, 0.366, 5, 4, 0.3, 0.42, 0.05, 0.1},
	{NEONSHAPE, 0.308, 0.308, 3, 4, 0.2, 0.4, 0.045, 0.07},
	{-1}};

/* the walls and the storeys of a building, 0 if it has no windows */

int buildingWalls(struct tree * t, float * x, float * z, int * rows, float * first, float * step)
{
    int i;

    for (i = 0; windows[i].shape != t->treeshape; i++)
	if (windows[i].shape == -1)
	    return(0);
    if (t->treeshape == BASESHAPE)
	return(0);
    *x = windows[i].wallX;
    *z = windows[i].wallZ;
    *rows = windows[i].rows + t->floors;
    *first = windows[i].first;
    *step = windows[i].step;
    return(1);
}

/* does somebody live behind this window? always the same answer */

static int litWindow(int building, int window, int wounds)
{
    unsigned int n = building * 7919u + window * 104729u;

    n = (n ^ (n >> 7)) * 2654435761u;
    return(((n >> 16) % 100) < 50 / (wounds + 1));
}

static void lightWindows(struct tree * t, float scrollX, float scrollZ)
{
    int i, wall, row, column, n = 0;
    float along, y, w, h, wallX, wallZ;

    for (i = 0; windows[i].shape != t->treeshape; i++)
	if (windows[i].shape == -1)
	    return;

    if (!hasPower(t->x, t->z))
	return;

    w = windows[i].width;
    h = windows[i].height;
    wallX = windows[i].wallX;
    wallZ = windows[i].wallZ;

    glPushMatrix();
    glTranslatef(t->x + scrollX, t->y, t->z + scrollZ);
    leanBuilding(t);

    glBegin(GL_QUADS);
    for (wall = 0; wall < 4; wall++)
	for (row = 0; row < windows[i].rows + t->floors; row++)
	    for (column = 0; column < windows[i].columns; column++)
		{
		n += 1;
		if (!litWindow(t->number, n, shownWounds(t)))
		    continue;

		along = (column - (windows[i].columns - 1) * 0.5) * 0.45 / windows[i].columns;
		y = windows[i].first + row * windows[i].step;

		glColor3f(1, 0.8 + 0.05 * (n % 3), 0.35 + 0.15 * (n % 4));
		if (wall < 2)
		    {
		    float z = wall ? wallZ : -wallZ;

		    glVertex3f(along - w, y - h, z);
		    glVertex3f(along + w, y - h, z);
		    glVertex3f(along + w, y + h, z);
		    glVertex3f(along - w, y + h, z);
		    }
		else
		    {
		    float x = (wall == 2) ? wallX : -wallX;

		    glVertex3f(x, y - h, along - w);
		    glVertex3f(x, y - h, along + w);
		    glVertex3f(x, y + h, along + w);
		    glVertex3f(x, y + h, along - w);
		    }
		}
    glEnd();
    glPopMatrix();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* light added to what is already drawn                             */

static GLfloat eye[16];	    /* the modelview matrix, to face the camera */

void groundLight(float x, float z, float radius, float r, float g, float b)
{
    int i;

    glBegin(GL_TRIANGLE_FAN);
    glColor3f(r, g, b);
    glVertex3f(x, PLANEY + 0.01, z);
    glColor3f(0, 0, 0);
    for (i = 0; i <= 12; i++)
	glVertex3f(x + sin(i * TWOPI / 12) * radius, PLANEY + 0.01, z + cos(i * TWOPI / 12) * radius);
    glEnd();
}

void halo(float x, float y, float z, float radius, float r, float g, float b)
{
    int i;
    float right, up;

    glBegin(GL_TRIANGLE_FAN);
    glColor3f(r, g, b);
    glVertex3f(x, y, z);
    glColor3f(0, 0, 0);
    for (i = 0; i <= 10; i++)
	{
	right = cos(i * TWOPI / 10) * radius;
	up = sin(i * TWOPI / 10) * radius;
	glVertex3f(x + eye[0] * right + eye[1] * up, y + eye[4] * right + eye[5] * up,
		   z + eye[8] * right + eye[9] * up);
	}
    glEnd();
}

/* two beams on the ground; the vehicles face the nearest monster, */
/* which is where theta is measured from                            */

static void headlights(struct tank * t)
{
    float dirX = sin(t->theta), dirZ = cos(t->theta);
    float x, z, side;
    int i;

    for (i = -1; i < 2; i += 2)
	{
	side = 0.09 * i;
	x = t->x + dirX * 0.2 + dirZ * side;
	z = t->z + dirZ * 0.2 - dirX * side;

	glBegin(GL_TRIANGLES);
	glColor3f(0.6, 0.6, 0.4);
	glVertex3f(x, PLANEY + 0.02, z);
	glColor3f(0, 0, 0);
	glVertex3f(x + dirX * 1.6 + dirZ * 0.35, PLANEY + 0.02, z + dirZ * 1.6 - dirX * 0.35);
	glVertex3f(x + dirX * 1.6 - dirZ * 0.35, PLANEY + 0.02, z + dirZ * 1.6 + dirX * 0.35);
	glEnd();

	halo(x, PLANEY + 0.12, z, 0.12, 1, 1, 0.7);
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* all the lights, once the darkness is over the image              */

void drawLights(float scrollX, float scrollZ)
{
    struct tank * tank;
    struct boom * boom;
    struct tree * t;
    int i;

    glGetFloatv(GL_MODELVIEW_MATRIX, eye);

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT | GL_FOG_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);

    for (i = 0; i < seenCount; i++)
	if ((seenTrees[i].type == 1) && seenTrees[i].intact)
	    lightWindows(&seenTrees[i], scrollX, scrollZ);

    /* what is added must become black in the distance, not blue */
    {
    static const GLfloat black[4] = {0, 0, 0, 1};

    glFogfv(GL_FOG_COLOR, black);
    }
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);

    for (i = 0; i < flameCount; i += 2)
	{
	groundLight(fires[i].x, fires[i].z, 0.9, 0.16, 0.08, 0.02);
	halo(fires[i].x, PLANEY + 0.2, fires[i].z, 0.4, 0.22, 0.11, 0.02);
	}

    for (i = 0; i < seenCount; i++)
	{
	t = &seenTrees[i];
	if ((t->type == 1) && t->intact)
	    lightLandmark(t, t->x + scrollX, t->z + scrollZ);
	if ((t->type == 1) && t->intact && (t->wounds > 0))
	    groundLight(t->x + scrollX, t->z + scrollZ, 1.0, 0.35, 0.17, 0.04);
	}

    for (boom = projectboom->next; boom != NULL; boom = boom->next)
	if ((fabs(boom->x) < PLANESIZE) && (fabs(boom->z) < PLANESIZE))
	    halo(boom->x, boom->y, boom->z, 0.6, 0.3, 0.22, 0.08);

    lightVolcano();
    lightBlazes();
    lightTitans();
    lightTraffic(paused ? 1 : blend);
    lightAirport(paused ? 1 : blend);

    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	{
	if ((fabs(tank->x) > PLANESIZE) || (fabs(tank->z) > PLANESIZE))
	    continue;
	switch (tank->type)
	    {
	    case TANK:
	    case LAUNCHER:
	    case MASERTANK: headlights(tank);
			    break;
	    case HELO:
	    case CHH:	    groundLight(tank->x, tank->z, 0.6, 0.45, 0.45, 0.35);
			    halo(tank->x, tank->y - 0.1, tank->z, 0.2, 0.8, 0.8, 0.6);
			    break;
	    }
	}

    glPopAttrib();
    glColor3f(1, 1, 1);
}
