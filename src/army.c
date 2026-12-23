/*
 * army.c
 * the army learns: it sends less of what the player destroys easily, and
 * more of what suits its monster and its way of fighting
 */

#include "game.h"
#include "language.h"

#define LOSSWEIGHT  0.12    /* each lost vehicle makes its type rarer */
#define FORGETTIME  500	    /* steps after which half of the losses is forgotten */
#define THINKTIME   750	    /* steps between two changes of tactics */
#define NEWSTIME    75	    /* steps of an announcement */
#define NUMTYPES    9	    /* TANK to FIGHTER */

/* usual share of each type, in the order of their numbers, and the age of */
/* the army from which it comes, see addNewTank()                          */

static const struct
    {
    float share;
    int age, name;
    } types[NUMTYPES] = {
	{30, 0,	   TEXT_tank},	{25, 750,  TEXT_maser},	  {17, 0,    TEXT_helo},
	{3,  1250, TEXT_mechag},{5,  2000, TEXT_hunter},  {2,  3000, TEXT_hero},
	{5,  1000, TEXT_bomber},{15, 0,	   TEXT_launcher}, {5, 750,  TEXT_fighter}};

static float losses[NUMTYPES];
static float walking, striking;	    /* habits of the player, from 0 to 1 */
static int favorite = -1;	    /* the type of the last announcement */
static int thinkTime;
static const char * news;
static int newsTime;

void resetArmy(void)
{
    memset(losses, 0, sizeof(losses));
    walking = 0.5;
    striking = 0;
    favorite = -1;
    thinkTime = THINKTIME;
    newsTime = 0;
}

/* a few words in the middle of the screen */

void announce(const char * text)
{
    news = text;
    newsTime = NEWSTIME;
}

const char * currentNews(void)
{
    return((newsTime > 0) ? news : NULL);
}

void noteLoss(int type)
{
    if ((mode == PLAYMODE) && (type >= 0) && (type < NUMTYPES))
	{
	losses[type] += 1;
	generalLoses();
	storyLoss();
	}
}

void noteStrike(void)
{
    striking += 0.15;
    if (striking > 1)
	striking = 1;
}

/* how much the army wants this type against this player; 1 = as usual */

static float interest(int type)
{
    float w = 1 / (1 + LOSSWEIGHT * losses[type]);
    int aircraft = (type == HELO) || (type == FIGHTER) || (type == AIRPLANE);

    /* the shells of the tanks seldom touch what flies */
    if ((Googelon.monster == FLUTTER) || (Googelon.monster == HYDRAX) || isFlying(&Googelon))
	w *= (type == TANK) ? 0.5 : ((type == HELO) || (type == FIGHTER)) ? 1.8 : 1;

    /* bombs and rockets on who does not move, fast vehicles on who runs */
    if (walking < 0.3)
	w *= ((type == AIRPLANE) || (type == LAUNCHER)) ? 1.8 : 1;
    else if (walking > 0.7)
	w *= ((type == HELO) || (type == MASERTANK)) ? 1.4 : 1;

    /* out of reach of who strikes with its body */
    if (striking > 0.5)
	w *= aircraft ? 1.6 : (type == TANK) ? 0.6 : 1;
    return(w);
}

/* what to send; the big ones stay as rare as before */

int chooseVehicle(int age)
{
    float weights[NUMTYPES], total = 0, draw;
    int i;

    for (i = 0; i < NUMTYPES; i++)
	{
	weights[i] = (types[i].age <= age) ? types[i].share * tacticShare(i) * scenarioSends(i) * airShare(i) : 0;
	if ((i != MECHAG) && (i != HERO) && (i != CHH))
	    weights[i] *= interest(i);
	total += weights[i];
	}

    if (total <= 0)
	return(scenarioSends(TANK) ? TANK : HELO);
    draw = total * (rand() % 10000) / 10000.0;
    for (i = 0; i < NUMTYPES; i++)
	{
	draw -= weights[i];
	if ((draw < 0) && (weights[i] > 0))
	    return(i);
	}
    return(TANK);
}

/* one step */

void updateArmy(void)
{
    static char line[60];
    float best = 1.3;
    int i, chosen = -1, age = armyAge();

    if (newsTime > 0)
	newsTime -= 1;
    if ((mode != PLAYMODE) || Googelon.monsterIsDead)
	return;

    walking += ((Googelon.monsterGo || Googelon.monsterBack) - walking) * 0.004;
    striking *= 0.998;
    for (i = 0; i < NUMTYPES; i++)
	losses[i] *= 1 - 0.693 / FORGETTIME;

    if (--thinkTime > 0)
	return;
    thinkTime = THINKTIME;

    for (i = 0; i < NUMTYPES; i++)
	if ((types[i].age <= age) && (i != MECHAG) && (i != HERO) && (i != CHH) && (interest(i) > best))
	    {
	    best = interest(i);
	    chosen = i;
	    }
    if ((chosen >= 0) && (chosen != favorite))
	{
	snprintf(line, sizeof(line), "%s %s", T(armysends), texts[types[chosen].name][language]);
	announce(line);
	}
    favorite = chosen;
}

/* for the tests */

float vehicleInterest(int type)
{
    return(interest(type));
}
