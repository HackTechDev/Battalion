/*
 * workshop.c
 * the player changes the speed, the resistance, the stamina and the color of
 * a monster, from its sheet
 *
 * The values are kept as levels from 0 to 10, 5 being the ones of the game
 * (see tuning.c), in one number for each monster. They go with the modifiers:
 * the same modes, and a game which counts for nothing. The color is free.
 */

#include "game.h"
#include "language.h"

#define LEVELS	    11
#define MIDDLE	    5
#define SPEEDSTEP   0.06
#define TURNSTEP    0.07
#define WOUNDSTEP   0.87	/* it multiplies the damage */
#define ENERGYSTEP  0.018	/* it comes back at each step */
#define MAXTINT	    0.8		/* the shape must still be seen */

enum line { LINESPEED, LINETURN, LINERESIST, LINEENERGY, LINERED, LINEGREEN, LINEBLUE, LINETINT, LINERESET, NUMLINES };
#define NUMVALUES   LINERED	/* then the color */

int showWorkshop;		/* instead of the sheet */
int builds[NUMMONSTERS];	/* settings: the difference with the monster of the game */
int tints[NUMMONSTERS];		/* 0 = the color of the trophies */

static int line;

/* the numbers are 0 when nothing is changed: a level is stored as its */
/* distance from the usual one, modulo LEVELS                          */

static int digit(int number, int which)
{
    while (which-- > 0)
	number /= LEVELS;
    return(number % LEVELS);
}

static int withDigit(int number, int which, int value)
{
    int unit = 1, i;

    for (i = 0; i < which; i++)
	unit *= LEVELS;
    return(number + (value - digit(number, which)) * unit);
}

static int levelOf(int monster, int which)
{
    return((which < NUMVALUES) ? (digit(builds[monster], which) + MIDDLE) % LEVELS : digit(tints[monster], which - LINERED));
}

static void setLevel(int monster, int which, int level)
{
    if (which < NUMVALUES)
	builds[monster] = withDigit(builds[monster], which, (level - MIDDLE + LEVELS) % LEVELS);
    else
	tints[monster] = withDigit(tints[monster], which - LINERED, level);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* what it changes                                                  */

struct monsterTuning builtTuning(int monster)
{
    struct monsterTuning t = *monsterTuning(monster);

    t.speed *= 1 + SPEEDSTEP * (levelOf(monster, LINESPEED) - MIDDLE);
    t.turn *= 1 + TURNSTEP * (levelOf(monster, LINETURN) - MIDDLE);
    t.wound *= pow(WOUNDSTEP, levelOf(monster, LINERESIST) - MIDDLE);
    t.energy += ENERGYSTEP * (levelOf(monster, LINEENERGY) - MIDDLE);
    if (t.energy < 0)
	t.energy = 0;
    return(t);
}

/* the modes where the monster of the player can be another one */

int canBuild(void)
{
    return((gameMode == GAMECAMPAIGN) || (gameMode == GAMESURVIVAL) || (gameMode == GAMEOWN));
}

/* the values of the player's monster in this game */

struct monsterTuning playerTuning(void)
{
    if ((mode == PLAYMODE) && ((modGame >> NUMMODS) & 1))
	return(builtTuning(Googelon.monster));
    return(*monsterTuning(Googelon.monster));
}

/* after resetMonsterParameters() */

void buildPlayer(void)
{
    struct monsterTuning t = playerTuning();

    Googelon.speed = t.speed;
    Googelon.xspeed = t.turn;
    Googelon.regenRate = t.energy;
}

/* the color of the workshop, or the one of the trophies; then endColor() */

void beginPlayerColor(int monster)
{
    int part = levelOf(monster, LINETINT);

    if (part == 0)
	beginColor(currentColor());
    else
	beginTint(levelOf(monster, LINERED) / 10.0, levelOf(monster, LINEGREEN) / 10.0,
		  levelOf(monster, LINEBLUE) / 10.0, MAXTINT * part / 10);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the screen                                                       */

#define BUILDTOP    1.6
#define BUILDSTEP   0.48
#define BARLEFT	    1.4
#define BARRIGHT    4.2

void openWorkshop(void)
{
    showWorkshop = 1;
    line = 0;
}

static void change(int step)
{
    int monster = shownSheet(), level;

    if (line == LINERESET)
	return;
    level = levelOf(monster, line) + step;
    if ((level < 0) || (level >= LEVELS))
	return;
    setLevel(monster, line, level);
    /* a color which is not mixed would not be seen */
    if ((line >= LINERED) && (line < LINETINT) && (levelOf(monster, LINETINT) == 0))
	setLevel(monster, LINETINT, 6);
}

void workshopArrow(int key)
{
    if (key == GLUT_KEY_UP)
	line = (line + NUMLINES - 1) % NUMLINES;
    else if (key == GLUT_KEY_DOWN)
	line = (line + 1) % NUMLINES;
    else if (key == GLUT_KEY_LEFT)
	change(-1);
    else if (key == GLUT_KEY_RIGHT)
	change(1);
}

/* returns 0 when Enter has nothing to do here: the game may start */

int workshopKey(int key)
{
    if ((key == 27) || (key == 'e'))
	{
	showWorkshop = 0;
	saveSettings();
	}
    else if (((key == 13) || (key == ' ')) && (line == LINERESET))
	builds[shownSheet()] = tints[shownSheet()] = 0;
    else if ((key == 13) || (key == ' '))
	{
	showWorkshop = 0;
	saveSettings();
	return(0);
	}
    return(1);
}

void clickWorkshop(float x, float y)
{
    int which = floor((BUILDTOP + 0.35 - y) / BUILDSTEP);
    float level;

    if ((fabs(x) > 5) || (y > 3) || (y < -4.6))
	workshopKey(27);
    if ((which < 0) || (which >= NUMLINES) || (x < -2))
	return;
    line = which;
    level = (x - BARLEFT) / (BARRIGHT - BARLEFT) * (LEVELS - 1);
    if (line == LINERESET)
	workshopKey(13);
    else if ((level > -1) && (level < LEVELS))
	{
	setLevel(shownSheet(), line, (level < 0) ? 0 : (level > LEVELS - 1) ? LEVELS - 1 : (int) (level + 0.5));
	change(0);
	}
}

void showWorkshopScreen(void)
{
    static const float bars[4][3] = {{1, 0.25, 0.2}, {0.3, 0.9, 0.3}, {0.4, 0.55, 1}, {0.9, 0.9, 0.9}};
    int monster = shownSheet(), i, level;
    float y, unit = (BARRIGHT - BARLEFT) / (LEVELS - 1), from;
    char text[80];

    snprintf(text, sizeof(text), "%s: %s", T(workshop), monsterName(monster));
    glColor3f(1, 1, 1);
    showTitle(2.3, text);

    for (i = 0; i < NUMLINES; i++)
	{
	y = BUILDTOP - BUILDSTEP * i;
	if (i == line)
	    glColor3f(1, 0.9, 0.1);
	else
	    glColor3f(1, 1, 1);
	showFittedSmall(-1.8, y, 3, texts[TEXT_build_speed + i][language]);
	if (i == LINERESET)
	    break;
	level = levelOf(monster, i);
	from = (i < NUMVALUES) ? BARLEFT + MIDDLE * unit : BARLEFT;
	glColor3f(0.35, 0.13, 0);
	glRectf(BARLEFT, y, BARRIGHT, y + 0.22);
	if (i >= NUMVALUES)
	    glColor3fv(bars[i - NUMVALUES]);
	else if (level >= MIDDLE)
	    glColor3f(0.4, 0.85, 0.35);
	else
	    glColor3f(1, 0.4, 0.15);
	glRectf(from, y, BARLEFT + level * unit, y + 0.22);
	glColor3f(1, 1, 1);
	glRectf(BARLEFT + level * unit - 0.04, y - 0.05, BARLEFT + level * unit + 0.04, y + 0.27);
	}

    if (builds[monster] != 0)
	{
	glColor3f(1, 0.75, 0.2);
	showFittedSmall(-4.7, -3.1, 9.4, T(builtnorank));
	}
    glColor3f(0.9, 0.9, 0.9);
    showFittedSmall(-4.7, -3.55, 9.4, T(buildmodes));
    glColor3f(1, 1, 1);
    showFittedSmall(-4.7, -4.3, 9.4, T(buildhelp));
}
