/*
 * missile.c
 * at five stars, the army prepares its last weapon: a missile guided by a
 * radar, which must be destroyed before the end of the countdown. It hurts
 * less a monster which hides under the water or under the ground
 */

#include "game.h"
#include "language.h"

#define PREPARETIME 75	    /* steps at five stars before the countdown */
#define COUNTDOWN   625
#define RESTTIME    2000    /* before another one */
#define FALLTIME    30	    /* the missile is seen during these steps */
#define FLASHTIME   18
#define WOUND	    55
#define BLAST	    2.6
#define RADARBONUS  500

static struct tree * radar;
static int prepared, left, rest, flash;
static float hitX, hitZ;    /* relative to the ground */

void resetMissile(void)
{
    radar = NULL;
    prepared = left = rest = flash = 0;
}

/* seconds left, 0 if nothing is coming */

int missileTime(void)
{
    return((left > 0) ? left * STEPTIME / 1000 + 1 : 0);
}

int radarPlace(float * x, float * z)
{
    if (radar == NULL)
	return(0);
    *x = radar->x;
    *z = radar->z;
    return(1);
}

static int placeRadar(void)
{
    float r, a;
    int i, before = buildingsToDestroy;

    for (r = 6; r < 14; r += 0.5)
	for (i = 0; i < 24; i++)
	    {
	    a = (i * 7 + mainCounter) * TWOPI / 24;
	    if (!freePlace(r * sin(a), r * cos(a), 0.9))
		continue;
	    addScenery(r * sin(a), r * cos(a), 1, RADARSHAPE);
	    buildingsToDestroy = before;
	    radar = treelist->next;
	    return(1);
	    }
    return(0);
}

void prepareMissile(void)
{
    if ((radar != NULL) || !placeRadar())
	return;
    left = COUNTDOWN;
    announce(T(missile));
#ifdef SOUND
    doSoundAt(getFreeSource(), SIREN, AL_FALSE, 0, 0, 0);
#endif
}

/* its tree is about to be freed */

void radarFalls(struct tree * t)
{
    if (t != radar)
	return;
    radar = NULL;
    rest = RESTTIME;
    prepared = 0;
    if (left == 0)
	return;	    /* the missile has already fallen */
    left = 0;
    if (mode == PLAYMODE)
	{
	Googelon.monsterScore += RADARBONUS;
	announce(T(radardown));
	}
}

static void strikeGround(void)
{
    struct tree * t;
    struct tank * tank;
    struct targetInfo * target;
    int i;

    flash = FLASHTIME;
    hitX = -globalxshift;
    hitZ = -globalzshift;
    for (i = 0; i < 16; i++)
	addBoom((0.5 + i % 3 * 0.6) * sin(i * PI / 8), PLANEY + 0.2 + 0.2 * (i % 4), (0.5 + i % 3 * 0.6) * cos(i * PI / 8), NULL);
    smokeTank(0, PLANEY + 0.6, 0, 1);
    shakeGround(0, 0, 1);
    addCrater(0, 0, 1.3);
#ifdef SOUND
    doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, 0, 0, 0);
#endif
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type <= 1) && (t->treeshape != 33) && (hypot(t->x, t->z) < BLAST))
	    hitTree(t, NULL, 3);
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if (hypot(tank->x, tank->z) < BLAST)
	    hitTank(tank, 15, NULL);
    for (target = targets->next; target != NULL; target = target->next)
	if (!target->monster.monsterIsDead && (hypot(target->x, target->z) < BLAST))
	    target->monster.energyRemaining -= WOUND;

    if (isHidden(&Googelon))
	announce(T(missilehid));
    else
	Googelon.energyRemaining -= WOUND * rageWound(&Googelon) * plantWound(&Googelon);
}

void updateMissile(void)
{
    if (flash > 0)
	flash -= 1;
    if ((mode != PLAYMODE) || challengeGame || Googelon.monsterIsDead)
	{
	left = 0;
	return;
	}
    if (rest > 0)
	rest -= 1;
    if (left == 0)
	{
	prepared = ((alertLevel() >= MAXALERT) && (rest == 0)) ? prepared + 1 : 0;
	if ((prepared > PREPARETIME) && (buildingsToDestroy > 3))
	    prepareMissile();
	return;
	}

    left -= 1;
#ifdef SOUND
    if ((left > 0) && (left < 250) && (left % 50 == 0))
	doSoundAt(getFreeSource(), SIREN, AL_FALSE, 0, 0, 0);
#endif
    if (left > 0)
	return;
    strikeGround();
    rest = RESTTIME;
    prepared = 0;
    /* the army takes its radar away */
    if (radar != NULL)
	radar->intact = 0;
}

void drawRadar(int counter)
{
    static float concrete[4] = {0.55, 0.55, 0.52, 1}, steel[4] = {0.75, 0.78, 0.8, 1}, red[4] = {1, 0.1, 0.1, 1}, dark[4] = {0.3, 0.32, 0.3, 1};
    int i;

    makercube(0, 0.1, 0, 0.36, 0.1, 0.3, concrete);
    makercube(0, 0.45, 0, 0.08, 0.3, 0.08, dark);
    glPushMatrix();
    glTranslatef(0, 0.95, 0);
    glRotatef(counter * 5, 0, 1, 0);
    glRotatef(-20, 1, 0, 0);
    for (i = -3; i <= 3; i++)
	makercube(i * 0.12, 0, 0.012 * i * i, 0.055, 0.24 - 0.015 * i * i, 0.015, steel);
    makercube(0, 0, 0.14, 0.015, 0.015, 0.14, dark);
    glPopMatrix();
    if (counter % 20 < 10)
	makercube(0, 1.25, 0, 0.05, 0.05, 0.05, red);
}

/* the target on the ground, the missile, then the flash */

void drawMissile(float still)
{
    static float body[4] = {0.9, 0.9, 0.92, 1}, tip[4] = {0.8, 0.1, 0.1, 1}, fire[4] = {1, 0.7, 0.1, 1};
    float a, r, y, now = left - still, x, z, light;
    int i, j;

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT | GL_LINE_BIT);
    glDisable(GL_CULL_FACE);
    if ((left > 0) && (left < 250) && (mainCounter % 10 < 7))
	{
	glColor3f(1, 0.1, 0.05);
	glLineWidth(2.01);
	for (j = 1; j <= 2; j++)
	    {
	    glBegin(GL_LINE_LOOP);
	    for (i = 0; i < 32; i++)
		glVertex3f(BLAST * j / 2 * sin(i * TWOPI / 32), PLANEY + 0.04, BLAST * j / 2 * cos(i * TWOPI / 32));
	    glEnd();
	    }
	glBegin(GL_LINES);
	    glVertex3f(-BLAST, PLANEY + 0.04, 0);
	    glVertex3f(BLAST, PLANEY + 0.04, 0);
	    glVertex3f(0, PLANEY + 0.04, -BLAST);
	    glVertex3f(0, PLANEY + 0.04, BLAST);
	glEnd();
	}
    if ((left > 0) && (left < FALLTIME))
	{
	y = PLANEY + now * 0.35;
	makercube(0, y + 0.7, 0, 0.13, 0.6, 0.13, body);
	makercube(0, y + 0.05, 0, 0.08, 0.1, 0.08, tip);
	makercube(0, y + 1.25, 0, 0.3, 0.12, 0.02, tip);
	makercube(0, y + 1.25, 0, 0.02, 0.12, 0.3, tip);
	makercube(0, y + 1.5 + 0.1 * (left % 3), 0, 0.09, 0.2, 0.09, fire);
	}
    if ((flash > 0) && (lod > 0))
	{
	/* a dome of light which grows */
	light = (float) flash / FLASHTIME;
	r = BLAST * (1.2 - 0.8 * light);
	x = hitX + globalxshift + scrollX;
	z = hitZ + globalzshift + scrollZ;
	glShadeModel(GL_SMOOTH);
	glEnable(GL_BLEND);
	glDepthMask(GL_FALSE);
	for (j = 0; j < 6; j++)
	    {
	    glBegin(GL_QUAD_STRIP);
	    for (i = 0; i <= 24; i++)
		{
		a = i * TWOPI / 24;
		glColor4f(1, 0.95, 0.7, 0.75 * light * flashLight());
		glVertex3f(x + r * cos(j * PI / 12) * sin(a), PLANEY + r * sin(j * PI / 12), z + r * cos(j * PI / 12) * cos(a));
		glColor4f(1, 0.9, 0.5, 0.75 * light * flashLight());
		glVertex3f(x + r * cos((j + 1) * PI / 12) * sin(a), PLANEY + r * sin((j + 1) * PI / 12), z + r * cos((j + 1) * PI / 12) * cos(a));
		}
	    glEnd();
	    }
	}
    glPopAttrib();
}
