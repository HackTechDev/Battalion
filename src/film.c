/*
 * film.c
 * the replay in a file which can be sent to somebody, and the list of those
 * which have been received; in the browser, a video too
 */

#include "game.h"
#include "language.h"
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#ifdef WIN32
#include <direct.h>
#endif

#define FILMDIR	    "films"
#define FILMEND	    ".film"
#define MAXFILMS    100
#define FILMNAME    50
#define FILMLINES   11

int showFilms;		    /* is the list on the screen? */

static char names[MAXFILMS][FILMNAME + 1];
static int count, line;
static char said[120];	    /* under the list, or during the replay */
static int video;	    /* the browser records the image */
static int watched;	    /* the replay comes from this list */

static void filmDirectory(char * path, int size)
{
    besideScores(path, size, FILMDIR);
#ifdef WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

/* the latest first: their names begin with the date */

static int compare(const void * a, const void * b)
{
    return(strcmp(b, a));
}

void openFilms(void)
{
    char path[MAXPATH + 16];
    struct dirent * entry;
    DIR * dir;
    int n;

    showFilms = 1;
    count = line = 0;
    said[0] = '\0';
    filmDirectory(path, sizeof(path));
    dir = opendir(path);
    if (dir == NULL)
	return;
    while ((count < MAXFILMS) && ((entry = readdir(dir)) != NULL))
	{
	n = strlen(entry->d_name) - strlen(FILMEND);
	if ((n < 1) || (n > FILMNAME) || strcmp(entry->d_name + n, FILMEND))
	    continue;
	memcpy(names[count], entry->d_name, n);
	names[count++][n] = '\0';
	}
    closedir(dir);
    qsort(names, count, sizeof(names[0]), compare);
}

/* during the replay: the game which is shown goes in a file */

void exportFilm(void)
{
    static const char * const monsters[NUMMONSTERS] = {
	"googelon", "vapour", "techs", "flutter", "mekagon", "arachna", "vermis", "florax", "kraken", "hydrax", "kongar", "morphax", "medusar", "granitor"};
    char path[MAXPATH + 100], name[FILMNAME + 10], date[30];
    time_t now = time(NULL);
    FILE * f;

    if (!filmAlone())
	{
	snprintf(said, sizeof(said), "%s", T(filmnotalone));
	return;
	}
    strftime(date, sizeof(date), "%Y%m%d-%H%M%S", localtime(&now));
    snprintf(name, sizeof(name), "%s-%s%s", date, monsters[filmMonster()], FILMEND);
    filmDirectory(path, MAXPATH + 16);
    snprintf(path + strlen(path), sizeof(path) - strlen(path), "/%s", name);
    f = fopen(path, "w");
    if (f == NULL)
	{
	snprintf(said, sizeof(said), "%s", T(noexport));
	return;
	}
    writeFilm(f);
    fclose(f);
    snprintf(said, sizeof(said), "%s/%s", FILMDIR, name);
#ifdef __EMSCRIPTEN__
    giveFile(path, name);
#endif
}

/* the browser records the image and the sound until the next call */

void toggleVideo(void)
{
#ifdef __EMSCRIPTEN__
    video = !video;
    recordVideo(video);
#else
    snprintf(said, sizeof(said), "%s", T(videoweb));
#endif
}

/* returns 0 if this is not a film of this version */

static int watch(int which)
{
    char path[MAXPATH + 100];
    FILE * f;
    int good;

    filmDirectory(path, MAXPATH + 16);
    snprintf(path + strlen(path), sizeof(path) - strlen(path), "/%s%s", names[which], FILMEND);
    f = fopen(path, "r");
    if (f == NULL)
	return(0);
    good = readFilm(f);
    fclose(f);
    if (good)
	{
	showFilms = 0;
	said[0] = '\0';
	startReplay();
	watched = 1;
	}
    return(good);
}

/* the replay ends; whole is 0 when it was not the same game any more: the */
/* film comes from another version or from another kind of computer          */

void filmEnds(int whole)
{
    if (video)
	toggleVideo();
    if (watched)
	{
	openFilms();
	if (!whole)
	    snprintf(said, sizeof(said), "%s", T(filmbroken));
	}
    else
	said[0] = '\0';
    watched = 0;
}

void filmKey(int key)
{
    if ((key == 27) || (key == 'w'))
	showFilms = 0;
    else if ((key == 13) && (count > 0) && !watch(line))
	snprintf(said, sizeof(said), "%s", T(badfilm));
}

void filmArrow(int key)
{
    if (count == 0)
	return;
    if (key == GLUT_KEY_UP)
	line = (line + count - 1) % count;
    else if (key == GLUT_KEY_DOWN)
	line = (line + 1) % count;
}

/* the lines are those of showFilmScreen() */

void clickFilms(float x, float y)
{
    int first = (line < FILMLINES) ? 0 : line - FILMLINES + 1, i = first + (int) floor((2.05 - y) / 0.42);

    if ((fabs(x) > 5) || (y > 3) || (y < -4.6))
	showFilms = 0;
    else if ((y < 2.05) && (i < count) && (i < first + FILMLINES))
	{
	line = i;
	filmKey(13);
	}
}

/* nothing else than the game is wanted on a video */

int filming(void)
{
    return(video);
}

/* what the last key has done, during a replay */

char * filmText(void)
{
    return(said);
}

void showFilmScreen(void)
{
    int i, first = (line < FILMLINES) ? 0 : line - FILMLINES + 1;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    showPanel(-5, 5, -4.6, 3, lod);
    glColor3f(1, 1, 1);
    showTitle(2.4, T(filmstitle));
    if (count == 0)
	{
	showTitle(0.6, T(nofilm));
	showTitle(0, FILMDIR "/");
	}
    for (i = first; (i < count) && (i < first + FILMLINES); i++)
	{
	if (i == line)
	    glColor3f(1, 0.9, 0.1);
	else
	    glColor3f(1, 1, 1);
	showSmall(-3.6, 1.7 - 0.42 * (i - first), names[i]);
	}
    if (said[0])
	{
	glColor3f(1, 0.7, 0.1);
	showTitle(-3.5, said);
	}
    glColor3f(1, 1, 1);
    showSmall(-3.6, -4.2, T(filmshelp));
    glPopAttrib();
}
