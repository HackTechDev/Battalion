/*
 * tourney.c
 * the tournament, one of the modes of modes.c: eight monsters, one to four of
 * them for the players, who share the keyboard. The matches are fought in the
 * arena (arena.c); those between two monsters of the computer are drawn
 */

#include "game.h"
#include "language.h"

#define ENTRANTS    8
#define ROUNDS	    3
#define TITLEPLACE  59	    /* the titles, after the times of the cities */

int entrants = 1;	    /* setting: how many players */
int picked;		    /* their monsters, four bits for each */
static int choosing;	    /* how many have chosen, in the menu */

static struct { int monster, player; } slots[ENTRANTS];	    /* player: 1 to 4, 0 = the computer */
/* who plays in each round, then the champion at the end */
static int table[ROUNDS + 1][ENTRANTS];
static int round_, match, page, champion;
static int left, right;	    /* the entrants of the match, left has the first keys */

int touring(void)
{
    return((specialGame == GAMETOURNEY) && (mode == PLAYMODE));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the menu                                                         */

void changeEntrants(void)
{
    entrants = entrants % MAXENTRANTS + 1;
    choosing = 0;
}

void forgetEntrants(void)
{
    choosing = 0;
}

/* returns 1 when everybody has chosen */

int pickEntrant(int monster)
{
    if (choosing == 0)
	picked = 0;
    picked |= monster << (4 * choosing);
    choosing += 1;
    if (choosing < entrants)
	return(0);
    choosing = 0;
    return(1);
}

int firstPick(void)
{
    return((picked & 15) % NUMMONSTERS);
}

char * entrantTitle(void)
{
    static char line[60];

    snprintf(line, sizeof(line), T(entrantchooses), choosing + 1);
    return(line);
}

char * entrantCount(void)
{
    static char line[60];

    snprintf(line, sizeof(line), "t-%d %s", entrants, (entrants > 1) ? T(entrantstitle) : T(entranttitle));
    return(line);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

int tourneyDuo(void)
{
    return((slots[left].player && slots[right].player) ? DUEL : VERSUS);
}

/* the final is longer */

int tourneyWins(void)
{
    return((round_ == ROUNDS - 1) ? 2 : 1);
}

/* the next match with a player; those of the computer are drawn on the way. */
/* Returns 0 when the tournament is over                                      */

static int findMatch(void)
{
    int a, b, swap;

    while (round_ < ROUNDS)
	{
	for (; match < (ENTRANTS >> (round_ + 1)); match++)
	    {
	    a = table[round_][2 * match];
	    b = table[round_][2 * match + 1];
	    if (slots[a].player || slots[b].player)
		{
		/* somebody must be on the left */
		swap = !slots[a].player || (slots[b].player && (slots[b].player < slots[a].player));
		left = swap ? b : a;
		right = swap ? a : b;
		return(1);
		}
	    table[round_ + 1][match] = (rand() % 2) ? a : b;
	    }
	round_ += 1;
	match = 0;
	}
    champion = table[ROUNDS][0];
    return(0);
}

static void enter(void)
{
    Googelon.monster = slots[left].monster;
    setSecond(slots[right].monster);
}

/* before the arena is built */

void startTourney(void)
{
    /* the players only meet at the end */
    static const int seats[MAXENTRANTS] = {0, 4, 2, 6};
    int i, j, used;

    if (!touring())
	return;
    memset(slots, 0, sizeof(slots));
    for (i = 0; i < entrants; i++)
	{
	slots[seats[i]].player = i + 1;
	slots[seats[i]].monster = ((picked >> (4 * i)) & 15) % NUMMONSTERS;
	}
    for (i = 0; i < ENTRANTS; i++)
	{
	table[0][i] = i;
	if (slots[i].player)
	    continue;
	do
	    {
	    slots[i].monster = rand() % NUMMONSTERS;
	    used = 0;
	    for (j = 0; j < ENTRANTS; j++)
		used += (j != i) && (slots[j].player || (j < i)) && (slots[j].monster == slots[i].monster);
	    }
	while (used);
	}
    round_ = match = 0;
    champion = -1;
    page = 1;
    findMatch();
    enter();
}

/* the winner of the match, 1 = left; returns 0 if it was the last one */

int tourneyGoesOn(int won)
{
    if (!touring())
	return(0);
    table[round_ + 1][match] = (won == 1) ? left : right;
    match += 1;
    if (findMatch())
	{
	enter();
	page = 1;
	return(1);
	}
    if (slots[champion].player && !replaying())
	writeTime(TITLEPLACE, bestTime(TITLEPLACE) + 1);
    return(0);
}

int tourneyTitles(void)
{
    return(bestTime(TITLEPLACE));
}

int tourneyRound(void)
{
    return(round_);
}

int tourneyWaits(void)
{
    return(touring() && page);
}

void leaveBracket(void)
{
    page = 0;
}

static char * entrantName(int slot)
{
    static char line[60];

    if (slots[slot].player)
	snprintf(line, sizeof(line), "%s (%s%d)", monsterName(slots[slot].monster), T(playerletter), slots[slot].player);
    else
	snprintf(line, sizeof(line), "%s", monsterName(slots[slot].monster));
    return(line);
}

char * tourneyResult(void)
{
    static char line[80];

    snprintf(line, sizeof(line), "%s: %s", T(champion), (champion >= 0) ? entrantName(champion) : "-");
    return(line);
}

/* who has which keys, during the first seconds of a match */

char * tourneyMatch(void)
{
    static char line[130];
    int n = snprintf(line, sizeof(line), "%s - ", entrantName(left));

    snprintf(line + n, sizeof(line) - n, "%s", entrantName(right));
    return(line);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static float heightOf(int round, int place)
{
    return(1.75 - 0.6 * ((place + 0.5) * (1 << round) - 0.5));
}

void showBracket(void)
{
    static const float columns[ROUNDS + 1] = {-6.2, -2.7, 0.8, 4.0};
    char line[60];
    int i, k, slot, playing;
    float x, y, next;

    showPanel(-6.5, 6.5, -4.3, 3, lod);
    glColor3f(1, 0.85, 0.1);
    showTitle(2.35, (round_ == 0) ? T(quarterfinal) : (round_ == 1) ? T(semifinal) : T(final));

    glPushAttrib(GL_LINE_BIT);
    glLineWidth(1.5);
    glColor3f(0.85, 0.7, 0.5);
    glBegin(GL_LINES);
    for (k = 0; k < ROUNDS; k++)
	for (i = 0; i < (ENTRANTS >> k); i++)
	    {
	    x = columns[k + 1] - 0.45;
	    y = heightOf(k, i) + 0.1;
	    next = heightOf(k + 1, i / 2) + 0.1;
	    glVertex3f(x - 0.25, y, 0);
	    glVertex3f(x, y, 0);
	    glVertex3f(x, y, 0);
	    glVertex3f(x, next, 0);
	    glVertex3f(x, next, 0);
	    glVertex3f(x + 0.3, next, 0);
	    }
    glEnd();
    glPopAttrib();

    for (k = 0; k <= round_; k++)
	for (i = 0; i < (ENTRANTS >> k); i++)
	    {
	    /* the winners of this round are already known, up to the match */
	    slot = table[k][i];
	    playing = (k == round_) && (i / 2 == match);
	    if (playing)
		glColor3f(1, 0.9, 0.1);
	    else if ((k < round_) && (table[k + 1][i / 2] != slot))
		glColor3f(0.6, 0.6, 0.6);
	    else if (slots[slot].player)
		glColor3f(0.6, 0.9, 1);
	    else
		glColor3f(1, 1, 1);
	    showFittedSmall(columns[k], heightOf(k, i), 2.7, entrantName(slot));
	    }
    for (i = 0; i < match; i++)
	{
	glColor3f(1, 1, 1);
	showFittedSmall(columns[round_ + 1], heightOf(round_ + 1, i), 2.4, entrantName(table[round_ + 1][i]));
	}

    glColor3f(1, 1, 1);
    snprintf(line, sizeof(line), "%s: %s", entrantName(left), T(keysarrows));
    showSmall(-6.2, -3.2, line);
    snprintf(line, sizeof(line), "%s: %s", entrantName(right), slots[right].player ? T(keysleft) : T(keyscomputer));
    showSmall(-6.2, -3.6, line);
    glColor3f(0.8, 0.8, 0.8);
    showSmall(-6.2, -4.1, T(pagehelp));
    glColor3f(1, 1, 1);
}
