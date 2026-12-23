/*
 * modes.c
 * the games which are neither the campaign nor one of its variants. Only one
 * is played at a time: specialGame is its number, see enum gamemode
 */

#include "game.h"
#include "language.h"

int specialGame;	    /* 0 in the other modes, and in the demonstration */

/* a new game, before the first city is loaded */

void startModes(void)
{
    specialGame = ((mode == PLAYMODE) && (gameMode >= FIRSTSPECIAL)) ? gameMode : 0;
}

/* nothing comes to attack the player */

int withoutArmy(void)
{
    return((mode == PLAYMODE) && (defendGame || arenaGame || (specialGame == GAMECALM)));
}

/* the only rule which is shown when a city begins, or NULL */

char * modeRule(void)
{
    return((specialGame == GAMECALM) ? T(calmrule) : NULL);
}

/* a city is loaded: its first vehicles go away */

void planModes(void)
{
    struct tank * t;

    if (!specialGame || !withoutArmy())
	return;
    while ((t = tanklist->next) != NULL)
	{
	tanklist->next = t->next;
	free(t);
	}
}

/* one step, after everything has moved */

void updateModes(void)
{
    struct targetInfo * t = secondPlayer();

    if (!specialGame || (mode != PLAYMODE) || victory)
	return;

    if (specialGame == GAMECALM)
	{
	Googelon.energyRemaining = maxEnergy();
	if ((t != NULL) && !t->monster.monsterIsDead)
	    t->monster.energyRemaining = MAXLIFE;
	}
}
