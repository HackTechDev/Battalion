/*
 * convoy.c
 * the special vehicles of the army: the airship which throws nets and the
 * truck which unrolls false tanks; the armoured train is in traffic.c
 *
 * They are a helicopter and a launcher whose field kind is set, like the
 * boats: every weapon already knows how to destroy them. The false tanks are
 * not in the list of the vehicles, so that nothing takes them for real ones.
 */

#include "game.h"
#include "language.h"

#define AIRSHIPAGE   900	/* age of the army from which they come */
#define TRUCKAGE     300
#define AIRSHIPSHARE 5		/* one helicopter out of so many */
#define TRUCKSHARE   5
#define AIRSHIPSCORE 60
#define NETRANGE     4.5
#define NETFLIGHT    22		/* steps before the net falls */
#define NETSIZE      0.55
#define NETTIME      75		/* steps under the net */
#define NETDELAY     160
#define SHAKE	     9		/* steps won each time the monster turns the other way */
#define NUMFAKES     6
#define FAKEDELAY    70		/* steps between two false tanks */
#define FAKELIFE     1500

static struct { float x, z, theta; int life, age; } fakes[NUMFAKES];
static struct { float x, y, z, goalx, goalz; int flight; } net;
static int netTime, side, lastHead;

static float dice(void)
{
    return((rand() % 1000) / 1000.0);
}

void resetConvoy(void)
{
    memset(fakes, 0, sizeof(fakes));
    memset(&net, 0, sizeof(net));
    netTime = side = 0;
    lastHead = Googelon.headHorzRotate;
}

int noneOf(int kind)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (t->kind == kind)
	    return(0);
    return(1);
}

/* the weapons of the monsters only know this one */

int typeOfSpecial(int kind)
{
    return(((kind == AIRSHIP) || (kind == SPOTTER)) ? HELO : ((kind == ROBOT) || (kind == COMMANDER)) ? MECHAG : (kind == GUARD) ? TANK : LAUNCHER);
}

void makeSpecial(struct tank * t, int kind)
{
    t->kind = kind;
    if (kind == ROBOT)
	startRobot(t);
    else if (kind == COMMANDER)
	startChief(t);
    else if (kind > ROBOT)
	startSquad(t);
    else if (kind == AIRSHIP)
	{
	t->damage = 3;
	t->speed *= 0.4;
	t->range = NETRANGE;
	t->finalR = 1.6;
	t->y = PLANEY + 1.3;
	t->count = NETDELAY / 2;
	}
    else if (kind == SUBMARINE)
	{
	t->damage = 2;
	t->range = 8;
	}
    else
	{
	t->damage = 2;
	t->finalR = 3.5;
	t->count = FAKEDELAY / 2;
	}
}

/* called for each reinforcement of the army */

void specialVehicle(struct tank * t)
{
    int kind;

    if ((mode != PLAYMODE) || defendGame || arenaGame || t->boat)
	return;
    if ((t->type == HELO) && (armyAge() >= AIRSHIPAGE) && noneOf(AIRSHIP) && (rand() % AIRSHIPSHARE == 0))
	makeSpecial(t, AIRSHIP);
    else if ((t->type == LAUNCHER) && (armyAge() >= TRUCKAGE) && noneOf(DECOY) && (rand() % TRUCKSHARE == 0))
	makeSpecial(t, DECOY);
    else if ((kind = squadKind(t->type)) != 0)
	makeSpecial(t, kind);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* instead of the rockets; r = distance of the monster which it aims at */

void specialFires(struct tank * t, struct monsterInfo * m)
{
    int i;

    if (t->count > 0)
	return;

    if (t->kind == ROBOT)
	{
	robotFires(t, m);
	return;
	}
    if (t->kind == COMMANDER)
	{
	chiefFires(t, m);
	return;
	}
    /* they have no weapon */
    if (t->kind > ROBOT)
	return;
    if (t->kind == SUBMARINE)
	{
	submarineFires(t, m);
	return;
	}
    if (t->kind == AIRSHIP)
	{
	if ((m != &Googelon) || (net.flight > 0) || (netTime > 0))
	    return;
	t->count = NETDELAY;
	net.flight = NETFLIGHT;
	net.x = t->x - globalxshift;
	net.y = t->y - 0.2;
	net.z = t->z - globalzshift;
	net.goalx = -globalxshift;
	net.goalz = -globalzshift;
#ifdef SOUND
	doSoundAt(getFreeSource(), SWIPE, AL_FALSE, t->x, 0, t->z);
#endif
	return;
	}

    for (i = 0; i < NUMFAKES; i++)
	if (fakes[i].life == 0)
	    {
	    t->count = FAKEDELAY;
	    fakes[i].theta = (i + 0.6 * dice()) * TWOPI / NUMFAKES;
	    fakes[i].x = t->x - globalxshift + 0.8 * sin(fakes[i].theta);
	    fakes[i].z = t->z - globalzshift + 0.8 * cos(fakes[i].theta);
	    fakes[i].life = FAKELIFE;
	    fakes[i].age = 0;
	    return;
	    }
}

void specialLost(struct tank * t)
{
    int i;

    if (t->kind == ROBOT)
	robotLost();
    if (t->kind == COMMANDER)
	chiefLost();

    if (t->kind == AIRSHIP)
	{
	Googelon.monsterScore += AIRSHIPSCORE;
	netTime = 0;
	}
    /* nobody blows air into them any more */
    if (t->kind == DECOY)
	for (i = 0; i < NUMFAKES; i++)
	    if (fakes[i].life > 30)
		fakes[i].life = 30;
}

int fakeCount(void)
{
    int i, count = 0;

    for (i = 0; i < NUMFAKES; i++)
	count += (fakes[i].life > 0);
    return(count);
}

int fakePlace(int i, float * x, float * z)
{
    if ((i >= NUMFAKES) || (fakes[i].life == 0))
	return(0);
    *x = fakes[i].x + globalxshift;
    *z = fakes[i].z + globalzshift;
    return(1);
}

/* steps during which the monster still cannot walk */

int underNet(void)
{
    return(netTime);
}

int numFakes(void)
{
    return(NUMFAKES);
}

void catchInNet(void)
{
    netTime = NETTIME;
    side = 0;
    announce(T(net));
}

static void updateNet(void)
{
    int turning = Googelon.headHorzRotate - lastHead;

    lastHead = Googelon.headHorzRotate;
    turning = (abs(turning) > 1800) ? 0 : (turning > 0) - (turning < 0);

    if (net.flight > 0)
	{
	net.x += (net.goalx - net.x) / net.flight;
	net.z += (net.goalz - net.z) / net.flight;
	net.y += (PLANEY + 0.5 - net.y) / net.flight;
	net.flight -= 1;
	if ((net.flight == 0) && !Googelon.monsterIsDead && !isHidden(&Googelon) && !climbing() &&
	    (hypot(net.x + globalxshift, net.z + globalzshift) < NETSIZE))
	    {
	    catchInNet();
	    }
	return;
	}
    if (netTime == 0)
	return;

    netTime -= 1;
    /* it shakes itself, or tears the net by striking */
    if ((turning != 0) && (turning != side))
	{
	netTime -= SHAKE;
	side = turning;
	}
    if ((strikeAngle(0, 0) != 0) || Googelon.monsterIsDead || (netTime < 0))
	netTime = 0;
}

/* one step */

void updateConvoy(void)
{
    int i;

    updateNet();
    for (i = 0; i < NUMFAKES; i++)
	{
	if (fakes[i].life == 0)
	    continue;
	fakes[i].life -= 1;
	fakes[i].age += 1;
	if (hurtAt(fakes[i].x, fakes[i].z, 0.1))
	    {
	    /* the whole effect of surprise is lost, and the combo too */
	    fakes[i].life = 0;
	    breakCombo();
	    if (mode == PLAYMODE)
		announce(T(fake));
#ifdef SOUND
	    doSoundAt(getFreeSource(), SWIPE, AL_FALSE, fakes[i].x + globalxshift, 0, fakes[i].z + globalzshift);
#endif
	    }
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static void mesh(float radius, float height)
{
    int i, j;
    float a, r;

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(1.5);
    glColor3f(0.85, 0.8, 0.6);
    for (i = 0; i < 10; i++)
	{
	glBegin(GL_LINE_STRIP);
	for (j = 0; j <= 5; j++)
	    {
	    a = i * TWOPI / 10;
	    r = radius * sin(j * PI / 10);
	    glVertex3f(r * sin(a), height * cos(j * PI / 10), r * cos(a));
	    }
	glEnd();
	}
    for (j = 1; j <= 5; j++)
	{
	r = radius * sin(j * PI / 10);
	glBegin(GL_LINE_LOOP);
	for (i = 0; i < 20; i++)
	    glVertex3f(r * sin(i * TWOPI / 20), height * cos(j * PI / 10), r * cos(i * TWOPI / 20));
	glEnd();
	}
    glPopAttrib();
}

void drawConvoy(float still)
{
    float back = 1 - still, size;
    int i;

    if (net.flight > 0)
	{
	glPushMatrix();
	glTranslatef(net.x + (net.goalx - net.x) / net.flight * still + globalxshift + scrollX, net.y,
		     net.z + (net.goalz - net.z) / net.flight * still + globalzshift + scrollZ);
	size = 0.15 + 0.4 * (1 - (float) net.flight / NETFLIGHT);
	mesh(size, 0.2);
	glPopMatrix();
	}
    if ((netTime > 0) && (lod >= 0))
	{
	glPushMatrix();
	glTranslatef(0.02 * sin(mainCounter * 1.7), PLANEY, 0);
	mesh(0.45, Googelon.height - PLANEY + 0.05);
	glPopMatrix();
	}

    for (i = 0; i < NUMFAKES; i++)
	{
	if (fakes[i].life == 0)
	    continue;
	/* it fills with air, trembles, and empties at the end */
	size = (fakes[i].age - back < 20) ? 0.1 + 0.045 * (fakes[i].age - back) : 1;
	if (fakes[i].life < 20)
	    size = 0.05 + 0.045 * fakes[i].life;
	glPushMatrix();
	glTranslatef(fakes[i].x + globalxshift + scrollX, PLANEY, fakes[i].z + globalzshift + scrollZ);
	glRotatef(fakes[i].theta * 180 / PI, 0, 1, 0);
	glScalef(1, size * (1 + 0.06 * sin(mainCounter * 0.3 + i)), 1);
	drawPlainTank();
	glPopMatrix();
	}
}

void drawAirship(struct tank * t, int counter)
{
    static float skin[4] = {0.55, 0.57, 0.5, 1}, fin[4] = {0.5, 0.15, 0.12, 1}, cabin[4] = {0.25, 0.27, 0.25, 1};
    static float glass[4] = {0.5, 0.75, 0.9, 1};
    static const float shape[8] = {0.02, 0.13, 0.19, 0.22, 0.22, 0.19, 0.13, 0.03};
    int i;

    /* slices, wider in the middle */
    for (i = 0; i < 8; i++)
	{
	makercube(0, 0.12, (i - 3.5) * 0.16, shape[i], shape[i] * 0.6, 0.082, skin);
	makercube(0, 0.12, (i - 3.5) * 0.16, shape[i] * 0.6, shape[i], 0.082, skin);
	}
    makercube(0, 0.12, -0.58, 0.012, 0.25, 0.09, fin);
    makercube(0, 0.12, -0.58, 0.25, 0.012, 0.09, fin);
    makercube(0, -0.14, 0.08, 0.06, 0.05, 0.18, cabin);
    makercube(0, -0.13, 0.2, 0.062, 0.025, 0.05, glass);
    glPushMatrix();
    glTranslatef(0, -0.14, -0.13);
    glRotatef(counter * 40 % 360, 0, 0, 1);
    makercube(0, 0, 0, 0.1, 0.012, 0.008, cabin);
    glPopMatrix();
}

void drawDecoy(struct tank * t)
{
    static float khaki[4] = {0.45, 0.42, 0.25, 1}, sheet[4] = {0.62, 0.58, 0.4, 1}, dark[4] = {0.12, 0.12, 0.12, 1};
    static float glass[4] = {0.5, 0.7, 0.85, 1}, hose[4] = {0.8, 0.65, 0.1, 1};
    int i;

    for (i = 0; i < 6; i++)
	makercube((i % 2) ? 0.1 : -0.1, 0.04, (i / 2 - 1) * 0.15, 0.02, 0.04, 0.04, dark);
    makercube(0, 0.08, 0, 0.1, 0.02, 0.25, khaki);
    makercube(0, 0.15, 0.18, 0.09, 0.07, 0.06, khaki);
    makercube(0, 0.18, 0.21, 0.08, 0.03, 0.035, glass);
    makercube(0, 0.18, -0.07, 0.1, 0.09, 0.17, sheet);
    makercube(0, 0.28, -0.07, 0.07, 0.02, 0.17, sheet);
    makercube(0, 0.14, -0.26, 0.05, 0.05, 0.02, hose);
}

/* those after the submarine; c: age of the wreck, 0 = none */

void drawSpecialModel(struct tank * t, int counter, int c)
{
    switch (t->kind)
	{
	case ROBOT: drawRobot(t, c);
		    break;
	case COMMANDER: drawChief(t, counter, c);
		    break;
	default:    drawSquad(t, counter, c > 0);
		    break;
	}
}
