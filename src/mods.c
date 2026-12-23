/*
 * mods.c
 * the changes of the rules which the player can choose for a game: they are
 * won with the achievements, and such a game counts for nothing
 */

#include "game.h"
#include "language.h"

#define TINYSIZE    0.5
#define TINYSPEED   1.15
#define TINYWOUND   1.5
#define GIANTSIZE   1.8

int modifiers;		    /* a setting: one bit for each chosen one, see enum modifier */
int modGame;		    /* those of the current game */

static int line;	    /* the selected one */

/* achievements needed */
static const int price[NUMMODS] = {3, 6, 10};

static int countAchievements(void)
{
    int i, n = 0;

    for (i = 0; i < NUMACHIEVEMENTS; i++)
	n += (achievements >> i) & 1;
    return(n);
}

static int modWon(int which)
{
    return(countAchievements() >= price[which]);
}

/* how many are chosen, for the menu */

int countMods(void)
{
    int i, n = 0;

    for (i = 0; i < NUMMODS; i++)
	n += ((modifiers >> i) & 1) && modWon(i);
    return(n);
}

/* the ones of these bits, on one line */

char * modNames(int bits)
{
    static char line[120];
    int i;

    line[0] = '\0';
    for (i = 0; i < NUMMODS; i++)
	if ((bits >> i) & 1)
	    snprintf(line + strlen(line), sizeof(line) - strlen(line), "%s%s", line[0] ? ", " : "",
		     texts[TEXT_mod_gravity + 2 * i][language]);
    if ((bits >> NUMMODS) & 1)
	snprintf(line + strlen(line), sizeof(line) - strlen(line), "%s%s", line[0] ? ", " : "", T(built));
    return(line);
}

/* a game starts */

void startMods(void)
{
    int i;

    modGame = 0;
    if ((mode == PLAYMODE) && (gameMode == GAMEWEEK))
	{
	prepareDaily();
	modGame = weekMods();
	announce(modNames(modGame));
	return;
	}
    if ((mode != PLAYMODE) || ((gameMode != GAMECAMPAIGN) && (gameMode != GAMESURVIVAL) && (gameMode != GAMEOWN)))
	return;
    for (i = 0; i < NUMMODS; i++)
	if (((modifiers >> i) & 1) && modWon(i))
	    modGame |= 1 << i;
    if (canBuild() && (builds[Googelon.monster] != 0))
	modGame |= 1 << NUMMODS;
    if (modGame)
	announce(modNames(modGame));
}

static int has(int which)
{
    return((mode == PLAYMODE) && ((modGame >> which) & 1));
}

/* see GRAVITY */

float gravity(void)
{
    return(has(LOWGRAVITY) ? 0.35 : 1);
}

float monsterSize(struct monsterInfo * m)
{
    if (m != &Googelon)
	return(1);
    return((has(TINYMONSTER) ? TINYSIZE : 1) * fusionSize() * stoneSize());
}

float modSpeed(void)
{
    return(has(TINYMONSTER) ? TINYSPEED : 1);
}

float modWound(struct monsterInfo * m)
{
    return((has(TINYMONSTER) && (m == &Googelon)) ? TINYWOUND : 1);
}

/* once its usual size is known */

void shrinkMonster(void)
{
    float size = monsterSize(&Googelon);

    Googelon.height = PLANEY + (Googelon.height - PLANEY) * size;
    Googelon.bottom = PLANEY + (Googelon.bottom - PLANEY) * size;
    Googelon.width *= size;
}

/* the bosses are big enough */

float vehicleSize(struct tank * t)
{
    return((has(GIANTARMY) && (t->strength == 0)) ? GIANTSIZE : 1);
}

/* those which roll keep their wheels on the ground */

void scaleVehicle(struct tank * t)
{
    float size = vehicleSize(t), y = (t->y > PLANEY + 0.6) ? t->y : PLANEY;

    if (size == 1)
	return;
    glTranslatef(t->x, y, t->z);
    glScalef(size, size, size);
    glTranslatef(-t->x, -y, -t->z);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the page where they are chosen, one of those of the trophies    */

void moveMod(int change)
{
    line = (line + change + NUMMODS) % NUMMODS;
}

void takeMod(void)
{
    if (!modWon(line))
	return;
    modifiers ^= 1 << line;
    saveSettings();
#ifdef SOUND
    doSoundAt(getFreeSource(), ITEMSOUND, AL_FALSE, 0, 0, 0);
#endif
}

void clickMod(float y)
{
    int which = floor((1.3 + 0.5 - y) / 1.3);

    if ((which < 0) || (which >= NUMMODS))
	return;
    line = which;
    takeMod();
}

void showMods(void)
{
    char text[80];
    float y;
    int i, on;

    for (i = 0; i < NUMMODS; i++)
	{
	y = 1.3 - 1.3 * i;
	on = ((modifiers >> i) & 1) && modWon(i);
	if (i == line)
	    glColor3f(1, 0.9, 0.1);
	else if (modWon(i))
	    glColor3f(1, 1, 1);
	else
	    glColor3f(0.75, 0.68, 0.62);
	glBegin(on ? GL_QUADS : GL_LINE_LOOP);
	    glVertex2f(-4.7, y);
	    glVertex2f(-4.45, y);
	    glVertex2f(-4.45, y + 0.25);
	    glVertex2f(-4.7, y + 0.25);
	glEnd();
	showSmall(-4.2, y, texts[TEXT_mod_gravity + 2 * i][language]);
	if (modWon(i))
	    snprintf(text, sizeof(text), "%s", texts[TEXT_mod_gravity + 2 * i + 1][language]);
	else
	    snprintf(text, sizeof(text), "%s: %d/%d", T(achievementspage), countAchievements(), price[i]);
	glColor3f(0.85, 0.85, 0.85);
	showSmall(-4.2, y - 0.45, text);
	}
    showSmall(-4.2, -3.2, T(modsnorank));
}
