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

extern char playerHome[256];
extern int lod, difficulty;

static char settingsPath[MAXPATH];

/* without sound, they are kept for the version with sound */
static int sound = 1, music = 1;

static const struct
    {
    const char * name;
    int * value;
    int min, max;
    } settings[] = {
	{"sound",	&sound,		0, 1},
	{"music",	&music,		0, 1},
	{"detail",	&lod,		-1, 2},
	{"difficulty",	&difficulty,	0, MAXDIFFICULTY},
	{NULL}};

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

/* read the settings, and apply those which need it */

void loadSettings(void)
{
    FILE * f;
    char name[32];
    int i, value;

    findSettings();

    f = fopen(settingsPath, "r");
    if (f != NULL)
	{
	while (fscanf(f, "%31s %d", name, &value) == 2)
	    for (i = 0; settings[i].name != NULL; i++)
		if (same(name, (char *) settings[i].name) &&
		    (value >= settings[i].min) && (value <= settings[i].max))
		    *settings[i].value = value;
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

    if (settingsPath[0] == '\0')
	return;

    f = fopen(settingsPath, "w");
    if (f == NULL)
	return;

    for (i = 0; settings[i].name != NULL; i++)
	fprintf(f, "%s %d\n", settings[i].name, *settings[i].value);
    fclose(f);
}
