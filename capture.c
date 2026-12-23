/*
 * capture.c
 * the key F2 writes what is on the screen in a PNG file, in the directory
 * "captures" beside the scores
 */

#include <time.h>
#include "game.h"
#include "language.h"
#ifdef WIN32
    #include <direct.h>
#endif

#define CAPTUREDIR  "captures"

static int wanted;
static char lastFile[MAXPATH + 64];

void askCapture(void)
{
    wanted = 1;
}

/* for the tests */

char * lastCapture(void)
{
    return(lastFile);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a PNG file without any library: its lines are not compressed     */

static unsigned int crcTable[256];

static unsigned int crc(unsigned int value, const unsigned char * data, int size)
{
    unsigned int c;
    int i, k;

    if (crcTable[1] == 0)
	for (i = 0; i < 256; i++)
	    {
	    for (c = i, k = 0; k < 8; k++)
		c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1;
	    crcTable[i] = c;
	    }
    for (i = 0; i < size; i++)
	value = crcTable[(value ^ data[i]) & 255] ^ (value >> 8);
    return(value);
}

static void put4(unsigned char * p, unsigned int value)
{
    p[0] = value >> 24;
    p[1] = value >> 16;
    p[2] = value >> 8;
    p[3] = value;
}

static void writeChunk(FILE * f, const char * name, const unsigned char * data, int size)
{
    unsigned char head[8], tail[4];
    unsigned int c = 0xffffffffu;

    put4(head, size);
    memcpy(head + 4, name, 4);
    c = crc(c, head + 4, 4);
    c = crc(c, data, size);
    put4(tail, c ^ 0xffffffffu);
    fwrite(head, 1, 8, f);
    fwrite(data, 1, size, f);
    fwrite(tail, 1, 4, f);
}

/* the pixels go from the bottom to the top, as OpenGL gives them */

static int writePng(char * path, const unsigned char * pixels, int width, int height)
{
    static const unsigned char signature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    unsigned char header[13] = {0}, * data, * p;
    unsigned int a = 1, b = 0;
    int row = 3 * width + 1, i, y, bad;
    FILE * f;

    /* each line is a block, whose size must stay under 65536 */
    if (row > 65535)
	return(0);
    data = malloc(height * (row + 5) + 6);
    if (data == NULL)
	return(0);
    f = fopen(path, "wb");
    if (f == NULL)
	{
	free(data);
	return(0);
	}

    p = data;
    *p++ = 0x78;
    *p++ = 0x01;
    for (y = 0; y < height; y++)
	{
	*p++ = (y == height - 1);
	*p++ = row & 255;
	*p++ = row >> 8;
	*p++ = ~row & 255;
	*p++ = (~row >> 8) & 255;
	p[0] = 0;
	memcpy(p + 1, pixels + (height - 1 - y) * 3 * width, 3 * width);
	for (i = 0; i < row; i++)
	    {
	    a = (a + p[i]) % 65521;
	    b = (b + a) % 65521;
	    }
	p += row;
	}
    put4(p, (b << 16) | a);
    p += 4;

    put4(header, width);
    put4(header + 4, height);
    header[8] = 8;	/* bits */
    header[9] = 2;	/* red, green, blue */
    fwrite(signature, 1, 8, f);
    writeChunk(f, "IHDR", header, 13);
    writeChunk(f, "IDAT", data, p - data);
    writeChunk(f, "IEND", header, 0);
    free(data);
    bad = ferror(f);
    return((fclose(f) == 0) && !bad);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* once the image is complete, before it is shown                  */

void capture(void)
{
    static char said[120];
    static int count;
    unsigned char * pixels;
    time_t now = time(NULL);
    struct tm * t = localtime(&now);
    char date[32] = "0", name[64];
    GLint size[4];

    if (!wanted)
	return;
    wanted = 0;

    glGetIntegerv(GL_VIEWPORT, size);
    pixels = malloc(3 * size[2] * size[3]);
    if (pixels == NULL)
	return;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, size[2], size[3], GL_RGB, GL_UNSIGNED_BYTE, pixels);

    if (t != NULL)
	strftime(date, sizeof(date), "%Y%m%d-%H%M%S", t);
    snprintf(name, sizeof(name), "battalion-%s-%d.png", date, ++count);
    besideScores(lastFile, sizeof(lastFile), CAPTUREDIR);
#ifdef WIN32
    _mkdir(lastFile);
#else
    mkdir(lastFile, 0755);
#endif
    snprintf(lastFile + strlen(lastFile), sizeof(lastFile) - strlen(lastFile), "/%s", name);

    if (writePng(lastFile, pixels, size[2], size[3]))
	{
	snprintf(said, sizeof(said), "%s: %s", T(captured), name);
#ifdef __EMSCRIPTEN__
	giveFile(lastFile, name);
	remove(lastFile);
#endif
	}
    else
	snprintf(said, sizeof(said), "%s", T(nocapture));
    free(pixels);
    announce(said);
}
