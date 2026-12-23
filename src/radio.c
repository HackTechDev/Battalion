/*
 * radio.c
 * somebody tells on the radio what the monster does, while it does it; the
 * general of the army speaks there too, see general.c
 *
 * Only a line of text and a short noise: nothing of the game depends on it.
 */

#include "game.h"
#include "language.h"

#define SPEAKTIME   110	    /* steps during which the line stays */
#define RESTTIME    200	    /* before the commentator speaks again */
#define LINEWIDTH   44	    /* letters */
#define QUIETTIME   600	    /* nothing has been destroyed for so long */

/* same order as the texts radio_, two for each; the first ones are the most */
/* important when several things happen together                              */
enum moment { BOSSCOMES, BOSSFALLS, NEARDEATH, DARKNESS, TRAINHIT, BIGFIRE, TALLFALLS, MANYSTARS, BIGCOMBO, COWEATEN,
	      FEWLEFT, HALFWAY, FIRSTONE, NOTHINGNEW, NUMMOMENTS };

static const char * words;
static int speaker, speakTime, restTime, quiet;
static int turnOf[NUMMOMENTS];	    /* the variant said the last time */
static int saidOnce;		    /* bits: what is said once per city */
static int spoken;

/* what it was at the last step */
static struct { int boss, dark, trains, fires, topples, stars, combo, cows, left, weak; } was;
static int total;

/* who: 0 = the commentator, 1 = the general, who can interrupt */

void sayRadio(const char * text, int who)
{
    if (!who && (speakTime > 0))
	return;
    words = text;
    speaker = who;
    speakTime = SPEAKTIME;
    restTime = RESTTIME;
    spoken += 1;
#ifdef SOUND
    doSoundAt(getFreeSource(), RADIOSOUND, AL_FALSE, 0, 0, 0);
#endif
}

int radioCount(void)
{
    return(spoken);
}

static int bossHere(void)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (t->strength > 0)
	    return(1);
    return(0);
}

static void look(void)
{
    was.boss = bossHere();
    was.dark = darkDistricts();
    was.trains = cityStat(STATTRAINS);
    was.fires = blazeCount();
    was.topples = toppleCount();
    was.stars = alertLevel();
    was.combo = comboFactor();
    was.cows = cowsEaten();
    was.left = buildingsToDestroy;
    was.weak = Googelon.energyRemaining < 20;
}

/* a city begins */

void resetRadio(void)
{
    speakTime = quiet = saidOnce = 0;
    restTime = RESTTIME / 2;
    total = buildingsToDestroy;
    look();
}

/* has it just happened? */

static int happens(int moment)
{
    switch (moment)
	{
	case BOSSCOMES:	return(!was.boss && bossHere());
	case BOSSFALLS:	return(was.boss && !bossHere() && !Googelon.monsterIsDead);
	case NEARDEATH:	return(!was.weak && (Googelon.energyRemaining < 20) && (Googelon.energyRemaining > 0));
	case DARKNESS:	return(darkDistricts() > was.dark);
	case TRAINHIT:	return(cityStat(STATTRAINS) > was.trains);
	case BIGFIRE:	return((was.fires < 4) && (blazeCount() >= 4));
	case TALLFALLS:	return(toppleCount() > was.topples);
	case MANYSTARS:	return((was.stars < 4) && (alertLevel() >= 4));
	case BIGCOMBO:	return((was.combo < 4) && (comboFactor() >= 4));
	case COWEATEN:	return(cowsEaten() > was.cows);
	case FEWLEFT:	return((was.left > 5) && (buildingsToDestroy <= 5) && (buildingsToDestroy > 0));
	case HALFWAY:	return((was.left > total / 2) && (buildingsToDestroy <= total / 2) && (total > 10));
	case FIRSTONE:	return(buildingsToDestroy < was.left);
	case NOTHINGNEW: return(quiet == QUIETTIME);
	}
    return(0);
}

/* one step */

void updateRadio(void)
{
    int i;

    if ((mode != PLAYMODE) || defendGame || arenaGame || challengeGame)
	return;
    if (speakTime > 0)
	speakTime -= 1;
    if (restTime > 0)
	restTime -= 1;
    quiet = (buildingsToDestroy < was.left) ? 0 : quiet + 1;

    for (i = 0; i < NUMMOMENTS; i++)
	if (happens(i) && ((i <= BOSSFALLS) || (restTime == 0)) && !((saidOnce >> i) & 1))
	    {
	    /* this cannot wait */
	    if (i <= BOSSFALLS)
		speakTime = 0;
	    sayRadio(texts[TEXT_radio_1 + 2 * i + turnOf[i]][language], 0);
	    turnOf[i] = !turnOf[i];
	    if ((i == TALLFALLS) || (i == BIGCOMBO) || (i == COWEATEN) || (i == TRAINHIT) || (i == NEARDEATH) || (i == FIRSTONE))
		saidOnce |= 1 << i;
	    break;
	    }
    look();
}

/* at the bottom of the screen, with a small antenna */

void showRadio(void)
{
    float x = -6.35, y = -4.62;
    char line[160];
    int i;

    if ((speakTime == 0) || (words == NULL) || replaying())
	return;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_DEPTH_TEST);
    if (speaker)
	glColor3f(1, 0.45, 0.35);
    else
	glColor3f(0.75, 0.95, 1);
    glBegin(GL_LINES);
	glVertex2f(x, y - 0.1);
	glVertex2f(x, y + 0.2);
	for (i = 0; i < 1 + mainCounter / 6 % 3; i++)
	    {
	    glVertex2f(x + 0.08 + 0.07 * i, y + 0.08);
	    glVertex2f(x + 0.08 + 0.07 * i, y + 0.3);
	    glVertex2f(x - 0.08 - 0.07 * i, y + 0.08);
	    glVertex2f(x - 0.08 - 0.07 * i, y + 0.3);
	    }
    glEnd();
    /* on two lines, or it would go under the mini-map */
    snprintf(line, sizeof(line), "%s", words);
    for (i = strlen(line); (i > 0) && ((i > LINEWIDTH) || (line[i] != ' ')); i--)
	;
    if ((strlen(line) > LINEWIDTH) && (i > 0))
	{
	line[i] = '\0';
	showSmall(x + 0.4, y + 0.36, line);
	showSmall(x + 0.4, y, line + i + 1);
	}
    else
	showSmall(x + 0.4, y, line);
    glPopAttrib();
}
