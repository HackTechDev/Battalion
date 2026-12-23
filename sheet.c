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
static const int order[NUMMONSTERS] = {GOOGELON, MEKAGON, TECHS, FLORAX, VAPOUR, ARACHNA, VERMIS, FLUTTER};

/* reach of the usual attack, in steps; 0 for the beams, whose length can be */
/* changed (see tuning.c)                                                     */
static const float reach[NUMMONSTERS] = {0, 1.5, 8, 0, 0, 0, 3.5, 2.6};

void openSheets(void)
{
    showSheets = 1;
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
    if ((key == GLUT_KEY_LEFT) || (key == GLUT_KEY_UP))
	move(-1);
    else if ((key == GLUT_KEY_RIGHT) || (key == GLUT_KEY_DOWN))
	move(1);
}

/* Enter takes the monster */

void sheetKey(int key)
{
    if ((key == 13) || (key == ' '))
	{
	showSheets = 0;
	chooseMonster(shown);
	}
    else if ((key == 27) || (key == 'f'))
	showSheets = 0;
}

void clickSheet(float x, float y)
{
    if ((fabs(x) > 5) || (y > 3) || (y < -4.6))
	showSheets = 0;
    else
	move((x < 0) ? -1 : 1);
}

/* from 0 to 1 */

static float strengthOf(int monster, int bar)
{
    const struct monsterTuning * t = monsterTuning(monster);
    float value = 0;

    switch (bar)
	{
	case 0:	value = t->speed / 0.13;
		break;
	/* the damage which it takes goes from 0.08 to 1.6 */
	case 1:	value = 1 - log(t->wound / 0.07) / log(1.9 / 0.07);
		break;
	case 2:	value = ((reach[monster] > 0) ? reach[monster] : t->beam) / 8;
		break;
	/* what it gets when it stands still, less what it loses when it walks */
	case 3:	value = 0.5 + 3.5 * (t->energy - t->cost);
		break;
	}
    return((value < 0.05) ? 0.05 : (value > 1) ? 1 : value);
}

void showSheetScreen(void)
{
    static const float colors[BARS][3] = {{0.95, 0.8, 0.1}, {0.35, 0.65, 1}, {1, 0.5, 0.15}, {0.4, 0.85, 0.35}};
    struct monsterInfo m = Googelon;
    char line[80];
    float y;
    int i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    showPanel(-5, 5, -4.6, 3, lod);
    glColor3f(1, 1, 1);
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

    m.monster = shown;
    m.energyRemaining = 100;
    m.monsterIsDead = m.deadCount = m.human = m.beamOn = 0;
    m.dig = m.oldDig = m.root = m.oldRoot = 0;
    m.headVertRotate = 0;
    m.headHorzRotate = mainCounter * 20 % 3600;
    glPushMatrix();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glTranslatef(-0.68, 0.14, 7.2);
    glScalef(0.26, 0.26, 0.26);
    drawAMonster(0, m, 0, 1, OMNISCIENTVIEW);
    glPopMatrix();
    glPopAttrib();
}
