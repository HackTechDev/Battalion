/*
 * bosses.c
 * the bosses which are not a giant MechaG: movements, weapons and drawing
 *
 * A boss is a vehicle of type MECHAG with a strength; its field boss says
 * what it really is. The train and the ship follow a path on the ground:
 * path is the distance they have covered.
 */

#include "game.h"

#define TRAINSPEED  0.11
#define TRAINPARTS  4	    /* the engine and its wagons */
#define TRAINGAP    0.95    /* between two of them */
#define TRAINSIDE   6	    /* half of the side of its loop around the city */
#define TRAINCORNER 2

#define SHIPSPEED   0.035
#define SHIPX	    3	    /* middle of its dock */
#define SHIPZ	    -15.2
#define SHIPWIDTH   1.7
#define SHIPDEPTH   0.9

/* each city has its boss */

int bossOfCity(int city)
{
    static const int bosses[] = {BOSSMECHAG, BOSSTRAIN, BOSSHERO, BOSSSHIP, BOSSUFO,
				 BOSSGOLEM, BOSSBREAKER, BOSSNEON, BOSSSHIP, BOSSGOLEM, BOSSUFO, BOSSSHIP, BOSSNEON, BOSSUFO, BOSSHERO};

    if (ownGame && (ownBoss() >= 0))
	return(ownBoss());
    return((rushBoss() >= 0) ? rushBoss() : bosses[city % (int) (sizeof(bosses) / sizeof(bosses[0]))]);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* paths                                                            */

/* a square with round corners, seen from the center of the city */

static void trainPlace(float path, float * x, float * z, float * heading)
{
    float side = 2 * (TRAINSIDE - TRAINCORNER), arc = TRAINCORNER * PI / 2;
    float s, a, lx, lz;
    int quarter;

    s = fmod(path, 4 * (side + arc));
    if (s < 0)
	s += 4 * (side + arc);
    quarter = s / (side + arc);
    s -= quarter * (side + arc);

    if (s < side)
	{
	lx = TRAINSIDE;
	lz = s - side / 2;
	a = 0;
	}
    else
	{
	a = (s - side) / TRAINCORNER;
	lx = TRAINSIDE - TRAINCORNER + TRAINCORNER * cos(a);
	lz = side / 2 + TRAINCORNER * sin(a);
	}

    /* the other sides are the same, turned */
    *x = lx * cos(quarter * PI / 2) - lz * sin(quarter * PI / 2);
    *z = lx * sin(quarter * PI / 2) + lz * cos(quarter * PI / 2);
    *heading = -(a + quarter * PI / 2);
}

static void shipPlace(float path, float * x, float * z, float * heading)
{
    float a = path / 1.3;

    *x = SHIPX + SHIPWIDTH * sin(a);
    *z = SHIPZ + SHIPDEPTH * cos(a);
    *heading = atan2(SHIPWIDTH * cos(a), -SHIPDEPTH * sin(a));
}

/* place of a part of the boss, in local coordinates */

static void partPlace(struct tank * t, float path, int part, float * x, float * z, float * heading)
{
    if (t->boss == BOSSTRAIN)
	trainPlace(path - part * TRAINGAP, x, z, heading);
    else
	shipPlace(path, x, z, heading);

    *x += globalxshift;
    *z += globalzshift;
}

static int onPath(struct tank * t)
{
    return((t->strength > 0) && ((t->boss == BOSSTRAIN) || (t->boss == BOSSSHIP)));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void startBoss(struct tank * t, int kind)
{
    float heading;

    t->boss = kind;
    t->path = 0;
    t->range = 6;
    t->finalR = 2;

    switch (kind)
	{
	case BOSSMECHAG:    t->y = PLANEY + 0.4 * BOSSSCALE;
			    t->speed *= 1.5;
			    break;
	case BOSSHERO:	    t->y = PLANEY + 0.4 * BOSSSCALE;
			    t->speed *= 2;
			    break;
	case BOSSTRAIN:	    t->y = PLANEY + 0.3;
			    t->path = 32;	/* it arrives from the west */
			    t->range = 8;
			    break;
	case BOSSSHIP:	    t->y = PLANEY + 0.3;
			    t->range = 16;
			    break;
	case BOSSUFO:	    t->y = PLANEY + 6;
			    break;
	}

    if (isTitan(t))
	startTitan(t);
    if (onPath(t))
	partPlace(t, t->path, 0, &t->x, &t->z, &heading);
}

/* returns 0 if it moves like a vehicle */

int moveBoss(struct tank * t)
{
    float heading, height, x, z;
    int phase;

    if (isTitan(t))
	return(moveTitan(t));
    switch (t->boss)
	{
	case BOSSTRAIN:	    if (!weakBroken(t))
				t->path += TRAINSPEED;
			    break;
	case BOSSSHIP:	    t->path += SHIPSPEED;
			    break;

	/* it turns around the monster, and comes down from time to time */
	case BOSSUFO:	    t->path += 0.035;
			    phase = (int) (t->path / 0.035) % 200;
			    height = PLANEY + (((phase < 110) && !weakBroken(t)) ? 1.7 : 0.35);
			    x = 1.9 * sin(t->path);
			    z = 1.9 * cos(t->path);
			    t->x += (x - t->x) * 0.06;
			    t->z += (z - t->z) * 0.06;
			    t->y += (height - t->y) * 0.08;
			    return(1);

	default:	    return(0);
	}

    partPlace(t, t->path, 0, &t->x, &t->z, &heading);
    return(1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a shell falls on the monster, a rocket goes straight to it */

void bossShell(float x, float z, float centerX, float centerZ)
{
    float dx = centerX - x, dz = centerZ - z, d = hypot(dx, dz);
    float v = sqrt(GRAVITY * d) * 0.7071;

    if (d < 0.1)
	return;
    addProjectile(x, PLANEY + 0.6, z, PROJTANK, dx / d * v, v, dz / d * v, 220, NULL);
    projectFlight->next->strong = 1;
#ifdef SOUND
    doSoundAt(getFreeSource(), TANKFIRE, AL_FALSE, x, 0, z);
#endif
}

void bossRocket(struct tank * t, float up, float centerX, float centerZ, int sound)
{
    addProjectile(t->x, t->y + up, t->z, PROJHERO, (centerX - t->x) / 15,
		  (PLANEY + 0.6 - t->y - up) / 15, (centerZ - t->z) / 15, 150, NULL);
    projectFlight->next->strong = 1;
#ifdef SOUND
    if (sound)
	doSoundAt(getFreeSource(), HELOROCKET, AL_FALSE, t->x, t->y, t->z);
#endif
}

/* returns 0 if it has the weapons of the MechaG; centerX and centerZ */
/* are the place of the nearest monster                               */

int bossFires(struct tank * t, float centerX, float centerZ)
{
    float x, z, heading;
    int part;

    t->walking += 1;

    if (isTitan(t))
	{
	titanFires(t, centerX, centerZ);
	return(1);
	}
    switch (t->boss)
	{
	case BOSSMECHAG:    return(0);

	case BOSSHERO:	    if (t->walking % 45 < (weakBroken(t) ? 2 : 6))
				bossRocket(t, 0.5, centerX, centerZ, t->walking % 45 == 0);
			    break;

	/* a gun on each wagon, in turn */
	case BOSSTRAIN:	    if (t->walking % 9 == 0)
				{
				part = 1 + (t->walking / 9) % (TRAINPARTS - 1);
				partPlace(t, t->path, part, &x, &z, &heading);
				bossShell(x, z, centerX, centerZ);
				}
			    break;

	/* a salvo of its three guns */
	case BOSSSHIP:	    if ((t->walking % 50 < (weakBroken(t) ? 3 : 9)) && (t->walking % 3 == 0))
				bossShell(t->x, t->z, centerX, centerZ);
			    break;

	case BOSSUFO:	    if (t->walking % (weakBroken(t) ? 32 : 16) == 0)
				bossRocket(t, -0.1, centerX, centerZ, 1);
			    break;
	}
    return(1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* half sizes of what can be hit: a part of the boss                */

void bossSize(struct tank * t, float * wide, float * high)
{
    switch (t->boss)
	{
	case BOSSTRAIN:	    *wide = 0.45;
			    *high = 0.5;
			    break;
	case BOSSBREAKER:   *wide = 0.8;
			    *high = 0.8;
			    break;
	case BOSSSHIP:	    *wide = 0.7;
			    *high = 0.6;
			    break;
	case BOSSUFO:	    *wide = 0.65;
			    *high = 0.4;
			    break;
	default:	    *wide = 0.5;
			    *high = 1.1;
			    break;
	}
}

int bossHit(struct tank * t, float x, float y, float z)
{
    float px = t->x, pz = t->z, heading, wide, high;
    int part, parts = (t->boss == BOSSTRAIN) ? TRAINPARTS : 1;

    bossSize(t, &wide, &high);

    for (part = 0; part < parts; part++)
	{
	if (part > 0)
	    partPlace(t, t->path, part, &px, &pz, &heading);
	if ((fabs(px - x) < wide) && (fabs(pz - z) < wide) && (fabs(t->y - y) < high))
	    return(1);
	}
    return(0);
}

/* the part of the boss which is the nearest to the direction of a beam */

void aimBoss(struct tank * t, float x, float z, float dirX, float dirZ, float * px, float * pz)
{
    float bestX = t->x, bestZ = t->z, heading, side, best = 1000;
    int part;

    if (t->boss != BOSSTRAIN)
	return;

    for (part = 0; part < TRAINPARTS; part++)
	{
	partPlace(t, t->path, part, px, pz, &heading);
	side = fabs((*px - x) * dirZ - (*pz - z) * dirX);
	if (((*px - x) * dirX + (*pz - z) * dirZ > 0) && (side < best))
	    {
	    best = side;
	    bestX = *px;
	    bestZ = *pz;
	    }
	}
    *px = bestX;
    *pz = bestZ;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing: everything looks towards +z                             */

static float steel[4]  = {0.35, 0.38, 0.42, 1};
static float dark[4]   = {0.16, 0.17, 0.2, 1};
static float rust[4]   = {0.45, 0.2, 0.12, 1};
static float olive[4]  = {0.3, 0.34, 0.2, 1};
static float hull[4]   = {0.42, 0.46, 0.5, 1};
static float glass[4]  = {0.3, 0.9, 0.8, 1};
static float red[4]    = {0.8, 0.1, 0.1, 1};
static float yellow[4] = {0.95, 0.85, 0.2, 1};

static void wheels(void)
{
    int i;

    for (i = -2; i <= 2; i++)
	{
	makercube(-0.24, 0.07, i * 0.16, 0.03, 0.07, 0.06, dark);
	makercube(0.24, 0.07, i * 0.16, 0.03, 0.07, 0.06, dark);
	}
}

/* the armoured train, or an ordinary one */

void drawTrainPart(int part, int civil)
{
    static float blue[4] = {0.15, 0.3, 0.6, 1};
    static float cream[4] = {0.9, 0.85, 0.7, 1};

    wheels();
    if (civil && (part > 0))
	{
	makercube(0, 0.24, 0, 0.23, 0.1, 0.43, blue);
	makercube(0, 0.42, 0, 0.225, 0.08, 0.42, cream);
	makercube(0, 0.42, 0, 0.23, 0.05, 0.36, glass);
	makercube(0, 0.52, 0, 0.23, 0.02, 0.43, dark);
	return;
	}
    if (part == 0)
	{
	makercube(0, 0.2, 0, 0.24, 0.07, 0.44, dark);
	makercube(0, 0.4, 0.1, 0.17, 0.15, 0.34, steel);
	makercube(0, 0.46, -0.3, 0.24, 0.24, 0.14, rust);
	makercube(0, 0.72, -0.3, 0.27, 0.03, 0.17, dark);
	makercube(0, 0.63, 0.3, 0.06, 0.1, 0.06, dark);
	makercube(0, 0.4, 0.46, 0.07, 0.07, 0.02, yellow);
	makercube(0, 0.12, 0.48, 0.26, 0.07, 0.03, red);
	}
    else
	{
	makercube(0, 0.32, 0, 0.24, 0.18, 0.42, olive);
	makercube(0, 0.52, 0, 0.2, 0.03, 0.36, dark);
	makercube(0, 0.62, 0, 0.14, 0.08, 0.14, steel);
	makercube(-0.06, 0.66, 0.26, 0.025, 0.025, 0.16, dark);
	makercube(0.06, 0.66, 0.26, 0.025, 0.025, 0.16, dark);
	}
    makercube(0, 0.18, -0.48, 0.04, 0.03, 0.06, dark);
}

/* two rails and their sleepers, around the city */

static void drawRails(float scrollX, float scrollZ)
{
    float x, z, heading, length = 8 * (TRAINSIDE - TRAINCORNER) + TWOPI * TRAINCORNER;
    float s, sx, cx;
    int side;

    glPushMatrix();
    glTranslatef(globalxshift + scrollX, 0, globalzshift + scrollZ);

    glColor3f(0.3, 0.2, 0.12);
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glBegin(GL_QUADS);
    for (s = 0; s < length; s += 0.4)
	{
	trainPlace(s, &x, &z, &heading);
	sx = sin(heading);
	cx = cos(heading);
	glVertex3f(x + cx * 0.34 + sx * 0.05, SHADOWS + 0.002, z - sx * 0.34 + cx * 0.05);
	glVertex3f(x - cx * 0.34 + sx * 0.05, SHADOWS + 0.002, z + sx * 0.34 + cx * 0.05);
	glVertex3f(x - cx * 0.34 - sx * 0.05, SHADOWS + 0.002, z + sx * 0.34 - cx * 0.05);
	glVertex3f(x + cx * 0.34 - sx * 0.05, SHADOWS + 0.002, z - sx * 0.34 - cx * 0.05);
	}
    glEnd();

    glColor3f(0.7, 0.7, 0.72);
    for (side = -1; side < 2; side += 2)
	{
	glBegin(GL_LINE_LOOP);
	for (s = 0; s < length; s += 0.4)
	    {
	    trainPlace(s, &x, &z, &heading);
	    glVertex3f(x + cos(heading) * 0.24 * side, SHADOWS + 0.02, z - sin(heading) * 0.24 * side);
	    }
	glEnd();
	}
    glPopAttrib();
    glPopMatrix();
}

static void drawShip(int counter)
{
    float z;
    int i;

    /* the hull narrows towards the bow */
    makercube(0, 0.14, -0.2, 0.3, 0.14, 0.6, hull);
    makercube(0, 0.14, 0.5, 0.22, 0.14, 0.14, hull);
    makercube(0, 0.14, 0.74, 0.12, 0.14, 0.12, hull);
    makercube(0, 0.02, -0.05, 0.31, 0.025, 0.75, red);
    makercube(0, 0.29, -0.1, 0.27, 0.01, 0.66, rust);

    makercube(0, 0.45, -0.15, 0.17, 0.16, 0.2, steel);
    makercube(0, 0.68, -0.12, 0.11, 0.09, 0.12, hull);
    makercube(0, 0.71, 0.005, 0.1, 0.03, 0.01, glass);
    makercube(0, 0.92, -0.14, 0.015, 0.18, 0.015, dark);
    makercube(0.06 * sin(counter * 0.2), 0.98, -0.14 + 0.06 * cos(counter * 0.2), 0.06, 0.02, 0.03, dark);
    makercube(0, 0.58, -0.42, 0.07, 0.16, 0.06, dark);

    /* three turrets */
    for (i = 0; i < 3; i++)
	{
	z = (i == 0) ? 0.55 : (i == 1) ? 0.25 : -0.65;
	makercube(0, 0.36 + 0.05 * (i == 1), z, 0.12, 0.07, 0.1, steel);
	makercube(-0.05, 0.38 + 0.05 * (i == 1), z + ((i == 2) ? -0.2 : 0.2), 0.02, 0.02, 0.14, dark);
	makercube(0.05, 0.38 + 0.05 * (i == 1), z + ((i == 2) ? -0.2 : 0.2), 0.02, 0.02, 0.14, dark);
	}
}

static void drawDisk(float y0, float r0, float y1, float r1, const float * color)
{
    int i;

    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= 16; i++)
	{
	float shade = 0.75 + 0.25 * sin(i * TWOPI / 16 + 0.7);

	glColor3f(color[0] * shade, color[1] * shade, color[2] * shade);
	glVertex3f(r0 * sin(i * TWOPI / 16), y0, r0 * cos(i * TWOPI / 16));
	glVertex3f(r1 * sin(i * TWOPI / 16), y1, r1 * cos(i * TWOPI / 16));
	}
    glEnd();
}

static void drawSaucer(int counter)
{
    int i;
    float a;

    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    drawDisk(-0.14, 0, -0.12, 0.3, dark);
    drawDisk(-0.12, 0.3, 0, 0.75, steel);
    drawDisk(0, 0.75, 0.1, 0.35, hull);
    drawDisk(0.1, 0.32, 0.25, 0.22, glass);
    drawDisk(0.25, 0.22, 0.32, 0, glass);
    glPopAttrib();

    for (i = 0; i < 8; i++)
	{
	a = i * TWOPI / 8 + counter * 0.08;
	makercube(0.66 * sin(a), 0.03, 0.66 * cos(a), 0.05, 0.04, 0.05,
		  ((i + counter / 4) % 2) ? yellow : red);
	}
}

/* back is what remains of the current step: 0 at its end; returns 0 for */
/* what is drawn like the ordinary vehicles                               */

/* alone, for the glossary */

void drawBossModel(int kind, int counter)
{
    struct tank t;

    memset(&t, 0, sizeof(t));
    t.type = MECHAG;
    t.boss = kind;
    t.strength = t.damage = 100;
    t.y = PLANEY;
    if (isTitan(&t))
	{
	drawTitan(&t, counter, 0, 0);
	return;
	}
    glPushMatrix();
    glTranslatef(0, PLANEY, 0);
    if (kind == BOSSTRAIN)
	{
	glScalef(1.4, 1.4, 1.4);
	drawTrainPart(0, 0);
	}
    else if (kind == BOSSSHIP)
	drawShip(counter);
    else if (kind == BOSSUFO)
	{
	glTranslatef(0, 0.6, 0);
	drawSaucer(counter);
	}
    glPopMatrix();
}

int drawBoss(struct tank * t, int counter, float back, int wreck)
{
    float x, z, heading, path;
    int part;

    if (isTitan(t))
	{
	drawTitan(t, counter, back, wreck);
	return(1);
	}
    switch (t->boss)
	{
	case BOSSTRAIN:
	case BOSSSHIP:
	    path = t->path - (wreck ? 0 : back * ((t->boss == BOSSSHIP) ? SHIPSPEED : t->broken ? 0 : TRAINSPEED));

	    if (t->boss == BOSSTRAIN)
		drawRails(scrollX, scrollZ);

	    for (part = 0; part < ((t->boss == BOSSTRAIN) ? TRAINPARTS : 1); part++)
		{
		partPlace(t, path, part, &x, &z, &heading);
		if ((fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
		    continue;
		glPushMatrix();
		glTranslatef(x + scrollX, PLANEY, z + scrollZ);
		glRotatef(heading * RAD_TO_SMALL_DEG, 0, 1, 0);
		if (wreck)
		    glRotatef((part % 2) ? 25 : -20, 0, 0, 1);
		if (t->boss == BOSSTRAIN)
		    drawTrainPart(part, 0);
		else
		    {
		    if (!wreck)
			glRotatef(2 * sin(counter * 0.1), 0, 0, 1);
		    glScalef(1.3, 1.3, 1.3);
		    drawShip(counter);
		    }
		glPopMatrix();
		}
	    return(1);

	case BOSSUFO:
	    glColor3f(0, 0, 0);
	    if (lod > 0)
		drawShadow(t->x, t->z, 0.5, 0.5);
	    glPushMatrix();
	    glTranslatef(t->x, t->y, t->z);
	    if (wreck)
		glRotatef(30, 1, 0, 0.4);
	    drawSaucer(counter);
	    glPopMatrix();
	    return(1);
	}
    return(0);
}
