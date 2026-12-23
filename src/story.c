/*
 * story.c
 * one of the modes of modes.c, the story: ten chapters, each with its city
 * and its goal, told by Mira, who understands the monster, and by the general
 * who hunts it. The choice of the last chapter gives one of the two endings
 */

#include "game.h"
#include "language.h"

enum goal { RAZE, HUNT, SURVIVE, BEATBOSS, BEATYARD, BEATCHIEF };
enum { NOPAGE, INTRO, CHOICE, ENDING };

#define FOLLOW	    (NUMCHAPTERS - 1)	/* the last chapter, with Mira or against everybody */
#define REVENGE	    NUMCHAPTERS
#define RADIOTIME   150	    /* steps before somebody speaks */
#define CALLWAIT    100	    /* before the one who must be beaten comes */
#define AFTERGOAL   60
#define LINELENGTH  50

static const struct { int city, goal, amount, seconds; } chapters[NUMCHAPTERS + 1] = {
    {0, RAZE, 10, 0}, {1, HUNT, 8, 0}, {2, SURVIVE, 60, 0}, {3, BEATBOSS, 0, 0}, {4, BEATYARD, 0, 0},
    {5, RAZE, 25, 120}, {6, HUNT, 20, 0}, {7, BEATCHIEF, 0, 0}, {8, SURVIVE, 90, 0},
    {9, BEATBOSS, 0, 0}, {12, RAZE, 60, 0}};

int storyStart, storyReached, storyEnds;    /* settings: chapter of the menu, the last one known, one bit for each ending */

static int chapter, page, steps, done, atFirst, hunted, called, ended;
int pageLine;		    /* the selected answer */

int storyOn(void)
{
    return((specialGame == GAMESTORY) && (mode == PLAYMODE));
}

/* before the first city is loaded; its number */

static int cityOf(int which)
{
    return((chapters[which].city < maxLevels) ? chapters[which].city : maxLevels - 1);
}

int startStory(void)
{
    if (storyStart > storyReached)
	storyStart = storyReached;
    if (storyStart > FOLLOW)
	storyStart = FOLLOW;
    chapter = storyStart;
    ended = 0;
    page = (chapter == FOLLOW) ? CHOICE : INTRO;
    pageLine = 0;
    return(cityOf(chapter));
}

/* the city is loaded */

void planStory(void)
{
    steps = done = hunted = called = 0;
    atFirst = buildingsToDestroy;
}

int storyChapter(void)
{
    return(chapter);
}

int storyWaits(void)
{
    return(storyOn() && (page != NOPAGE));
}

int storyChooses(void)
{
    return(storyWaits() && (page == CHOICE));
}

/* one vehicle less, see noteLoss() */

void storyLoss(void)
{
    hunted += 1;
}

/* the army is everywhere in this chapter */

int storySiege(void)
{
    return(storyOn() && (chapter == 8));
}

/* how much of the goal is done */

static int progress(void)
{
    switch (chapters[chapter].goal)
	{
	case RAZE:	return(atFirst - buildingsToDestroy);
	case HUNT:	return(hunted);
	case SURVIVE:	return(steps * STEPTIME / 1000);
	}
    return(0);
}

static int reached(void)
{
    switch (chapters[chapter].goal)
	{
	case RAZE:	return((progress() >= chapters[chapter].amount) || (buildingsToDestroy <= 0));
	case BEATBOSS:	return(called && (bossHealth() < 0));
	case BEATYARD:	return(robotWork() < 0);
	case BEATCHIEF:	return(called && chiefBeaten());
	}
    return(progress() >= chapters[chapter].amount);
}

static void loadChapter(void)
{
    currentLevel = cityOf(chapter);
    keycontrol = 0;
    loadLevel(currentLevel);
    page = INTRO;
}

/* the player has read the page; which: the answer to the choice */

void storyAnswer(int which)
{
    if (page == CHOICE)
	{
	chapter = which ? REVENGE : FOLLOW;
	loadChapter();
	return;
	}
    if (page == ENDING)
	{
	ended = 1 + (chapter == REVENGE);
	winMode();
	}
    page = NOPAGE;
}

static void nextChapter(void)
{
    if (chapter >= FOLLOW)
	{
	page = ENDING;
	if (!replaying())
	    {
	    storyEnds |= 1 << (chapter == REVENGE);
	    saveSettings();
	    }
	return;
	}
    chapter += 1;
    if (!replaying() && (chapter > storyReached))
	{
	storyReached = storyStart = chapter;
	saveSettings();
	}
    giveCityEnergy();
    earnUpgrade();
    pageLine = 0;
    if (chapter == FOLLOW)
	page = CHOICE;
    else
	loadChapter();
}

/* one step */

void updateStory(void)
{
    if (!storyOn() || page || Googelon.monsterIsDead)
	return;
    steps += 1;
    if (steps == RADIOTIME)
	sayRadio(texts[TEXT_storyradio0 + chapter][language], chapter % 2);
    if (!called && (steps >= CALLWAIT))
	{
	if (chapters[chapter].goal == BEATBOSS)
	    called = callBoss();
	else if (chapters[chapter].goal == BEATCHIEF)
	    {
	    callChief();
	    called = !noneOf(COMMANDER);
	    }
	}
    if (done || reached())
	{
	if (!done)
	    announce(T(chapterdone));
	if (++done > AFTERGOAL)
	    nextChapter();
	return;
	}
    if (chapters[chapter].seconds && (steps * STEPTIME / 1000 >= chapters[chapter].seconds))
	{
	announce(T(chaptertime));
	loadChapter();
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* texts                                                            */

static char * goalText(void)
{
    static char line[100];

    snprintf(line, sizeof(line), texts[TEXT_goalraze + chapters[chapter].goal][language], chapters[chapter].amount);
    if (chapters[chapter].seconds)
	snprintf(line + strlen(line), sizeof(line) - strlen(line), " (%d s)", chapters[chapter].seconds);
    return(line);
}

/* during the game, on one line; NULL = nothing */

char * chapterLine(void)
{
    static char line[120];
    int now = progress(), left = chapters[chapter].seconds - steps * STEPTIME / 1000;

    if (!storyOn())
	return(NULL);
    snprintf(line, sizeof(line), "%s", goalText());
    if (chapters[chapter].amount)
	snprintf(line, sizeof(line), "%s: %d/%d", texts[TEXT_shortraze + chapters[chapter].goal][language],
		 (now > chapters[chapter].amount) ? chapters[chapter].amount : now, chapters[chapter].amount);
    if (chapters[chapter].seconds)
	snprintf(line + strlen(line), sizeof(line) - strlen(line), "  %d s", left);
    return(line);
}

/* at the end, or NULL when the monster is dead before */

char * storyResult(void)
{
    static char line[100];

    if (ended && victory)
	snprintf(line, sizeof(line), "%s: %s", T(theend), texts[TEXT_endname0 + ended - 1][language]);
    else
	snprintf(line, sizeof(line), T(storylost), (chapter < NUMCHAPTERS) ? chapter + 1 : NUMCHAPTERS);
    return(line);
}

/* in the menu */

char * storyMenu(void)
{
    static char line[100];

    if (storyStart >= FOLLOW)
	snprintf(line, sizeof(line), "%s", T(storychoice));
    else
	snprintf(line, sizeof(line), "%d. %s", storyStart + 1, texts[TEXT_storyname0 + storyStart][language]);
    return(line);
}

/* on several lines; returns the height of the next one */

float wrapText(float x, float y, const char * text, int length)
{
    char line[120];
    int i;

    while ((int) strlen(text) > length)
	{
	for (i = length; (i > 1) && (text[i] != ' '); i--)
	    ;
	snprintf(line, sizeof(line), "%.*s", i, text);
	showSmall(x, y, line);
	text += i + (text[i] == ' ');
	y -= 0.42;
	}
    showSmall(x, y, (char *) text);
    return(y - 0.42);
}

static float said(float y, int who, int text)
{
    if (who)
	glColor3f(1, 0.45, 0.35);
    else
	glColor3f(0.6, 0.9, 1);
    showSmall(-4.6, y, who ? T(storygeneral) : T(storymira));
    glColor3f(1, 1, 1);
    return(wrapText(-4.6, y - 0.42, texts[text][language], LINELENGTH) - 0.15);
}

void showStoryPage(void)
{
    char line[120];
    float y = 1.4;
    int i;

    showPanel(-5, 5, -3.6, 3, lod);
    glColor3f(1, 0.85, 0.1);
    if (page == ENDING)
	snprintf(line, sizeof(line), "%s: %s", T(theend), texts[TEXT_endname0 + (chapter == REVENGE)][language]);
    else
	snprintf(line, sizeof(line), "%d. %s", (chapter < FOLLOW) ? chapter + 1 : NUMCHAPTERS, texts[TEXT_storyname0 + chapter][language]);
    showTitle(2.3, (page == CHOICE) ? T(storychoice) : line);

    if (page == ENDING)
	{
	y = said(y, 0, TEXT_endmira0 + (chapter == REVENGE));
	said(y, 1, TEXT_endgeneral0 + (chapter == REVENGE));
	}
    else if (page == CHOICE)
	{
	y = said(y, 0, TEXT_choicemira);
	said(y, 1, TEXT_choicegeneral);
	for (i = 0; i < 2; i++)
	    {
	    glColor3f(1, (i == pageLine) ? 0.9 : 1, (i == pageLine) ? 0.1 : 1);
	    snprintf(line, sizeof(line), "%d  %s", i + 1, i ? T(choicerevenge) : T(choicefollow));
	    showSmall(-4.6, -2.1 - 0.5 * i, line);
	    }
	}
    else
	{
	y = said(y, chapter % 2, TEXT_storyfirst0 + chapter);
	said(y, 1 - chapter % 2, TEXT_storysecond0 + chapter);
	glColor3f(1, 0.85, 0.1);
	showSmall(-4.6, -2.5, goalText());
	}
    glColor3f(0.8, 0.8, 0.8);
    showSmall(-4.6, -3.3, T(pagehelp));
    glColor3f(1, 1, 1);
}
