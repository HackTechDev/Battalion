/*
 * style.c
 * the look of the whole game: a comic, an old film, or neon lights. The image
 * goes into a texture, a small copy of it is read, which gives the edges and
 * the tones, and both are drawn again. Nothing of the game changes, and the
 * texts are written over it. The filters of photo.c are for one picture
 */

#include "game.h"

#define SMALLWIDTH  640	    /* of the copy which is read */
#define MAXTEXTURE  4096

enum { PLAIN, COMIC, OLDFILM, NEON };

int style;		    /* a setting */

static GLuint whole, small;	/* the textures */
static int wholeWidth, wholeHeight, smallWidth, smallHeight;	/* powers of two */
static unsigned char * pixels, * result;
static int room;

static int powerOfTwo(int n)
{
    int p = 64;

    while (p < n)
	p *= 2;
    return(p);
}

/* a texture as large as this, without any content; the image of a browser */
/* has no transparency, and can only be copied into a GL_RGB one            */

static void prepare(GLuint * texture, int * width, int * height, int w, int h, int format)
{
    w = powerOfTwo(w);
    h = powerOfTwo(h);
    if (*texture == 0)
	glGenTextures(1, texture);
    glBindTexture(GL_TEXTURE_2D, *texture);
    if ((w == *width) && (h == *height))
	return;
    *width = w;
    *height = h;
    glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
}

/* the texture, from the corner to these places of the image (0 to 1) */

static void sheet(float s, float t, float x, float y, float dx, float dy)
{
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);
    glVertex2f(dx, dy);
    glTexCoord2f(s, 0);
    glVertex2f(x + dx, dy);
    glTexCoord2f(s, t);
    glVertex2f(x + dx, y + dy);
    glTexCoord2f(0, t);
    glVertex2f(dx, y + dy);
    glEnd();
}

/* how much the color changes to the right and above, from 0 to 255 */

static int edge(const unsigned char * p, int line)
{
    int a = abs(p[0] - p[4]) + abs(p[1] - p[5]) + abs(p[2] - p[6]);
    int b = abs(p[0] - p[line]) + abs(p[1] - p[line + 1]) + abs(p[2] - p[line + 2]);

    a = 3 * ((a > b) ? a : b) - 90;
    return((a < 0) ? 0 : (a > 255) ? 255 : a);
}

static int light(const unsigned char * p)
{
    return((77 * p[0] + 150 * p[1] + 29 * p[2]) >> 8);
}

/* black lines, and dots in the shadows */

static void drawComic(int w, int h)
{
    const unsigned char * p;
    unsigned char * r;
    int i, j, e, shade;

    for (j = 0; j < h; j++)
	for (i = 0; i < w; i++)
	    {
	    p = pixels + 4 * (j * w + i);
	    r = result + 4 * (j * w + i);
	    e = ((i < w - 1) && (j < h - 1)) ? edge(p, 4 * w) : 0;
	    shade = 0;
	    if ((light(p) < 90) && (((i + j) % 4) == 0) && (((i - j) & 3) == 0))
		shade = 110;
	    r[0] = r[1] = r[2] = 0;
	    r[3] = (e > shade) ? e : shade;
	    }
}

/* only the edges, in their own color */

static void drawNeon(int w, int h)
{
    const unsigned char * p;
    unsigned char * r;
    int i, j, k, e, most, least;

    for (j = 0; j < h; j++)
	for (i = 0; i < w; i++)
	    {
	    p = pixels + 4 * (j * w + i);
	    r = result + 4 * (j * w + i);
	    e = ((i < w - 1) && (j < h - 1)) ? edge(p, 4 * w) : 0;
	    most = (p[0] > p[1]) ? p[0] : p[1];
	    most = (p[2] > most) ? p[2] : most;
	    least = (p[0] < p[1]) ? p[0] : p[1];
	    least = (p[2] < least) ? p[2] : least;
	    /* the greys become blue */
	    for (k = 0; k < 3; k++)
		r[k] = (most - least < 25) ? e * (90 + 80 * k) / 255 : e * (p[k] - least) / (most - least);
	    r[3] = 255;
	    }
}

/* grey, a little brown, with dust, scratches and dark corners */

static void drawFilm(int w, int h)
{
    static int scratch, until;
    const unsigned char * p;
    unsigned char * r;
    unsigned int noise = drawRand();
    int i, j, v;
    float x, y, flicker = 1 - 0.08 * flashLight() * (drawRand() % 100) / 100.0;

    if (--until < 0)
	{
	scratch = drawRand() % (2 * w);	/* there is none half of the time */
	until = 5 + drawRand() % 40;
	}
    for (j = 0; j < h; j++)
	{
	y = 2.0 * j / h - 1;
	for (i = 0; i < w; i++)
	    {
	    p = pixels + 4 * (j * w + i);
	    r = result + 4 * (j * w + i);
	    noise = noise * 1103515245u + 12345u;
	    x = 2.0 * i / w - 1;
	    v = light(p) + (int) ((noise >> 16) % 25) - 12;
	    if (i == scratch)
		v += 70;
	    v *= flicker * (1.08 - 0.32 * (x * x + y * y));
	    v = (v < 0) ? 0 : (v > 255) ? 255 : v;
	    r[0] = v;
	    r[1] = v * 235 / 255;
	    r[2] = v * 200 / 255;
	    r[3] = 255;
	    }
	}
    /* a few specks of dust */
    for (i = 0; i < 4; i++)
	{
	j = drawRand() % (w * h - 1);
	memset(result + 4 * j, (i % 2) ? 230 : 20, 7);
	}
}

/* the image is finished, but for the texts */

void applyStyle(void)
{
    GLint size[4];
    int w, h;
    float s, t, u, v;

    if ((style == PLAIN) || mode3D || (lod == -1) || editing)
	return;
    glGetIntegerv(GL_VIEWPORT, size);
    if ((size[2] < 64) || (size[3] < 64) || (size[2] > MAXTEXTURE) || (size[3] > MAXTEXTURE))
	return;
    w = (size[2] < SMALLWIDTH) ? size[2] : SMALLWIDTH;
    h = size[3] * w / size[2];
    if (h > size[3])
	h = size[3];
    if (4 * w * h > room)
	{
	free(pixels);
	free(result);
	room = 4 * w * h;
	pixels = malloc(room);
	result = malloc(room);
	}
    if ((pixels == NULL) || (result == NULL))
	{
	room = 0;
	return;
	}

    glPushAttrib(GL_ENABLE_BIT | GL_TRANSFORM_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_POLYGON_BIT | GL_TEXTURE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 1, 0, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glColor4f(1, 1, 1, 1);

    prepare(&whole, &wholeWidth, &wholeHeight, size[2], size[3], GL_RGB);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, size[0], size[1], size[2], size[3]);
    s = (float) size[2] / wholeWidth;
    t = (float) size[3] / wholeHeight;

    /* the small copy, in the corner for a moment */
    if (w < size[2])
	sheet(s, t, (float) w / size[2], (float) h / size[3], 0, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glReadPixels(size[0], size[1], w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    if (style == COMIC)
	drawComic(w, h);
    else if (style == NEON)
	drawNeon(w, h);
    else
	drawFilm(w, h);

    if (style != OLDFILM)
	{
	if (style == NEON)
	    glColor4f(0.16, 0.14, 0.26, 1);
	else
	    glColor4f(0.72, 0.72, 0.72, 1);
	sheet(s, t, 1, 1, 0, 0);
	glColor4f(1, 1, 1, 1);
	glEnable(GL_BLEND);
	if (style == COMIC)
	    {
	    /* more contrast, but the texts must be seen on the sky */
	    glBlendFunc(GL_DST_COLOR, GL_ONE);
	    glColor4f(0.3, 0.3, 0.3, 1);
	    sheet(s, t, 1, 1, 0, 0);
	    glColor4f(1, 1, 1, 1);
	    }
	}

    prepare(&small, &smallWidth, &smallHeight, w, h, GL_RGBA);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, result);
    /* not the border, where the texture has nothing beside it */
    u = (w - 0.5) / smallWidth;
    v = (h - 0.5) / smallHeight;
    if (style == COMIC)
	{
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	sheet(u, v, 1, 1, 0, 0);
	}
    else if (style == OLDFILM)
	sheet(u, v, 1, 1, 0, 0);
    else
	{
	glBlendFunc(GL_ONE, GL_ONE);
	sheet(u, v, 1, 1, 0, 0);
	/* a halo around the lines */
	glColor4f(0.3, 0.3, 0.3, 1);
	sheet(u, v, 1, 1, 0.003, 0);
	sheet(u, v, 1, 1, -0.003, 0);
	sheet(u, v, 1, 1, 0, 0.004);
	sheet(u, v, 1, 1, 0, -0.004);
	}

    glBindTexture(GL_TEXTURE_2D, 0);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
}
