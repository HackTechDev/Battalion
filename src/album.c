/*
 * album.c
 * the pictures of the player (F2 and the photo mode) and the best moments of
 * the games, which are taken without being asked, sorted by city
 *
 * The code of the city is at the end of the names: c05 for the sixth one. A
 * moment is a small picture, "moment-c05-1-240.png": what it shows, then its
 * value; there is only one of each kind for a city, the best.
 */

#include "game.h"
#include "language.h"
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#ifdef WIN32
#include <direct.h>
#endif

#define CAPTUREDIR  "captures"
#define ALBUMDIR    "album"
#define PICTURENAME 80
#define MAXPICTURES 1000
#define MOMENTWIDTH 480	    /* of the pictures of the moments */
#define MOMENTDELAY 10	    /* steps, for the explosions to grow */
#define MOMENTREST  50	    /* between two of them */
#define MINCOMBO    8	    /* destructions in a row */
#define TEXTURE	    1024
#define ALBUMLINES  12

/* after the cities */
#define OWNPLACE    97
#define DAILYPLACE  98
#define OTHERPLACE  99	    /* taken before the album, or in the menu */
#define NUMPLACES   100

struct picture {
    char name[PICTURENAME];
    int  place, kind;	    /* kind: -1 = taken by the player */
    long value;
    time_t date;
};

int showAlbum;		    /* is it on the screen? */

static struct picture * pictures;
static int count;
static int place, which;    /* the city, and its picture */
static int large;	    /* the picture alone */
static int loaded = -1;	    /* the one of the texture */
static int bad;		    /* it cannot be read */
static int wide, high;
static GLuint texture;

static void pictureDirectory(char * path, int size, int moments)
{
    besideScores(path, size, moments ? ALBUMDIR : CAPTUREDIR);
#ifdef WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

/* where the game is played */

int albumPlace(void)
{
    if (mode != PLAYMODE)
	return(OTHERPLACE);
    return(dailyGame ? DAILYPLACE : ownGame ? OWNPLACE : (currentLevel < OWNPLACE) ? currentLevel : OTHERPLACE);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the moments                                                      */

static struct { int kind, delay, place; long value; } moment;
static int resting;

/* those of the last game, for the summary: they are not in the files */
#define MEMORIES    8
#define KEEPSAKE    -1	    /* taken from time to time, when nothing better happens */
#define KEEPTIME    750	    /* steps */
#define LISTTIME    125	    /* the numbers, before the pictures */
#define SLIDETIME   75

static struct { unsigned char * pixels; int wide, high, place, kind; long value; } memories[MEMORIES];
static int memoryCount, slide, souvenir, sinceLast, shownMemory = -1;
static int stood = -1;	    /* buildings at the last step */

/* the name of the picture of this moment which is kept, and its value */

static long bestMoment(int where, int kind, char * name, int size)
{
    char path[MAXPATH + 16], begin[32];
    struct dirent * entry;
    long best = -1;
    DIR * dir;

    name[0] = '\0';
    pictureDirectory(path, sizeof(path), 1);
    dir = opendir(path);
    if (dir == NULL)
	return(-1);
    snprintf(begin, sizeof(begin), "moment-c%02d-%d-", where, kind);
    while ((entry = readdir(dir)) != NULL)
	if (!strncmp(entry->d_name, begin, strlen(begin)) && ((int) strlen(entry->d_name) < size))
	    {
	    best = atol(entry->d_name + strlen(begin));
	    strcpy(name, entry->d_name);
	    }
    closedir(dir);
    return(best);
}

void noteMoment(int kind, long value)
{
    if ((mode != PLAYMODE) || replaying() || defendGame || arenaGame || editing || (value < 0))
	return;
    if ((kind == MOMENTCOMBO) && ((value < MINCOMBO) || (resting > 0)))
	return;
    /* the end of a boss is worth more than a combo */
    if ((moment.delay > 0) && (kind < moment.kind))
	return;
    if ((moment.delay == 0) || (kind != moment.kind))
	moment.delay = MOMENTDELAY;
    moment.kind = kind;
    moment.value = value;
    moment.place = albumPlace();
}

/* a new game */

void forgetMemories(void)
{
    int i;

    for (i = 0; i < memoryCount; i++)
	free(memories[i].pixels);
    memset(memories, 0, sizeof(memories));
    memoryCount = slide = souvenir = sinceLast = 0;
    shownMemory = -1;
}

int memoriesKept(void)
{
    return(memoryCount);
}

/* the summary lasts longer, in steps */

int memoryTime(void)
{
    return(memoryCount * SLIDETIME);
}

/* takes the picture: the same kind in the same city is replaced by a better */
/* one, and the least interesting one goes when there are too many           */

static void rememberPicture(unsigned char * small, int w, int h, int where, int kind, long value)
{
    int i, n = -1;

    for (i = 0; i < memoryCount; i++)
	if ((kind != KEEPSAKE) && (memories[i].place == where) && (memories[i].kind == kind))
	    n = i;
    if (n >= 0)
	{
	if (memories[n].value > value)
	    {
	    free(small);
	    return;
	    }
	}
    else if (memoryCount == MEMORIES)
	{
	n = 0;
	for (i = 1; i < memoryCount; i++)
	    if (memories[i].kind < memories[n].kind)
		n = i;
	}
    if (n >= 0)
	{
	free(memories[n].pixels);
	memoryCount -= 1;
	memmove(&memories[n], &memories[n + 1], (memoryCount - n) * sizeof(memories[0]));
	}
    /* in the order of the game */
    memories[memoryCount].pixels = small;
    memories[memoryCount].wide = w;
    memories[memoryCount].high = h;
    memories[memoryCount].place = where;
    memories[memoryCount].kind = kind;
    memories[memoryCount].value = value;
    memoryCount += 1;
}

/* called at each step */

void updateAlbum(void)
{
    if (resting > 0)
	resting -= 1;
    if (moment.delay > 1)
	moment.delay -= 1;
    if ((mode == PLAYMODE) && (stood > 0) && (buildingsToDestroy == 0))
	noteMoment(MOMENTRAZED, Googelon.monsterScore);
    stood = (mode == PLAYMODE) ? buildingsToDestroy : -1;

    /* the summary of a game which is over */
    slide = ((mode == DEMOMODE) && (victory || (Googelon.timeDead > 100))) ? slide + 1 : 0;
    if ((mode != PLAYMODE) || paused || onHold() || editing || replaying())
	return;
    sinceLast += 1;
    if ((sinceLast > KEEPTIME) && (alertLevel() > 0))
	{
	souvenir = 1;
	sinceLast = 0;
	}
}

/* once the world is drawn, before the texts */

void keepMoment(void)
{
    char path[MAXPATH + 200], old[PICTURENAME];
    unsigned char * pixels, * small;
    GLint size[4];
    int better;

    if (souvenir && (moment.delay != 1) && !onHold())
	{
	souvenir = 0;
	glGetIntegerv(GL_VIEWPORT, size);
	pixels = malloc(3 * size[2] * size[3]);
	if (pixels == NULL)
	    return;
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(size[0], size[1], size[2], size[3], GL_RGB, GL_UNSIGNED_BYTE, pixels);
	small = shrinkPicture(pixels, &size[2], &size[3], MOMENTWIDTH);
	free(pixels);
	if (small != NULL)
	    rememberPicture(small, size[2], size[3], albumPlace(), KEEPSAKE, Googelon.monsterScore);
	return;
	}
    if (moment.delay != 1)
	return;
    moment.delay = 0;
    resting = MOMENTREST;
    sinceLast = 0;
    /* another city, or another screen */
    if ((moment.place != albumPlace()) || replaying() || photoMode)
	return;
    better = bestMoment(moment.place, moment.kind, old, sizeof(old)) < moment.value;

    glGetIntegerv(GL_VIEWPORT, size);
    pixels = malloc(3 * size[2] * size[3]);
    if (pixels == NULL)
	return;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(size[0], size[1], size[2], size[3], GL_RGB, GL_UNSIGNED_BYTE, pixels);
    small = shrinkPicture(pixels, &size[2], &size[3], MOMENTWIDTH);
    free(pixels);
    if (small == NULL)
	return;

    if (!better)
	{
	rememberPicture(small, size[2], size[3], moment.place, moment.kind, moment.value);
	return;
	}
    pictureDirectory(path, MAXPATH + 16, 1);
    snprintf(path + strlen(path), sizeof(path) - strlen(path), "/moment-c%02d-%d-%ld.png", moment.place, moment.kind, moment.value);
    if (writePng(path, small, size[2], size[3]) && old[0])
	{
	/* the one which was not as good */
	pictureDirectory(path, MAXPATH + 16, 1);
	snprintf(path + strlen(path), sizeof(path) - strlen(path), "/%s", old);
	remove(path);
	}
    rememberPicture(small, size[2], size[3], moment.place, moment.kind, moment.value);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the list                                                         */

/* what the name says; returns 0 if it is not one of the pictures */

static int understand(struct picture * p, int moments)
{
    char * end = strrchr(p->name, '.'), * code;
    int n;

    if ((end == NULL) || strcmp(end, ".png"))
	return(0);
    p->place = OTHERPLACE;
    p->kind = -1;
    p->value = 0;
    if (moments)
	return((sscanf(p->name, "moment-c%2d-%1d-%ld.png%n", &p->place, &p->kind, &p->value, &n) == 3)
	       && (p->place >= 0) && (p->kind >= 0) && (p->kind < NUMMEMORIES));
    if (strncmp(p->name, "battalion-", 10))
	return(0);
    code = end - 4;
    if (!strncmp(code, "-c", 2) && isdigit((unsigned char) code[2]) && isdigit((unsigned char) code[3]))
	p->place = atoi(code + 2);
    return(1);
}

/* by city, the moments first, then the latest pictures */

static int compare(const void * a, const void * b)
{
    const struct picture * p = a, * q = b;

    if (p->place != q->place)
	return(p->place - q->place);
    if ((p->kind < 0) != (q->kind < 0))
	return((p->kind < 0) ? 1 : -1);
    if (p->kind != q->kind)
	return(p->kind - q->kind);
    return(strcmp(q->name, p->name));
}

static void readDirectory(int moments)
{
    char path[MAXPATH + 200];
    struct dirent * entry;
    struct stat about;
    int length;
    DIR * dir;

    pictureDirectory(path, MAXPATH + 16, moments);
    length = strlen(path);
    dir = opendir(path);
    if (dir == NULL)
	return;
    while ((count < MAXPICTURES) && ((entry = readdir(dir)) != NULL))
	{
	if (strlen(entry->d_name) >= PICTURENAME)
	    continue;
	strcpy(pictures[count].name, entry->d_name);
	if (!understand(&pictures[count], moments))
	    continue;
	snprintf(path + length, sizeof(path) - length, "/%s", entry->d_name);
	pictures[count].date = stat(path, &about) ? 0 : about.st_mtime;
	count += 1;
	}
    closedir(dir);
}

/* the first picture of this city, and how many it has */

static int findPlace(int wanted, int * many)
{
    int i, first = -1;

    *many = 0;
    for (i = 0; i < count; i++)
	if (pictures[i].place == wanted)
	    {
	    if (first < 0)
		first = i;
	    *many += 1;
	    }
    return(first);
}

int albumCount(void)
{
    return(showAlbum ? count : -1);
}

/* the picture which is shown: its city, or -1 */

int albumShown(void)
{
    return((showAlbum && (count > 0) && (loaded >= 0) && !bad) ? place : -1);
}

void openAlbum(void)
{
    if (pictures == NULL)
	pictures = malloc(MAXPICTURES * sizeof(*pictures));
    if (pictures == NULL)
	return;
    showAlbum = 1;
    count = which = large = 0;
    loaded = -1;
    readDirectory(1);
    readDirectory(0);
    qsort(pictures, count, sizeof(*pictures), compare);
    place = (count > 0) ? pictures[0].place : 0;
}

static void closeAlbum(void)
{
    showAlbum = 0;
    if (texture != 0)
	glDeleteTextures(1, &texture);
    texture = 0;
}

void albumKey(int key)
{
    if (large && ((key == 27) || (key == 13) || (key == ' ')))
	large = 0;
    else if (key == 27)
	closeAlbum();
    else if (((key == 13) || (key == ' ')) && (count > 0))
	large = 1;
}

void albumArrow(int key)
{
    int many, i, step = (key == GLUT_KEY_UP) ? -1 : 1;

    if (key == GLUT_KEY_F3)
	closeAlbum();
    if (!showAlbum || (count == 0))
	return;
    findPlace(place, &many);
    if (key == GLUT_KEY_LEFT)
	which = (which + many - 1) % many;
    else if (key == GLUT_KEY_RIGHT)
	which = (which + 1) % many;
    else if ((key == GLUT_KEY_UP) || (key == GLUT_KEY_DOWN))
	{
	for (i = 0, many = 0; (i < NUMPLACES) && (many == 0); i++)
	    {
	    place = (place + step + NUMPLACES) % NUMPLACES;
	    findPlace(place, &many);
	    }
	which = 0;
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* on the screen                                                    */

#define LISTLEFT    -4.8
#define LISTRIGHT   -1.75
#define LISTTOP	    1.75
#define LISTSTEP    0.42
#define PICTUREX    1.55	/* middle */
#define PICTUREY    -0.5
#define PICTUREW    3.2		/* halves */
#define PICTUREH    2.4

/* the texture has its own size: every card can draw it; returns 0 if it */
/* is not possible                                                       */

static int toTexture(const unsigned char * pixels, int w, int h)
{
    unsigned char * square = malloc(3 * TEXTURE * TEXTURE);
    int i, j, k;

    if (square == NULL)
	return(0);
    for (j = 0; j < TEXTURE; j++)
	for (i = 0; i < TEXTURE; i++)
	    for (k = 0; k < 3; k++)
		square[3 * (j * TEXTURE + i) + k] = pixels[3 * (j * h / TEXTURE * w + i * w / TEXTURE) + k];
    if (texture == 0)
	glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEXTURE, TEXTURE, 0, GL_RGB, GL_UNSIGNED_BYTE, square);
    free(square);
    return(1);
}

static void load(int n)
{
    char path[MAXPATH + 200];
    unsigned char * pixels;

    loaded = n;
    bad = 1;
    pictureDirectory(path, MAXPATH + 16, pictures[n].kind >= 0);
    snprintf(path + strlen(path), sizeof(path) - strlen(path), "/%s", pictures[n].name);
    pixels = readPng(path, &wide, &high);
    if (pixels == NULL)
	return;
    bad = !toTexture(pixels, wide, high);
    shownMemory = -1;
    free(pixels);
}

/* as large as it can be in this place */

static void drawPicture(float x, float y, float w, float h)
{
    if (w * high > h * wide)
	w = h * wide / high;
    else
	h = w * high / wide;

    glColor3f(1, 1, 1);
    glRectf(x - w - 0.05, y - h - 0.05, x + w + 0.05, y + h + 0.05);
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);
    glVertex2f(x - w, y - h);
    glTexCoord2f(1, 0);
    glVertex2f(x + w, y - h);
    glTexCoord2f(1, 1);
    glVertex2f(x + w, y + h);
    glTexCoord2f(0, 1);
    glVertex2f(x - w, y + h);
    glEnd();
    glPopAttrib();
}

static char * placeName(int n)
{
    return((n == OWNPLACE) ? T(albumown) : (n == DAILYPLACE) ? T(albumdaily) : (n < maxLevels) ? levelNames[n] : T(albumother));
}

/* in the place of the numbers of the summary; returns 0 when it is their turn */

int showMemory(int score)
{
    char text[100];
    int n, turn = LISTTIME + memoryCount * SLIDETIME;

    if ((memoryCount == 0) || (slide % turn < LISTTIME))
	return(0);
    n = (slide % turn - LISTTIME) / SLIDETIME;
    if (shownMemory != n)
	{
	loaded = -1;	/* the album uses the same texture */
	if (!toTexture(memories[n].pixels, memories[n].wide, memories[n].high))
	    return(0);
	shownMemory = n;
	}
    wide = memories[n].wide;
    high = memories[n].high;
    drawPicture(0, -1.95, 4, 1.95);
    if (memories[n].kind == KEEPSAKE)
	snprintf(text, sizeof(text), "%s - %d/%d", placeName(memories[n].place), n + 1, memoryCount);
    else
	snprintf(text, sizeof(text), "%s, %s: %ld - %d/%d", placeName(memories[n].place), texts[TEXT_moment_combo + memories[n].kind][language],
		 memories[n].value, n + 1, memoryCount);
    showFittedSmall(-4.2, -4.45, 6, text);
    snprintf(text, sizeof(text), "score: %d", score);
    glColor3f(1, 0.9, 0.1);
    showFittedSmall(2.2, -4.45, 2.2, text);
    glColor3f(1, 1, 1);
    return(1);
}

static void describe(struct picture * p, char * text, int size)
{
    struct tm * t = localtime(&p->date);
    char date[32] = "";

    if (t != NULL)
	strftime(date, sizeof(date), "%d/%m/%Y %H:%M", t);
    if (p->kind == MOMENTCOMBO)
	snprintf(text, size, "%s: %ld", texts[TEXT_moment_combo][language], p->value);
    else if (p->kind >= 0)
	snprintf(text, size, "%s (%ld)", texts[TEXT_moment_combo + p->kind][language], p->value);
    else
	snprintf(text, size, "%s", T(captured));
    snprintf(text + strlen(text), size - strlen(text), "   %s", date);
}

/* the cities of the list which can be seen: the first one, by its number */

static int listFrom(void)
{
    int i, many, before = 0, first = 0;

    for (i = 0; i <= place; i++)
	{
	findPlace(i, &many);
	before += (many > 0);
	}
    for (i = 0; (i < NUMPLACES) && (before > ALBUMLINES); i++)
	{
	findPlace(i, &many);
	if (many > 0)
	    {
	    before -= 1;
	    first = i + 1;
	    }
	}
    return(first);
}

void showAlbumScreen(void)
{
    char text[120];
    int i, many, first, row = 0;

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_CULL_FACE);
    first = findPlace(place, &many);
    if ((count > 0) && (loaded != first + which))
	load(first + which);

    if (large && !bad)
	{
	glColor3f(0, 0, 0);
	glRectf(-20, -20, 20, 20);
	drawPicture(0, 0.2, 6.6, 4.75);
	glColor3f(1, 1, 1);
	describe(&pictures[first + which], text, sizeof(text));
	showSmall(-6.5, -5.05, text);
	glPopAttrib();
	return;
	}

    showPanel(-5, 5, -4.6, 3, lod);
    glColor3f(1, 1, 1);
    showTitle(2.4, T(albumtitle));
    if (count == 0)
	{
	showTitle(0.4, T(albumempty));
	showTitle(-0.3, T(albumhow));
	}
    else
	{
	for (i = listFrom(); (i < NUMPLACES) && (row < ALBUMLINES); i++)
	    {
	    findPlace(i, &many);
	    if (many == 0)
		continue;
	    if (i == place)
		glColor3f(1, 0.9, 0.1);
	    else
		glColor3f(1, 1, 1);
	    snprintf(text, sizeof(text), "%s (%d)", placeName(i), many);
	    showFittedSmall(LISTLEFT, LISTTOP - LISTSTEP * row, LISTRIGHT - LISTLEFT, text);
	    row += 1;
	    }
	findPlace(place, &many);
	if (bad)
	    {
	    glColor3f(1, 0.7, 0.1);
	    showSmall(-0.6, PICTUREY, T(albumbad));
	    }
	else
	    drawPicture(PICTUREX, PICTUREY, PICTUREW, PICTUREH);
	glColor3f(1, 1, 1);
	describe(&pictures[first + which], text, sizeof(text));
	snprintf(text + strlen(text), sizeof(text) - strlen(text), "   %d/%d", which + 1, many);
	showFittedSmall(PICTUREX - PICTUREW, -3.4, 2 * PICTUREW, text);
	}
    glColor3f(1, 1, 1);
    showFittedSmall(LISTLEFT, -4.2, 9.5, T(albumhelp));
    glPopAttrib();
}

void clickAlbum(float x, float y)
{
    int i, many, row = floor((LISTTOP + 0.3 - y) / LISTSTEP);

    if (large)
	large = 0;
    else if ((fabs(x) > 5) || (y > 3) || (y < -4.6))
	closeAlbum();
    else if (count == 0)
	return;
    else if (x > LISTRIGHT)
	{
	if (y < -3)
	    albumArrow((x < PICTUREX) ? GLUT_KEY_LEFT : GLUT_KEY_RIGHT);
	else
	    large = 1;
	}
    else if (row >= 0)
	for (i = listFrom(); i < NUMPLACES; i++)
	    {
	    findPlace(i, &many);
	    if ((many > 0) && (row-- == 0))
		{
		place = i;
		which = 0;
		return;
		}
	    }
}
