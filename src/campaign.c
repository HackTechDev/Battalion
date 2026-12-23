/*
 * campaign.c
 * the map between two cities of a campaign: an easy road to the next one,
 * or a hard road, which goes farther and gives more
 */

#include "game.h"
#include "language.h"

#define HARDUPGRADES 1	    /* more than after another city */

int choosingRoad;	    /* the game waits for the choice */
int hardRoad;		    /* the current city is at the end of a hard road */

static int road;	    /* the selected one: 0 = easy, 1 = hard */
static int visited;	    /* one bit for each city */
static int startScore;	    /* of the player in this city */
static int bonus;	    /* given at its end */

/* a new game, or one which is continued */

void startCampaign(int hard)
{
    stopNews();
    choosingRoad = 0;
    hardRoad = hard;
    visited = 1 << currentLevel;
    startScore = Googelon.monsterScore;
    bonus = 0;
}

/* the simulation is stopped until the player has chosen something */

int onHold(void)
{
    return((mode == PLAYMODE) && (offering || pageWaits() || newsOnAir || choosingRoad || (choicesLeft > 0)));
}

/* the last city has only two ways to be reached: one of them is guarded */

int roadCity(int which)
{
    int city = currentLevel + 1 + (which != 0);

    if (trekking())
	return(trekCity(which));
    return((city >= maxLevels) ? maxLevels - 1 : city);
}

void askRoad(void)
{
    choosingRoad = 1;
    startNews();
    road = 0;
}

void moveRoad(void)
{
    road = !road;
}

void takeRoad(int which)
{
    int city, i;

    recordCall(CALLROAD, which, 0, 0);
    if (!choosingRoad || (which < 0) || (which > 1))
	return;

    city = roadCity(which);
    if (trekking())
	trekLeaves(which);
    for (i = 0; !trekking() && (i < (hardRoad ? 1 + HARDUPGRADES : 1)); i++)
	earnUpgrade();

    stopNews();
    choosingRoad = 0;
    hardRoad = which;
    bonus = 0;
    startScore = Googelon.monsterScore;
    currentLevel = city;
    visited |= 1 << city;
    if ((currentLevel > reachedCity) && !specialGame)
	{
	reachedCity = currentLevel;
	saveSettings();
	}
    loadLevel(currentLevel);
    saveGame();
#ifdef SOUND
    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
}

void takeSelectedRoad(void)
{
    takeRoad(road);
}

/* the city is destroyed: what was won in it counts twice */

int winRoad(void)
{
    bonus = hardRoad ? Googelon.monsterScore - startScore : 0;
    return(bonus);
}

int roadBonus(void)
{
    return(bonus);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the map                                                          */

static void cityPlace(int city, float * x, float * y)
{
    *x = -3.9 + 7.8 * city / ((maxLevels > 1) ? maxLevels - 1 : 1);
    *y = (city % 2) ? 0.35 : 1.25;
}

static void drawRoad(int which, int selected)
{
    float x1, y1, x2, y2, px, py, t, bend = which ? 1 : -1;
    int i;

    cityPlace(currentLevel, &x1, &y1);
    cityPlace(roadCity(which), &x2, &y2);
    /* two roads to the same city must not be drawn at the same place */
    bend *= (roadCity(0) == roadCity(1)) ? 0.5 : which ? 0.35 : 0;

    if (which)
	glColor3f(1, 0.35, 0.15);
    else
	glColor3f(0.4, 0.95, 0.4);
    glLineWidth(selected ? 4.01 : 1.51);
    glBegin(GL_LINES);
    for (i = 0; i <= 21; i++)
	{
	t = i / 21.0;
	px = x1 + (x2 - x1) * t;
	py = y1 + (y2 - y1) * t + bend * sin(t * PI);
	glVertex2f(px, py);
	}
    glEnd();
}

static void drawCity(int city)
{
    float x, y, size = 0.16;

    cityPlace(city, &x, &y);
    if (city == currentLevel)
	glColor3f(1, 0.85, 0.1);
    else if (visited & (1 << city))
	glColor3f(0.35, 0.3, 0.28);
    else
	glColor3f(0.9, 0.9, 0.95);

    /* three towers; those of a razed city are lower */
    if ((visited & (1 << city)) || (city == currentLevel))
	size *= 0.6;
    glRectf(x - 0.26, y, x - 0.1, y + size * 2);
    glRectf(x - 0.07, y, x + 0.09, y + size * 3.2);
    glRectf(x + 0.12, y, x + 0.28, y + size * 1.5);
}

void showMap(int detail)
{
    char line[80];
    float x, y;
    int i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT | GL_LINE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    showMapTexts(road, detail);

    drawRoad(!road, 0);
    drawRoad(road, 1);
    glLineWidth(2.01);
    for (i = 0; i < maxLevels; i++)
	drawCity(i);
    glColor3f(1, 1, 1);
    for (i = 0; i < maxLevels; i++)
	{
	cityPlace(i, &x, &y);
	snprintf(line, sizeof(line), "%s", levelNames[i]);
	showMapName(x, y - 0.35, line);
	}
    glPopAttrib();
}
