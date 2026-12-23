/*
 * tv.c
 * the news on television between two cities: what the player has just done,
 * told by somebody who sees the bright side of it
 */

#include "game.h"
#include "language.h"

int newsOnAir;		    /* the game waits until the player has read them */

enum subject { NAMECITY, NAMEMONSTER, COUNTBUILDINGS, COUNTCARS, COUNTVEHICLES, NOTHING };

/* same order as the texts tv_: the headline, then its comment; the usual */
/* ones come first, the others need something to have happened             */
static const int subjects[] = {
    NAMECITY, NAMEMONSTER, NAMECITY, COUNTBUILDINGS,
    NOTHING, COUNTCARS, COUNTVEHICLES, NOTHING, NOTHING, NAMECITY, NOTHING, NAMEMONSTER};
#define NUMREPORTS  ((int) (sizeof(subjects) / sizeof(subjects[0])))
#define USUAL	    4

static int report = -1, ticks;
static char headline[100];

static int happened(int which)
{
    int i, improvements = 0;

    for (i = 0; i < NUMUPGRADES; i++)
	improvements += upgrades[i];
    switch (which)
	{
	case 4:	    return(cityStat(STATTRAINS) > 0);
	case 5:	    return(cityStat(STATCARS) >= 3);
	case 6:	    return(cityStat(STATVEHICLES) >= 15);
	case 7:	    return(cityMedal == GOLD);
	case 8:	    return(cityStat(STATVEHICLES) < 3);
	case 9:	    return(hardRoad);
	case 10:    return(cityStat(STATBOSSES) > 0);
	case 11:    return(improvements >= 2);
	}
    return(1);
}

/* the city is razed; rand() would change the course of the game */

void startNews(void)
{
    int i, count = 0, chosen, previous = report, choice[NUMREPORTS * 2];

    for (i = 0; i < NUMREPORTS; i++)
	if ((i != previous) && happened(i))
	    {
	    choice[count++] = i;
	    /* what is rare is told more often */
	    if (i >= USUAL)
		choice[count++] = i;
	    }
    chosen = choice[(Googelon.monsterScore / 5 + 7 * currentLevel) % count];
    setNews(chosen);
}

void setNews(int which)
{
    char * text;

    report = which % NUMREPORTS;
    text = texts[TEXT_tv_1 + 2 * report][language];
    switch (subjects[report])
	{
	case NAMECITY:		snprintf(headline, sizeof(headline), text, cityName());
				break;
	case NAMEMONSTER:	snprintf(headline, sizeof(headline), text, monsterName(Googelon.monster));
				break;
	case COUNTBUILDINGS:	snprintf(headline, sizeof(headline), text, (int) cityStat(STATBUILDINGS));
				break;
	case COUNTCARS:		snprintf(headline, sizeof(headline), text, (int) cityStat(STATCARS));
				break;
	case COUNTVEHICLES:	snprintf(headline, sizeof(headline), text, (int) cityStat(STATVEHICLES));
				break;
	default:		snprintf(headline, sizeof(headline), "%s", text);
	}
    newsOnAir = 1;
    ticks = 0;
#ifdef SOUND
    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
}

void stopNews(void)
{
    recordCall(CALLNEWS, 0, 0, 0);
    newsOnAir = 0;
}

/* a step while the game waits */

void updateNews(void)
{
    ticks += 1;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static void box(float x1, float y1, float x2, float y2, float r, float g, float b)
{
    glColor3f(r, g, b);
    glRectf(x1, y1, x2, y2);
}

static void oval(float x, float y, float rx, float ry, float r, float g, float b)
{
    int i;

    glColor3f(r, g, b);
    glBegin(GL_TRIANGLE_FAN);
    for (i = 0; i < 24; i++)
	glVertex2f(x + rx * sin(i * TWOPI / 24), y + ry * cos(i * TWOPI / 24));
    glEnd();
}

static void newsreader(float x, float y)
{
    float mouth = 0.03 + 0.05 * fabs(sin(ticks * 0.45)) * (sin(ticks * 0.07) > -0.6);
    float nod = 0.03 * sin(ticks * 0.13);

    /* jacket, shirt and tie */
    oval(x, y - 0.95, 0.85, 0.85, 0.16, 0.18, 0.32);
    glColor3f(0.95, 0.95, 0.95);
    glBegin(GL_TRIANGLES);
	glVertex2f(x - 0.22, y - 0.15);
	glVertex2f(x + 0.22, y - 0.15);
	glVertex2f(x, y - 0.75);
    glEnd();
    glColor3f(0.8, 0.1, 0.1);
    glBegin(GL_TRIANGLES);
	glVertex2f(x - 0.06, y - 0.2);
	glVertex2f(x + 0.06, y - 0.2);
	glVertex2f(x, y - 0.75);
    glEnd();
    /* head */
    y += nod;
    oval(x, y + 0.36, 0.38, 0.45, 0.3, 0.2, 0.12);
    oval(x, y + 0.22, 0.33, 0.42, 0.95, 0.76, 0.6);
    if (ticks % 70 > 3)
	{
	oval(x - 0.13, y + 0.3, 0.04, 0.05, 0.1, 0.1, 0.1);
	oval(x + 0.13, y + 0.3, 0.04, 0.05, 0.1, 0.1, 0.1);
	}
    else
	{
	box(x - 0.18, y + 0.29, x - 0.08, y + 0.31, 0.1, 0.1, 0.1);
	box(x + 0.08, y + 0.29, x + 0.18, y + 0.31, 0.1, 0.1, 0.1);
	}
    oval(x, y + 0.02, 0.1, mouth, 0.55, 0.1, 0.1);
}

/* behind the newsreader: the ruins, which still burn */

static void ruins(float x, float y)
{
    static const float towers[6] = {0.7, 1.15, 0.5, 0.9, 0.35, 0.75};
    float left, flame;
    int i;

    box(x, y, x + 3.4, y + 2.1, 0.2, 0.12, 0.22);
    box(x, y, x + 3.4, y + 0.5, 0.75, 0.3, 0.1);
    for (i = 0; i < 6; i++)
	{
	left = x + 0.15 + 0.54 * i;
	glColor3f(0.08, 0.07, 0.1);
	glBegin(GL_POLYGON);
	    glVertex2f(left, y);
	    glVertex2f(left + 0.42, y);
	    glVertex2f(left + 0.42, y + towers[i] * 0.75);
	    glVertex2f(left + 0.25, y + towers[i]);
	    glVertex2f(left, y + towers[i] * 0.85);
	glEnd();
	flame = 0.25 + 0.12 * sin(ticks * 0.5 + i * 2);
	glColor3f(1, 0.65, 0.1);
	glBegin(GL_TRIANGLES);
	    glVertex2f(left + 0.08, y + towers[i] * 0.8);
	    glVertex2f(left + 0.36, y + towers[i] * 0.8);
	    glVertex2f(left + 0.22 + 0.04 * sin(ticks * 0.3 + i), y + towers[i] * 0.8 + flame);
	glEnd();
	}
}

void showNews(void)
{
    char line[90];
    char * ticker = texts[TEXT_tv_ticker1 + report % 3][language];
    int first, shown = 48, length = strlen(ticker), i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT | GL_POLYGON_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    /* the television, then the studio */
    box(-5.1, -3.5, 5.1, 3.3, 0.12, 0.1, 0.1);
    box(-4.85, -3.25, 4.85, 3.05, 0.1, 0.22, 0.45);
    ruins(1.1, 0.35);
    newsreader(-1.9, 0.75);
    box(-4.85, -0.65, 4.85, -0.2, 0.35, 0.22, 0.14);

    box(-4.85, -2.55, 4.85, -0.65, 0.92, 0.92, 0.95);
    box(-4.85, -0.8, 4.85, -0.65, 0.8, 0.1, 0.1);
    glColor3f(0.05, 0.08, 0.25);
    showFitted(0, -1.4, 9.3, headline);
    glColor3f(0.35, 0.1, 0.1);
    showFitted(0, -2.15, 8.6, texts[TEXT_tv_1 + 2 * report + 1][language]);

    if (ticks % 25 < 17)
	oval(-4.5, 2.7, 0.12, 0.12, 0.95, 0.1, 0.1);
    glColor3f(1, 1, 1);
    snprintf(line, sizeof(line), "%s", T(tv_live));
    showSmall(-4.25, 2.55, line);

    /* the text at the bottom goes from right to left */
    box(-4.85, -3.25, 4.85, -2.55, 0.75, 0.6, 0.05);
    first = ticks / 4 % (length + shown);
    for (i = 0; i < shown; i++)
	{
	int c = first + i - shown;

	line[i] = ((c >= 0) && (c < length)) ? ticker[c] : ' ';
	}
    line[shown] = '\0';
    glColor3f(0.1, 0.05, 0);
    showSmall(-4.7, -3, line);

    glColor3f(1, 1, 1);
    showFitted(0, -4.1, 8, T(tv_help));
    glPopAttrib();
}
