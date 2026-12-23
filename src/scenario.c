/*
 * scenario.c
 * what the author of a city has chosen in the editor: the objective, the
 * time and the army. They are the last line of the file of the city
 */

#include "game.h"
#include "language.h"

#define PREYS	    25	    /* vehicles to destroy */
#define USUALTIME   3	    /* minutes to hold when none is chosen */

/* The numbers are those of the file: new ones at the end, with their text */

enum goal { GOALRAZE, GOALHOLD, GOALHUNT, GOALDEFENSES, NUMGOALS };
enum reinforcements { ARMYUSUAL, ARMYNONE, ARMYFEW, ARMYMANY, ARMYSKY, ARMYGROUND, NUMARMIES };

static const int minutes[] = {0, 1, 2, 3, 5, 8};

#define NUMMINUTES ((int) (sizeof(minutes) / sizeof(minutes[0])))

static int choice[NUMSCENARIO];
static int spent, killed, defended;

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the choices, and the file                                        */

static const int limits[NUMSCENARIO] = {NUMGOALS, NUMMINUTES, NUMARMIES};

void clearScenario(void)
{
    memset(choice, 0, sizeof(choice));
}

int hasScenario(void)
{
    int i, n = 0;

    for (i = 0; i < NUMSCENARIO; i++)
	n += choice[i];
    return(n > 0);
}

void changeScenario(int which)
{
    choice[which] = (choice[which] + 1) % limits[which];
}

/* it may come from anybody */

void readScenario(const char * line)
{
    int found[NUMSCENARIO], i;

    clearScenario();
    if (sscanf(line, "@%d %d %d", &found[0], &found[1], &found[2]) != NUMSCENARIO)
	return;
    for (i = 0; i < NUMSCENARIO; i++)
	if ((found[i] >= 0) && (found[i] < limits[i]))
	    choice[i] = found[i];
}

void writeScenario(FILE * f)
{
    fprintf(f, "@%d %d %d\n", choice[0], choice[1], choice[2]);
}

/* what the editor shows */

char * scenarioText(int which)
{
    static char line[80];

    if (which == SCENARIOGOAL)
	snprintf(line, sizeof(line), "O-%s: %s", T(goal), texts[TEXT_goal_raze + choice[which]][language]);
    else if (which == SCENARIOARMY)
	snprintf(line, sizeof(line), "A-%s: %s", T(army), texts[TEXT_army_usual + choice[which]][language]);
    else if (choice[which] == 0)
	snprintf(line, sizeof(line), "D-%s: %s", T(duration), (choice[SCENARIOGOAL] == GOALHOLD) ? "3 min" : T(nolimit));
    else
	snprintf(line, sizeof(line), "D-%s: %d min", T(duration), minutes[choice[which]]);
    return(line);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the game; a duel keeps its own rules                             */

static int playing(void)
{
    return(ownGame && !editing && (mode == PLAYMODE) && (duoGame != DUEL));
}

static int countDefenses(void)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	n += (t->type == 1) && t->intact &&
	    ((t->treeshape == TURRETSHAPE) || (t->treeshape == GENERATORSHAPE) || (t->treeshape == POWERSHAPE));
    return(n);
}

/* once the city is built */

void startScenario(void)
{
    spent = killed = 0;
    defended = countDefenses();
}

/* an objective which nobody could reach becomes the usual one */

static int goalNow(void)
{
    if (!playing() ||
	((choice[SCENARIOGOAL] == GOALHUNT) && (choice[SCENARIOARMY] == ARMYNONE)) ||
	((choice[SCENARIOGOAL] == GOALDEFENSES) && (defended == 0)))
	return(GOALRAZE);
    return(choice[SCENARIOGOAL]);
}

/* in steps, 0 = as long as the player wants */

static int limit(void)
{
    int n = playing() ? minutes[choice[SCENARIOTIME]] : 0;

    if ((n == 0) && (goalNow() == GOALHOLD))
	n = USUALTIME;
    return(n * 60 * 1000 / STEPTIME);
}

int scenarioTime(void)
{
    return(((limit() > 0) && (spent < limit())) ? (limit() - spent) * STEPTIME / 1000 + 1 : 0);
}

int otherGoal(void)
{
    return(goalNow() != GOALRAZE);
}

int goalReached(void)
{
    switch (goalNow())
	{
	case GOALHOLD:	    return(spent >= limit());
	case GOALHUNT:	    return(killed >= PREYS);
	case GOALDEFENSES:  return(countDefenses() == 0);
	}
    return(0);
}

void scenarioKill(void)
{
    killed += 1;
}

/* one step */

void updateScenario(void)
{
    if (!playing() || (levelStartCount > 0) || (levelEndCount > 0) || victory ||
	Googelon.monsterIsDead || (Googelon.energyRemaining <= 0))
	return;
    if (spent <= limit())
	spent += 1;
    /* too late; the boss does not count */
    if ((limit() > 0) && (spent > limit()) && !goalReached() && (otherGoal() || (buildingsToDestroy > 0)))
	Googelon.energyRemaining = 0;
}

/* shown at the beginning of the city, or NULL */

char * scenarioRule(void)
{
    static char line[80];

    if (!playing() || !hasScenario())
	return(NULL);
    snprintf(line, sizeof(line), "%s", texts[TEXT_goalrule_raze + goalNow()][language]);
    return(line);
}

/* how far the player is, or NULL */

char * scenarioScore(void)
{
    static char line[40];

    if (goalNow() == GOALHUNT)
	snprintf(line, sizeof(line), "%d/%d", (killed < PREYS) ? killed : PREYS, PREYS);
    else if (goalNow() == GOALDEFENSES)
	snprintf(line, sizeof(line), "%d/%d", defended - countDefenses(), defended);
    else
	return(NULL);
    return(line);
}

/* the reinforcements                                               */

int scenarioPeace(void)
{
    return(playing() && (choice[SCENARIOARMY] == ARMYNONE));
}

/* multiplies the time between two arrivals */

float scenarioArrival(void)
{
    if (!playing())
	return(1);
    return((choice[SCENARIOARMY] == ARMYFEW) ? 2 : (choice[SCENARIOARMY] == ARMYMANY) ? 0.5 : 1);
}

/* the share of a type of vehicle, 0 to 1 */

int scenarioSends(int type)
{
    int flies = (type == HELO) || (type == FIGHTER) || (type == AIRPLANE);

    if (!playing())
	return(1);
    return((choice[SCENARIOARMY] == ARMYSKY) ? flies : (choice[SCENARIOARMY] == ARMYGROUND) ? !flies : 1);
}
