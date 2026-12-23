/*
 * input.c
 * the mouse and the gamepad: they do what the keys do, in the menus and in
 * the game
 */

#include "game.h"

int mouse;		    /* a setting: the mouse steers the monster */
int menuMonster;	    /* line of the menu which is shown */

/* the monsters, in the order of the menu: two columns, see showMonsters() */
static const int menuOrder[NUMMONSTERS] = {
    GOOGELON, KONGAR, MEKAGON, TECHS, FLORAX, HYDRAX, ARACHNA, VAPOUR, VERMIS, FLUTTER, KRAKEN, MORPHAX, MEDUSAR, GRANITOR};
#define LISTROWS    ((NUMMONSTERS + 1) / 2)
#define LISTTOP	    0.95    /* first line */
#define LISTSTEP    0.45
#define LISTRIGHT   -1.6    /* second column */
#define LISTEND	    1.25    /* then comes the monster itself */
#define JUSTSHOWN   100	    /* ms: a finger moves the pointer, then clicks at once */

static int shownAt;	    /* when the mouse chose this line */

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* choosing a monster with the arrows                               */

int chosenMonster(void)
{
    return(menuOrder[menuMonster]);
}

/* the menu opens on the last one */

void menuShows(int monster)
{
    int i;

    for (i = 0; i < NUMMONSTERS; i++)
	if (menuOrder[i] == monster)
	    menuMonster = i;
}

void menuArrow(int key)
{
    int other = (menuMonster + LISTROWS) % (2 * LISTROWS);

    if (key == GLUT_KEY_UP)
	menuMonster = (menuMonster + NUMMONSTERS - 1) % NUMMONSTERS;
    else if (key == GLUT_KEY_DOWN)
	menuMonster = (menuMonster + 1) % NUMMONSTERS;
    else if ((key == GLUT_KEY_LEFT) || (key == GLUT_KEY_RIGHT))
	menuMonster = (other < NUMMONSTERS) ? other : NUMMONSTERS - 1;
}

void menuEnter(void)
{
    chooseMonster(chosenMonster());
}

/* the line at this place, or -1 */

static int menuLine(float x, float y)
{
    int row = floor((LISTTOP + 0.355 - y) / LISTSTEP), line = row + ((x < LISTRIGHT - 0.1) ? 0 : LISTROWS);

    return(((x < -4.7) || (x > LISTEND) || (row < 0) || (row >= LISTROWS) || (line >= NUMMONSTERS)) ? -1 : line);
}

/* the names, then the one which is chosen */

void showMonsters(void)
{
    float x, y;
    int i;

    for (i = 0; i < NUMMONSTERS; i++)
	{
	x = (i < LISTROWS) ? -4.4 : LISTRIGHT;
	y = LISTTOP - LISTSTEP * (i % LISTROWS);
	if (i == menuMonster)
	    {
	    glColor3f(0.45, 0.17, 0);
	    glRectf(x - 0.12, y - 0.09, x + ((i < LISTROWS) ? 2.7 : 2.95), y + 0.35);
	    }
	showName(x, y, menuOrder[i], i == menuMonster);
	}
    showPreview(chosenMonster());
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the mouse                                                        */

#define TURNRATE    6	    /* tenths of a degree for each pixel */
#define TILTRATE    3
#define WHEELUP	    3	    /* the wheel is seen as two buttons */
#define WHEELDOWN   4

static int turn, tilt;	    /* not applied yet */
static int hidden;	    /* the pointer is hidden, and kept in the middle */

/* is a monster driven, without any screen above the game? */

static int driving(void)
{
    return((mode == PLAYMODE) && !quitAsked && !replaying() && !editing && !paused && !photoMode && !onHold() && !showSettings && !showControls && !showTrophies && !showSheets && !showFilms && !showSaves && !showAlbum);
}

/* what the controls on the screen of a phone are for: 0 = nothing, */
/* 1 = a monster, 2 = only a pause or a replay to end               */

int driveState(void)
{
    return(driving() ? 1 : ((mode == PLAYMODE) && !editing && !quitAsked && (replaying() || paused)) ? 2 : 0);
}

static void hidePointer(int hide)
{
    if (hide == hidden)
	return;
    hidden = hide;
    glutSetCursor(hide ? GLUT_CURSOR_NONE : GLUT_CURSOR_INHERIT);
#ifdef __EMSCRIPTEN__
    lockPointer(hide);
#endif
    if (hide)
	glutWarpPointer(viewW / 2, viewH / 2);
}

static void hoverMenu(int px, int py);

void mouseMoved(int x, int y)
{
    float px, py;

    if (quitAsked && !hidden)
	{
	textPlace(x, y, &px, &py);
	quitPointer(px, py, 0);
	return;
	}
    if (!hidden && pauseMenu())
	{
	textPlace(x, y, &px, &py);
	pausePointer(px, py, 0);
	return;
	}
    if (!hidden && driving() && cameraMoved(x, y))
	return;
    if (editing)
	{
	editorDrag(x, y);
	return;
	}
    if (!hidden && (mode == DEMOMODE) && showOptions && !showSettings && !showControls && !showTrophies && !showSheets && !showFilms && !showSaves && !showAlbum)
	hoverMenu(x, y);
    if (!hidden)
	return;
#ifdef __EMSCRIPTEN__
    if (!pointerLocked())
	return;
#endif
    x -= viewW / 2;
    y -= viewH / 2;
    if ((x == 0) && (y == 0))
	return;
    turn += x * TURNRATE;
    tilt += y * TILTRATE;
    glutWarpPointer(viewW / 2, viewH / 2);
}

/* from the pixels to the units of text.c */

void textPlace(int px, int py, float * x, float * y)
{
    float half = 9 * tan(30 * DEG_TO_RAD), aspect = (float) viewW / viewH;

    if (aspect < 1)
	half /= aspect;
    *x = (2.0 * px / viewW - 1) * half * aspect;
    *y = (1 - 2.0 * py / viewH) * half;
}

/* the pointer shows a monster, before any click */

static void hoverMenu(int px, int py)
{
    float x, y;
    int line;

    textPlace(px, py, &x, &y);
    line = menuLine(x, y);
    if ((line >= 0) && (line != menuMonster))
	{
	menuMonster = line;
	shownAt = glutGet(GLUT_ELAPSED_TIME);
	}
}

/* the menu: a monster, or one of the lines under them */

static void clickMenu(float x, float y)
{
    int line = menuLine(x, y);

    if ((y >= 2.35) && (y < 2.9) && (x > 1) && canReplay())
	demoKeys('w');
    else if ((y >= 2.35) && (y < 2.9) && (x > -4.6) && (x < 1))
	(x < -1.2) ? openFilms() : openAlbum();
    else if ((y >= 1.6) && (y < 2.3) && (x > 2.6))
	demoKeys('f');
    /* a click on the one which is already shown, or on its picture */
    else if ((line >= 0) && ((line != menuMonster) || (glutGet(GLUT_ELAPSED_TIME) - shownAt < JUSTSHOWN)))
	{
	menuMonster = line;
	shownAt = glutGet(GLUT_ELAPSED_TIME) - JUSTSHOWN;
	}
    else if ((line >= 0) || ((y < 1.6) && (y > -2.8) && (x > LISTEND) && (x < 5)))
	menuEnter();
    else if ((y > -3.5) && (y <= -3))
	demoKeys((x < 1.9) ? 'e' : 'r');
    else if ((y > -3.95) && (y <= -3.5))
	demoKeys((x < 1.9) ? 'v' : 'o');
    else if ((y > -4.4) && (y <= -3.95))
	demoKeys((x < 1.9) ? 'b' : 't');
    else if ((y > -4.9) && (y <= -4.4))
	demoKeys((x < 1.9) ? 'c' : 'a');
}

static void clickScreen(int px, int py)
{
    float x, y;
    int line;

    textPlace(px, py, &x, &y);
    if (pausePointer(x, y, 1) || recallKey(13))
	return;
    if (showAlbum)
	clickAlbum(x, y);
    else if (showSaves)
	clickSaves(x, y);
    else if (showFilms)
	clickFilms(x, y);
    else if (showSheets)
	clickSheet(x, y);
    else if (showTrophies)
	{
	if ((fabs(x) > 5) || (y > 3) || (y < -4.6))
	    showTrophies = 0;
	else if ((trophiesPage() == PAGECOLORS) && (y < 2) && (y > -3.6))
	    clickColor(y);
	else if ((trophiesPage() == PAGEMODS) && (y < 2) && (y > -2.6))
	    clickMod(y);
	else
	    trophiesKey((x < 0) ? GLUT_KEY_LEFT : GLUT_KEY_RIGHT);
	}
    else if (showControls)
	{
	/* out of the box */
	if ((fabs(x) > 5) || (y > 3) || (y < -4.6))
	    controlsKey(27);
	}
    else if (showSettings)
	{
	line = floor((OPTIONTOP + 0.36 - y) / OPTIONSTEP);
	if ((fabs(x) > 5) || (y > 3) || (y < -4.6))
	    showSettings = 0;
	else if ((line >= 0) && (line < NUMOPTIONS))
	    {
	    settingsLine = line;
	    settingsChange((x > 1.2) || (x < 0.8) ? 1 : -1);
	    }
	}
    else if (pageWaits())
	clickPage(y);
    else if ((mode == PLAYMODE) && newsOnAir)
	stopNews();
    else if ((mode == PLAYMODE) && offering)
	takeHand((int) floor((0.1 + 0.5 - y) / 0.7));
    else if ((mode == PLAYMODE) && choosingRoad)
	takeRoad((int) floor((-0.6 + 0.5 - y) / 0.95));
    else if ((mode == PLAYMODE) && (choicesLeft > 0))
	chooseUpgrade((int) floor((0.9 + 0.5 - y) / 0.7));
    else if (mode == DEMOMODE)
	{
	if (showOptions)
	    clickMenu(x, y);
	else
	    demoKeys(' ');
	}
}

void mouseButton(int button, int state, int x, int y)
{
    int bit = (button == GLUT_LEFT_BUTTON) ? KEY_FIRE : (button == GLUT_RIGHT_BUTTON) ? KEY_FORW : 0;
    float px, py;

    if (quitAsked && (state == GLUT_DOWN))
	{
	textPlace(x, y, &px, &py);
	if (button == GLUT_LEFT_BUTTON)
	    quitPointer(px, py, 1);
	return;
	}
    if (replaying())
	return;
    if (editing)
	{
	editorButton(button, state == GLUT_DOWN, x, y);
	return;
	}
    if (state == GLUT_UP)
	{
	cameraButton(button, 0, x, y);
	keycontrol &= ~bit;
	return;
	}

    if (driving() && defendGame)
	{
	if (button == GLUT_LEFT_BUTTON)
	    clickGround(x, y);
	else if (button == GLUT_RIGHT_BUTTON)
	    nextUnit();
	return;
	}
    if (!driving())
	{
	if (button == GLUT_LEFT_BUTTON)
	    clickScreen(x, y);
	return;
	}
    if (!mouse)
	{
	cameraButton(button, 1, x, y);
	return;
	}

    keycontrol |= bit;
    if (bit == KEY_FIRE)
	clashPush(0);
    if (button == GLUT_MIDDLE_BUTTON)
	startPower();
    else if (button == WHEELUP)
	startStrike(0);
    else if (button == WHEELDOWN)
	grabOrThrow();
}

/* one step: the monster turns as fast as with the keys, or a little faster */

void applyMouse(void)
{
    int most = 0.8 * Googelon.xspeed, now;

    hidePointer(mouse && driving() && !defendGame);
    if (replaying())
	replayTurn(&turn, &tilt);
    else if (!hidden)
	{
	turn = tilt = 0;
	return;
	}

    now = (turn > most) ? most : (turn < -most) ? -most : turn;
    recordTurn(now, (tilt > 40) ? 40 : (tilt < -40) ? -40 : tilt);
    if (now != 0)
	{
	Googelon.headHorzRotate -= now;
	Googelon.monsterMoving = 1;
	offsetX = 0.5 * now / most;
	}
    /* a sudden movement does not make it turn for a long time */
    turn = (abs(turn - now) > 6 * most) ? ((turn > 0) ? 6 * most : -6 * most) : turn - now;

    now = (tilt > 40) ? 40 : (tilt < -40) ? -40 : tilt;
    Googelon.headVertRotate += now;
    tilt = 0;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the gamepad: the first stick and eight buttons, in their usual   */
/* order. With two players, it is the one of the second player      */

#define PADTHRESHOLD 400    /* of the stick, from 0 to 1000 */

enum pad { PADA, PADB, PADX, PADY, PADL, PADR, PADBACK, PADSTART, PADSTICK, PADCRY, PADDODGE, PADMISSILE };

static int padButtons, padStick;
static int padUsed;	    /* a badly adjusted stick alone does nothing */

static void padMenu(int pressed, int stick)
{
    static const struct { int bit, key; } arrows[] = {
	{KEY_LEFT, GLUT_KEY_LEFT}, {KEY_RIGHT, GLUT_KEY_RIGHT}, {KEY_FORW, GLUT_KEY_UP}, {KEY_BACK, GLUT_KEY_DOWN}};
    int i;

    for (i = 0; i < 4; i++)
	if (stick & arrows[i].bit)
	    processSpKey(arrows[i].key, 0, 0);

    if (quitAsked)
	{
	if (pressed & ((1 << PADA) | (1 << PADB)))
	    quitKey((pressed & (1 << PADA)) ? 13 : 27);
	return;
	}
    if ((pressed & (1 << PADB)) && pauseMenu())
	{
	paused = 0;
	return;
	}
    if (pressed & (1 << PADB))
	{
	if (showControls)
	    controlsKey(27);
	else if (showSettings)
	    showSettings = 0;
	else if (showTrophies)
	    showTrophies = 0;
	else if (showAlbum)
	    albumKey(27);
	else if (showSaves)
	    showSaves = 0;
	else if (showFilms)
	    showFilms = 0;
	else if (showSheets)
	    showSheets = 0;
	else if (mode == DEMOMODE)
	    showOptions = 0;
	return;
	}
    if ((mode == PLAYMODE) || showControls || showSettings || showTrophies || showSheets || showFilms || showSaves || showAlbum)
	{
	if ((pressed & (1 << PADSTART)) && (mode == PLAYMODE) && !onHold())
	    paused = !paused;
	else if (pressed & (1 << PADA))
	    processNormalKey(13, 0, 0);
	return;
	}
    if (!showOptions)
	{
	if (pressed)
	    demoKeys(' ');
	return;
	}
    if (pressed & (1 << PADA))
	menuEnter();
    else if (pressed & (1 << PADX))
	demoKeys('v');
    else if (pressed & (1 << PADY))
	demoKeys('b');
    else if (pressed & (1 << PADSTART))
	demoKeys('o');
}

void padMoved(unsigned int buttons, int x, int y, int z)
{
    int stick = 0, pressed, bits, before;

    if ((abs(x) > 1000) || (abs(y) > 1000))	/* unplugged */
	buttons = x = y = 0;
    if (buttons != 0)
	padUsed = 1;
    if (!padUsed)
	return;
    if (replaying())
	{
	if (buttons & ((1 << PADB) | (1 << PADSTART)) & ~padButtons)
	    endReplay();
	padButtons = buttons;
	return;
	}

    stick |= (x < -PADTHRESHOLD) ? KEY_LEFT : (x > PADTHRESHOLD) ? KEY_RIGHT : 0;
    stick |= (y < -PADTHRESHOLD) ? KEY_FORW : (y > PADTHRESHOLD) ? KEY_BACK : 0;
    if ((stick == padStick) && ((int) buttons == padButtons))
	return;			/* the keyboard can be used too */

    pressed = buttons & ~padButtons;
    if (editing)
	{
	padStick = stick;
	padButtons = buttons;
	return;
	}
    if (driving())
	{
	bits = stick | ((buttons & (1 << PADA)) ? KEY_FIRE : 0) |
	       ((buttons & (1 << PADL)) ? KEY_UP : 0) | ((buttons & (1 << PADR)) ? KEY_DOWN : 0);
	if (defendGame)
	    {
	    keycontrol = (keycontrol & ~(padStick & ~stick)) | stick;
	    if (pressed & (1 << PADA))
		placeUnit();
	    if (pressed & (1 << PADX))
		nextUnit();
	    }
	else if (twoHumans())
	    {
	    duoPad(bits);
	    if (pressed & (1 << PADY))
		startSecondSpecial();
	    }
	else
	    {
	    before = padStick | ((padButtons & (1 << PADA)) ? KEY_FIRE : 0) |
		     ((padButtons & (1 << PADL)) ? KEY_UP : 0) | ((padButtons & (1 << PADR)) ? KEY_DOWN : 0);
	    keycontrol = (keycontrol & ~(before & ~bits)) | (bits & ~before);
	    if (pressed & (1 << PADA))
		clashPush(0);
	    /* in the air there is nothing to grab */
	    if ((pressed & (1 << PADX)) && (Googelon.monster == MEKAGON) && (Googelon.dig > 0))
		missileKey(0);
	    else if (pressed & (1 << PADX))
		grabOrThrow();
	    if (pressed & (1 << PADY))
		startPower();
	    if (pressed & (1 << PADBACK))
		startSecond();
	    if ((pressed & (1 << PADSTICK)) && holding())
		eatHeld();
	    /* the same button for the towers and for the jets */
	    else if ((pressed & (1 << PADSTICK)) && ((Googelon.monster == MEKAGON) || (Googelon.monster == KONGAR)) && !climbing() &&
		     (((Googelon.monster == MEKAGON) && (Googelon.dig > 0)) || !nearTower()))
		flyKey(0);
	    else if (pressed & (1 << PADSTICK))
		climbKey();
	    if (pressed & (1 << PADCRY))
		startRoar();
	    }
	if ((pressed & (1 << PADB)) && !defendGame)
	    startStrike(twoHumans());
	if ((pressed & (1 << PADDODGE)) && !defendGame)
	    startDodge(twoHumans(), turningNow(stick));
	if ((pressed & (1 << PADMISSILE)) && !defendGame)
	    missileKey(twoHumans());
	if (pressed & (1 << PADSTART))
	    paused = 1;
	}
    else
	{
	/* nothing stays held behind a screen */
	keycontrol &= ~(padStick | KEY_FIRE | KEY_UP | KEY_DOWN);
	duoPad(0);
	padMenu(pressed, stick & ~padStick);
	}
    padButtons = buttons;
    padStick = stick;
}

void startInput(void)
{
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMoved);
    glutPassiveMotionFunc(mouseMoved);
    if (glutDeviceGet(GLUT_HAS_JOYSTICK))
	glutJoystickFunc(padMoved, 20);
}
