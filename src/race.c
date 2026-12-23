/*
 * race.c
 * one of the modes of modes.c: gates across the city, one after the other.
 * Alone against the clock and the ghost of the record, or against a friend
 */

#include "game.h"
#include "language.h"

#define GATES	    12
#define INNER	    5.0	    /* one near, one far */
#define OUTER	    9.0
#define ROOM	    0.75
#define REACH	    0.85
#define WIDTH	    0.7	    /* half of a gate */
#define RACEPLACE   40	    /* of the records, see modes.c */

/* the places are relative to the ground */
static struct { float x, z, angle; } gates[GATES];
static int gateCount, passed[2];

int racing(void)
{
    return((specialGame == GAMERACE) && (mode == PLAYMODE));
}

/* a city has just been read */

void planRace(void)
{
    float a, r, x, z, beforeX = -globalxshift, beforeZ = -globalzshift, wanted;
    int i, j, k;

    gateCount = passed[0] = passed[1] = 0;
    if (!racing())
	return;
    for (i = 0; i < GATES; i++)
	{
	wanted = (i % 2) ? OUTER : INNER;
	/* the nearest free place: farther or nearer, then on the sides */
	for (k = 0; k < 9 * 10; k++)
	    {
	    j = k / 9;
	    a = (i + 0.1 * (((k % 9) + 1) / 2) * ((k % 2) ? 1 : -1)) * TWOPI / GATES;
	    r = wanted + 0.4 * ((j + 1) / 2) * ((j % 2) ? 1 : -1);
	    x = r * sin(a);
	    z = r * cos(a);
	    if (!freePlace(x, z, ROOM))
		continue;
	    gates[gateCount].x = x - globalxshift;
	    gates[gateCount].z = z - globalzshift;
	    gateCount += 1;
	    break;
	    }
	}
    /* across the way from the previous one to the next one */
    for (i = 0; i < gateCount; i++)
	{
	j = (i + 1 < gateCount) ? i + 1 : i;
	gates[i].angle = atan2(gates[j].x - beforeX, gates[j].z - beforeZ);
	beforeX = gates[i].x;
	beforeZ = gates[i].z;
	}
}

int gatesPassed(int who)
{
    return(passed[who]);
}

int gatesInAll(void)
{
    return(gateCount);
}

/* the next one of a player; 0 when there is none */

int nextGate(int who, float * x, float * z)
{
    if (!racing() || (passed[who] >= gateCount))
	return(0);
    *x = gates[passed[who]].x + globalxshift;
    *z = gates[passed[who]].z + globalzshift;
    return(1);
}

int raceBest(int city)
{
    return(bestTime(RACEPLACE + city));
}

/* returns 1 if it is the best time of this city */

int raceRecord(int spent)
{
    int best = raceBest(currentLevel);

    if ((duoGame != ONEPLAYER) || ((best > 0) && (spent >= best)))
	return(0);
    if (!replaying())
	writeTime(RACEPLACE + currentLevel, spent);
    return(1);
}

/* one step; returns the number of the winner */

int updateRace(void)
{
    struct targetInfo * t = secondPlayer();
    float x, z;
    int who;

    Googelon.energyRemaining = maxEnergy();
    if (t != NULL)
	t->monster.energyRemaining = MAXLIFE;
    for (who = 0; who < ((t != NULL) ? 2 : 1); who++)
	{
	if (!nextGate(who, &x, &z) || (hypot(x - (who ? t->x : 0), z - (who ? t->z : 0)) > REACH))
	    continue;
	passed[who] += 1;
#ifdef SOUND
	doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
	if (passed[who] == gateCount)
	    return(who + 1);
	}
    return(0);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static void drawGate(int i)
{
    static float grey[4] = {0.55, 0.57, 0.6, 1}, green[4] = {0.2, 0.6, 0.25, 1};
    static float white[4] = {0.95, 0.95, 0.95, 1}, black[4] = {0.08, 0.08, 0.08, 1};
    float gold[4] = {1, 0.75 + 0.25 * sin(mainCounter * 0.3), 0.1, 1}, blue[4] = {0.2, 0.5 + 0.3 * sin(mainCounter * 0.3), 1, 1};
    float * color = (i == passed[0]) ? gold : ((duoGame != ONEPLAYER) && (i == passed[1])) ? blue : (i < passed[0]) ? green : grey;
    int j;

    glPushMatrix();
    glTranslatef(gates[i].x + globalxshift + scrollX, PLANEY, gates[i].z + globalzshift + scrollZ);
    glRotatef(gates[i].angle * 180 / PI, 0, 1, 0);
    makercube(-WIDTH, 1, 0, 0.06, 1, 0.06, color);
    makercube(WIDTH, 1, 0, 0.06, 1, 0.06, color);
    makercube(0, 2.05, 0, WIDTH + 0.06, 0.06, 0.06, color);
    /* the last one has the pattern of the flag */
    if (i == gateCount - 1)
	for (j = 0; j < 14; j++)
	    makercube(-0.6 + 0.2 * (j % 7), 2.21 + 0.2 * (j / 7), 0, 0.1, 0.1, 0.02, ((j % 7 + j / 7) % 2) ? black : white);
    glPopMatrix();
}

/* above the monster, the way to its next gate */

static void drawArrow(int who, float x, float z)
{
    float gx, gz, a, y = PLANEY + 2.5;

    if (!nextGate(who, &gx, &gz))
	return;
    a = atan2(gx - x, gz - z);
    x += scrollX;
    z += scrollZ;
    if (who)
	glColor3f(0.3, 0.7, 1);
    else
	glColor3f(1, 0.85, 0.1);
    glBegin(GL_TRIANGLES);
	glVertex3f(x + 0.55 * sin(a), y, z + 0.55 * cos(a));
	glVertex3f(x - 0.3 * sin(a) + 0.25 * cos(a), y, z - 0.3 * cos(a) - 0.25 * sin(a));
	glVertex3f(x - 0.12 * sin(a), y + 0.1, z - 0.12 * cos(a));
	glVertex3f(x + 0.55 * sin(a), y, z + 0.55 * cos(a));
	glVertex3f(x - 0.3 * sin(a) - 0.25 * cos(a), y, z - 0.3 * cos(a) + 0.25 * sin(a));
	glVertex3f(x - 0.12 * sin(a), y + 0.1, z - 0.12 * cos(a));
    glEnd();
}

void drawRace(void)
{
    struct targetInfo * t = secondPlayer();
    int i;

    if (!racing())
	return;
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    for (i = 0; i < gateCount; i++)
	if (hypot(gates[i].x + globalxshift - eyeX, gates[i].z + globalzshift - eyeZ) < PLANESIZE)
	    drawGate(i);
    drawArrow(0, 0, 0);
    if (t != NULL)
	drawArrow(1, t->x, t->z);
    glPopAttrib();
    glColor3f(1, 1, 1);
}
