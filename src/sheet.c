/*
 * sheet.c
 * the sheet of each monster, before choosing one: its strengths and attacks
 */

#include "game.h"
#include "language.h"

#define BARS 4

int showSheets;		    /* is it on the screen? */

static int shown = GOOGELON;

/* same order as the menu */
static const int order[NUMMONSTERS] = {GOOGELON, KONGAR, MEKAGON, TECHS, FLORAX, HYDRAX, ARACHNA, VAPOUR, VERMIS, FLUTTER, KRAKEN, MORPHAX, MEDUSAR, GRANITOR};

/* reach of the usual attack, in steps; 0 for the beams, whose length can be */
/* changed (see tuning.c)                                                     */
static const float reach[NUMMONSTERS] = {0, 1.5, 8, 0, 0, 0, 3.5, 2.6, 2.2, 3.4, 2.4, 2, 2, 1.8};

void openSheets(void)
{
    showSheets = 1;
    showGlossary = showWorkshop = 0;
}

static void move(int change)
{
    int i;

    for (i = 0; order[i] != shown; i++)
	;
    shown = order[(i + change + NUMMONSTERS) % NUMMONSTERS];
}

int shownSheet(void)
{
    return(shown);
}

void sheetArrow(int key)
{
    if (showWorkshop)
	workshopArrow(key);
    else if (showGlossary)
	glossaryArrow(((key == GLUT_KEY_LEFT) || (key == GLUT_KEY_UP)) ? -1 : 1);
    else if ((key == GLUT_KEY_LEFT) || (key == GLUT_KEY_UP))
	move(-1);
    else if ((key == GLUT_KEY_RIGHT) || (key == GLUT_KEY_DOWN))
	move(1);
}

/* Enter takes the monster */

void sheetKey(int key)
{
    if (showWorkshop)
	{
	if (!workshopKey(key))
	    {
	    showSheets = 0;
	    chooseMonster(shown);
	    }
	}
    else if ((key == 'e') && !showGlossary)
	openWorkshop();
    else if (key == 'g')
	showGlossary = !showGlossary;
    else if (((key == 13) || (key == ' ')) && !showGlossary)
	{
	showSheets = 0;
	chooseMonster(shown);
	}
    else if ((key == 27) || (key == 'f'))
	showSheets = 0;
}

void clickSheet(float x, float y)
{
    if (showWorkshop)
	clickWorkshop(x, y);
    else if ((fabs(x) > 5) || (y > 3) || (y < -4.6))
	showSheets = 0;
    else if ((y < -3.8) && (x > 1.5) && !showGlossary)
	openWorkshop();
    else if (y < -3.8)
	showGlossary = !showGlossary;
    else if (showGlossary)
	glossaryArrow((x < 0) ? -1 : 1);
    else
	move((x < 0) ? -1 : 1);
}

/* from 0 to 1 */

static float strengthOf(int monster, int bar)
{
    struct monsterTuning t = canBuild() ? builtTuning(monster) : *monsterTuning(monster);
    float value = 0;

    switch (bar)
	{
	case 0:	value = t.speed / 0.13;
		break;
	/* the damage which it takes goes from 0.08 to 1.6 */
	case 1:	value = 1 - log(t.wound / 0.07) / log(1.9 / 0.07);
		break;
	case 2:	value = ((reach[monster] > 0) ? reach[monster] : t.beam) / 8;
		break;
	/* what it gets when it stands still, less what it loses when it walks */
	case 3:	value = 0.5 + 3.5 * (t.energy - t.cost);
		break;
	}
    return((value < 0.05) ? 0.05 : (value > 1) ? 1 : value);
}

static const float colors[BARS][3] = {{0.95, 0.8, 0.1}, {0.35, 0.65, 1}, {1, 0.5, 0.15}, {0.4, 0.85, 0.35}};

/* a monster which turns on itself, in front of a panel */

static void drawModel(int monster, float x, float y, float size)
{
    struct monsterInfo m = Googelon;

    m.monster = monster;
    m.energyRemaining = 100;
    m.monsterIsDead = m.deadCount = m.human = m.beamOn = 0;
    m.hill = m.oldHill = m.dig = m.oldDig = m.root = m.oldRoot = 0;
    m.headVertRotate = m.burst = m.vine = m.regrown = 0;
    m.headHorzRotate = mainCounter * 20 % 3600;
    glPushMatrix();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glTranslatef(x, y, 7.2);
    glScalef(size, size, size);
    beginPlayerColor(monster);
    drawAMonster(0, m, 0, 1, OMNISCIENTVIEW);
    endColor();
    glPopMatrix();
}

static void showTiny(float x, float y, char * line)
{
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(0.88, 0.88, 1);
    showSmall(0, 0, line);
    glPopMatrix();
}

/* the one which is chosen in the menu, on the right of the list */

void showPreview(int monster)
{
    float y;
    int i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    for (i = 0; i < BARS; i++)
	{
	y = -1.45 - 0.4 * i;
	glColor3f(1, 1, 1);
	showTiny(1.35, y, texts[TEXT_sheet_speed + i][language]);
	glColor3f(0.35, 0.13, 0);
	glRectf(3.1, y, 4.4, y + 0.2);
	glColor3fv(colors[i]);
	glRectf(3.1, y, 3.1 + 1.3 * strengthOf(monster, i), y + 0.2);
	}
    glColor3f(1, 0.85, 0.1);
    showTiny(-4.4, -2.2, texts[TEXT_attack_googelon + monster][language]);
    glColor3f(1, 1, 1);
    showTiny(-4.4, -2.65, texts[TEXT_attack_googelon + 2 * NUMMONSTERS + monster][language]);
    drawModel(monster, 0.57, 0.09, 0.3);
    glPopAttrib();
    glColor3f(1, 1, 1);
}

void showSheetScreen(void)
{
    char line[80];
    float y;
    int i;

    if (showGlossary)
	{
	showGlossaryScreen();
	return;
	}
    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    showPanel(-5, 5, -4.6, 3, lod);
    glColor3f(1, 1, 1);
    if (showWorkshop)
	{
	showWorkshopScreen();
	drawModel(shown, -0.68, 0, 0.26);
	glPopAttrib();
	return;
	}
    snprintf(line, sizeof(line), "<  %s  >", monsterName(shown));
    showTitle(2.3, line);

    for (i = 0; i < BARS; i++)
	{
	y = 1.4 - 0.55 * i;
	glColor3f(1, 1, 1);
	showSmall(-1.2, y, texts[TEXT_sheet_speed + i][language]);
	glColor3fv(colors[i]);
	glRectf(1.6, y, 1.6 + 3 * strengthOf(shown, i), y + 0.26);
	glColor3f(1, 1, 1);
	glBegin(GL_LINE_LOOP);
	    glVertex2f(1.6, y);
	    glVertex2f(4.6, y);
	    glVertex2f(4.6, y + 0.26);
	    glVertex2f(1.6, y + 0.26);
	glEnd();
	}

    for (i = 0; i < 4; i++)
	{
	y = -1.15 - 0.62 * i;
	glColor3f(1, 0.85, 0.1);
	showSmall(-4.7, y, texts[TEXT_sheet_attack + i][language]);
	glColor3f(1, 1, 1);
	showSmall(-2.6, y, texts[(i == 2) ? TEXT_second_googelon + shown : TEXT_attack_googelon + ((i == 3) ? 2 : i) * NUMMONSTERS + shown][language]);
	}
    showSmall(-4.7, -4.3, T(sheethelp));

    drawModel(shown, -0.68, 0.14, 0.26);
    glPopAttrib();
}
