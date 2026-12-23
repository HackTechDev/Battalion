/*
 * mutation.c
 * the waste of a destroyed power plant can be eaten: it changes the monster
 * until the end of the city, for the better and for the worse
 */

#include "game.h"
#include "language.h"

#define WASTERANGE  1.8
#define GROWS	    0.05    /* energy at each step */

enum { NOMUTATION, LONGRAY, LEADSKIN, NERVES, SPONGE, NUMMUTATIONS };

static const struct { float wound, speed, range; } effects[NUMMUTATIONS] = {
    {1, 1, 1}, {1.25, 1, 1.4}, {0.5, 0.7, 1}, {1.4, 1.45, 1}, {1, 1, 0.75}};

static int mutation;

void resetMutation(void)
{
    mutation = NOMUTATION;
}

int mutationNow(void)
{
    return(mutation);
}

float mutantWound(struct monsterInfo * m)
{
    return((m == &Googelon) ? effects[mutation].wound : 1);
}

float mutantSpeed(void)
{
    return(effects[mutation].speed);
}

float mutantRange(struct monsterInfo * m)
{
    return((m == &Googelon) ? effects[mutation].range : 1);
}

/* the key which eats, with nothing in the hands; returns 0 if there is no waste */

int eatWaste(void)
{
    if ((mode != PLAYMODE) || !takeWaste(WASTERANGE))
	return(0);
    /* a second meal always changes something */
    mutation = 1 + (mutation ? (mutation + rand() % (NUMMUTATIONS - 2)) : rand() % (NUMMUTATIONS - 1)) % (NUMMUTATIONS - 1);
    announce(texts[TEXT_mutation1 + mutation - 1][language]);
#ifdef SOUND
    doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
#endif
    return(1);
}

const char * mutationName(void)
{
    return(mutation ? texts[TEXT_mutant1 + mutation - 1][language] : NULL);
}

void updateMutation(void)
{
    if ((mutation == SPONGE) && !Googelon.monsterIsDead && (Googelon.energyRemaining > 0) &&
	(Googelon.energyRemaining < maxEnergy()))
	Googelon.energyRemaining += GROWS;
}

/* green bubbles around the monster */

void drawMutation(float still)
{
    float age, a, r, y;
    int i;

    if (!mutation || Googelon.monsterIsDead || (view == MONSTERVIEW) || isHidden(&Googelon))
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_CULL_FACE);
    for (i = 0; i < 8; i++)
	{
	age = fmod((mainCounter + still) * 0.03 + i * 0.618, 1);
	a = i * 2.4 + age;
	r = 0.38 - 0.15 * age;
	y = Googelon.bottom + 0.1 + 1.4 * age;
	glColor3f(0.35 + 0.3 * age, 1, 0.2);
	glPushMatrix();
	glTranslatef(r * sin(a), y, r * cos(a));
	glRotatef(yrot * -0.1, 0, 1, 0);
	r = 0.045 * (1 - 0.6 * age);
	glBegin(GL_QUADS);
	glVertex3f(-r, 0, 0);
	glVertex3f(0, -r, 0);
	glVertex3f(r, 0, 0);
	glVertex3f(0, r, 0);
	glEnd();
	glPopMatrix();
	}
    glPopAttrib();
}
