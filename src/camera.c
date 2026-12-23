/*
 * camera.c
 * the mouse turns the camera around the monster and brings it nearer, when it
 * does not drive the monster. Drawn only: the view of the game stays as it was,
 * and the camera goes back to it by itself when the monster walks
 */

#include "game.h"

#define DRAGYAW	    3		/* tenths of a degree for each pixel */
#define DRAGTILT    2
#define WHEELSTEP   0.6
#define NEAREST	    5
#define FARTHEST    -8
#define LOWEST	    30		/* tenths of a degree above the ground */
#define HIGHEST	    900
#define RESTTIME    1500	/* milliseconds before it goes back */
#define BACKTIME    0.5		/* seconds, for two thirds of the way */

static float yaw, tilt, nearer;	/* added to the camera of the game */
static float keptX, keptY;
static int dragging, fromX, fromY, lastTouch, lastDrawn, swapped;

static int freeView(void)
{
    return((mode == PLAYMODE) && (view == OMNISCIENTVIEW) && !editing && !photoMode && !watching() && !defendGame);
}

void resetCamera(void)
{
    yaw = tilt = nearer = 0;
    dragging = 0;
}

/* returns 0 if this button is not one of the camera */

int cameraButton(int button, int down, int x, int y)
{
    if (!down)
	{
	dragging = 0;
	return(0);
	}
    if (!freeView())
	return(0);
    lastTouch = now_time;
    if ((button == 3) || (button == 4))		/* the wheel */
	{
	nearer += (button == 3) ? WHEELSTEP : -WHEELSTEP;
	nearer = (nearer > NEAREST) ? NEAREST : (nearer < FARTHEST) ? FARTHEST : nearer;
	return(1);
	}
    dragging = 1;
    fromX = x;
    fromY = y;
    return(1);
}

int cameraMoved(int x, int y)
{
    if (!dragging || !freeView())
	return(0);
    yaw += (x - fromX) * DRAGYAW;
    tilt += (y - fromY) * DRAGTILT;
    if (xrot + tilt < LOWEST)
	tilt = LOWEST - xrot;
    if (xrot + tilt > HIGHEST)
	tilt = HIGHEST - xrot;
    fromX = x;
    fromY = y;
    lastTouch = now_time;
    return(1);
}

/* between two images */

static void goBack(void)
{
    float t = (now_time - lastDrawn) * 0.001, k;

    lastDrawn = now_time;
    if (dragging || paused || (now_time - lastTouch < RESTTIME) || !(Googelon.monsterGo || Googelon.monsterBack))
	return;
    /* the shortest way */
    yaw = fmod(yaw, 3600);
    if (yaw > 1800)
	yaw -= 3600;
    if (yaw < -1800)
	yaw += 3600;
    k = exp(-((t > 0.1) ? 0.1 : t) / BACKTIME);
    yaw *= k;
    tilt *= k;
    nearer *= k;
}

/* around the drawing of an image, as swapCamera() of the replay */

void swapFree(int on)
{
    if (on)
	{
	goBack();
	swapped = freeView();
	if (!swapped)
	    return;
	keptX = xrot;
	keptY = yrot;
	xrot += tilt;
	yrot += yaw;
	}
    else if (swapped)
	{
	xrot = keptX;
	yrot = keptY;
	swapped = 0;
	}
}

float freeZoom(void)
{
    return(swapped ? nearer : 0);
}

float cameraYaw(void)
{
    return(yaw);
}
