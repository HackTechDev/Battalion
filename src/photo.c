/*
 * photo.c
 * the photo mode: the game stops, the camera turns freely, and the player
 * chooses the hour, the weather and a filter before keeping the image
 *
 * Nothing of the game changes: the sky is given back at the end.
 */

#include "game.h"
#include "language.h"

enum filter { FILTERNONE, FILTERSEPIA, FILTERGREY, FILTERCOMIC, FILTERFILM, FILTERNIGHT, NUMFILTERS };

int photoMode;
static int filter, hour;	/* hour: -1 = as it is */
static int keptSky, wasPaused;
static int asked;		/* the image goes without the texts */
static int taken;		/* the news tell where it is */

int photoHour(void)
{
    return(photoMode ? hour : -1);
}

int photoFilter(void)
{
    return(photoMode ? filter : 0);
}

void startPhoto(void)
{
    if (photoMode || (mode != PLAYMODE) || editing || onHold() || filming())
	return;
    photoMode = 1;
    filter = FILTERNONE;
    hour = -1;
    asked = taken = 0;
    keptSky = currentSky();
    keycontrol = 0;
    if (replaying())
	wasPaused = freezeReplay(1);
    else
	{
	wasPaused = paused;
	paused = 1;
	}
    aimPhoto();
}

void endPhoto(void)
{
    if (!photoMode)
	return;
    photoMode = 0;
    setSky(keptSky);
    if (replaying())
	freezeReplay(wasPaused);
    else
	paused = wasPaused;
    releaseCamera();
}

/* the keys which are not those of the camera */

void photoKey(int key)
{
    switch (key)
	{
	case 'h':	hour = (hour + 2) % (NUMSKIES + 1) - 1;
			setSky((hour < 0) ? keptSky : hour);
			break;
	case 'f':	filter = (filter + 1) % NUMFILTERS;
			break;
	case 13:
	case ' ':	asked = taken = 1;
			askCapture();
			break;
	case 27:
	case 'p':	endPhoto();
			break;
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the filters change the pixels one by one: the fixed pipeline     */
/* cannot do it, but the image does not move much                   */

static int limit(float v)
{
    return((v < 0) ? 0 : (v > 255) ? 255 : v);
}

static void change(unsigned char * p, float x, float y, unsigned int noise)
{
    float r = p[0], g = p[1], b = p[2], grey = 0.3 * r + 0.59 * g + 0.11 * b, edge = x * x + y * y;

    switch (filter)
	{
	case FILTERSEPIA:
	    r = grey * 1.08 + 18;
	    g = grey * 0.9 + 6;
	    b = grey * 0.68;
	    break;
	case FILTERGREY:
	    r = g = b = (grey - 128) * 1.25 + 128;
	    break;
	case FILTERCOMIC:
	    r = floor(r / 52 + 0.5) * 52 * 1.1;
	    g = floor(g / 52 + 0.5) * 52 * 1.1;
	    b = floor(b / 52 + 0.5) * 52 * 1.1;
	    break;
	case FILTERFILM:	/* an old film: grain and dark corners */
	    grey = (grey - 128) * 1.3 + 128 + (int) (noise % 41) - 20;
	    grey *= 1.05 - 0.45 * edge;
	    r = grey + 8;
	    g = grey + 3;
	    b = grey - 8;
	    break;
	case FILTERNIGHT:	/* the glasses of a soldier */
	    grey = grey * 1.3 + 20 + (int) (noise % 31) - 15;
	    grey *= 1.1 - 0.6 * edge;
	    r = 0.15 * grey;
	    g = grey;
	    b = 0.2 * grey;
	    break;
	}
    p[0] = limit(r);
    p[1] = limit(g);
    p[2] = limit(b);
}

/* over the world, under the texts */

void applyFilter(void)
{
    static unsigned char * pixels;
    static int room;
    unsigned int noise = 1;
    GLint size[4];
    int i, j, n;

    if (!photoMode || (filter == FILTERNONE))
	return;
    glGetIntegerv(GL_VIEWPORT, size);
    n = 4 * size[2] * size[3];
    if (n > room)
	{
	free(pixels);
	pixels = malloc(n);
	room = (pixels == NULL) ? 0 : n;
	}
    if (pixels == NULL)
	return;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glReadPixels(size[0], size[1], size[2], size[3], GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    for (j = 0; j < size[3]; j++)
	for (i = 0; i < size[2]; i++)
	    {
	    noise = noise * 1103515245u + 12345u;
	    change(pixels + 4 * (j * size[2] + i), 2.0 * i / size[2] - 1, 2.0 * j / size[3] - 1, noise >> 16);
	    }

    glPushAttrib(GL_ENABLE_BIT | GL_TRANSFORM_BIT | GL_CURRENT_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glColor3f(1, 1, 1);
    glRasterPos2f(-1, -1);
    glDrawPixels(size[2], size[3], GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
}

/* what the keys do; nothing on the image which is kept */

void showPhoto(void)
{
    char line[120];

    if (asked)
	{
	asked = 0;
	return;
	}
    glColor3f(1, 1, 0.3);
    snprintf(line, sizeof(line), "H-%s: %s   F-%s: %s", T(hourword),
	     (hour < 0) ? T(asitis) : texts[TEXT_sky_day + hour][language], T(filterword), texts[TEXT_filter_none + filter][language]);
    showSmall(-6.6, -3.9, line);
    glColor3f(1, 1, 1);
    showSmall(-6.6, -4.3, T(replayhelp));
    showSmall(-6.6, -4.7, T(photohelp));
    if (taken && (currentNews() != NULL))
	showSmall(-6.6, 4.6, (char *) currentNews());
}
