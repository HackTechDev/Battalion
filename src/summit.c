/*
 * summit.c
 * one of the modes of modes.c, king of the hill: two monsters, and a mound on
 * which each one must stay alone. All of them can walk on it
 */

#include "game.h"
#include "language.h"

#define MOUND	    0.8	    /* its height */
#define TOP	    1.5	    /* radius of the flat part */
#define FOOTHILL    3.1
#define CLEARED	    3.6	    /* nothing stands around it */
#define HOLDTIME    1000    /* steps on the top to win */
#define GAMETIME    4500    /* the game is no longer than that */
#define BACKPLACE   4.6	    /* where a dead monster comes back */
#define SIDES	    40

static float midX, midZ;    /* relative to the ground */
static int held[2], steps, king;	/* king: 1, 2, 0 = nobody, 3 = both */

int summiting(void)
{
    return((specialGame == GAMEHILL) && (mode == PLAYMODE));
}

/* a city has just been read: the mound takes the place of what was there */

void planSummit(void)
{
    static const float places[] = {5.5, -5.5, 7.5, -7.5, 9.5, -9.5};
    struct targetInfo * r = secondPlayer();
    struct tree * t, * next;
    float z = places[0];
    unsigned int i;

    held[0] = held[1] = steps = king = 0;
    if (!summiting())
	return;
    for (i = 0; i < sizeof(places) / sizeof(places[0]); i++)
	if (fabs(places[i] - railwayPlace()) > CLEARED)
	    {
	    z = places[i];
	    break;
	    }
    midX = -globalxshift;
    midZ = z - globalzshift;
    for (t = treelist; t->next != NULL; )
	if (hypot(t->next->x, t->next->z - z) < CLEARED)
	    {
	    next = t->next->next;
	    if ((t->next->type == 1) && !isDefense(t->next) && (t->next->treeshape != BASESHAPE) && (t->next->treeshape != 33))
		buildingsToDestroy -= 1;
	    free(t->next);
	    t->next = next;
	    }
	else
	    t = t->next;
    cutRoads(0, z, FOOTHILL, FOOTHILL);
    /* the opponent is on the other side */
    if (r != NULL)
	{
	r->x = 0;
	r->z = 2 * z;
	r->monster.headHorzRotate = (z > 0) ? 1800 : 0;
	setMotion(&r->motion, r->x, 0, r->z);
	}
}

float summitHeight(float x, float z)
{
    float d;

    if (!summiting())
	return(0);
    d = hypot(x - midX - globalxshift, z - midZ - globalzshift);
    return((d < TOP) ? MOUND : (d < FOOTHILL) ? MOUND * (FOOTHILL - d) / (FOOTHILL - TOP) : 0);
}

int summitPlace(float * x, float * z)
{
    *x = midX + globalxshift;
    *z = midZ + globalzshift;
    return(summiting());
}

/* seconds on the top */

int summitTime(int who)
{
    return(held[who] * STEPTIME / 1000);
}

static int isUpThere(struct monsterInfo * m, float x, float z)
{
    return(!m->monsterIsDead && !isHidden(m) && (hypot(x - midX - globalxshift, z - midZ - globalzshift) < TOP));
}

/* one which comes back begins again from below */

void leaveSummit(int who)
{
    struct targetInfo * r = secondPlayer();
    float z = midZ + globalzshift + (who ? BACKPLACE : -BACKPLACE);

    if (!summiting())
	return;
    if (!who)
	{
	scrollWorld(midX + globalxshift, z);
	rememberStep();
	}
    else if (r != NULL)
	{
	r->x = midX + globalxshift;
	r->z = z;
	setMotion(&r->motion, r->x, 0, r->z);
	}
}

/* one step; returns 1 when the game is over, with the winner */

int updateSummit(void)
{
    struct targetInfo * r = secondPlayer();
    int before = king;

    king = isUpThere(&Googelon, 0, 0) + ((r != NULL) ? 2 * isUpThere(&r->monster, r->x, r->z) : 0);
    steps += 1;
    if ((king == 1) || (king == 2))
	{
	held[king - 1] += 1;
#ifdef SOUND
	if (king != before)
	    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
	}
    (void) before;
    if ((held[0] < HOLDTIME) && (held[1] < HOLDTIME) && (steps < GAMETIME))
	return(0);
    winner = (held[0] > held[1]) ? 1 : (held[0] < held[1]) ? 2 : 0;
    return(1);
}

/* the opponent of the computer goes to the top, and fights there; returns 0
   when it only has to fight */

int driveKing(struct targetInfo * t)
{
    struct monsterInfo * m = &t->monster;
    float x, z;
    int change;

    if (!summitPlace(&x, &z) || paused || m->monsterIsDead || (levelStartCount > 0))
	return(0);
    x -= t->x;
    z -= t->z;
    if ((hypot(x, z) < 0.7 * TOP) || ((hypot(x, z) < TOP + 0.4) && (hypot(t->x, t->z) < 2)))
	return(0);
    m->monsterBack = m->beamOn = 0;
    change = turnTowards(m, x, z);
    m->monsterGo = (abs(change) < 400);
    if ((hypot(t->x, t->z) < 1.1) && (mainCounter % 20 < 2))
	startStrike(1);
    return(1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void drawSummit(void)
{
    static const float colors[4][3] = {{0.9, 0.9, 0.9}, {1, 0.85, 0.1}, {0.2, 0.6, 1}, {1, 0.3, 0.2}};
    static float pole[4] = {0.95, 0.95, 0.95, 1};
    float x, z, a, b, light, wave = 0.05 * sin(mainCounter * 0.25), y = PLANEY + MOUND;
    int i;

    if (!summiting())
	return;
    x = midX + globalxshift + scrollX;
    z = midZ + globalzshift + scrollZ;
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_FLAT);
    glBegin(GL_QUADS);
    for (i = 0; i < SIDES; i++)
	{
	a = i * TWOPI / SIDES;
	b = (i + 1) * TWOPI / SIDES;
	light = 0.78 + 0.18 * sin(a + 0.6) + ((i % 2) ? 0.03 : 0);
	glColor3f(0.5 * light, 0.42 * light, 0.24 * light);
	glVertex3f(x + FOOTHILL * sin(a), PLANEY, z + FOOTHILL * cos(a));
	glVertex3f(x + FOOTHILL * sin(b), PLANEY, z + FOOTHILL * cos(b));
	glVertex3f(x + TOP * sin(b), y, z + TOP * cos(b));
	glVertex3f(x + TOP * sin(a), y, z + TOP * cos(a));
	}
    glEnd();
    glColor3f(0.36, 0.55, 0.2);
    glBegin(GL_POLYGON);
    for (i = 0; i < SIDES; i++)
	glVertex3f(x + TOP * sin(i * TWOPI / SIDES), y, z + TOP * cos(i * TWOPI / SIDES));
    glEnd();
    glColor3fv(colors[king]);
    glBegin(GL_QUADS);
    for (i = 0; i < SIDES; i++)
	{
	a = i * TWOPI / SIDES;
	b = (i + 1) * TWOPI / SIDES;
	glVertex3f(x + (TOP - 0.12) * sin(a), y + 0.015, z + (TOP - 0.12) * cos(a));
	glVertex3f(x + (TOP - 0.12) * sin(b), y + 0.015, z + (TOP - 0.12) * cos(b));
	glVertex3f(x + TOP * sin(b), y + 0.015, z + TOP * cos(b));
	glVertex3f(x + TOP * sin(a), y + 0.015, z + TOP * cos(a));
	}
    glEnd();
    makercube(x, y + 1, z, 0.025, 1, 0.025, pole);
    glColor3fv(colors[king]);
    glBegin(GL_TRIANGLES);
	glVertex3f(x, y + 2, z);
	glVertex3f(x, y + 1.4, z);
	glVertex3f(x + 0.8, y + 1.7 + wave, z + 2 * wave);
    glEnd();
    glPopAttrib();
    glColor3f(1, 1, 1);
}
