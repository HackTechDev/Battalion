/*
 * train.c
 * one of the modes of modes.c, the training room: targets which come back,
 * the damage of each blow above them, and a list of moves to master
 */

#include "game.h"
#include "language.h"

extern GLuint strokeBase;

#define NUMDRILLS   6
#define NUMTARGETS  10
#define NUMMARKS    20
#define MARKTIME    40	    /* steps */
#define BACKTIME    75	    /* before a target comes back */
#define WINDOWTIME  125	    /* steps of the measure of the damage: five seconds */
#define DUMMYLIFE   400	    /* the big robot, on which the damage is measured */
#define BESTDAMAGE  58	    /* the record, after the times of the cities */
#define REFILLTIME  75
#define BUILDINGS   100	    /* what follows is a shape */

/* around the middle of the room */
static const struct { float x, z; int what; } places[NUMTARGETS] = {
    {0, 2.6, MECHAG}, {-3, 3, TANK}, {3, 3, MASERTANK}, {-4.5, 0, LAUNCHER}, {4.5, 0, HELO},
    {-2.2, -3.5, BUILDINGS}, {2.2, -3.5, BUILDINGS + 1}, {0, -5, BUILDINGS + 5}, {-6.5, 5, TANK}, {6.5, 5, TANK}};

static struct { struct tank * tank; struct tree * tree; int left, wait; } goals[NUMTARGETS];
static struct { float x, y, z; int amount, age; } marks[NUMMARKS];
static int refill;	    /* steps since the special attack */
static int nextMark, window[WINDOWTIME], now, best, record;
static int drills[NUMDRILLS], over, blows;
static const int wanted[NUMDRILLS] = {3, 1, 1, 1, 2, 3};

int training(void)
{
    return((specialGame == GAMETRAINING) && (mode == PLAYMODE));
}

/* instead of the files of a city */

void buildTraining(void)
{
    roadSystem = (struct road *) calloc(1, sizeof(struct road));
    if (roadSystem != NULL)
	roadSystem[0].type = NULLROAD;
}

static struct tank * placeTank(int type, float x, float z)
{
    struct tank * before = tanklist->next, * t;

    addNewTank(targets, x, z, type, tanklist, treelist, mainCounter, firingDelay, &Googelon);
    t = tanklist->next;
    if (t == before)
	return(NULL);
    t->x = x;
    t->z = z;
    if (type == MECHAG)
	t->damage = DUMMYLIFE;
    return(t);
}

static void placeGoal(int i)
{
    float x = places[i].x + globalxshift, z = places[i].z + globalzshift;
    int before = buildingsToDestroy;

    goals[i].tank = NULL;
    goals[i].tree = NULL;
    if (places[i].what >= BUILDINGS)
	{
	addScenery(x, z, 1, places[i].what - BUILDINGS);
	buildingsToDestroy = before;
	goals[i].tree = treelist->next;
	goals[i].left = 0;
	return;
	}
    goals[i].tank = placeTank(places[i].what, x, z);
    if (goals[i].tank != NULL)
	goals[i].left = goals[i].tank->damage;
}

/* the city is loaded */

void planTraining(void)
{
    int i;

    memset(marks, 0, sizeof(marks));
    memset(window, 0, sizeof(window));
    memset(drills, 0, sizeof(drills));
    nextMark = now = best = record = over = blows = 0;
    refill = REFILLTIME;
    if (!training())
	return;
    for (i = 0; i < NUMTARGETS; i++)
	placeGoal(i);
    /* the room never ends */
    buildingsToDestroy = 1;
}

static void mark(float x, float y, float z, int amount)
{
    if (amount <= 0)
	return;
    marks[nextMark].x = x - globalxshift;
    marks[nextMark].y = y;
    marks[nextMark].z = z - globalzshift;
    marks[nextMark].amount = amount;
    marks[nextMark].age = MARKTIME;
    nextMark = (nextMark + 1) % NUMMARKS;
    window[now] += amount;
}

/* a move of the list has just been made */

void noteDrill(int which)
{
    int i, left = 0;

    if (!training() || over)
	return;
    if (drills[which] < wanted[which])
	{
	drills[which] += 1;
	if (drills[which] == wanted[which])
	    {
	    announce(texts[TEXT_drill0 + which][language]);
#ifdef SOUND
	    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
	    }
	}
    for (i = 0; i < NUMDRILLS; i++)
	left += drills[i] < wanted[i];
    if (left)
	return;
    over = 1;
    announce(T(drillsdone));
}

int drillsMade(void)
{
    int i, n = 0;

    for (i = 0; i < NUMDRILLS; i++)
	n += drills[i] >= wanted[i];
    return(n);
}

int trainingDamage(void)
{
    int i, sum = 0;

    for (i = 0; i < WINDOWTIME; i++)
	sum += window[i];
    return(sum);
}

int trainingBest(void)
{
    return((best > bestTime(BESTDAMAGE)) ? best : bestTime(BESTDAMAGE));
}

/* the player leaves, or starts something else */

static void keepRecord(int damage)
{
    if (damage <= best)
	return;
    best = damage;
    if (replaying() || modGame || (best <= bestTime(BESTDAMAGE)))
	return;
    record = 1;
}

static void lookAtTank(int i)
{
    struct tank * t;
    float x = places[i].x + globalxshift, z = places[i].z + globalzshift;
    int left;

    for (t = tanklist->next; (t != NULL) && (t != goals[i].tank); t = t->next)
	;
    if (t == NULL)
	{
	/* destroyed, or in the hands of the monster */
	if (goals[i].tank != NULL)
	    mark(x, PLANEY + 1, z, goals[i].left);
	goals[i].tank = NULL;
	return;
	}
    left = (t->damage < 0) ? 0 : t->damage;
    mark(t->x, t->y + 1 + ((t->type == MECHAG) ? 0.8 : 0), t->z, goals[i].left - left);
    goals[i].left = left;
    if (t->damage <= 0)
	{
	goals[i].tank = NULL;
	return;
	}
    if (t->type == MECHAG)
	goals[i].left = t->damage = DUMMYLIFE;
    /* it neither moves nor fires */
    t->dazed = 5;
    t->x = x;
    t->z = z;
}

static void lookAtTree(int i)
{
    struct tree * t;
    int whole = buildingStrength(places[i].what - BUILDINGS), wounds;

    for (t = treelist->next; (t != NULL) && (t != goals[i].tree); t = t->next)
	;
    if (t != NULL)
	whole += floorsStrength(t);
    wounds = ((t == NULL) || !t->intact) ? whole : t->wounds;
    mark(places[i].x + globalxshift, PLANEY + 1.6, places[i].z + globalzshift, wounds - goals[i].left);
    goals[i].left = wounds;
    if ((t == NULL) || !t->intact)
	goals[i].tree = NULL;
}

/* one step, after everything has moved */

void updateTraining(void)
{
    int i;

    if (!training())
	return;
    now = (now + 1) % WINDOWTIME;
    window[now] = 0;
    for (i = 0; i < NUMTARGETS; i++)
	{
	if (goals[i].tank != NULL)
	    lookAtTank(i);
	else if (goals[i].tree != NULL)
	    lookAtTree(i);
	else if (++goals[i].wait > BACKTIME)
	    {
	    /* not on the monster */
	    if (hypot(places[i].x + globalxshift, places[i].z + globalzshift) < 1.2)
		continue;
	    goals[i].wait = 0;
	    placeGoal(i);
	    }
	}
    for (i = 0; i < NUMMARKS; i++)
	if (marks[i].age > 0)
	    marks[i].age -= 1;
    keepRecord(trainingDamage());
    if (record && (mainCounter % 250 == 0))
	{
	writeTime(BESTDAMAGE, best);
	record = 0;
	}

    while (blows < signaturesMade())
	{
	blows += 1;
	noteDrill(DRILLBLOW);
	}
    if (comboFactor() >= 2)
	noteDrill(DRILLCOMBO);

    Googelon.energyRemaining = maxEnergy();
    refill = (powerGauge() < 1) ? refill + 1 : 0;
    if (refill > REFILLTIME)
	givePower();
    buildingsToDestroy = 1;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing                                                          */

static void number(float x, float y, float z, float size, int value)
{
    char line[20];

    snprintf(line, sizeof(line), "%d", value);
    glPushMatrix();
	glTranslatef(x, y, z);
	/* towards the camera */
	glRotatef(-0.1 * yrot, 0, 1, 0);
	glRotatef(-0.1 * xrot, 1, 0, 0);
	glScalef(size, size, 1);
	glTranslatef(-0.135 * strlen(line), 0, 0);
	DrawStr(strokeBase, line);
    glPopMatrix();
}

void drawTraining(float still)
{
    float x = globalxshift + scrollX, z = globalzshift + scrollZ, r, a, age;
    int i;

    if (!training())
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    glShadeModel(GL_FLAT);
    /* the distances from the monster */
    glLineWidth(1.5);
    for (r = 2; r < 9; r += 2)
	{
	glColor3f(0.8, 0.8, 0.6);
	glBegin(GL_LINE_LOOP);
	for (i = 0; i < 48; i++)
	    glVertex3f(r * sin(i * TWOPI / 48), PLANEY + 0.02, r * cos(i * TWOPI / 48));
	glEnd();
	a = (0.1 * yrot - 135) * DEG_TO_RAD;
	number(-r * sin(a), PLANEY + 0.1, r * cos(a), 0.8, r);
	}
    glLineWidth(3.01);
    glDisable(GL_DEPTH_TEST);
    for (i = 0; i < NUMMARKS; i++)
	{
	if (marks[i].age == 0)
	    continue;
	age = MARKTIME - marks[i].age + still;
	glColor3f(1, (marks[i].amount > 4) ? 0.35 : 0.9, 0.1);
	number(marks[i].x + x, marks[i].y + 0.025 * age, marks[i].z + z, (marks[i].amount > 4) ? 2.2 : 1.6, marks[i].amount);
	}
    glPopAttrib();
}

void showTraining(void)
{
    static const int keysOf[3] = {TEXT_movestrike, TEXT_movegrab, TEXT_movefire};
    char line[80];
    int i, done = signatureProgress();
    float x = -6.5;

    if (!training() || onHold())
	return;
    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    showPanel(-6.7, -1.2, -1.9, 2.6, lod);
    glColor3f(1, 0.9, 0.1);
    snprintf(line, sizeof(line), "%s: %d (%d)", T(damagetitle), trainingDamage(), trainingBest());
    showSmall(-6.5, 2.1, line);
    for (i = 0; i < NUMDRILLS; i++)
	{
	if (drills[i] >= wanted[i])
	    glColor3f(0.4, 1, 0.5);
	else
	    glColor3f(1, 1, 1);
	snprintf(line, sizeof(line), "%s %d/%d", texts[TEXT_drill0 + i][language], drills[i], wanted[i]);
	showSmall(-6.5, 1.5 - 0.42 * i, line);
	}
    /* the sequence of the monster, whose keys are lit one after the other */
    for (i = 0; i < 3; i++)
	{
	if (i < done)
	    glColor3f(1, 0.9, 0.1);
	else
	    glColor3f(0.6, 0.9, 1);
	snprintf(line, sizeof(line), "%s", texts[keysOf[signatureMove(i)]][language]);
	showSmall(x, -1.4, line);
	x += 0.19 * (strlen(line) + 1.5);
	}
    glColor3f(1, 1, 1);
    glPopAttrib();
}
