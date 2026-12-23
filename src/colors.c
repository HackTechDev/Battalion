/*
 * colors.c
 * the colors of the player's monster, won with the medals and the challenges
 */

#include "game.h"
#include "language.h"

int monsterColor;	    /* a setting: the chosen one, see colors[] */

static int line;	    /* the selected one */

enum condition { ALWAYS, SILVERS, GOLDS, MEDALS, CITYMEDAL, CHALLENGES };

/* same order as the texts color_; new ones at the end, as the choice is */
/* saved. The part is how much the color covers the original ones         */
static const struct
    {
    int condition, amount;
    float r, g, b, part;
    } colors[NUMCOLORS] = {
	{ALWAYS,     0, 0,    0,    0,	  0},
	{SILVERS,    1, 0.8,  0.84, 0.9,  0.6},
	{GOLDS,	     2, 1,    0.78, 0.1,  0.6},
	{CHALLENGES, 1, 0.1,  0.75, 0.4,  0.6},
	{CHALLENGES, 3, 1,    0.25, 0,	  0.6},	    /* it glows */
	{MEDALS,     5, 0.08, 0.08, 0.2,  0.7},
	{CITYMEDAL,  6, 0.55, 0.85, 1,	  0.65},
	{CHALLENGES, NUMCHALLENGES, 1, 1, 1, 0.6},  /* all of them, in turn */
	{GOLDS,	     8, 0.85, 1,    1,	  0.7}};    /* it sparkles */

#define LAVA	4
#define RAINBOW 7
#define DIAMOND 8

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static int countMedals(int least)
{
    int i, n = 0;

    for (i = 0; i < MAXMEDALS; i++)
	n += (medals[i] >= least);
    return(n);
}

static int countChallenges(void)
{
    int i, n = 0;

    for (i = 0; i < NUMCHALLENGES; i++)
	n += (challengesDone >> i) & 1;
    return(n);
}

int colorWon(int which)
{
    int n = colors[which].amount;

    switch (colors[which].condition)
	{
	case SILVERS:	    return(countMedals(SILVER) >= n);
	case GOLDS:	    return(countMedals(GOLD) >= n);
	case MEDALS:	    return(countMedals(BRONZE) >= n);
	case CITYMEDAL:	    return(medals[n] != NOMEDAL);
	case CHALLENGES:    return(countChallenges() >= n);
	}
    return(1);
}

int currentColor(void)
{
    return(colorWon(monsterColor) ? monsterColor : 0);
}

/* The fog mixes a color with whatever is drawn, at the same rate wherever */
/* it is: see also blacken(). To be followed by endColor()                  */

static void mixColor(const float * color, float part)
{
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, color);
    glFogf(GL_FOG_START, -10000 * part);
    glFogf(GL_FOG_END, 10000 * (1 - part));
}

void beginTint(float r, float g, float b, float part)
{
    float color[4] = {r, g, b, 1};

    glPushAttrib(GL_FOG_BIT | GL_ENABLE_BIT);
    mixColor(color, part);
}

void beginColor(int which)
{
    float color[4], part = colors[which].part, t = mainCounter * 0.08;

    glPushAttrib(GL_FOG_BIT | GL_ENABLE_BIT);
    if (part == 0)
	return;
    color[0] = colors[which].r;
    color[1] = colors[which].g;
    color[2] = colors[which].b;
    color[3] = 1;
    if (which == LAVA)
	color[1] += 0.2 * sin(t);
    else if (which == DIAMOND)
	part += 0.15 * sin(4 * t) * sin(1.3 * t);
    else if (which == RAINBOW)
	{
	color[0] = 0.5 + 0.5 * sin(t * 0.5);
	color[1] = 0.5 + 0.5 * sin(t * 0.5 + TWOPI / 3);
	color[2] = 0.5 + 0.5 * sin(t * 0.5 + 2 * TWOPI / 3);
	}
    mixColor(color, part);
}

void endColor(void)
{
    glPopAttrib();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the page where they are chosen                                   */

void openColors(void)
{
    line = currentColor();
}

void moveColor(int change)
{
    line = (line + change + NUMCOLORS) % NUMCOLORS;
}

void takeColor(void)
{
    if (!colorWon(line))
	return;
    monsterColor = line;
    saveSettings();
#ifdef SOUND
    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
}

void clickColor(float y)
{
    int which = floor((1.5 + 0.4 - y) / 0.55);

    if ((which < 0) || (which >= NUMCOLORS))
	return;
    line = which;
    takeColor();
}

void showColors(void)
{
    struct monsterInfo m = Googelon;
    float y;
    int i;

    for (i = 0; i < NUMCOLORS; i++)
	{
	y = 1.5 - 0.55 * i;
	if (i == line)
	    glColor3f(1, 0.9, 0.1);
	else if (colorWon(i))
	    glColor3f(1, 1, 1);
	else
	    glColor3f(0.75, 0.68, 0.62);
	if (i == currentColor())
	    showSmall(-4.7, y, ">");
	showSmall(-4.4, y, texts[TEXT_color_original + 2 * i][language]);
	showSmall(-1.9, y, colorWon(i) ? T(colorwon) : texts[TEXT_color_original + 2 * i + 1][language]);
	}

    /* what it looks like, turning */
    m.monster = GOOGELON;
    m.energyRemaining = 100;
    m.monsterIsDead = m.deadCount = m.human = m.beamOn = 0;
    m.hill = m.oldHill = m.dig = m.oldDig = 0;
    m.headVertRotate = 0;
    m.headHorzRotate = mainCounter * 20 % 3600;
    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glTranslatef(0.68, 0.02, 7.2);
    glScalef(0.25, 0.25, 0.25);
    beginColor(line);
    drawAMonster(0, m, 0, 1, OMNISCIENTVIEW);
    endColor();
    glPopAttrib();
    glPopMatrix();
}
