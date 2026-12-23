/*
 * salvo.c
 * The missiles of Mekagon: its key launches a salvo, one from each hand in
 * turn. The computer's Mekagon still launches them with its beam
 * (updateMissiles(), in update.c).
 */

#include "game.h"
#include "language.h"

#define SALVO	    4
#define BETWEEN	    4	    /* steps */
#define RELOAD	    30	    /* from one salvo to the next */
#define SALVOCOST   1.5

static int left[2], rest[2];	/* 1 is the second player */

void resetSalvos(void)
{
    left[0] = left[1] = rest[0] = rest[1] = 0;
}

int salvoLeft(void)
{
    return(left[0]);
}

int missileRest(void)
{
    return(rest[0]);
}

static struct monsterInfo * launcher(int who, float * x, float * z)
{
    struct targetInfo * second = who ? secondPlayer() : NULL;

    *x = second ? second->x : 0;
    *z = second ? second->z : 0;
    return(second ? &second->monster : who ? NULL : &Googelon);
}

void missileKey(int who)
{
    float x, z;
    struct monsterInfo * m = launcher(who, &x, &z);

    recordCall(CALLMISSILE, who, 0, 0);
    if ((m == NULL) || (mode != PLAYMODE) || m->monsterIsDead)
	return;
    if (m->monster != MEKAGON)
	{
	announce(T(nomissiles));
	return;
	}
    if ((rest[who] > 0) || isHidden(m) || clashing() || (m->energyRemaining <= SALVOCOST + 1))
	return;
    left[who] = SALVO;
    if (who == 0)
	golfStroke(1);
    rest[who] = RELOAD;
    m->energyRemaining -= SALVOCOST;
}

/* one step, before the projectiles move */

void updateSalvos(void)
{
    struct monsterInfo * m;
    float x, z;
    int who;

    for (who = 0; who < 2; who++)
	{
	if (rest[who] > 0)
	    rest[who] -= 1;
	if (left[who] == 0)
	    continue;
	m = launcher(who, &x, &z);
	if ((m == NULL) || m->monsterIsDead || (m->monster != MEKAGON))
	    {
	    left[who] = 0;
	    continue;
	    }
	if (rest[who] % BETWEEN)
	    continue;
	launchMissile(x, z, m->headHorzRotate, m->headVertRotate, (left[who] % 2) ? 0.3 : -0.3, m);
	left[who] -= 1;
#ifdef SOUND
	doSoundAt(getFreeSource(), HELOROCKET, AL_FALSE, x, 0, z);
#endif
	}
}

/* its nose is towards z */

void drawRocket(float xv, float yv, float zv, int counter)
{
    static float grey[4] = {0.82, 0.84, 0.88, 1}, red[4] = {0.85, 0.1, 0.08, 1}, dark[4] = {0.3, 0.32, 0.36, 1};
    static float flame[4] = {1, 0.6, 0.1, 1}, core[4] = {1, 0.95, 0.5, 1};
    float smoke[4] = {0.75, 0.75, 0.75, 1};
    int i;
    float fire = 0.05 + 0.02 * (counter % 3);

    glRotatef(atan2(xv, zv) * 180 / PI, 0, 1, 0);
    glRotatef(-atan2(yv, hypot(xv, zv)) * 180 / PI, 1, 0, 0);
    glScalef(1.4, 1.4, 1.4);
    makercube(0, 0, 0, 0.026, 0.026, 0.1, grey);
    makercube(0, 0, 0.055, 0.028, 0.028, 0.012, dark);
    makercube(0, 0, 0.115, 0.02, 0.02, 0.02, red);
    makercube(0, 0, 0.145, 0.01, 0.01, 0.014, red);
    makercube(0, 0, -0.08, 0.075, 0.006, 0.026, red);
    makercube(0, 0, -0.08, 0.006, 0.075, 0.026, red);
    makercube(0, 0, -0.1 - fire, 0.018, 0.018, fire, flame);
    /* the smoke which it leaves */
    for (i = 0; i < 4; i++)
	{
	smoke[3] = 0.5 - i * 0.11;
	makercube(0.01 * ((counter + i) % 3 - 1), 0.008 * i, -0.28 - i * 0.12, 0.022 + i * 0.008, 0.022 + i * 0.008, 0.04, smoke);
	}
    makercube(0, 0, -0.1 - fire / 2, 0.01, 0.01, fire / 2, core);
}
