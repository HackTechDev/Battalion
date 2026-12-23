/*
 * temper.c
 * the rivals do not all behave alike: some attack the player on sight, some
 * run away, and others take its side against the army
 */

#include "game.h"
#include "language.h"

#define SIGHT	    7	    /* a bold one attacks from here */
#define FEAR	    4.5	    /* a shy one runs away from here */
#define TELLRANGE   9

static int told;	    /* monsterID of the last one which was announced */

void giveTemper(struct monsterInfo * m)
{
    m->temper = 0;
    if ((mode != PLAYMODE) || duoGame || challengeGame || arenaGame || defendGame || specialGame)
	return;
    m->temper = 1 + m->monsterID / 16 % 3;
}

int isAllied(struct monsterInfo * m)
{
    return(m->temper == ALLIED);
}

/* after its autopilot */

void followTemper(struct targetInfo * t)
{
    struct monsterInfo * m = &t->monster;
    float d = hypot(t->x, t->z);

    if (!m->temper || m->monsterIsDead || Googelon.monsterIsDead || (mode != PLAYMODE))
	return;
    if ((d < TELLRANGE) && (told != m->monsterID))
	{
	told = m->monsterID;
	announce(texts[TEXT_temper1 + m->temper - 1][language]);
	}
    if (isHidden(&Googelon))
	return;

    if ((m->temper == BOLD) && (d < SIGHT))
	provoke(m);
    if ((m->temper == SHY) && (d < FEAR))
	{
	m->angry = 0;
	m->beamOn = 0;
	m->monsterBack = 0;
	m->monsterGo = abs(turnTowards(m, t->x, t->z)) < 900;
	}
}

/* the color of its mark: red, yellow or green */

int temperColor(struct monsterInfo * m, float * color)
{
    static const float colors[3][3] = {{1, 0.2, 0.1}, {1, 0.85, 0.2}, {0.2, 0.9, 0.3}};

    if (!m->temper || m->monsterIsDead)
	return(0);
    memcpy(color, colors[m->temper - 1], sizeof(colors[0]));
    return(1);
}
