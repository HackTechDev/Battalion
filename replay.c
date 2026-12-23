/*
 * replay.c
 * the last game can be watched again, with a free camera. Only what the
 * players have done is kept, with the state of the random numbers at the
 * beginning: the same game is then played again by the program
 */

#include "game.h"
#include <ctype.h>
#include "language.h"

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the random numbers of the game. They are those of the GNU C       */
/* library, but their state can be kept, and they are the same on    */
/* every system. What is only drawn must use drawRand()              */

#define LONGLAG	    31
#define SHORTLAG    3

static struct { unsigned int value[LONGLAG]; int at; } dice;

int gameRand(void)
{
    unsigned int n;

    n = dice.value[dice.at] += dice.value[(dice.at + LONGLAG - SHORTLAG) % LONGLAG];
    dice.at = (dice.at + 1) % LONGLAG;
    return(n >> 1);
}

void gameSrand(unsigned int seed)
{
    long long n = (int) (seed ? seed : 1);
    int i;

    for (i = 0; i < LONGLAG; i++)
	{
	dice.value[i] = n;
	n = n * 16807 % 2147483647;
	if (n < 0)
	    n += 2147483647;
	}
    dice.at = SHORTLAG;
    for (i = 0; i < 10 * LONGLAG; i++)
	gameRand();
}

int drawRand(void)
{
    static unsigned int state = 1;

    state = state * 1103515245u + 12345u;
    return((state >> 16) & 0x7fff);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* what is recorded                                                 */

#define CHECKSTEPS  25	    /* between two checks that it is still the same game */
#define SHORTEST    50	    /* steps: nothing to see in less */
#define MAXWAITS    3000    /* steps of a pause or of a question, not shown */

struct event { int step, call, a; float x, z; };

/* what changes a game among the settings: the other ones stay as they are */
static int * const choices[] = {&lod, &difficulty, &gameMode, &tutorial, &players, &failedCity,
    &defeats, &monsterColor, &modifiers, &ownSlot, &challenge, &challengesDone, &startCity, &reachedCity, &achievements};
#define NUMCHOICES ((int) (sizeof(choices) / sizeof(choices[0])))

struct choices
    {
    /* the choices of the menu, and what the previous games have left */
    struct monsterInfo monster, second;
    int counter, view, oldview;
    int firing, arrival, wave, survival;	/* used before they are computed again */
    float accuracy;
    unsigned int disaster, mission;
    int medals[MAXMEDALS];
    int values[NUMCHOICES];
    };
static struct choices begin, after;
static struct { unsigned int value[LONGLAG]; int at; } beginDice;

static struct event * film;
static int filmSize, filmRoom;
static int length;	    /* steps of the film, 0 = there is none */
static int recording, playing;
static int step, next;
static int insideStep;	    /* what is called then does not come from a player */
static int lastKeys, lastPaused, lastLod, lastSecond, keysNow, secondNow;
static int turnNow, tiltNow;
static int broken;	    /* step where the replay was not the same game any more */

/* the one who watches */
static int frozen, speed, freeCamera, held;
static float yaw, tilt, zoom, aimX, aimZ;
static float keptX, keptY;
static int keptView;
static unsigned int lastMove;

int replaying(void)
{
    return(playing);
}

int canReplay(void)
{
    return((length > 0) && !recording);
}

int replayStep(void)
{
    return(playing ? step : 0);
}

int replayBroken(void)
{
    return(broken);
}

static void add(int call, int a, float x, float z)
{
    struct event * bigger;

    if (filmSize == filmRoom)
	{
	bigger = realloc(film, (filmRoom + 1000) * 2 * sizeof(struct event));
	if (bigger == NULL)
	    {
	    recording = length = 0;
	    return;
	    }
	film = bigger;
	filmRoom = (filmRoom + 1000) * 2;
	}
    film[filmSize].step = step;
    film[filmSize].call = call;
    film[filmSize].a = a;
    film[filmSize].x = x;
    film[filmSize++].z = z;
}

/* at the beginning of each function which a player can call */

void recordCall(int call, int a, float x, float z)
{
    if (recording && !insideStep)
	add(call, a, x, z);
}

/* the mouse, in the middle of a step */

void recordTurn(int turn, int up)
{
    if (recording && (turn || up))
	add(CALLMOUSE, turn, up, 0);
}

void replayTurn(int * turn, int * up)
{
    *turn = turnNow;
    *up = tiltNow;
}

static void keepChoices(struct choices * to)
{
    int i;

    to->monster = Googelon;
    to->view = view;
    to->oldview = oldview;
    to->firing = firingDelay;
    to->arrival = arrivalTime;
    to->wave = wave;
    to->survival = survivalGame;
    to->accuracy = accuracy;
    to->second = secondMonster();
    to->counter = mainCounter;
    to->disaster = disasterSeed();
    to->mission = missionSeed();
    memcpy(to->medals, medals, sizeof(to->medals));
    for (i = 0; i < NUMCHOICES; i++)
	to->values[i] = *choices[i];
}

static void giveChoices(struct choices * from)
{
    int i;

    seedDisasters(from->disaster);
    seedMissions(from->mission);
    memcpy(medals, from->medals, sizeof(from->medals));
    for (i = 0; i < NUMCHOICES; i++)
	*choices[i] = from->values[i];
}

/* a new game starts */

void startFilm(void)
{
    if (playing)
	return;
    recording = 0;
    if ((mode != PLAYMODE) || editing)
	return;
    keepChoices(&begin);
    memcpy(&beginDice, &dice, sizeof(dice));
    recording = 1;
    filmSize = step = length = 0;
    lastKeys = lastSecond = 0;
    lastPaused = paused;
    lastLod = lod;
}

/* a few numbers which would soon be different in another game */

static int print(void)
{
    struct tank * t;
    unsigned int sum = 2166136261u;
    float values[8] = {globalxshift, globalzshift, Googelon.energyRemaining, 0, 0};
    int i, n = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	{
	values[3] += t->x;
	values[4] += t->z;
	n += 1;
	}
    values[5] = n;
    values[6] = Googelon.monsterScore;
    values[7] = Googelon.headHorzRotate;
    for (i = 0; i < (int) sizeof(values); i++)
	sum = (sum ^ ((unsigned char *) values)[i]) * 16777619u;
    return((sum ^ dice.value[0]) & 0x7fffffff);
}

static void recordStep(void)
{
    if (keycontrol != lastKeys)
	add(CALLKEYS, lastKeys = keycontrol, 0, 0);
    if (secondKeys(-1) != lastSecond)
	add(CALLSECOND, lastSecond = secondKeys(-1), 0, 0);
    if (paused != lastPaused)
	add(CALLPAUSE, lastPaused = paused, 0, 0);
    if (lod != lastLod)
	add(CALLDETAIL, lastLod = lod, 0, 0);
    if (step % CHECKSTEPS == 0)
	add(CALLCHECK, print(), 0, 0);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* and played again                                                 */

static void replayCall(struct event * e)
{
    switch (e->call)
	{
	case CALLKEYS:	    keysNow = e->a;
			    break;
	case CALLSECOND:    secondNow = e->a;
			    break;
	case CALLPAUSE:	    paused = e->a;
			    break;
	case CALLDETAIL:    lod = e->a;
			    break;
	case CALLMOUSE:	    turnNow = e->a;
			    tiltNow = e->x;
			    break;
	case CALLCHECK:	    if (!broken && (e->a != print()))
				broken = step + 1;
			    break;
	case CALLCLASH:	    clashPush(e->a);
			    break;
	case CALLGRAB:	    grabOrThrow();
			    break;
	case CALLPOWER:	    startPower();
			    break;
	case CALLSECONDPOWER: startSecond();
			    break;
	case CALLEAT:	    eatHeld();
			    break;
	case CALLCLIMB:	    climbKey();
			    break;
	case CALLROAR:	    startRoar();
			    break;
	case CALLDODGE:	    startDodge(e->a, e->x);
			    break;
	case CALLJOINT:	    startSecondSpecial();
			    break;
	case CALLSTRIKE:    startStrike(e->a);
			    break;
	case CALLUNIT:	    chooseUnit(e->a);
			    break;
	case CALLNEXTUNIT:  nextUnit();
			    break;
	case CALLPLACE:	    placeUnit();
			    break;
	case CALLCURSOR:    setCursor(e->x, e->z);
			    break;
	case CALLNEWS:	    stopNews();
			    break;
	case CALLHAND:	    takeHand(e->a);
			    break;
	case CALLROAD:	    takeRoad(e->a);
			    break;
	case CALLUPGRADE:   chooseUpgrade(e->a);
			    break;
	case CALLVIEW:	    if (e->a == OMNISCIENTVIEW)
				doOmniscientView();
			    else
				view = e->a;
			    break;
	case CALLCONTINUE:  takeSaved(1);
			    break;
	}
}

void startReplay(void)
{
    if (!canReplay())
	return;
    keepChoices(&after);
    keepStats();
    giveChoices(&begin);
    playing = 1;
    showOptions = 0;
    mode = PLAYMODE;
    paused = 0;
    keycontrol = 0;
    keysNow = secondNow = 0;
    forgetKeys();
    Googelon = begin.monster;
    view = begin.view;
    oldview = begin.oldview;
    firingDelay = begin.firing;
    arrivalTime = begin.arrival;
    wave = begin.wave;
    survivalGame = begin.survival;
    accuracy = begin.accuracy;
    chooseSecond(begin.second);
    mainCounter = begin.counter;
    memcpy(&dice, &beginDice, sizeof(dice));
    step = next = broken = 0;
    frozen = freeCamera = held = 0;
    speed = 1;
    yaw = 0;
    tilt = 30;
    zoom = aimX = aimZ = 0;
    setPlayConditions();
#ifdef SOUND
    playMusic(PLAY_MUSIC, AL_TRUE);
#endif
}

void endReplay(void)
{
    if (!playing)
	return;
    playing = 0;
    giveChoices(&after);
    returnStats();
    keycontrol = paused = 0;
    forgetKeys();
    mode = DEMOMODE;
    showOptions = 1;
    loadModeScores();
    setPlayConditions();
#ifdef SOUND
    stopAllSounds();
    playMusic(DEMO_MUSIC, AL_TRUE);
#endif
}

static void oneStep(void)
{
    turnNow = tiltNow = 0;
    while ((next < filmSize) && (film[next].step <= step))
	replayCall(&film[next++]);
    keycontrol = keysNow;
    secondKeys(secondNow);
    insideStep = 1;
    stepGame();
    insideStep = 0;
    step += 1;
}

/* instead of stepGame() for the main loop */

void runStep(void)
{
    int i, waits;

    if (!playing)
	{
	if (recording && (mode != PLAYMODE))
	    {
	    recording = 0;
	    length = (step >= SHORTEST) ? step : 0;
	    }
	if (recording)
	    recordStep();
	insideStep = 1;
	stepGame();
	insideStep = 0;
	step += 1;
	return;
	}

    if (frozen)
	return;
    for (i = 0; playing && (i < speed); i++)
	{
	oneStep();
	/* nobody wants to watch a pause */
	for (waits = 0; (paused || onHold()) && (step < length) && (waits < MAXWAITS); waits++)
	    oneStep();
	if ((step >= length) || broken)
	    endReplay();
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the camera of the one who watches                                 */

enum watch { WLEFT = 1, WRIGHT = 2, WUP = 4, WDOWN = 8, WNEAR = 16, WFAR = 32, WNORTH = 64, WSOUTH = 128, WEAST = 256, WWEST = 512 };

int replayFrozen(void)
{
    return(playing && frozen);
}

static int watchBit(int key, int special)
{
    static const struct { int key, special, bit; } bits[] = {
	{GLUT_KEY_LEFT, 1, WLEFT}, {GLUT_KEY_RIGHT, 1, WRIGHT}, {GLUT_KEY_UP, 1, WUP}, {GLUT_KEY_DOWN, 1, WDOWN},
	{'a', 0, WNEAR}, {'z', 0, WFAR}, {'i', 0, WNORTH}, {'k', 0, WSOUTH}, {'l', 0, WEAST}, {'j', 0, WWEST}, {0, 0, 0}};
    int i;

    for (i = 0; bits[i].bit; i++)
	if ((bits[i].key == key) && (bits[i].special == special))
	    return(bits[i].bit);
    return(0);
}

/* returns 1 when the key is for the replay: nobody plays */

int replayKey(int key, int special, int down)
{
    int bit;

    if (!playing)
	return(0);
    if (!special)
	key = tolower(key);
    bit = watchBit(key, special);
    if (!down)
	held &= ~bit;
    else if (bit)
	{
	held |= bit;
	freeCamera = 1;
	}
    else if (special)
	return(key != GLUT_KEY_F2);
    else if (key == ' ')
	frozen = !frozen;
    else if (key == 'v')
	speed = (speed >= 8) ? 1 : 2 * speed;
    else if (key == '1')
	freeCamera = 0;
    else if ((key == 27) || (key == 13) || (key == 'w'))
	endReplay();
    return(1);
}

/* between two images: the camera moves even when the game is frozen */

static void moveCamera(void)
{
    float t = (now_time - lastMove) * 0.001, a, x, z;

    lastMove = now_time;
    if (t > 0.1)
	t = 0.1;
    yaw += t * 90 * (((held & WLEFT) != 0) - ((held & WRIGHT) != 0));
    tilt += t * 50 * (((held & WUP) != 0) - ((held & WDOWN) != 0));
    zoom += t * 8 * (((held & WNEAR) != 0) - ((held & WFAR) != 0));
    tilt = (tilt < 3) ? 3 : (tilt > 90) ? 90 : tilt;
    zoom = (zoom > 6.5) ? 6.5 : (zoom < -14) ? -14 : zoom;
    /* the way of the screen */
    x = t * 6 * (((held & WEAST) != 0) - ((held & WWEST) != 0));
    z = t * 6 * (((held & WSOUTH) != 0) - ((held & WNORTH) != 0));
    a = yaw * DEG_TO_RAD;
    aimX += x * cos(a) + z * sin(a) * -1;
    aimZ += x * sin(a) + z * cos(a);
    aimX = (aimX > 18) ? 18 : (aimX < -18) ? -18 : aimX;
    aimZ = (aimZ > 18) ? 18 : (aimZ < -18) ? -18 : aimZ;
}

/* around the drawing of an image: the game keeps its own camera */

void swapCamera(int on)
{
    if (!playing || !freeCamera)
	return;
    if (on)
	{
	moveCamera();
	keptX = xrot;
	keptY = yrot;
	keptView = view;
	view = OMNISCIENTVIEW;
	xrot = 10 * tilt;
	yrot = 10 * yaw;
	}
    else
	{
	xrot = keptX;
	yrot = keptY;
	view = keptView;
	}
}

/* does the one who watches move the camera? */

int watching(void)
{
    return(playing && freeCamera);
}

float replayZoom(void)
{
    return((playing && freeCamera) ? zoom : 0);
}

void centerReplay(void)
{
    if (playing && freeCamera)
	glTranslatef(-aimX, 0, -aimZ);
}

void showReplay(void)
{
    char line[80];
    int s = step * STEPTIME / 1000, all = length * STEPTIME / 1000;

    if (!playing)
	return;
    snprintf(line, sizeof(line), frozen ? "%s %d:%02d / %d:%02d" : "%s %d:%02d / %d:%02d  x%d", T(replay), s / 60, s % 60,
	     all / 60, all % 60, speed);
    glColor3f(1, 1, 0.3);
    showSmall(-6.6, -3.5, line);
    glColor3f(1, 1, 1);
    showSmall(-6.6, -3.9, T(replayhelp));
    showSmall(-6.6, -4.3, T(replaykeys));
    showSmall(-6.6, -4.7, T(replayend));
}
