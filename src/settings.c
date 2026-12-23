/*
 * settings.c
 * remembers the choices of the player from one game to the next
 */

#ifndef WIN32
 #include <sys/types.h>
 #include <sys/stat.h>
 #include <unistd.h>
#endif

#include "battalion.h"
#include <ctype.h>
#include "language.h"

extern char playerHome[256];
extern int lod, difficulty, startCity, reachedCity, gameMode, miniMap;
extern int medals[];

/* the screen of the options */
int showSettings;	/* is it on the screen? */
int settingsLine;	/* the selected option */

/* the screen where the keys are chosen */
int showControls;	/* is it on the screen? */
int controlsLine;	/* the selected action */
int controlsWaiting;	/* waiting for its new key */

int safeColors;		/* for the color-blind */
int bigText;
int shaking = MAXSHAKING;	/* of the camera, 0 = none */

static char settingsPath[MAXPATH];

/* without sound, they are kept for the version with sound */
static int sound = 1, music = 1;
int soundVolume = MAXVOLUME, musicVolume = MAXVOLUME;	/* from 0 to MAXVOLUME */

static const struct
    {
    const char * name;
    int * value;
    int min, max;
    } settings[] = {
	{"sound",	&sound,		0, 1},
	{"music",	&music,		0, 1},
	{"sound_volume", &soundVolume,	0, MAXVOLUME},
	{"music_volume", &musicVolume,	0, MAXVOLUME},
	{"detail",	&lod,		-1, 2},
	{"difficulty",	&difficulty,	0, MAXDIFFICULTY},
	{"language",	&language,	0, NUMLANGUAGES - 1},
	{"survival",	&gameMode,	0, NUMGAMEMODES - 1},	/* see enum gamemode */
	{"tutorial",	&tutorial,	0, 1},
	{"mouse",	&mouse,		0, 1},
	{"players",	&players,	0, NUMDUOS - 1},	/* see enum duo */
	{"daily_date",	&dailyDate,	0, 99999999},
	{"week_date",	&weekDate,	0, 99999999},
	{"minimap",	&miniMap,	0, 1},
	{"safe_colors",	&safeColors,	0, 1},
	{"big_text",	&bigText,	0, 1},
	{"shadows",	&shadows,	0, 1},
	{"vibration",	&vibration,	0, 1},
	{"flashes",	&flashes,	0, 1},
	{"one_hand",	&oneHand,	0, 1},
	{"style",	&style,		0, NUMSTYLES - 1},
	{"slow_motion",	&slowMotion,	0, 1},
	{"shaking",	&shaking,	0, MAXSHAKING},
	{"failed_city",	&failedCity,	0, 98},
	{"defeats",	&defeats,	0, 99},
	{"color",	&monsterColor,	0, NUMCOLORS - 1},
	{"modifiers",	&modifiers,	0, (1 << NUMMODS) - 1},
	{"own_city",	&ownSlot,	0, OWNCITIES},
	{"challenge",	&challenge,	0, NUMCHALLENGES - 1},
	{"challenges_done", &challengesDone, 0, (1 << NUMCHALLENGES) - 1},
	{"story",	&storyStart,	0, NUMCHAPTERS - 1},
	{"story_reached", &storyReached, 0, NUMCHAPTERS - 1},
	{"story_ends",	&storyEnds,	0, 3},
	{"entrants",	&entrants,	1, MAXENTRANTS},
	{"last_day",	&lastDay,	0, 1000000},
	{"genes",	&genes,		0, NUMGENES},
	{"gene",	&gene,		0, NUMGENES},
	{"city_start",	&startCity,	0, 98},
	{"city_reached", &reachedCity,	0, 98},
	{"build_googelon", &builds[0], 0, MAXBUILD},
	{"tint_googelon", &tints[0], 0, MAXBUILD},
	{"build_vapour", &builds[1], 0, MAXBUILD},
	{"tint_vapour", &tints[1], 0, MAXBUILD},
	{"build_techs", &builds[2], 0, MAXBUILD},
	{"tint_techs", &tints[2], 0, MAXBUILD},
	{"build_flutter", &builds[3], 0, MAXBUILD},
	{"tint_flutter", &tints[3], 0, MAXBUILD},
	{"build_mekagon", &builds[4], 0, MAXBUILD},
	{"tint_mekagon", &tints[4], 0, MAXBUILD},
	{"build_arachna", &builds[5], 0, MAXBUILD},
	{"tint_arachna", &tints[5], 0, MAXBUILD},
	{"build_vermis", &builds[6], 0, MAXBUILD},
	{"tint_vermis", &tints[6], 0, MAXBUILD},
	{"build_florax", &builds[7], 0, MAXBUILD},
	{"tint_florax", &tints[7], 0, MAXBUILD},
	{"build_kraken", &builds[8], 0, MAXBUILD},
	{"tint_kraken", &tints[8], 0, MAXBUILD},
	{"build_hydrax", &builds[9], 0, MAXBUILD},
	{"tint_hydrax", &tints[9], 0, MAXBUILD},
	{"build_kongar", &builds[10], 0, MAXBUILD},
	{"tint_kongar", &tints[10], 0, MAXBUILD},
	{"build_morphax", &builds[11], 0, MAXBUILD},
	{"tint_morphax", &tints[11], 0, MAXBUILD},
	{"build_medusar", &builds[12], 0, MAXBUILD},
	{"tint_medusar", &tints[12], 0, MAXBUILD},
	{"build_granitor", &builds[13], 0, MAXBUILD},
	{"tint_granitor", &tints[13], 0, MAXBUILD},
	{NULL}};

/* the rest of the program only knows the original keys: code is the one of */
/* an action, and key the one the player uses, 0 if there is none           */
static struct
    {
    const char * name;
    int code, key;
    } bindings[NUMACTIONS] = {
	{"key_forward",	  CODEFORWARD, 0},  /* besides the arrows */
	{"key_back",	  CODEBACK,    0},
	{"key_left",	  CODELEFT,    0},
	{"key_right",	  CODERIGHT,   0},
	{"key_fire",	  'x', 'x'},
	{"key_special",	  'c', 'c'},
	{"key_second",	  'v', 'v'},
	{"key_melee",	  'f', 'f'},
	{"key_grab",	  'g', 'g'},
	{"key_lookup",	  'a', 'a'},
	{"key_lookdown",  'z', 'z'},
	{"key_viewup",	  'i', 'i'},
	{"key_viewdown",  'k', 'k'},
	{"key_viewleft",  'j', 'j'},
	{"key_viewright", 'l', 'l'},
	{"key_zoomin",	  'q', 'q'},
	{"key_zoomout",	  'w', 'w'},
	{"key_pause",	  'p', 'p'},
	{"key_detail",	  'd', 'd'},
	{"key_sound",	  's', 's'},
	{"key_music",	  'm', 'm'},
	{"key_minimap",	  'n', 'n'},
	{"key_climb",	  'e', 'e'},
	{"key_roar",	  'r', 'r'},
	{"key_eat",	  'b', 'b'},
	{"key_dodge",	  'h', 'h'},
	{"key_fly",	  't', 't'},
	{"key_missile",	  'y', 'y'}};

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* create the missing directories of a path, one level at a time    */
/* returns 0 if it is not possible to write there                   */

int makeDirectories(char * path)
{
#ifndef WIN32
    char * p;

    for (p = path + 1; *p != '\0'; p++)
	if (*p == '/')
	    {
	    *p = '\0';
	    mkdir(path, 0755);
	    *p = '/';
	    }
    mkdir(path, 0755);

    return(access(path, W_OK) == 0);
#else
    return(1);
#endif
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static void findSettings(void)
{
    char dir[MAXPATH - 16];
    int length = snprintf(dir, sizeof(dir), ".");

#ifndef WIN32
    char * config = getenv("XDG_CONFIG_HOME");

    if (config != NULL && *config == '/')
	length = snprintf(dir, sizeof(dir), "%s/battalion", config);
    else if (playerHome[0] != '\0')
	length = snprintf(dir, sizeof(dir), "%s/.config/battalion", playerHome);
#endif

    /* no path: the settings are not kept */
    settingsPath[0] = '\0';
    if (length < (int) sizeof(dir) && makeDirectories(dir))
	snprintf(settingsPath, sizeof(settingsPath), "%s/settings", dir);
}

/* the digits choose the views and the monsters */

static int validKey(int key)
{
    return((key == ' ') || ((key > ' ') && (key < 127) && !isdigit(key)));
}

/* the language of the system, or English if it is unknown */

static int systemLanguage(void)
{
    static const char * variables[] = {"LC_ALL", "LC_MESSAGES", "LANG", NULL};
    char * value;
    int i;

    for (i = 0; variables[i] != NULL; i++)
	{
	value = getenv(variables[i]);
	if ((value != NULL) && (*value != '\0'))
	    return((strncmp(value, "fr", 2) == 0) ? LANGFRENCH :
		   (strncmp(value, "es", 2) == 0) ? LANGSPANISH : LANGENGLISH);
	}
    return(LANGENGLISH);
}

/* read the settings, and apply those which need it */

void loadSettings(void)
{
    FILE * f;
    char name[32];
    int i, value;

    if (language < 0)
	language = systemLanguage();

    findSettings();

    f = fopen(settingsPath, "r");
    if (f != NULL)
	{
	while (fscanf(f, "%31s %d", name, &value) == 2)
	    {
	    for (i = 0; settings[i].name != NULL; i++)
		if (same(name, (char *) settings[i].name) &&
		    (value >= settings[i].min) && (value <= settings[i].max))
		    *settings[i].value = value;
	    if ((sscanf(name, "medal_%d", &i) == 1) && (i >= 0) && (i < MAXMEDALS) &&
		(value >= NOMEDAL) && (value <= GOLD))
		medals[i] = value;
	    for (i = 0; i < NUMACTIONS; i++)
		if (same(name, (char *) bindings[i].name) && ((value == 0) || validKey(value)))
		    bindings[i].key = value;
	    }
	fclose(f);
	}

    if (lod == -1)
	goToLowDetail();
    else
	goToHighDetail();

#ifdef SOUND
    if (!sound)
	turnSoundOff();
    if (!music)
	turnMusicOff();
    setVolumes();
#endif
}

void saveSettings(void)
{
    FILE * f;
    int i;

#ifdef SOUND
    sound = getSoundOn();
    music = getMusicOn();
#endif

    if ((settingsPath[0] == '\0') || replaying())
	return;

    f = fopen(settingsPath, "w");
    if (f == NULL)
	return;

    for (i = 0; settings[i].name != NULL; i++)
	fprintf(f, "%s %d\n", settings[i].name, *settings[i].value);
    for (i = 0; i < MAXMEDALS; i++)
	if (medals[i] != NOMEDAL)
	    fprintf(f, "medal_%d %d\n", i, medals[i]);
    for (i = 0; i < NUMACTIONS; i++)
	fprintf(f, "%s %d\n", bindings[i].name, bindings[i].key);
    fclose(f);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* give the original key of the action chosen by the player, or 0    */
/* menu: a key was pressed while the menus are active                */

int translateKey(int key, int menu)
{
    int i;

    if ((key >= 'A') && (key <= 'Z'))
	key = tolower(key);

    /* escape and the digits cannot change, nor can the menus */
    if ((key == 27) || isdigit(key) || (menu && (strchr(MENUKEYS, key) != NULL)))
	return(key);

    if (key < ' ')
	return(0);

    for (i = 0; i < NUMACTIONS; i++)
	if (bindings[i].key == key)
	    return(bindings[i].code);

    /* the original key of an action which now has another one */
    for (i = 0; i < NUMACTIONS; i++)
	if (bindings[i].code == key)
	    return(0);

    return(key);
}

int actionKey(int action)
{
    return(bindings[action].key);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* keys of the screen where they are chosen                         */

void controlsMove(int change)
{
    if (!controlsWaiting)
	controlsLine = (controlsLine + change + NUMACTIONS) % NUMACTIONS;
}

void controlsKey(int key)
{
    int i;

    if ((key >= 'A') && (key <= 'Z'))
	key = tolower(key);

    if (controlsWaiting)
	{
	if (key == 27)
	    controlsWaiting = 0;
	else if (validKey(key))
	    {
	    /* an action which had this key takes the previous one */
	    for (i = 0; i < NUMACTIONS; i++)
		if (bindings[i].key == key)
		    bindings[i].key = bindings[controlsLine].key;

	    bindings[controlsLine].key = key;
	    controlsWaiting = 0;
	    saveSettings();
	    }
	return;
	}

    switch (key)
	{
	case 27:    showControls = 0;
		    break;

	case 13:    controlsWaiting = 1;
		    break;

	case 8:	    /* back to the original keys */
	case 127:   for (i = 0; i < NUMACTIONS; i++)
			bindings[i].key = (bindings[i].code < ' ') ? 0 : bindings[i].code;
		    saveSettings();
		    break;
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* keys of the screen of the options                                */

/* what each option changes; same order as enum option */
static const struct
    {
    int * value;
    int min, max;
    } options[NUMOPTIONS] = {
	{&difficulty,	0, MAXDIFFICULTY},
	{&lod,		-1, 2},
	{&shadows,	0, 1},
	{&miniMap,	0, 1},
	{&soundVolume,	0, MAXVOLUME},
	{&musicVolume,	0, MAXVOLUME},
	{&tutorial,	0, 1},
	{&mouse,	0, 1},
	{&safeColors,	0, 1},
	{&bigText,	0, 1},
	{&shaking,	0, MAXSHAKING},
	{&vibration,	0, 1},
	{&slowMotion,	0, 1},
	{&flashes,	0, 1},
	{&oneHand,	0, 1},
	{&style,	0, NUMSTYLES - 1},
	{&language,	0, NUMLANGUAGES - 1}};

int optionValue(int option)
{
    return(*options[option].value);
}

void settingsMove(int change)
{
    settingsLine = (settingsLine + change + NUMOPTIONS) % NUMOPTIONS;
}

void settingsChange(int change)
{
    int * value = options[settingsLine].value;

    /* that of a game does not change on the way */
    if ((settingsLine == OPTDIFFICULTY) && (mode == PLAYMODE))
	return;
    *value += change;
    if (*value > options[settingsLine].max)
	*value = options[settingsLine].min;
    if (*value < options[settingsLine].min)
	*value = options[settingsLine].max;

    if (settingsLine == OPTDETAIL)
	{
	if (lod == -1)
	    goToLowDetail();
	else
	    goToHighDetail();
	}

    if (settingsLine == OPTTUTORIAL)
	startTutorial();

#ifdef SOUND
    setVolumes();
    if (settingsLine == OPTSOUND)	/* to hear the new volume */
	doSound(getPlayersSource(), HELOROCKET, AL_FALSE);
#endif

    saveSettings();
}
