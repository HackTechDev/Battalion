/*
 * duo.c
 * two players on the same keyboard, together or against each other: the
 * second one plays one of the targets
 */

#include <ctype.h>

#include "game.h"

int players;		    /* a setting: see enum duo */
int duoGame;		    /* the same for the current game */
int winner;		    /* of a duel: 1, 2, or 0 as long as nobody has won */

#define LEASH	    8.0	    /* the ally stays near the player */
#define RACELEASH   40
#define LONGLEASH   16	    /* two players: the screen is shared when they are far, see split.c */
#define HELPTIME    250	    /* steps */
#define FOLLOWFAR   5.5	    /* the ally comes back when it is farther */
#define FOLLOWNEAR  3
#define ALLYWOUND   0.35    /* part of the wounds which it feels */
#define ALLYREST    500	    /* steps before it comes back in the same city */
#define TIRED	    20	    /* energy under which it does not fire */
#define LENDENERGY  20	    /* energy that a player needs to help the other one */

static struct monsterInfo second;   /* follows from one city to the next */
static int firstMonster = -1;	    /* chosen by the first player in the menu */
static int keys;		    /* keys held by the second player, as keycontrol */
static int pad;			    /* the same for the gamepad */
static int helpTime;
static int resting;		    /* steps since the ally fell */
static int following;		    /* the ally is coming back */

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the menu                                                         */

struct monsterInfo secondMonster(void)
{
    return(second);
}

void chooseSecond(struct monsterInfo m)
{
    second = m;
    firstMonster = -1;
}

/* the keys which it holds; bits < 0 only reads them */

int secondKeys(int bits)
{
    if (bits >= 0)
	{
	keys = bits;
	pad = 0;
	}
    return(keys | pad);
}

void forgetKeys(void)
{
    secondKeys(0);
}

void changePlayers(void)
{
    if (gameMode == GAMETOURNEY)
	changeEntrants();
    else if (facesFoe(gameMode))
	players = (arenaDuo() == DUEL) ? ONEPLAYER : DUEL;
    else if ((gameMode == GAMERACE) || (gameMode == GAMEHIDE))
	players = (players == ONEPLAYER) ? DUEL : ONEPLAYER;
    else
	players = (players + 1) % NUMDUOS;
    firstMonster = -1;
    saveSettings();
}

/* is the second player choosing a monster? */

/* another opponent, see tourney.c */

void setSecond(int monster)
{
    second.monster = monster;
    second.monsterScore = 0;
}

int secondChooses(void)
{
    return(((players != ONEPLAYER) || (facesFoe(gameMode))) && (firstMonster >= 0));
}

void forgetChoice(void)
{
    forgetEntrants();
    firstMonster = -1;
}

void chooseMonster(int monster)
{
    /* nothing to destroy: it has to be built first */
    if (((gameMode == GAMEOWN) && (ownBuildings() == 0)) || ((gameMode == GAMETOUR) && (nextOfTour(-1) < 0)))
	{
	openEditor();
	return;
	}

    menuShows(monster);
    if (gameMode == GAMETOURNEY)
	{
	if (!pickEntrant(monster))
	    {
	    showOptions = 1;
	    return;
	    }
	monster = firstPick();
	}
    if (((players != ONEPLAYER) || (facesFoe(gameMode))) && (firstMonster < 0) && !soloMode(gameMode))
	{
	firstMonster = monster;
	showOptions = 1;
	return;
	}

    if (((players != ONEPLAYER) || (facesFoe(gameMode))) && !soloMode(gameMode))
	{
	second.monster = monster;
	monster = firstMonster;
	firstMonster = -1;
	}

    mode = PLAYMODE;
    showOptions = 0;
    Googelon.monster = monster;
    setPlayConditions();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

struct targetInfo * secondPlayer(void)
{
    struct targetInfo * t;

    if (duoGame == ONEPLAYER)
	return(NULL);
    for (t = targets->next; t != NULL; t = t->next)
	if (t->monster.human)
	    return(t);
    return(NULL);
}

/* is somebody else at the keyboard? */

int twoHumans(void)
{
    return((duoGame == COOPERATION) || (duoGame == DUEL));
}

/* the weapons of these monsters do not hurt each other */

int friends(struct monsterInfo * a, struct monsterInfo * b)
{
    /* an allied rival and the player, who has no character */
    if ((a != NULL) && (b != NULL) && ((isAllied(a) && !b->temper) || (isAllied(b) && !a->temper)))
	return(1);
    return(((duoGame == COOPERATION) || (duoGame == ALLY)) && (a != NULL) && (b != NULL) && a->human && b->human);
}

/* before the first city is loaded */

void startDuo(void)
{
    duoGame = ((mode == PLAYMODE) && !challengeGame && !defendGame && !soloMode(specialGame)) ? players : ONEPLAYER;
    if ((facesFoe(gameMode) || touring()) && (mode == PLAYMODE))
	duoGame = arenaDuo();
    if ((specialGame == GAMERACE) && (duoGame != ONEPLAYER))
	duoGame = DUEL;
    winner = 0;
    keys = pad = 0;
    helpTime = twoHumans() ? HELPTIME : 0;
    if (duoGame == ONEPLAYER)
	return;

    second = resetMonsterParameters(second);
    second.human = 2;
}

/* a city is loaded: the second monster comes in it, beside the first one */

void placeSecond(void)
{
    struct targetInfo * t;
    struct tree * tree;
    float angle, x = 0, z = 0;
    int i, isFree = 0;

    if (duoGame == ONEPLAYER)
	return;

    if (arenaGame)
	{
	i = second.monsterScore;
	second = resetMonsterParameters(second);
	second.monsterScore = i;
	second.human = 2;
	second.headHorzRotate = 1800;
	isFree = 1;
	z = 2 * ARENAHALF;
	}

    /* it comes back if it was dead */
    if (second.monsterIsDead || (second.energyRemaining <= 0))
	{
	i = second.monsterScore;
	second = resetMonsterParameters(second);
	second.monsterScore = i;
	second.energyRemaining = MAXLIFE / 2;
	}

    for (i = 0; (i < 12) && !isFree; i++)
	{
	angle = PI / 2 + i * TWOPI / 12;
	x = 1.5 * sin(angle);
	z = 1.5 * cos(angle);
	isFree = 1;
	for (tree = treelist->next; tree != NULL; tree = tree->next)
	    if ((tree->treeshape != 33) && (hypot(tree->x - x, tree->z - z) < 0.8))
		isFree = 0;
	}
    if (!isFree && !arenaGame)
	{
	x = 1.5;
	z = 0;
	}

    t = (struct targetInfo *) calloc(1, sizeof(struct targetInfo));
    if (t == NULL)
	return;
    t->monster = second;
    t->net_clientFrom = COMPUTER_MONSTER;
    t->x = x;
    t->z = z;
    setMotion(&t->motion, x, 0, z);
    t->oldHorz = t->monster.headHorzRotate;
    t->oldVert = t->monster.headVertRotate;
    t->next = targets->next;
    targets->next = t;
}

/* instead of the autopilot; the turns do not cost energy */

void driveSecond(struct monsterInfo * m)
{
    int control = keys | pad;

    if (paused || m->monsterIsDead || (mode != PLAYMODE))
	return;

    if (control & KEY_LEFT)
	m->headHorzRotate += (int) (0.5 * m->xspeed);
    if (control & KEY_RIGHT)
	m->headHorzRotate -= (int) (0.5 * m->xspeed);
    if (control & (KEY_LEFT | KEY_RIGHT))
	m->monsterMoving = 1;
    if (control & KEY_UP)
	m->headVertRotate -= 15;
    if (control & KEY_DOWN)
	m->headVertRotate += 15;

    m->monsterGo = (control & KEY_FORW) != 0;
    m->monsterBack = !m->monsterGo && (control & KEY_BACK);
    m->beamOn = (control & KEY_FIRE) != 0;
}

/* it cannot flee as a player would do */

float allyWound(struct monsterInfo * m)
{
    return(((duoGame == ALLY) && (m->human == 2)) ? ALLYWOUND : 1);
}

/* the ally fights by itself, but it does not leave the player */

void driveAlly(struct targetInfo * t)
{
    struct monsterInfo * m = &t->monster;
    int heading = m->headHorzRotate, change;
    float d = hypot(t->x, t->z);

    if (paused || m->monsterIsDead || (mode != PLAYMODE))
	return;

    *m = autopilot(t->x, t->z, *m);
    /* it comes back until it is near enough */
    if (d > FOLLOWFAR)
	following = 1;
    else if (d < FOLLOWNEAR)
	following = 0;
    if (following)
	{
	m->headHorzRotate = heading;
	change = turnTowards(m, -t->x, -t->z);
	m->monsterBack = 0;
	m->monsterGo = (abs(change) < 300);
	/* what is in its way */
	m->beamOn = (abs(change) < 100) && (m->energyRemaining > TIRED) && ((mainCounter % 50) < 15);
	}
    if (m->energyRemaining < TIRED)
	m->beamOn = 0;
}

void duoPad(int bits)
{
    if (bits & ~pad & KEY_FIRE)
	clashPush(1);
    pad = bits;
}

/* in cooperation, nobody dies as long as the other one can help */

void lendEnergy(struct monsterInfo * poor, struct monsterInfo * rich)
{
    /* the ally helps, and asks for nothing */
    if ((duoGame == ALLY) && (poor != &Googelon))
	return;
    if (!friends(poor, rich) || (poor->energyRemaining > 0) || poor->monsterIsDead ||
	rich->monsterIsDead || (rich->energyRemaining < LENDENERGY))
	return;

    poor->energyRemaining = rich->energyRemaining = rich->energyRemaining / 2;
#ifdef SOUND
    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
}

static void endDuel(int who)
{
    winner = who;
    if (who == 1)
	{
	/* the first monster is still alive */
	victory = 1;
	mode = DEMOMODE;
	view = OMNISCIENTVIEW;
	Googelon.beamOn = 0;
	}
}

/* one step, after everything has moved */

void updateDuo(void)
{
    struct targetInfo * t = secondPlayer();
    float d, leash = (twoHumans() || (specialGame == GAMELAND)) ? LONGLEASH : LEASH;

    if (racing())
	leash = RACELEASH;

    if ((duoGame == ONEPLAYER) || victory)
	return;

    if (helpTime > 0)
	helpTime -= 1;

    if ((t != NULL) && !t->monster.monsterIsDead)
	resting = 0;
    else if ((duoGame == ALLY) && (mode == PLAYMODE) && !Googelon.monsterIsDead && (++resting > ALLYREST))
	{
	resting = 0;
	if (t == NULL)
	    placeSecond();
	else
	    {
	    t->monster = resetMonsterParameters(t->monster);
	    t->monster.energyRemaining = MAXLIFE / 2;
	    }
	}

    if (t != NULL)
	{
	d = hypot(t->x, t->z);
	if ((d > leash) && !arenaGame)
	    {
	    t->x *= leash / d;
	    t->z *= leash / d;
	    }

	/* only one score when they play together */
	if (duoGame != DUEL)
	    {
	    if (mode == PLAYMODE)
		Googelon.monsterScore += t->monster.monsterScore;
	    t->monster.monsterScore = 0;
	    }
	second = t->monster;
	}

    if ((duoGame == DUEL) && !arenaGame && !endsItself() && (winner == 0))
	{
	if (Googelon.monsterIsDead)
	    endDuel(2);
	else if (second.monsterIsDead && (second.timeDead > 30))
	    endDuel(1);
	}
}

/* the last city is destroyed: the best score wins the duel */

void endOfDuo(void)
{
    if ((duoGame == DUEL) && (winner == 0))
	winner = (second.monsterScore > Googelon.monsterScore) ? 2 : 1;
}

int secondScore(void)
{
    return(second.monsterScore);
}

int duoHelp(void)
{
    return((helpTime > 0) && (mode == PLAYMODE));
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* The keyboard is shared: the first player has the arrows and the  */
/* right hand side of the letters, the second one the left hand     */
/* side. Returns 0 if the key belongs to nobody, 1 if it was the    */
/* second player's, or the original key for the first one.          */

int duoKey(int key, int down)
{
    static const struct { int key, original; } first[] = {
	{13, 'x'}, {'i', 'a'}, {'k', 'z'}, {'l', 'f'}, {'j', 'g'}, {'o', 'c'}, {'u', 'v'}, {'y', 'e'}, {',', 'h'}, {';', 't'}, {':', 'y'}, {'.', 'y'}, {0, 0}};
    static const struct { int key, bit; } other[] = {
	{'t', KEY_FORW}, {'g', KEY_BACK}, {'f', KEY_LEFT}, {'h', KEY_RIGHT},
	{'e', KEY_UP}, {'d', KEY_DOWN}, {'x', KEY_FIRE}, {0, 0}};
    int i;

    if (!twoHumans() || (mode != PLAYMODE))
	return(0);

    key = tolower(key);

    for (i = 0; first[i].key != 0; i++)
	if (first[i].key == key)
	    return(first[i].original);

    for (i = 0; other[i].key != 0; i++)
	if (other[i].key == key)
	    {
	    if (down)
		{
		keys |= other[i].bit;
		if (other[i].bit == KEY_FIRE)
		    clashPush(1);
		}
	    else
		keys &= ~other[i].bit;
	    return(1);
	    }

    if (key == 'v')
	{
	if (down && !paused)
	    startDodge(1, turningNow(keys | pad));
	return(1);
	}
    if (key == 'a')
	{
	if (down && !paused)
	    flyKey(1);
	return(1);
	}
    if (key == 'z')
	{
	if (down && !paused)
	    missileKey(1);
	return(1);
	}
    if (key == 'b')
	{
	if (down && !paused)
	    startSecondSpecial();
	return(1);
	}
    if (key == 'c')
	{
	if (down && !paused)
	    startStrike(1);
	return(1);
	}
    return(0);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* called after the rotations of the view from above: the middle of the */
/* screen is between the two monsters, and farther when they are apart   */

float duoDistance(void)
{
    struct targetInfo * t = secondPlayer();

    return(((t == NULL) || !twoHumans() || splitScreen()) ? 0 : 0.6 * hypot(t->x, t->z));
}

void centerDuo(void)
{
    struct targetInfo * t = secondPlayer();

    if (splitScreen())
	glTranslatef(-eyeX, 0, -eyeZ);
    else if ((t != NULL) && twoHumans())
	glTranslatef(-t->x / 2, 0, -t->z / 2);
}

static void drawMark(float x, float z, float height, float r, float g, float b)
{
    int i;

    glPushMatrix();
    glTranslatef(x, height + 0.35 + 0.05 * sin(mainCounter * 0.2), z);
    glRotatef(mainCounter * 5, 0, 1, 0);
    glBegin(GL_TRIANGLES);
    for (i = 0; i < 4; i++)
	{
	glColor3f(r * (1 - i * 0.12), g * (1 - i * 0.12), b * (1 - i * 0.12));
	glVertex3f(0, -0.2, 0);
	glVertex3f(0.12 * cos(i * PI / 2), 0.06, 0.12 * sin(i * PI / 2));
	glVertex3f(0.12 * cos((i + 1) * PI / 2), 0.06, 0.12 * sin((i + 1) * PI / 2));
	}
    glEnd();
    glPopMatrix();
}

/* a mark over each player: yellow for the first one, blue for the second */

void drawMarks(void)
{
    struct targetInfo * t = secondPlayer(), * rival;
    float color[3];

    if (mode != PLAYMODE)
	return;
    if (duoGame == ONEPLAYER)
	{
	glPushAttrib(GL_ENABLE_BIT);
	glDisable(GL_CULL_FACE);
	for (rival = targets->next; rival != NULL; rival = rival->next)
	    if (temperColor(&rival->monster, color))
		drawMark(rival->x, rival->z, rival->monster.height, color[0], color[1], color[2]);
	glPopAttrib();
	return;
	}

    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    if ((view != MONSTERVIEW) && !Googelon.monsterIsDead)
	drawMark(0, 0, Googelon.height, 1, 0.9, 0.1);
    if ((t != NULL) && !t->monster.monsterIsDead)
	drawMark(t->x, t->z, t->monster.height, 0.2, 0.7, 1);
    glPopAttrib();
}
