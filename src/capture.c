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
#define MAXSIDE	    16384	/* of a picture which is read */
#ifdef __EMSCRIPTEN__
#define KEPTWIDTH   640		/* of the one which stays in the browser */
#endif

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

int writePng(char * path, const unsigned char * pixels, int width, int height)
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

static unsigned int get4(const unsigned char * p)
{
    return(((unsigned int) p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
}

/* the pictures of writePng() only: the others would need the whole library. */
/* Returns the pixels, from the bottom to the top, or NULL                   */

unsigned char * readPng(const char * path, int * width, int * height)
{
    unsigned char head[41], line[5], * pixels = NULL;
    int row, y, good;
    FILE * f = fopen(path, "rb");

    if (f == NULL)
	return(NULL);
    good = (fread(head, 1, 41, f) == 41) && !memcmp(head + 1, "PNG", 3) && !memcmp(head + 12, "IHDR", 4)
	   && (head[24] == 8) && (head[25] == 2) && (head[28] == 0) && !memcmp(head + 37, "IDAT", 4);
    if (good)
	{
	*width = get4(head + 16);
	*height = get4(head + 20);
	good = (*width > 0) && (*width <= MAXSIDE) && (*height > 0) && (*height <= MAXSIDE)
	       && (get4(head + 33) == (unsigned int) *height * (3 * *width + 6) + 6)
	       && (fread(line, 1, 2, f) == 2) && (line[0] == 0x78);
	}
    if (good)
	pixels = malloc(3 * *width * *height);
    row = good ? 3 * *width + 1 : 0;
    good = (pixels != NULL);
    for (y = 0; good && (y < *height); y++)
	/* a block for each line, which has no filter */
	good = (fread(line, 1, 5, f) == 5) && (line[0] < 2) && (line[1] + 256 * line[2] == row) && (fgetc(f) == 0)
	       && (fread(pixels + 3 * *width * (*height - 1 - y), 1, row - 1, f) == (size_t) row - 1);
    fclose(f);
    if (!good)
	{
	free(pixels);
	pixels = NULL;
	}
    return(pixels);
}

/* a copy which is not wider; the sizes become its own */

unsigned char * shrinkPicture(const unsigned char * pixels, int * width, int * height, int widest)
{
    int w = (*width > widest) ? widest : *width, h = (long) *height * w / *width;
    int x, y, i, j, k, x1, x2, y1, y2, sum;
    unsigned char * small;

    if (h < 1)
	h = 1;
    small = malloc(3 * w * h);
    if (small == NULL)
	return(NULL);
    for (y = 0; y < h; y++)
	for (x = 0; x < w; x++)
	    {
	    x1 = (long) x * *width / w;
	    x2 = (long) (x + 1) * *width / w;
	    y1 = (long) y * *height / h;
	    y2 = (long) (y + 1) * *height / h;
	    for (k = 0; k < 3; k++)
		{
		for (sum = 0, j = y1; j < y2; j++)
		    for (i = x1; i < x2; i++)
			sum += pixels[3 * (j * *width + i) + k];
		small[3 * (y * w + x) + k] = sum / ((x2 - x1) * (y2 - y1));
		}
	    }
    *width = w;
    *height = h;
    return(small);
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
#ifdef __EMSCRIPTEN__
    unsigned char * small;
#endif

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
    snprintf(name, sizeof(name), "battalion-%s-%d-c%02d.png", date, ++count, albumPlace());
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
	small = shrinkPicture(pixels, &size[2], &size[3], KEPTWIDTH);
	if (small != NULL)
	    writePng(lastFile, small, size[2], size[3]);
	free(small);
#endif
	}
    else
	snprintf(said, sizeof(said), "%s", T(nocapture));
    free(pixels);
    announce(said);
}
