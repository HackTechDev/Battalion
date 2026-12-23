/*
 * golf.c
 * one of the modes of modes.c: raze a quarter of the city in as few strokes as
 * possible. There is no army, and the energy does not matter
 */

#include "game.h"
#include "language.h"

#define QUARTER	    3.1	    /* its radius */
#define WANTED	    12	    /* buildings */
#define FEWEST	    5
#define FARTHEST    16
#define HOLD	    12	    /* steps with the weapon for each stroke */
#define ENDING	    45	    /* the last buildings fall */
#define BESTPLACE   20	    /* the records, after the times of the cities */

static float midX, midZ;    /* relative to the ground */
static int count, strokes, held, ending, record;

int golfing(void)
{
    return((specialGame == GAMEGOLF) && (mode == PLAYMODE));
}

static int inside(struct tree * t)
{
    return((t->type == 1) && !isDefense(t) && !isBridge(t) && (t->treeshape != BASESHAPE) && (t->treeshape != 33) &&
	   (hypot(t->x - globalxshift - midX, t->z - globalzshift - midZ) < QUARTER));
}

static int buildingsLeft(void)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	n += inside(t) && t->intact;
    return(n);
}

/* a city has just been read: the monster goes beside the best quarter */

void planGolf(void)
{
    struct tree * t;
    float x, z, a, r, value, best = -1000, bestX = 0, bestZ = 0;
    int i;

    count = strokes = held = ending = record = 0;
    if (!golfing())
	return;
    for (t = treelist->next; t != NULL; t = t->next)
	{
	if ((t->type != 1) || (hypot(t->x, t->z) > FARTHEST))
	    continue;
	midX = t->x - globalxshift;
	midZ = t->z - globalzshift;
	i = buildingsLeft();
	value = -fabs(i - WANTED) - 0.1 * hypot(t->x, t->z) - ((i < FEWEST) ? 100 : 0);
	if (value > best)
	    {
	    best = value;
	    bestX = midX;
	    bestZ = midZ;
	    }
	}
    midX = bestX;
    midZ = bestZ;
    count = buildingsToDestroy = buildingsLeft();

    /* in front of it, as near as possible to the usual direction */
    for (r = QUARTER + 0.6; r < QUARTER + 5; r += 0.4)
	for (i = 0; i < 24; i++)
	    {
	    a = (i + 1) / 2 * TWOPI / 24 * ((i % 2) ? 1 : -1);
	    x = midX + globalxshift - r * sin(a);
	    z = midZ + globalzshift - r * cos(a);
	    if (freePlace(x, z, 0.8))
		{
		scrollWorld(x, z);
		rememberStep();
		Googelon.headHorzRotate = ((int) (a * RAD_TO_BIG_DEG) + 3600) % 3600;
		return;
		}
	    }
}

/* each attack of the player is counted where it starts */

void golfStroke(int n)
{
    if (golfing() && !ending)
	strokes += n;
}

int golfStrokes(void)
{
    return(strokes);
}

int golfPar(void)
{
    return(count);
}

int golfBest(int city)
{
    return(bestTime(BESTPLACE + city));
}

int golfRecord(void)
{
    return(record);
}

/* one step; returns 1 when the game is over */

int updateGolf(void)
{
    int best = golfBest(currentLevel);

    Googelon.energyRemaining = maxEnergy();
    buildingsToDestroy = buildingsLeft();
    if (!Googelon.beamOn)
	held = 0;
    else if (held++ % HOLD == 0)
	golfStroke(1);

    if (buildingsToDestroy > 0)
	return(0);
    if (++ending < ENDING)
	return(0);
    record = (best == 0) || (strokes < best);
    if (record && !replaying())
	writeTime(BESTPLACE + currentLevel, strokes);
    return(1);
}

/* the limit of the quarter, and the flag in its middle */

void drawGolf(void)
{
    static float pole[4] = {0.95, 0.95, 0.95, 1};
    float x, z, a, b, wave = 0.05 * sin(mainCounter * 0.25);
    int i;

    if (!golfing())
	return;
    x = midX + globalxshift + scrollX;
    z = midZ + globalzshift + scrollZ;
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glColor3f(1, 0.85, 0.1);
    glBegin(GL_QUADS);
    for (i = 0; i < 48; i += 2)
	{
	a = i * TWOPI / 48;
	b = (i + 1.2) * TWOPI / 48;
	glVertex3f(x + QUARTER * sin(a), PLANEY + 0.02, z + QUARTER * cos(a));
	glVertex3f(x + QUARTER * sin(b), PLANEY + 0.02, z + QUARTER * cos(b));
	glVertex3f(x + (QUARTER + 0.1) * sin(b), PLANEY + 0.02, z + (QUARTER + 0.1) * cos(b));
	glVertex3f(x + (QUARTER + 0.1) * sin(a), PLANEY + 0.02, z + (QUARTER + 0.1) * cos(a));
	}
    glEnd();
    makercube(x, PLANEY + 1.6, z, 0.025, 1.6, 0.025, pole);
    glColor3f(0.95, 0.1, 0.1);
    glBegin(GL_TRIANGLES);
	glVertex3f(x, PLANEY + 3.2, z);
	glVertex3f(x, PLANEY + 2.5, z);
	glVertex3f(x + 0.9, PLANEY + 2.85 + wave, z + 2 * wave);
    glEnd();
    glPopAttrib();
    glColor3f(1, 1, 1);
}
