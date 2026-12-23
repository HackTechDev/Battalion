/*
 * defend.c
 * the opposite game: the computer drives the monster, and the player spends
 * the money of the army on vehicles and turrets to save the city
 */

#include "game.h"
#include "language.h"

#define DEFENDTIME  6000    /* steps to hold */
#define LOSTPART    0.25    /* part of the buildings whose fall loses the city */
#define INCOMETIME  25	    /* steps between two incomes */
#define MAXMONEY    400
#define RESERVE	    40	    /* given between two battles, see war.c */
#define MAXVEHICLES 40
#define FARCITY	    24	    /* the cursor stays in the city */
#define TOONEAR	    2.5	    /* nothing can be placed so near the monster */
#define VIEWAWAY    5	    /* the camera is farther than in the other games */
#define CURSORSLOW  0.05
#define CURSORFAST  0.3

#define STUCKTIME   250
#define ASIDETIME   50

#define TURRET	    -1

static const struct { int type, cost, name; } units[] = {
    {TANK,	10, TEXT_tank},
    {LAUNCHER,	15, TEXT_launcher},
    {MASERTANK, 20, TEXT_maser},
    {HELO,	20, TEXT_helo},
    {AIRPLANE,	35, TEXT_bomber},
    {TURRET,	50, TEXT_turret}};
#define NUMUNITS ((int) (sizeof(units) / sizeof(units[0])))

/* for each difficulty */
static const struct { int money; float income; } budgets[MAXDIFFICULTY + 1] = {
    {120, 4.5}, {80, 3.2}, {60, 2.5}};

/* what the shots take from each monster here, instead of its resistance.  */
/* Measured with the commander of the bench, a poor player: it must win about */
/* one city out of two                                                        */
static const float weakness[NUMMONSTERS] = {
    1.45,	/* Googelon */
    0.65,	/* Vapour */
    1.45,	/* Techs */
    0.35,	/* Flutter */
    1.25,	/* Mekagon */
    1.6,	/* Arachna */
    1.05,	/* Vermis */
    1.6,	/* Florax */
    0.3,	/* Kraken */
    0.4,	/* Hydrax */
    0.32,	/* Kongar */
    0.3,	/* Morphax */
    0.6,	/* Medusar */
    0.28};	/* Granitor */

int defendGame;		    /* the current game is a defense */

static int keptHead;	    /* direction while it walks aside */
static int unit;	    /* the selected one */
static float money;
static int spent;	    /* steps since the beginning */
static int buildings;	    /* at the beginning */
static int lastCount, idle;  /* steps since the last building which fell */
static int result;	    /* 1 = saved, -1 = lost */
static float cursorX, cursorZ, cursorSpeed;	/* relative to the ground */
static GLdouble modelview[16], projection[16];	/* of the last image */
static GLint viewport[4];

void startDefend(void)
{
    defendGame = ((gameMode == GAMEDEFEND) || (gameMode == GAMEWAR) || (gameMode == GAMEHIDE)) && (mode == PLAYMODE);
    result = 0;
}

/* once the city is loaded */

void prepareDefend(void)
{
    if (!defendGame)
	return;
    money = budgets[difficulty].money + (battleNow() ? money + RESERVE : 0);
    result = 0;
    spent = unit = idle = 0;
    lastCount = buildingsToDestroy;
    keptHead = 0;
    buildings = buildingsToDestroy;
    cursorX = 0;
    cursorZ = -4;
    if (hiding())
	hideCursor(&cursorX, &cursorZ);
    cursorSpeed = CURSORSLOW;
    miniMap = 1;
}

int defendResult(void)
{
    return(result);
}

int savedBuildings(void)
{
    return(buildingsToDestroy);
}

/* how many can still fall before the city is lost */

int spareBuildings(void)
{
    int left = buildingsToDestroy - (int) (buildings * (1 - LOSTPART));

    return((left > 0) ? left : 0);
}

int defendTime(void)
{
    return((DEFENDTIME - spent) * STEPTIME / 1000);
}

int defendMoney(void)
{
    return((int) money);
}

float defendWound(struct monsterInfo * m)
{
    return(weakness[m->monster] * warShells());
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the cursor                                                       */

static void keepCursor(void)
{
    if (hiding())
	{
	keepInDistrict(&cursorX, &cursorZ);
	return;
	}
    if (cursorX > FARCITY)
	cursorX = FARCITY;
    if (cursorX < -FARCITY)
	cursorX = -FARCITY;
    if (cursorZ > FARCITY)
	cursorZ = FARCITY;
    if (cursorZ < -FARCITY)
	cursorZ = -FARCITY;
}

/* the keys which drive the monster in the other games; up is always the */
/* top of the screen, wherever the camera is                              */

void moveCursor(int held)
{
    float x = ((held & KEY_RIGHT) != 0) - ((held & KEY_LEFT) != 0);
    float z = ((held & KEY_BACK) != 0) - ((held & KEY_FORW) != 0);
    float a = 0.1 * yrot * DEG_TO_RAD;

    if ((x == 0) && (z == 0))
	{
	cursorSpeed = CURSORSLOW;
	return;
	}
    if (cursorSpeed < CURSORFAST)
	cursorSpeed += 0.01;
    cursorX += cursorSpeed * (x * cos(a) - z * sin(a));
    cursorZ += cursorSpeed * (x * sin(a) + z * cos(a));
    keepCursor();
}

/* in local coordinates */

void cursorPlace(float * x, float * z)
{
    *x = cursorX + globalxshift;
    *z = cursorZ + globalzshift;
}

void setCursor(float x, float z)
{
    recordCall(CALLCURSOR, 0, x, z);
    cursorX = x - globalxshift;
    cursorZ = z - globalzshift;
    keepCursor();
}

static int vehicles(void)
{
    struct tank * t;
    int n = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	n += 1;
    return(n);
}

static int cost(int which)
{
    return((int) (units[which].cost * warPrice() + 0.5));
}

/* is there room for this unit under the cursor? */

static int hasRoom(int which)
{
    struct tree * t;
    float x, z;
    int flies = (units[which].type == HELO) || (units[which].type == AIRPLANE);

    cursorPlace(&x, &z);
    if (hypot(x, z) < TOONEAR)
	return(0);
    if (units[which].type == TURRET)
	return(freePlace(x, z, 0.8));
    for (t = treelist->next; (t != NULL) && !flies; t = t->next)
	if ((hypot(t->x - x, t->z - z) < 0.6) && !isBridge(t))
	    return(0);
    return(vehicles() < MAXVEHICLES);
}

void placeUnit(void)
{
    struct tank * before = tanklist->next;
    float x, z;

    recordCall(CALLPLACE, 0, 0, 0);
    if (!defendGame || (mode != PLAYMODE) || result)
	return;
    if (hiding())
	{
	hideFire();
	return;
	}
    if (money < cost(unit))
	{
	announce(T(nomoney));
	return;
	}
    if (!hasRoom(unit))
	{
	announce(T(noroom));
	return;
	}

    cursorPlace(&x, &z);
    if (units[unit].type == TURRET)
	buildTurret(x, z);
    else
	{
	addNewTank(targets, x, z, units[unit].type, tanklist, treelist, mainCounter, firingDelay, &Googelon);
	if (tanklist->next == before)
	    return;
	tanklist->next->damage += warArmor();
	}
    money -= cost(unit);
#ifdef SOUND
    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
}

void chooseUnit(int which)
{
    recordCall(CALLUNIT, which, 0, 0);
    if ((which >= 0) && (which < NUMUNITS))
	unit = which;
}

void nextUnit(void)
{
    recordCall(CALLNEXTUNIT, 0, 0, 0);
    if (hiding())
	{
	hideProbe();
	return;
	}
    unit = (unit + 1) % NUMUNITS;
}

/* returns 0 if the key is not one of this game */

int defendKey(int key)
{
    if (!defendGame || (mode != PLAYMODE))
	return(0);
    if (paused)
	return((key != 27) && (key != 'p') && (key != 'P'));

    if ((key >= '1') && (key <= '9'))
	chooseUnit(key - '1');
    else if (key == '\t')
	nextUnit();
    else if ((key == 13) || (key == ' ') || (key == 'x') || (key == 'X'))
	placeUnit();
    else
	return(0);
    return(1);
}

/* called while the image is drawn, for groundAt() */

void rememberCamera(void)
{
    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);
}

/* the point of the ground which is under this pixel; returns 0 for the sky */

int groundAt(int px, int py, float * x, float * z)
{
    GLdouble x1, y1, z1, x2, y2, z2, t;

    if (viewport[2] == 0)
	return(0);
    gluUnProject(px, viewport[3] - py, 0, modelview, projection, viewport, &x1, &y1, &z1);
    gluUnProject(px, viewport[3] - py, 1, modelview, projection, viewport, &x2, &y2, &z2);
    if (y2 >= y1)
	return(0);
    t = (PLANEY - y1) / (y2 - y1);
    *x = x1 + t * (x2 - x1);
    *z = z1 + t * (z2 - z1);
    return(1);
}

void clickGround(int px, int py)
{
    float x, z;

    if (!groundAt(px, py, &x, &z))
	return;
    setCursor(x, z);
    placeUnit();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static void endDefend(int won)
{
    if (warGoesOn(won))
	return;
    result = won ? 1 : -1;
    if (won && !specialGame)
	achieve(ACHDEFENSE);

    /* the monster which dies already ends the game */
    if (Googelon.monsterIsDead && !warGame)
	return;
    victory = 1;
    mode = DEMOMODE;
    view = OMNISCIENTVIEW;
    Googelon.beamOn = 0;
#ifdef SOUND
    stopSound(Googelon.source);
    playMusic(won ? SUCCESS_MUSIC : DEFEAT_MUSIC, AL_FALSE);
#endif
}

/* The autopilot can turn around a building, or push against an obstacle: */
/* when nothing falls any more, the monster walks straight on for a while  */

void unblockMonster(void)
{
    if (!defendGame || (mode != PLAYMODE))
	return;
    idle = (buildingsToDestroy < lastCount) ? 0 : idle + 1;
    lastCount = buildingsToDestroy;
    if (idle < STUCKTIME)
	return;
    if (idle == STUCKTIME)
	Googelon.headHorzRotate += (rand() % 2) ? 1000 : -1000;
    else
	Googelon.headHorzRotate = keptHead;
    keptHead = Googelon.headHorzRotate;
    Googelon.monsterGo = 1;
    Googelon.monsterBack = 0;
    if (idle > STUCKTIME + ASIDETIME)
	idle = 0;
}

/* one step */

void updateDefend(void)
{
    int won;

    if (!defendGame || (mode != PLAYMODE) || result)
	return;

    view = OMNISCIENTVIEW;
    if (hiding())
	{
	won = updateHide();
	if (won)
	    endDefend(won > 0);
	return;
	}
    spent += 1;
    if (spent % INCOMETIME == 0)
	money += budgets[difficulty].income * warIncome();
    if (money > MAXMONEY)
	money = MAXMONEY;

    if (Googelon.monsterIsDead || (spent >= DEFENDTIME))
	endDefend(1);
    else if (spareBuildings() == 0)
	endDefend(0);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static int shown(void)
{
    return(defendGame && (mode == PLAYMODE));
}

float defendDistance(void)
{
    return(hiding() ? hideDistance() : shown() ? VIEWAWAY : 0);
}

/* the cursor is in the middle of the screen */

void centerDefend(void)
{
    float x, z;

    if (hiding())
	{
	hideCenter(&x, &z);
	glTranslatef(-x - scrollX, 0, -z - scrollZ);
	}
    else if (shown())
	glTranslatef(-cursorX - globalxshift - scrollX, 0, -cursorZ - globalzshift - scrollZ);
}

static void ring(float x, float z, float r)
{
    int i;

    glBegin(GL_LINE_LOOP);
    for (i = 0; i < 32; i++)
	glVertex3f(x + r * sin(i * TWOPI / 32), PLANEY + 0.03, z + r * cos(i * TWOPI / 32));
    glEnd();
}

void drawCursor(void)
{
    float x, z, r;

    if (!shown())
	return;

    rememberCamera();
    if (hiding())
	{
	drawHide(paused ? 1 : blend);
	return;
	}
    cursorPlace(&x, &z);
    x += scrollX;
    z += scrollZ;

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_LIGHTING_BIT);
    glShadeModel(GL_FLAT);
    glLineWidth(2.51);
    if (!hasRoom(unit) || (money < cost(unit)))
	signColor(SIGNFOE);
    else
	signColor(SIGNITEM);
    r = 0.45 + 0.05 * sin(mainCounter * 0.2);
    ring(x, z, r);
    glBegin(GL_LINES);
	glVertex3f(x - 0.2, PLANEY + 0.03, z);
	glVertex3f(x + 0.2, PLANEY + 0.03, z);
	glVertex3f(x, PLANEY + 0.03, z - 0.2);
	glVertex3f(x, PLANEY + 0.03, z + 0.2);
	glVertex3f(x, PLANEY + 0.03, z);
	glVertex3f(x, PLANEY + 0.8, z);
    glEnd();

    /* where nothing can be placed */
    glColor3f(1, 0.6, 0.2);
    ring(0, 0, TOONEAR);
    glPopAttrib();
}

/* the shop: name and price of each unit */

void showShop(void)
{
    char line[60];
    int i;

    if (!shown() || onHold())
	return;
    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    if (hiding())
	{
	showHide();
	glPopAttrib();
	return;
	}
    showPanel(-6.7, -3.35, -1.7, 2.6, lod);
    for (i = 0; i < NUMUNITS; i++)
	{
	snprintf(line, sizeof(line), "%d %s: %d", i + 1, texts[units[i].name][language], cost(i));
	if (i == unit)
	    glColor3f(1, 0.9, 0.1);
	else if (money < cost(i))
	    glColor3f(0.55, 0.55, 0.55);
	else
	    glColor3f(1, 1, 1);
	showSmall(-6.5, 1.6 - 0.45 * i, line);
	}
    glColor3f(1, 0.9, 0.1);
    snprintf(line, sizeof(line), "%s: %d", T(money), defendMoney());
    showSmall(-6.5, 2.2, line);
    glColor3f(1, 1, 1);
    snprintf(line, sizeof(line), "%s: %d", T(spare), spareBuildings());
    showSmall(-6.5, -1.4, line);
    if (warGame)
	{
	glColor3f(1, 0.9, 0.1);
	snprintf(line, sizeof(line), "%d/%d", battleNow() + 1, battlesInAll());
	showSmall(-4.25, -1.4, line);
	}
    glPopAttrib();
}
