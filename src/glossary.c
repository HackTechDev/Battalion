/*
 * glossary.c
 * the vehicles and the bosses which the player has met: what they do, and
 * how to beat them; the weak point of a boss once it has been hit
 */

#include "game.h"
#include "language.h"

/* the types of vehicles, the special ones, then the bosses */
/* (new vehicles at the end: one bit each is kept in a file) */
enum { FIRSTSPECIALONE = FIGHTER + 1, BOATONE = FIRSTSPECIALONE, AIRSHIPONE, DECOYONE, TRAINONE, FIRSTBOSS,
       SUBONE = FIRSTBOSS + NUMBOSSES, ROBOTONE, GUARDONE, MECHANICONE, SPOTTERONE, COMMANDERONE, NUMENTRIES };

#define MEETRANGE   9	    /* near enough to be seen */

int metOnes, knownWeaks;
int showGlossary;	    /* instead of the sheets of the monsters */

static int entry;

static const struct { int name, points, strength; } vehicles[NUMENTRIES] = {
    {TEXT_tank, 5, 1}, {TEXT_maser, 15, 1}, {TEXT_helo, 8, 1}, {TEXT_mechag, 4, 1}, {TEXT_hunter, 3, 1},
    {TEXT_hero, 5, 1}, {TEXT_bomber, 25, 1}, {TEXT_launcher, 10, 1}, {TEXT_fighter, 20, 1},
    {TEXT_glossname_boat, 10, 1}, {TEXT_glossname_airship, 68, 3}, {TEXT_glossname_decoy, 10, 2},
    {TEXT_glossname_armoured, 300, 6}, [SUBONE] = {TEXT_glossname_submarine, 20, 2}, {TEXT_glossname_robot, 4, 16}, {TEXT_glossname_guard, 5, 2},
    {TEXT_glossname_mechanic, 10, 2}, {TEXT_glossname_spotter, 8, 1}, {TEXT_glossname_chief, 4, 12}};

void meetOne(int which)
{
    if ((metOnes >> which) & 1)
	return;
    metOnes |= 1 << which;
    statsChanged();
}

/* one step */

void updateGlossary(void)
{
    struct tank * t;

    if ((mode != PLAYMODE) || replaying() || editing || (mainCounter % 5))
	return;
    for (t = tanklist->next; t != NULL; t = t->next)
	{
	if (hypot(t->x, t->z) > MEETRANGE)
	    continue;
	if (t->strength > 0)
	    {
	    meetOne(FIRSTBOSS + t->boss);
	    if ((t->weak > 0) && !((knownWeaks >> t->boss) & 1))
		{
		knownWeaks |= 1 << t->boss;
		statsChanged();
		}
	    }
	else if (t->kind == SUBMARINE)
	    {
	    if (!isUnder(t))
		meetOne(SUBONE);
	    }
	else if (t->boat)
	    meetOne(BOATONE);
	else if (t->kind >= ROBOT)
	    meetOne(ROBOTONE + t->kind - ROBOT);
	else if (t->kind)
	    meetOne((t->kind == AIRSHIP) ? AIRSHIPONE : DECOYONE);
	else
	    meetOne(t->type);
	}
    if (armouredTrain())
	meetOne(TRAINONE);
}

void glossaryArrow(int change)
{
    entry = (entry + change + NUMENTRIES) % NUMENTRIES;
}

int glossaryShown(void)
{
    return(entry);
}

static void line(float y, int name, const char * text)
{
    glColor3f(1, 0.85, 0.1);
    showSmall(-4.7, y, texts[name][language]);
    glColor3f(1, 1, 1);
    showSmall(-1.6, y, (char *) text);
}

void showGlossaryScreen(void)
{
    char text[100];
    int met = (metOnes >> entry) & 1, boss = (entry >= SUBONE) ? -1 : entry - FIRSTBOSS, strength, i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    showPanel(-5, 5, -4.6, 3, lod);

    glColor3f(1, 1, 1);
    snprintf(text, sizeof(text), "<  %s  >", !met ? "???" :
	     texts[(boss >= 0) ? TEXT_boss + boss : vehicles[entry].name][language]);
    /* the names of the bosses are shouts */
    for (i = strlen(text) - 1; i > 0; i--)
	if (text[i] == '!')
	    text[i] = ' ';
    showTitle(2.3, text);
    snprintf(text, sizeof(text), "%s  %d / %d", T(glossary), entry + 1, NUMENTRIES);
    showSmall(1.3, 1.5, text);

    /* one point for each, lit when it is known */
    for (i = 0; i < NUMENTRIES; i++)
	{
	if ((metOnes >> i) & 1)
	    glColor3f(1, ((i >= FIRSTBOSS) && (i < SUBONE)) ? 0.35 : 0.85, 0.2);
	else
	    glColor3f(0.35, 0.35, 0.4);
	glRectf(1.3 + 0.13 * i, (i == entry) ? 1.02 : 1.08, 1.39 + 0.13 * i, (i == entry) ? 1.25 : 1.19);
	}

    if (!met)
	{
	glColor3f(1, 1, 1);
	showSmall(-4.7, -1.8, T(gloss_unknown));
	}
    else
	{
	line(-1.4, TEXT_gloss_attack, texts[TEXT_glossattack_0 + entry][language]);
	if (boss < 0)
	    {
	    strength = (entry < FIRSTSPECIALONE) ? vehicleTuning(entry)->strength : vehicles[entry].strength;
	    snprintf(text, sizeof(text), "%d", strength);
	    line(-2, TEXT_gloss_strength, text);
	    snprintf(text, sizeof(text), "%d%s", vehicles[entry].points, (strength >= 20) ? " x" : "");
	    line(-2.6, TEXT_gloss_points, text);
	    }
	else
	    {
	    glColor3f(1, 0.6, 0.4);
	    showSmall(-4.7, -2.1, ((knownWeaks >> boss) & 1) ? texts[TEXT_weak + boss][language] : T(gloss_weak));
	    }
	glColor3f(1, 0.85, 0.1);
	showSmall(-4.7, -3.2, texts[TEXT_gloss_tipname][language]);
	glColor3f(1, 1, 1);
	showSmall(-4.7, -3.65, texts[TEXT_glosstip_0 + entry][language]);

	glPushMatrix();
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glDisable(GL_BLEND);
	glTranslatef(-0.68, 0.14, 7.2);
	glScalef(0.26, 0.26, 0.26);
	glRotatef(mainCounter * 2 % 360, 0, 1, 0);
	if ((boss == BOSSMECHAG) || (boss == BOSSHERO))
	    drawVehicleModel((boss == BOSSMECHAG) ? MECHAG : HERO, mainCounter);
	else if (boss >= 0)
	    {
	    glScalef(0.7, 0.7, 0.7);
	    drawBossModel(boss, mainCounter);
	    }
	else
	    drawVehicleModel((entry >= ROBOTONE) ? VEHICLEMODELS + ROBOT + entry - ROBOTONE : entry, mainCounter);
	glPopMatrix();
	}
    glColor3f(1, 1, 1);
    showSmall(-4.7, -4.3, T(glosshelp));
    glPopAttrib();
}
