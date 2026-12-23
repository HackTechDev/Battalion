/*
 * sea.c
 * the city at the bottom of the sea: everybody is slower there, nothing
 * burns, and the districts are under big domes. A dome takes the hits in
 * place of its buildings; once it is pierced, the water comes in, and what
 * is inside is weakened
 *
 * What depends on the water only follows the sky of the city, so that it
 * also works in a city of the editor. The domes are those of SEACITY: their
 * places must stay the ones of abyss() in tools/makeCity.py.
 */

#include "game.h"
#include "language.h"

#define DOMESIZE    3.1
#define DOMEHIGH    0.8	    /* their height, for a radius of 1 */
#define DOMEHITS    4
#define HITTIME	    6	    /* steps between two hits which count */
#define PUSHTIME    20	    /* steps of a monster against the glass, for one hit */
#define FLOODTIME   260
#define FLOODHIGH   1.5
#define BURSTTIME   70	    /* the big bubbles */
#define DOMESCORE   150
#define TELLTIME    150

#define SLOWWALK    0.8	    /* speed of a monster, of a vehicle, of an aircraft */
#define SEAWALK	    1.15    /* the kraken is at home */
#define SLOWWHEELS  0.8
#define SLOWWINGS   0.65

static const float places[][2] = {{-6, -6}, {6, -6}, {-6, 6}, {6, 6}, {0, -13}, {0, 13}};
#define NUMDOMES ((int) (sizeof(places) / sizeof(places[0])))

/* the places are relative to the ground */
static struct
    {
    int here, hits, wait, flash;
    int flood;		    /* steps since it was pierced, 0 = full of air */
    float holeX, holeZ;
    } domes[NUMDOMES];
static int pushing, tellTime;

int underSea(void)
{
    return(currentSky() == SKYSEA);
}

float seaSpeed(struct monsterInfo * m)
{
    return(!underSea() ? 1 : (m->monster == KRAKEN) ? SEAWALK : SLOWWALK);
}

float seaVehicle(int flies)
{
    return(!underSea() ? 1 : flies ? SLOWWINGS : SLOWWHEELS);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* domes                                                            */

/* a city has just been read */

void placeDomes(int city)
{
    int i;

    memset(domes, 0, sizeof(domes));
    pushing = tellTime = 0;
    if (ownGame || dailyGame || arenaGame || challengeGame || editing || (city != SEACITY) || (specialGame == GAMERACE))
	return;
    for (i = 0; i < NUMDOMES; i++)
	domes[i].here = 1;
}

static float awayFrom(int i, float x, float z)
{
    return(hypot(x - globalxshift - places[i][0], z - globalzshift - places[i][1]));
}

/* the one which is still full of air at this place, or -1 */

static int domeOver(float x, float z)
{
    int i;

    for (i = 0; i < NUMDOMES; i++)
	if (domes[i].here && !domes[i].flood && (awayFrom(i, x, z) < DOMESIZE))
	    return(i);
    return(-1);
}

int inAir(float x, float z)
{
    return(!underSea() || (domeOver(x, z) >= 0));
}

int domesLeft(void)
{
    int i, n = 0;

    for (i = 0; i < NUMDOMES; i++)
	n += domes[i].here && !domes[i].flood;
    return(n);
}

/* how much water in the first one which is pierced, from 0 to 1 */

float floodLevel(void)
{
    int i;

    for (i = 0; i < NUMDOMES; i++)
	if (domes[i].flood)
	    return((float) domes[i].flood / FLOODTIME);
    return(0);
}

static void crack(int i, struct monsterInfo * m, int force)
{
    struct tank * t;
    float d, x = places[i][0] + globalxshift, z = places[i][1] + globalzshift;

    if (domes[i].wait > 0)
	return;
    domes[i].wait = HITTIME;
    domes[i].flash = 8;
    domes[i].hits += force;
#ifdef SOUND
    doSoundAt(getFreeSource(), (domes[i].hits >= DOMEHITS) ? CRASH : SLAG, AL_FALSE, x, 0, z);
#endif
    if (domes[i].hits < DOMEHITS)
	{
	if ((m == &Googelon) && (tellTime == 0))
	    {
	    announce(T(domecracks));
	    tellTime = TELLTIME;
	    }
	return;
	}

    /* the hole is on the side of the player */
    d = hypot(x, z);
    domes[i].flood = 1;
    domes[i].holeX = places[i][0] - ((d > 0.1) ? x / d * DOMESIZE : 0);
    domes[i].holeZ = places[i][1] - ((d > 0.1) ? z / d * DOMESIZE : 0);
    announce(T(domebreaks));
    if (m == &Googelon)
	Googelon.monsterScore += DOMESCORE;
    /* the water crushes the vehicles which are near the hole */
    for (t = tanklist->next; t != NULL; t = t->next)
	if ((t->strength == 0) && (t->damage > 0) &&
	    (hypot(t->x - globalxshift - domes[i].holeX, t->z - globalzshift - domes[i].holeZ) < 1.3))
	    hitTank(t, 99, NULL);
}

/* a weapon hits a tree or a building: returns 1 if the glass stops it */

int domeStops(struct tree * t, struct monsterInfo * m, int force)
{
    int i = domeOver(t->x, t->z);

    if (i < 0)
	return(0);
    crack(i, m, force);
    return(1);
}

/* the monster m, in x and z, walks against the glass (angle: where it goes) */

int glassStops(struct monsterInfo * m, float x, float z, float angle)
{
    float d, dx, dz;
    int i;

    if (goesThrough(m))
	return(0);
    for (i = 0; i < NUMDOMES; i++)
	{
	if (!domes[i].here || domes[i].flood)
	    continue;
	d = awayFrom(i, x, z);
	if ((d > DOMESIZE + 0.35) || (d < DOMESIZE - 0.5))
	    continue;
	dx = places[i][0] + globalxshift - x;
	dz = places[i][1] + globalzshift - z;
	if (dx * sin(angle) + dz * cos(angle) < 0.3 * d)
	    continue;
	if (++pushing >= PUSHTIME)
	    {
	    pushing = 0;
	    crack(i, m, 1);
	    }
	return(1);
	}
    return(0);
}

/* the water has filled a dome: the houses give way, the others are weaker */

static void soak(int i)
{
    struct tree * t;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && t->intact && !isDefense(t) && (awayFrom(i, t->x, t->z) < DOMESIZE))
	    hitTree(t, &Googelon, 1);
}

/* one step */

void updateDomes(void)
{
    int i;

    if (tellTime > 0)
	tellTime -= 1;
    for (i = 0; i < NUMDOMES; i++)
	{
	if (domes[i].wait > 0)
	    domes[i].wait -= 1;
	if (domes[i].flash > 0)
	    domes[i].flash -= 1;
	if (domes[i].flood && (domes[i].flood < FLOODTIME) && (++domes[i].flood == FLOODTIME))
	    {
	    announce(T(domefull));
	    soak(i);
	    }
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static void onGlass(int row, int column, int rows)
{
    float up = row * PI / 2 / rows, a = column * TWOPI / 24;

    glVertex3f(DOMESIZE * cos(up) * sin(a), DOMEHIGH * DOMESIZE * sin(up), DOMESIZE * cos(up) * cos(a));
}

static void disc(float r, float y)
{
    int j;

    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0, y, 0);
    for (j = 0; j <= 32; j++)
	glVertex3f(r * sin(j * TWOPI / 32), y, r * cos(j * TWOPI / 32));
    glEnd();
}

/* the gardens inside, drawn with the ground: without the depth */

void drawDomeFloors(void)
{
    int i;

    for (i = 0; i < NUMDOMES; i++)
	{
	if (!domes[i].here || (awayFrom(i, eyeX, eyeZ) > PLANESIZE + DOMESIZE))
	    continue;
	glPushMatrix();
	glTranslatef(places[i][0] + globalxshift + scrollX, 0, places[i][1] + globalzshift + scrollZ);
	glColor3f(0.35, 0.4, 0.42);
	disc(DOMESIZE + 0.12, ROADS);
	if (domes[i].flood)
	    glColor3f(0.16, 0.34, 0.25);
	else
	    glColor3f(0.25, 0.55, 0.12);
	disc(DOMESIZE - 0.08, ROADS);
	glPopMatrix();
	}
    glColor3f(1, 1, 1);
}

static void bubble(float x, float y, float z, float r)
{
    int j;

    glBegin(GL_LINE_LOOP);
    for (j = 0; j < 8; j++)
	glVertex3f(x + r * cos(j * TWOPI / 8), y + r * sin(j * TWOPI / 8), z);
    glEnd();
}

static void drawOne(int i, float now)
{
    float light = domes[i].flash * 0.05 * flashLight(), a, y, age, level = (domes[i].flood + now) / FLOODTIME;
    int broken = domes[i].flood > 0, rows = (lod > 1) ? 6 : 4, row, j, k;

    glPushMatrix();
    glTranslatef(places[i][0] + globalxshift + scrollX, PLANEY, places[i][1] + globalzshift + scrollZ);

    /* the water which goes up inside */
    if (broken)
	{
	glColor4f(0.1, 0.45, 0.65, 0.4);
	disc(DOMESIZE * 0.97 * cos(asin(fmin(level, 1) * FLOODHIGH / DOMEHIGH / DOMESIZE)), 0.03 + fmin(level, 1) * FLOODHIGH);
	}

    /* the glass; what stays of a broken one is near the ground */
    glBegin(GL_QUADS);
    for (row = 0; row < rows; row++)
	for (j = 0; j < 24; j++)
	    {
	    if (broken && (row > (j * 7 + i) % 5 - 2))
		continue;
	    glColor4f(0.6, 0.95, 1, 0.1 + 0.03 * ((j + row) % 2) + light);
	    onGlass(row, j, rows);
	    onGlass(row, j + 1, rows);
	    onGlass(row + 1, j + 1, rows);
	    onGlass(row + 1, j, rows);
	    }
    glEnd();

    /* its frame */
    glColor4f(0.75, 0.9, 0.95, 0.75);
    for (j = 0; j < 24; j += 3)
	{
	glBegin(GL_LINE_STRIP);
	for (row = 0; row <= (broken ? 1 + (j * 5 + i) % 3 : rows); row++)
	    onGlass(row, j, rows);
	glEnd();
	}
    for (row = 0; row < (broken ? 1 : rows); row += 2)
	{
	glBegin(GL_LINE_LOOP);
	for (j = 0; j < 24; j++)
	    onGlass(row, j, rows);
	glEnd();
	}

    /* the cracks, more of them after each hit */
    if (!broken)
	{
	glColor4f(1, 1, 1, 0.9);
	for (k = 0; k < 5 * domes[i].hits; k++)
	    {
	    glBegin(GL_LINE_STRIP);
	    for (j = 0; j < 5; j++)
		{
		a = k * 2.4 + 0.09 * j * ((k % 2) ? 1 : -1) + 0.05 * sin(j * 5 + k);
		y = 0.25 + 0.11 * (k % 5) + 0.09 * j;
		glVertex3f(DOMESIZE * 1.005 * cos(y) * sin(a), DOMEHIGH * DOMESIZE * 1.005 * sin(y), DOMESIZE * 1.005 * cos(y) * cos(a));
		}
	    glEnd();
	    }
	}

    /* the air which goes away */
    if (broken && (domes[i].flood < FLOODTIME))
	{
	glColor4f(0.85, 1, 1, 0.8);
	for (k = 0; k < ((domes[i].flood < BURSTTIME) ? 60 : 22); k++)
	    {
	    age = fmod((domes[i].flood + now) * 0.02 + k * 0.137, 1);
	    a = k * 2.4;
	    bubble(domes[i].holeX - places[i][0] + (0.15 + 0.5 * age) * sin(a) * (k % 5) / 4, 0.3 + 4 * age,
		   domes[i].holeZ - places[i][1] + (0.15 + 0.5 * age) * cos(a) * (k % 5) / 4, 0.03 + 0.02 * (k % 4));
	    }
	}
    glPopMatrix();
}

void drawDomes(float now)
{
    int i;

    if (!domes[0].here)
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    if (lod > 0)
	glEnable(GL_BLEND);
    glLineWidth(1.5);
    for (i = 0; i < NUMDOMES; i++)
	if ((lod > 0) && (awayFrom(i, eyeX, eyeZ) < PLANESIZE + DOMESIZE))
	    drawOne(i, now);
    glPopAttrib();
    glColor3f(1, 1, 1);
}

/* the plants of the bottom: a seaweed which sways, or a coral */

void drawSeaPlant(float x, float y, float z, int coral)
{
    static const float colors[4][3] = {{0.95, 0.35, 0.4}, {0.95, 0.6, 0.25}, {0.8, 0.4, 0.85}, {0.95, 0.85, 0.5}};
    float still = x - globalxshift + 3 * (z - globalzshift), a, r, sway, w;
    const float * c = colors[(int) fabs(floor(still * 3)) % 4];
    int i, j;

    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    for (i = 0; i < 5; i++)
	{
	a = i * TWOPI / 5 + still;
	r = coral ? 0.05 : 0.1;
	glBegin(GL_QUAD_STRIP);
	for (j = 0; j < 6; j++)
	    {
	    if (coral)
		{
		glColor3f(c[0] * (0.6 + 0.08 * j), c[1] * (0.6 + 0.08 * j), c[2] * (0.6 + 0.08 * j));
		sway = 0.06 * j;
		w = 0.05 + 0.012 * j;
		}
	    else
		{
		glColor3f(0.08 + 0.05 * j, 0.35 + 0.07 * j, 0.15 + 0.01 * i);
		sway = 0.02 * j + 0.035 * j * sin(mainCounter * 0.05 + j * 0.6 + still);
		w = 0.05 - 0.009 * j;
		}
	    glVertex3f(x + (r + sway) * sin(a) - w * cos(a), y + (coral ? 0.1 : 0.27) * j, z + (r + sway) * cos(a) + w * sin(a));
	    glVertex3f(x + (r + sway) * sin(a) + w * cos(a), y + (coral ? 0.1 : 0.27) * j, z + (r + sway) * cos(a) - w * sin(a));
	    }
	glEnd();
	}
    glPopAttrib();
    glColor3f(1, 1, 1);
}

/* what comes out of a ruin, instead of flames */

void drawRuinBubbles(float x, float z)
{
    float up;
    int i;

    glColor3f(0.75, 0.95, 1);
    for (i = 0; i < 3; i++)
	{
	up = fmod(mainCounter * 0.03 + i * 0.33 + fabs(x - globalxshift), 1);
	bubble(x + 0.06 * sin(up * 9 + i), PLANEY + 0.1 + 1.6 * up, z, 0.02 + 0.015 * i);
	}
    glColor3f(1, 1, 1);
}

/* what the aircraft become; the front is towards -z */

void drawPocketSubmarine(int fast)
{
    static float yellow[4] = {0.9, 0.72, 0.1, 1}, dark[4] = {0.2, 0.22, 0.26, 1}, glass[4] = {0.5, 0.9, 1, 1}, grey[4] = {0.38, 0.46, 0.52, 1};
    float * hull = fast ? grey : yellow, wide = fast ? 0.05 : 0.09, half = fast ? 0.24 : 0.2;
    int i;

    makercube(0, 0, 0, wide, wide, half, hull);
    makercube(0, 0, -half - 0.03, wide * 0.7, wide * 0.7, 0.03, glass);
    makercube(0, 0, half + 0.05, wide * 0.6, wide * 0.6, 0.05, hull);
    makercube(0, wide + 0.04, -0.03, wide * 0.5, 0.04, 0.06, dark);
    makercube(0, 0, half + 0.03, 0.14, 0.01, 0.03, dark);
    makercube(0, 0, half + 0.03, 0.01, 0.12, 0.03, dark);
    glPushMatrix();
    glTranslatef(0, 0, half + 0.12);
    glRotatef((mainCounter * 31) % 360, 0, 0, 1);
    for (i = 0; i < 2; i++)
	makercube(0, 0, 0, i ? 0.09 : 0.015, i ? 0.015 : 0.09, 0.008, dark);
    glPopMatrix();
}
