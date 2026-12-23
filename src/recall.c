/*
 * recall.c
 * the player comes back after a long time: the main keys, and the campaign
 * which is waiting, are shown once before the menu
 */

#include "game.h"
#include "language.h"
#include <time.h>

#define LONGTIME    14	    /* days */

int lastDay;		    /* a setting: when the game was started, in days since 1970 */
static int daysAway;	    /* 0 = nothing to say */

/* the settings have just been read */

void welcomeBack(void)
{
    int today = time(NULL) / 86400;

    daysAway = ((lastDay > 0) && (today - lastDay >= LONGTIME)) ? today - lastDay : 0;
    if (today == lastDay)
	return;
    lastDay = today;
    saveSettings();
}

int recalling(void)
{
    return((daysAway > 0) && (mode == DEMOMODE));
}

/* any key closes it; c goes on with the campaign. Returns 0 if the key is */
/* for somebody else                                                         */

int recallKey(int key)
{
    if (!recalling())
	return(0);
    daysAway = 0;
    if (((key == 'c') || (key == 'C')) && canContinue())
	{
	continueGame();
	return(1);
	}
    /* straight to the menu */
    if (key != 27)
	showOptions = 1;
    return(1);
}

void showRecall(void)
{
    static const int keys[] = {ACTFORWARD, ACTBACK, ACTLEFT, ACTRIGHT, ACTFIRE, ACTSPECIAL, ACTSECOND, ACTMELEE, ACTGRAB, ACTDODGE, ACTROAR, ACTCLIMB, ACTEAT, ACTPAUSE};
    int n = sizeof(keys) / sizeof(keys[0]), i;
    char line[120];
    float x, y;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    showPanel(-5, 5, -3.8, 3, lod);
    glColor3f(1, 0.85, 0.1);
    showTitle(2.3, T(welcomeback));
    glColor3f(1, 1, 1);
    snprintf(line, sizeof(line), T(daysaway), daysAway);
    showSmall(-4.6, 1.7, line);

    for (i = 0; i < n; i++)
	{
	x = (i < n / 2) ? -4.6 : 0.3;
	y = 1.05 - 0.42 * (i % (n / 2));
	glColor3f(1, 0.9, 0.1);
	showFittedSmall(x, y, 1.3, keyName(keys[i]));
	glColor3f(1, 1, 1);
	showFittedSmall(x + 1.4, y, 3.1, texts[TEXT_action_forward + keys[i]][language]);
	}

    if (canContinue())
	{
	snprintf(line, sizeof(line), "%s: %s, %d", T(waitinggame), savedCity(), savedScore());
	showFittedSmall(-4.6, -2.3, 9.2, line);
	glColor3f(1, 0.9, 0.1);
	showSmall(-4.6, -2.75, T(waitingkey));
	}
    else
	{
	snprintf(line, sizeof(line), "%s: %s (%d/%d)", T(lastreached), levelNames[(reachedCity < maxLevels) ? reachedCity : maxLevels - 1], reachedCity + 1, maxLevels);
	showFittedSmall(-4.6, -2.3, 9.2, line);
	}
    glColor3f(0.8, 0.8, 0.8);
    showSmall(-4.6, -3.45, T(recallhelp));
    glColor3f(1, 1, 1);
    glPopAttrib();
}
