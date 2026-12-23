/*
 * web.c
 * what the browser lacks: the start of gl4es, which translates the old OpenGL
 * for WebGL, and the functions of GLU and GLUT used by the game. It is only
 * compiled by "make web", see INSTALL_WEB.md
 */

#ifdef __EMSCRIPTEN__

#include <stdlib.h>
#include <emscripten.h>
#include <emscripten/html5.h>

#include "game.h"

#define CANVAS "#canvas"

void initialize_gl4es(void);
static void readPad(void);

/* after the creation of the window, and before any function of OpenGL */

void startWeb(void)
{
    /* with these buffers WebGL refuses to draw the display lists */
    setenv("LIBGL_USEVBO", "0", 1);
    setenv("LIBGL_NOBANNER", "1", 1);
    initialize_gl4es();
}

/* the image has as many pixels as its place in the page */

static EM_BOOL resized(int type, const EmscriptenUiEvent * event, void * data)
{
    double width, height;

    if (emscripten_get_element_css_size(CANVAS, &width, &height) != EMSCRIPTEN_RESULT_SUCCESS)
	return(EM_FALSE);
    emscripten_set_canvas_element_size(CANVAS, (int) width, (int) height);
    reshape((int) width, (int) height);
    return(EM_TRUE);
}

static int stopped;

/* before the files are replaced by those of another browser: the page is */
/* then loaded again, see replaceSaves() in tools/web.js                  */

EMSCRIPTEN_KEEPALIVE void stopWeb(void)
{
    stopped = 1;
    emscripten_cancel_main_loop();
}

/* a page may be closed without any warning once it is hidden */

static EM_BOOL hiddenOrShown(int type, const EmscriptenVisibilityChangeEvent * event, void * data)
{
    if (event->hidden && !stopped)
	saveStats();

    /* the game stops when it is hidden, so must the music */
    EM_ASM({
	var sound = AL.currentCtx && AL.currentCtx.audioCtx;

	if (sound && $0 && (sound.state == 'running'))
	    {
	    AL.heldByPage = true;
	    sound.suspend();
	    }
	else if (sound && !$0 && AL.heldByPage)
	    {
	    AL.heldByPage = false;
	    sound.resume();
	    }
    }, event->hidden);
    return(EM_FALSE);
}

/* the key which is released in another window is never known */

static EM_BOOL lostFocus(int type, const EmscriptenFocusEvent * event, void * data)
{
    keycontrol = 0;
    return(EM_FALSE);
}

/* what the tests of tests/web read, in this order */

EMSCRIPTEN_KEEPALIVE double webState(int what)
{
    switch (what)
	{
	case 0:	return(mode);
	case 1:	return(Googelon.monster);
	case 2:	return(fabs(globalxshift) + fabs(globalzshift));
	case 3:	return(difficulty);
	case 4:	return(gameMode);
	case 5:	return(ownBuildings());
	case 6:	return(keycontrol);
	case 7:	return(showOptions);
	case 8:	return(editing);
	case 9:	return(Googelon.headHorzRotate);
	case 10: return(mainCounter);
	case 11: return(viewW);
	case 12: return(viewH);
	case 13: return(driveState());
	case 14: return(replayStep());
	case 15: return(replayBroken());
	default: return(-1);
	}
}

/* the browser calls this before each image */

static void nextImage(void)
{
    readPad();
    id();
}

/* this never returns */

void runWeb(void)
{
    /* the page was opened with the link of a city, see tools/web.js */
    if (EM_ASM_INT({ return FS.analyzePath('/linked.city').exists ? 1 : 0; }))
	{
	receiveCity("/linked.city");
	loadModeScores();
	}
    resized(0, NULL, NULL);
    emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, EM_FALSE, resized);
    emscripten_set_visibilitychange_callback(NULL, EM_FALSE, hiddenOrShown);
    emscripten_set_blur_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, EM_FALSE, lostFocus);
    emscripten_set_main_loop(nextImage, 0, 1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the mouse: the browser must lock the pointer, or it leaves the page */

void lockPointer(int lock)
{
    if (lock)
	emscripten_request_pointerlock(CANVAS, 1);
    else
	emscripten_exit_pointerlock();
}

int pointerLocked(void)
{
    EmscriptenPointerlockChangeEvent state;

    return((emscripten_get_pointerlock_status(&state) == EMSCRIPTEN_RESULT_SUCCESS) && state.isActive);
}

/* once it is locked, its place is only a count of the movements */

void glutWarpPointer(int x, int y)
{
    EM_ASM({ Browser.mouseX = $0; Browser.mouseY = $1; }, x, y);
}

/* the browser has its own full screen, with the button of the page */

void glutGameModeString(const char * mode)
{
}

int glutGameModeGet(GLenum what)
{
    return(0);
}

int glutEnterGameMode(void)
{
    return(0);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the gamepad: it may be plugged at any time                       */

static void (* padFunction)(unsigned int, int, int, int);

int glutDeviceGet(GLenum what)
{
    return(what == GLUT_HAS_JOYSTICK);
}

void glutJoystickFunc(void (* function)(unsigned int, int, int, int), int interval)
{
    padFunction = function;
}

static void readPad(void)
{
    /* the fingers, see tools/web.html */
    static int touched;
    /* the buttons of the browser, in the order of enum pad (input.c) */
    static const int order[] = {0, 1, 2, 3, 4, 5, 8, 9, 10, 11, 7, 6};
    static int plugged;
    EmscriptenGamepadEvent pad;
    int i, j, x, y, buttons = 0;

    if (padFunction == NULL)
	return;
    if (EM_ASM_INT({ return touchPad.active ? 1 : 0; }) || touched)
	{
	touched = EM_ASM_INT({ return touchPad.active ? 1 : 0; });
	padFunction(EM_ASM_INT({ var b = touchPad.buttons | touchPad.pressed; touchPad.pressed = 0; return b; }), EM_ASM_INT({ return touchPad.x * 1000; }), EM_ASM_INT({ return touchPad.y * 1000; }), 0);
	return;
	}
    if ((emscripten_sample_gamepad_data() != EMSCRIPTEN_RESULT_SUCCESS))
	return;
    for (i = 0; i < emscripten_get_num_gamepads(); i++)
	{
	if ((emscripten_get_gamepad_status(i, &pad) != EMSCRIPTEN_RESULT_SUCCESS) || !pad.connected || (pad.numAxes < 2))
	    continue;
	for (j = 0; j < (int) (sizeof(order) / sizeof(order[0])); j++)
	    if ((order[j] < pad.numButtons) && pad.digitalButton[order[j]])
		buttons |= 1 << j;
	x = pad.axis[0] * 1000;
	y = pad.axis[1] * 1000;
	/* the cross does the same as the stick */
	if (!strcmp(pad.mapping, "standard") && (pad.numButtons > 15))
	    {
	    x = pad.digitalButton[14] ? -1000 : pad.digitalButton[15] ? 1000 : x;
	    y = pad.digitalButton[12] ? -1000 : pad.digitalButton[13] ? 1000 : y;
	    }
	plugged = 1;
	padFunction(buttons, x, y, 0);
	return;
	}
    /* nothing stays held when it is unplugged */
    if (plugged)
	padFunction(0, 0, 0, 0);
    plugged = 0;
}

/* already done by the GLUT of Emscripten */

void glutIgnoreKeyRepeat(int ignore)
{
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* ALUT: the sound itself is played by the OpenAL of Emscripten     */

void alutInit(int * argc, char ** argv)
{
    ALCdevice * device = alcOpenDevice(NULL);

    if (device == NULL)
	return;
    alcMakeContextCurrent(alcCreateContext(device, NULL));

    /* several loud sounds together would crackle: this OpenAL has no limiter */
    EM_ASM({
	var context = AL.currentCtx;
	var limiter;

	if (!context)
	    return;
	limiter = context.audioCtx.createDynamicsCompressor();
	limiter.threshold.value = -12;
	limiter.knee.value = 6;
	limiter.ratio.value = 20;
	limiter.attack.value = 0.002;
	limiter.release.value = 0.2;
	context.gain.disconnect();
	context.gain.connect(limiter);
	limiter.connect(context.audioCtx.destination);
    });
}

void alutExit(void)
{
    ALCcontext * context = alcGetCurrentContext();
    ALCdevice * device;

    if (context == NULL)
	return;
    device = alcGetContextsDevice(context);
    alcMakeContextCurrent(NULL);
    alcDestroyContext(context);
    alcCloseDevice(device);
}

int soundReady(void)
{
    return(EM_ASM_INT({ return AL.currentCtx && (AL.currentCtx.audioCtx.state == 'running') ? 1 : 0; }));
}

static unsigned int littleEndian(const unsigned char * p, int size)
{
    unsigned int value = 0;

    while (size-- > 0)
	value = (value << 8) | p[size];
    return(value);
}

/* PCM only; *data is not changed if the file cannot be read */

void alutLoadWAVFile(const char * path, ALenum * format, void ** data, ALsizei * size, ALsizei * freq, ALboolean * loop)
{
    FILE * f = fopen(path, "rb");
    unsigned char head[16];
    unsigned int length;
    int channels = 0, bits = 0;
    void * samples;

    *loop = AL_FALSE;
    if (f == NULL)
	return;
    if ((fread(head, 1, 12, f) == 12) && !memcmp(head, "RIFF", 4) && !memcmp(head + 8, "WAVE", 4))
	while (fread(head, 1, 8, f) == 8)
	    {
	    length = littleEndian(head + 4, 4);
	    if (!memcmp(head, "fmt ", 4) && (length >= 16))
		{
		if ((fread(head, 1, 16, f) != 16) || (littleEndian(head, 2) != 1))
		    break;
		channels = littleEndian(head + 2, 2);
		*freq = littleEndian(head + 4, 4);
		bits = littleEndian(head + 14, 2);
		length -= 16;
		}
	    else if (!memcmp(head, "data", 4))
		{
		if ((channels < 1) || (channels > 2) || ((bits != 8) && (bits != 16)) ||
		    ((samples = malloc(length)) == NULL))
		    break;
		*size = fread(samples, 1, length, f);
		*size -= *size % (channels * bits / 8);
		*format = (channels == 1) ? ((bits == 8) ? AL_FORMAT_MONO8 : AL_FORMAT_MONO16) :
					    ((bits == 8) ? AL_FORMAT_STEREO8 : AL_FORMAT_STEREO16);
		*data = samples;
		break;
		}
	    /* the parts always have an even size */
	    fseek(f, length + (length & 1), SEEK_CUR);
	    }
    fclose(f);
}

void alutUnloadWAV(ALenum format, void * data, ALsizei size, ALsizei freq)
{
    free(data);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* GLU: the matrices                                                */

void gluPerspective(GLdouble angle, GLdouble aspect, GLdouble zNear, GLdouble zFar)
{
    GLdouble top = zNear * tan(angle * PI / 360);

    glFrustum(-top * aspect, top * aspect, -top, top, zNear, zFar);
}

static void normalize(GLdouble v[3])
{
    GLdouble n = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    int i;

    for (i = 0; (n > 0) && (i < 3); i++)
	v[i] /= n;
}

static void cross(const GLdouble a[3], const GLdouble b[3], GLdouble out[3])
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

void gluLookAt(GLdouble eyeX, GLdouble eyeY, GLdouble eyeZ, GLdouble atX, GLdouble atY, GLdouble atZ,
	       GLdouble upX, GLdouble upY, GLdouble upZ)
{
    GLdouble forward[3] = {atX - eyeX, atY - eyeY, atZ - eyeZ}, up[3] = {upX, upY, upZ}, side[3];
    GLdouble m[16] = {0};
    int i;

    normalize(forward);
    cross(forward, up, side);
    normalize(side);
    cross(side, forward, up);
    for (i = 0; i < 3; i++)
	{
	m[4 * i]     = side[i];
	m[4 * i + 1] = up[i];
	m[4 * i + 2] = -forward[i];
	}
    m[15] = 1;
    glMultMatrixd(m);
    glTranslated(-eyeX, -eyeY, -eyeZ);
}

/* the inverse of a matrix, by elimination; returns 0 if there is none */

static int invert(const GLdouble in[16], GLdouble out[16])
{
    GLdouble a[4][8], t;
    int i, j, k, best;

    for (i = 0; i < 4; i++)
	for (j = 0; j < 4; j++)
	    {
	    a[i][j] = in[4 * j + i];
	    a[i][j + 4] = (i == j);
	    }
    for (i = 0; i < 4; i++)
	{
	best = i;
	for (j = i + 1; j < 4; j++)
	    if (fabs(a[j][i]) > fabs(a[best][i]))
		best = j;
	if (a[best][i] == 0)
	    return(0);
	for (k = 0; k < 8; k++)
	    {
	    t = a[i][k];
	    a[i][k] = a[best][k];
	    a[best][k] = t;
	    }
	t = a[i][i];
	for (k = 0; k < 8; k++)
	    a[i][k] /= t;
	for (j = 0; j < 4; j++)
	    if (j != i)
		{
		t = a[j][i];
		for (k = 0; k < 8; k++)
		    a[j][k] -= t * a[i][k];
		}
	}
    for (i = 0; i < 4; i++)
	for (j = 0; j < 4; j++)
	    out[4 * j + i] = a[i][j + 4];
    return(1);
}

GLint gluUnProject(GLdouble winX, GLdouble winY, GLdouble winZ, const GLdouble * model, const GLdouble * proj,
		   const GLint * view, GLdouble * x, GLdouble * y, GLdouble * z)
{
    GLdouble both[16], inverse[16], in[4], out[4];
    int i, j, k;

    for (i = 0; i < 4; i++)
	for (j = 0; j < 4; j++)
	    for (both[4 * j + i] = 0, k = 0; k < 4; k++)
		both[4 * j + i] += proj[4 * k + i] * model[4 * j + k];
    if (!invert(both, inverse))
	return(GL_FALSE);
    in[0] = 2 * (winX - view[0]) / view[2] - 1;
    in[1] = 2 * (winY - view[1]) / view[3] - 1;
    in[2] = 2 * winZ - 1;
    in[3] = 1;
    for (i = 0; i < 4; i++)
	for (out[i] = 0, k = 0; k < 4; k++)
	    out[i] += inverse[4 * k + i] * in[k];
    if (out[3] == 0)
	return(GL_FALSE);
    *x = out[0] / out[3];
    *y = out[1] / out[3];
    *z = out[2] / out[3];
    return(GL_TRUE);
}

const GLubyte * gluErrorString(GLenum error)
{
    static char text[32];

    snprintf(text, sizeof(text), "OpenGL error 0x%x", error);
    return((const GLubyte *) text);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* GLU: the textures and the round shapes, only filled ones         */

GLint gluBuild2DMipmaps(GLenum target, GLint components, GLsizei width, GLsizei height, GLenum format,
			GLenum type, const void * data)
{
    int size = (format == GL_RGBA) ? 4 : (format == GL_RGB) ? 3 : 1, wide = 1, high = 1, x, y, k;
    const unsigned char * from = data, * p, * q, * r, * s;
    unsigned char * scaled, * to;
    float fx, fy;

    /* WebGL only repeats the textures whose sizes are powers of two */
    while (wide < width)
	wide *= 2;
    while (high < height)
	high *= 2;
    scaled = to = malloc(wide * high * size);
    if (scaled == NULL)
	return(GL_OUT_OF_MEMORY);
    for (y = 0; y < high; y++)
	for (x = 0; x < wide; x++)
	    {
	    fx = (float) x * width / wide;
	    fy = (float) y * height / high;
	    p = from + size * ((int) fy * width + (int) fx);
	    q = ((int) fx + 1 < width) ? p + size : p;
	    r = ((int) fy + 1 < height) ? p + size * width : p;
	    s = r + (q - p);
	    fx -= (int) fx;
	    fy -= (int) fy;
	    for (k = 0; k < size; k++)
		*to++ = (1 - fy) * ((1 - fx) * p[k] + fx * q[k]) + fy * ((1 - fx) * r[k] + fx * s[k]);
	    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(target, GL_GENERATE_MIPMAP, GL_TRUE);
    glTexImage2D(target, 0, format, wide, high, 0, format, type, scaled);
    free(scaled);
    return(0);
}

/* the game never changes the settings of a quadric: there is nothing in it */

GLUquadric * gluNewQuadric(void)
{
    static int unused;

    return((GLUquadric *) &unused);
}

void gluDeleteQuadric(GLUquadric * quadric)
{
}

void gluDisk(GLUquadric * quadric, GLdouble inner, GLdouble outer, GLint slices, GLint loops)
{
    int i;

    glNormal3f(0, 0, 1);
    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= slices; i++)
	{
	float s = sin(i * TWOPI / slices), c = cos(i * TWOPI / slices);

	glVertex3f(outer * s, outer * c, 0);
	glVertex3f(inner * s, inner * c, 0);
	}
    glEnd();
}

void gluSphere(GLUquadric * quadric, GLdouble radius, GLint slices, GLint stacks)
{
    int i, j, k;

    for (j = 0; j < stacks; j++)
	{
	glBegin(GL_QUAD_STRIP);
	for (i = 0; i <= slices; i++)
	    for (k = 1; k >= 0; k--)
		{
		float a = (j + k) * PI / stacks, r = sin(a), s = sin(i * TWOPI / slices), c = cos(i * TWOPI / slices);

		glNormal3f(r * s, r * c, cos(a));
		glVertex3f(radius * r * s, radius * r * c, radius * cos(a));
		}
	glEnd();
	}
}

#endif

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a city in the address of the page, for a friend                 */

void shareCity(const char * path)
{
    EM_ASM({
	shareCity(UTF8ToString($0));
    }, path);
}

EMSCRIPTEN_KEEPALIVE void linkCopied(void)
{
    cityLinked();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the image and the sound of the page in a file, see tools/web.js  */

void recordVideo(int on)
{
    EM_ASM({
	recordVideo($0);
    }, on);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the browser downloads a file of the game                        */

void giveFile(const char * path, const char * name)
{
    EM_ASM({
	giveFile(UTF8ToString($0), UTF8ToString($1));
    }, path, name);
}
