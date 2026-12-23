/*
 * airport.c
 * the airport of some cities: airliners land, wait and take off. They can be
 * seized, shot down, or prevented from landing; the planes of the army come
 * from there too, and are rarer when the runway is cut or the tower destroyed
 *
 * As in traffic.c, the places are relative to the ground, and the random
 * numbers are not those of the game.
 */

#include "game.h"
#include "language.h"

#define HALFRUN	    4.6	    /* of the length of the runway */
#define HALFWIDE    0.55
#define ROOM	    1.2	    /* free on each side */
#define FAST	    0.11    /* when it touches the ground, or leaves it */
#define SLOW	    0.018
#define BRAKE	    0.0009
#define FARAWAY	    26	    /* where it appears */
#define SLOPE	    0.13
#define STOPTIME    250
#define PLANESCORE  150
#define TOWERSCORE  200
#define HURTS	    8	    /* energy lost by the monster it runs into */
#define CUTSHARE    0.15    /* of the planes of the army */

static struct
    {
    int here, alongX;
    float x, z;		    /* its middle */
    struct tree * tower;    /* NULL = destroyed */
    int told;
    } port;

enum { AWAY, LANDING, ROLLING, TURNING, WAITING, LEAVING, GOINGAROUND };

static struct
    {
    int state, wait, dir;
    float s, y, speed;	    /* place along the runway, height */
    float turn;		    /* half of a turn, from 0 to 1 */
    float oldS, oldY, oldTurn;
    } plane;

static unsigned int randomState = 1;
static int lost;	    /* planes destroyed or taken, for the scenarios */

static int dice(int n)
{
    randomState = randomState * 1103515245u + 12345u;
    return((randomState >> 16) % n);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

int onRunway(float x, float z, float room)
{
    float along, across;

    if (!port.here)
	return(0);
    along = port.alongX ? x - globalxshift - port.x : z - globalzshift - port.z;
    across = port.alongX ? z - globalzshift - port.z : x - globalxshift - port.x;
    return((fabs(along) < HALFRUN + room) && (fabs(across) < HALFWIDE + room));
}

static int freeStrip(float x, float z, int alongX, float side)
{
    float s;

    for (s = -HALFRUN; s <= HALFRUN + 0.1; s += ROOM / 2)
	if (!freePlace(x + (alongX ? s : 0), z + (alongX ? 0 : s), ROOM))
	    return(0);
    return(freePlace(x + (alongX ? 0 : side), z + (alongX ? side : 0), 1));
}

/* no monster begins on it, and it is not too far */

void placeAirport(int city)
{
    float r, a, x, z, side;
    int i, k, before = buildingsToDestroy;

    memset(&port, 0, sizeof(port));
    memset(&plane, 0, sizeof(plane));
    lost = 0;
    randomState = 77 + city;
    plane.wait = 100 + dice(200);
    if (ownGame || dailyGame || arenaGame || challengeGame || editing || !(airportCities() & (1 << city)) || (specialGame && withoutArmy()))
	return;
    for (r = 6; r < 17; r += 0.5)
	for (i = 0; i < 24; i++)
	    for (k = 0; k < 4; k++)
		{
		a = (i * 7) * TWOPI / 24;
		x = r * sin(a);
		z = r * cos(a);
		side = (k & 2) ? 1.75 : -1.75;
		if ((fabs((k & 1) ? z : x) < 4) || !freeStrip(x, z, k & 1, side))
		    continue;
		port.alongX = k & 1;
		port.x = x - globalxshift;
		port.z = z - globalzshift;
		addScenery(x + ((k & 1) ? 0 : side), z + ((k & 1) ? side : 0), 1, TOWERSHAPE);
		buildingsToDestroy = before;
		port.tower = treelist->next;
		port.here = 1;
		return;
		}
}

int airportHere(float * x, float * z)
{
    *x = port.x + globalxshift;
    *z = port.z + globalzshift;
    return(port.here);
}

int planesLost(void)
{
    return(lost);
}

/* its tree is about to be freed */

void towerFalls(struct tree * t)
{
    if ((t != port.tower) || !port.here)
	return;
    port.tower = NULL;
    if (mode == PLAYMODE)
	{
	Googelon.monsterScore += TOWERSCORE;
	announce(T(towerdown));
	}
}

static int isCut(void)
{
    float s;

    for (s = -HALFRUN; s <= HALFRUN; s += 0.4)
	if (craterNear(port.x + (port.alongX ? s : 0), port.z + (port.alongX ? 0 : s), HALFWIDE))
	    return(1);
    return(0);
}

static int monsterOnIt(void)
{
    return(!Googelon.monsterIsDead && !isFlying(&Googelon) && !isHidden(&Googelon) && onRunway(0, 0, Googelon.width));
}

/* the share of the planes among the reinforcements */

float airShare(int type)
{
    if (!port.here || ((type != AIRPLANE) && (type != FIGHTER)))
	return(1);
    return(((port.tower == NULL) || isCut()) ? CUTSHARE : 1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the airliner                                                     */

/* its place around the player */

int planePlace(float * x, float * y, float * z)
{
    *x = port.x + (port.alongX ? plane.s : 0) + globalxshift;
    *z = port.z + (port.alongX ? 0 : plane.s) + globalzshift;
    *y = PLANEY + plane.y;
    return(port.here && (plane.state != AWAY));
}

/* the monster has it in its hands */

void takePlane(void)
{
    plane.state = AWAY;
    plane.wait = 800 + dice(400);
    lost += 1;
}

static void explode(void)
{
    float x, y, z;
    int i;

    planePlace(&x, &y, &z);
    for (i = 0; i < 7; i++)
	addBoom(x + randy(0.6), y + 0.2 + randy(0.2), z + randy(0.6), &Googelon);
    smokeTank(x, y + 0.2, z, 0);
    if (plane.y < 0.2)
	addCrater(x, z, 0.55);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRASH, AL_FALSE, x, y, z);
#endif
    if (mode == PLAYMODE)
	Googelon.monsterScore += PLANESCORE;
    if ((hypot(x, z) < 1.4) && (y < Googelon.height + 0.3) && !isHidden(&Googelon) && !Googelon.monsterIsDead)
	{
	Googelon.energyRemaining -= woundOf(&Googelon, HURTS);
	addShake(0, 0, 0.8);
	}
    takePlane();
}

/* does a weapon of a monster touch it? */

static int touched(void)
{
    float x, y, z;
    struct projectile * p;
    struct boom * b;

    if (!planePlace(&x, &y, &z) || (fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	return(0);
    if (!Googelon.monsterIsDead && !isHidden(&Googelon) && (hypot(x, z) < Googelon.width + 0.45) && (y < Googelon.height - 0.1) && (y + 0.4 > Googelon.bottom))
	return(1);
    for (p = projectFlight->next; p != NULL; p = p->next)
	if ((p->mine != NULL) && (p->type != PROJWATER) && (fabs(p->y - y - 0.2) < 0.45) && (hypot(p->x - x, p->z - z) < 0.6))
	    return(1);
    for (b = projectboom->next; b != NULL; b = b->next)
	if ((b->mine != NULL) && (fabs(b->y - y - 0.2) < 0.5) && (hypot(b->x - x, b->z - z) < 0.6))
	    return(1);
    return(0);
}

static void arrive(void)
{
    plane.dir = dice(2) ? 1 : -1;
    plane.state = LANDING;
    plane.s = plane.oldS = -plane.dir * FARAWAY;
    plane.speed = FAST;
    plane.y = plane.oldY = (FARAWAY - HALFRUN + 0.4) * SLOPE;
    plane.turn = plane.oldTurn = 0;
}

void updateAirport(void)
{
    float before;

    if (!port.here)
	return;
    if (!port.told && (mode == PLAYMODE) && ((port.tower == NULL) || isCut()))
	{
	port.told = 1;
	announce(T(runwaycut));
	}
    plane.oldS = plane.s;
    plane.oldY = plane.y;
    plane.oldTurn = plane.turn;
    before = plane.dir * plane.s;	/* from -HALFRUN to HALFRUN on the runway */

    if ((plane.state != AWAY) && touched())
	{
	explode();
	return;
	}
    switch (plane.state)
	{
	case AWAY:
	    if (--plane.wait > 0)
		return;
	    plane.wait = 200;
	    if ((port.tower != NULL) && !isCut())
		arrive();
	    return;

	case LANDING:
	    plane.s += plane.dir * plane.speed;
	    plane.y = (-before - HALFRUN + 0.4) * SLOPE;
	    if ((plane.y > 0.5) && (plane.y < 1.1) && (monsterOnIt() || isCut() || (port.tower == NULL)))
		{
		plane.state = GOINGAROUND;
		if ((mode == PLAYMODE) && monsterOnIt())
		    announce(T(goingaround));
		}
	    if (plane.y <= 0)
		{
		plane.y = 0;
		plane.state = ROLLING;
		}
	    break;

	case GOINGAROUND:
	    plane.s += plane.dir * plane.speed;
	    plane.y += 0.035;
	    if (before > FARAWAY)
		{
		plane.state = AWAY;
		plane.wait = 300 + dice(300);
		}
	    break;

	case ROLLING:
	    /* what is in front of it makes it brake harder */
	    plane.speed -= monsterOnIt() ? 1.8 * BRAKE : BRAKE;
	    if (plane.speed < SLOW)
		plane.speed = monsterOnIt() ? 0 : SLOW;
	    plane.s += plane.dir * plane.speed;
	    if (craterNear(port.x + (port.alongX ? plane.s : 0), port.z + (port.alongX ? 0 : plane.s), 0.1))
		explode();
	    else if (before > HALFRUN - 0.7)
		plane.state = TURNING;
	    break;

	case TURNING:
	    plane.turn += 0.02;
	    if (plane.turn >= 1)
		{
		plane.dir = -plane.dir;
		plane.turn = plane.oldTurn = 0;
		plane.state = WAITING;
		plane.wait = STOPTIME;
		}
	    break;

	case WAITING:
	    if ((--plane.wait <= 0) && !monsterOnIt() && !isCut())
		{
		plane.state = LEAVING;
		plane.speed = 0;
		}
	    break;

	case LEAVING:
	    if ((plane.y == 0) && (plane.speed < 0.6 * FAST) && monsterOnIt())
		plane.speed = (plane.speed > 0.004) ? plane.speed - 0.004 : 0;
	    else
		plane.speed += (plane.speed < FAST) ? 0.0011 : 0;
	    plane.s += plane.dir * plane.speed;
	    if (plane.speed >= 0.9 * FAST)
		plane.y += (plane.y < 0.3) ? 0.012 : 0.03;
	    if ((plane.y == 0) && craterNear(port.x + (port.alongX ? plane.s : 0), port.z + (port.alongX ? 0 : plane.s), 0.1))
		explode();
	    else if (before > FARAWAY)
		{
		plane.state = AWAY;
		plane.wait = 250 + dice(300);
		}
	    break;
	}
}

/* for the scenarios: the plane is there, stopped in the middle */

void callPlane(int landing)
{
    arrive();
    if (!landing)
	{
	plane.state = WAITING;
	plane.wait = STOPTIME;
	plane.s = plane.oldS = 0;
	plane.y = plane.oldY = 0;
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static void line(float s1, float s2, float c1, float c2)
{
    if (port.alongX)
	{
	glVertex2f(s1, c1);
	glVertex2f(s2, c1);
	glVertex2f(s2, c2);
	glVertex2f(s1, c2);
	}
    else
	{
	glVertex2f(c1, s1);
	glVertex2f(c2, s1);
	glVertex2f(c2, s2);
	glVertex2f(c1, s2);
	}
}

/* flat on the ground, before the craters and without the depth */

void drawRunway(void)
{
    float x = port.x + globalxshift + scrollX, z = port.z + globalzshift + scrollZ, s;
    int i;

    if (!port.here || (fabs(x) > PLANESIZE + HALFRUN) || (fabs(z) > PLANESIZE + HALFRUN))
	return;
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glPushMatrix();
    glTranslatef(x, PLANEY + 0.003, z);
    glRotatef(90, 1, 0, 0);
    glBegin(GL_QUADS);
    glColor3f(0.24, 0.24, 0.26);
    line(-HALFRUN, HALFRUN, -HALFWIDE, HALFWIDE);
    if (lod >= 0)
	{
	glColor3f(0.92, 0.92, 0.92);
	for (s = -HALFRUN + 1.1; s < HALFRUN - 1.1; s += 0.6)
	    line(s, s + 0.35, -0.025, 0.025);
	for (i = -3; i <= 3; i++)
	    if (i != 0)
		{
		line(-HALFRUN + 0.15, -HALFRUN + 0.7, 0.13 * i - 0.04, 0.13 * i + 0.04);
		line(HALFRUN - 0.7, HALFRUN - 0.15, 0.13 * i - 0.04, 0.13 * i + 0.04);
		}
	line(-HALFRUN, HALFRUN, -HALFWIDE + 0.03, -HALFWIDE + 0.05);
	line(-HALFRUN, HALFRUN, HALFWIDE - 0.05, HALFWIDE - 0.03);
	}
    glEnd();
    glPopMatrix();
    glPopAttrib();
}

/* the nose is along z; its wheels are at the height 0 */

void drawAirliner(void)
{
    static float white[4] = {0.93, 0.94, 0.96, 1}, blue[4] = {0.1, 0.3, 0.7, 1}, grey[4] = {0.55, 0.57, 0.6, 1}, dark[4] = {0.1, 0.12, 0.16, 1};
    int s, i;

    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    makercube(0, 0.2, 0, 0.1, 0.1, 0.6, white);
    makercube(0, 0.18, 0.66, 0.07, 0.07, 0.08, white);
    makercube(0, 0.24, 0.62, 0.08, 0.025, 0.05, dark);
    makercube(0, 0.22, -0.68, 0.06, 0.06, 0.1, white);
    makercube(0, 0.17, 0, 0.103, 0.015, 0.6, blue);
    makercube(0, 0.42, -0.68, 0.015, 0.16, 0.09, blue);
    makercube(0, 0.27, -0.7, 0.28, 0.012, 0.07, grey);
    for (s = -1; s < 2; s += 2)
	{
	glBegin(GL_TRIANGLES);
	glColor3f(0.72, 0.74, 0.78);
	glVertex3f(0.08 * s, 0.17, 0.2);
	glVertex3f(0.08 * s, 0.17, -0.18);
	glVertex3f(0.8 * s, 0.24, -0.3);
	glVertex3f(0.08 * s, 0.17, 0.2);
	glVertex3f(0.8 * s, 0.24, -0.3);
	glVertex3f(0.8 * s, 0.24, -0.18);
	glEnd();
	makercube(0.33 * s, 0.12, 0.04, 0.045, 0.045, 0.1, grey);
	makercube(0.06 * s, 0.05, -0.08, 0.02, 0.05, 0.03, dark);
	if (lod > 0)
	    for (i = 0; i < 8; i++)
		makercube(0.101 * s, 0.24, -0.45 + 0.12 * i, 0.002, 0.018, 0.025, dark);
	}
    makercube(0, 0.05, 0.48, 0.015, 0.05, 0.03, dark);
    glPopAttrib();
}

void drawAirport(float still)
{
    float s, x, z, y;

    if (!port.here || (plane.state == AWAY))
	return;
    s = plane.oldS + (plane.s - plane.oldS) * still;
    y = plane.oldY + (plane.y - plane.oldY) * still;
    x = port.x + (port.alongX ? s : 0) + globalxshift + scrollX;
    z = port.z + (port.alongX ? 0 : s) + globalzshift + scrollZ;
    if ((fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	return;
    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glTranslatef(x, PLANEY + y, z);
    glRotatef((port.alongX ? 90 : 0) + ((plane.dir > 0) ? 0 : 180) + 180 * (plane.oldTurn + (plane.turn - plane.oldTurn) * still), 0, 1, 0);
    if ((plane.state == GOINGAROUND) || ((plane.state == LEAVING) && (plane.y > 0)))
	glRotatef(-12, 1, 0, 0);
    drawAirliner();
    glPopAttrib();
    glPopMatrix();
}

/* the control tower and the terminal */

void drawControlTower(int counter)
{
    static float wall[4] = {0.8, 0.8, 0.78, 1}, glass[4] = {0.3, 0.5, 0.62, 1}, dark[4] = {0.25, 0.27, 0.3, 1}, red[4] = {0.9, 0.15, 0.1, 1}, roof[4] = {0.5, 0.55, 0.6, 1};

    makercube(0.3, 0.45, 0, 0.09, 0.45, 0.09, wall);
    makercube(0.3, 0.96, 0, 0.17, 0.08, 0.17, glass);
    makercube(0.3, 1.06, 0, 0.19, 0.02, 0.19, dark);
    makercube(0.3, 1.18, 0, 0.012, 0.1, 0.012, red);
    makercube(-0.22, 0.14, 0, 0.36, 0.14, 0.3, wall);
    makercube(-0.22, 0.15, 0, 0.365, 0.05, 0.305, glass);
    makercube(-0.22, 0.3, 0, 0.4, 0.02, 0.34, roof);
    if (counter >= 0)
	{
	glPushMatrix();
	glTranslatef(-0.35, 0.32, 0);
	glRotatef(5 * counter, 0, 1, 0);
	makercube(0, 0.07, 0, 0.015, 0.06, 0.015, dark);
	makercube(0, 0.15, 0, 0.14, 0.04, 0.012, red);
	glPopMatrix();
	}
}

/* at night, see lights.c */

void lightAirport(float still)
{
    float x = port.x + globalxshift + scrollX, z = port.z + globalzshift + scrollZ, s, s2;
    int i;

    if (!port.here || !hasPower(port.x + globalxshift, port.z + globalzshift))
	return;
    if ((fabs(x) < PLANESIZE) && (fabs(z) < PLANESIZE))
	for (s = -HALFRUN; s <= HALFRUN + 0.1; s += HALFRUN / 6)
	    for (i = -1; i < 2; i += 2)
		halo(x + (port.alongX ? s : i * HALFWIDE), PLANEY + 0.05, z + (port.alongX ? i * HALFWIDE : s), 0.07, 0.5, 0.7, 1);
    if (plane.state == AWAY)
	return;
    s = plane.oldS + (plane.s - plane.oldS) * still;
    s2 = s + 0.75 * plane.dir * cos(PI * plane.turn);
    x += port.alongX ? s2 : 0;
    z += port.alongX ? 0 : s2;
    if ((fabs(x) < PLANESIZE) && (fabs(z) < PLANESIZE))
	halo(x, PLANEY + plane.y + 0.2, z, 0.25, 1, 1, 0.85);
}
