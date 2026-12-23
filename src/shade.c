/*
 * shade.c
 * the shadows on the ground and the reflections in the water. Both need the
 * stencil buffer, and draw the city a second time: they can be turned off
 */

#include "game.h"

#define WATERLINE   (ROADS)
#define MIRRORED    2	    /* in the stencil buffer: 1 is a shadow */
#define SHADEGRID   8
#define SHADERANGE  15	    /* farther, the shadows cannot be seen */
#define SHORE	    2.6	    /* farther from the water, there is no reflection */
#define MAXSOLIDS   2000

int shadows = 1;	    /* a setting */

/* how far the shadows go for a height of 1, and how dark they are: there is */
/* no sun in the rain, at night or under the ashes                          */

static const struct { float x, z, dark; } suns[] =
    {
	{-0.45, -0.3, 0.38},	/* SKYDAY */
	{-1.3, -0.35, 0.32},	/* SKYSUNSET */
	{0, 0, 0},		/* SKYNIGHT */
	{0, 0, 0},		/* SKYRAIN */
	{-0.5, -0.3, 0.16},	/* SKYSNOW */
	{0, 0, 0},		/* SKYASH */
	{-0.35, -0.25, 0.4},	/* SKYSAND */
	{0, 0, 0}		/* SKYSEA */
    };

/* the hour changes them little by little; which: 0 = x, 1 = z, 2 = dark */

static float sunNow(int which)
{
    const float * from = &suns[currentSky()].x;
    float part;
    int next = nextSky(&part);

    if (next < 0)
	return(from[which]);
    /* a sun which has set keeps its last place */
    if ((which < 2) && (suns[next].dark == 0))
	return(from[which]);
    if ((which < 2) && (suns[currentSky()].dark == 0))
	return((&suns[next].x)[which]);
    return(from[which] + ((&suns[next].x)[which] - from[which]) * part);
}

/* -1: not known yet */
static int stencil = -1;

int shadeOn(void)
{
    GLint bits;

    if (stencil < 0)
	{
	glGetIntegerv(GL_STENCIL_BITS, &bits);
	stencil = (bits > 1);
	}
    return(shadows && stencil && (lod >= 1) && !mode3D && (view != MAPVIEW));
}

int castShadows(void)
{
    return(shadeOn() && (sunNow(2) > 0));
}

/* only what is near: drawing twice is slow */

static struct tree solids[MAXSOLIDS];
static int solidCount;

static int nearWater(struct tree * t)
{
    int i;

    for (i = 0; i < seenCount; i++)
	if ((seenTrees[i].type == 2) && (fabs(seenTrees[i].x - t->x) < SHORE) && (fabs(seenTrees[i].z - t->z) < SHORE))
	    return(1);
    return(0);
}

static void findSolids(int mirror)
{
    int i;

    solidCount = 0;
    for (i = 0; (i < seenCount) && (solidCount < MAXSOLIDS); i++)
	if ((seenTrees[i].type != 2) && (mirror ? nearWater(&seenTrees[i]) :
	    (hypot(seenTrees[i].x - eyeX, seenTrees[i].z - eyeZ) < SHADERANGE)))
	    solids[solidCount++] = seenTrees[i];
}

static int lakes(void)
{
    int i;

    for (i = 0; i < seenCount; i++)
	if ((seenTrees[i].type == 2) && (hypot(seenTrees[i].x - eyeX, seenTrees[i].z - eyeZ) < PLANESIZE))
	    return(1);
    return(0);
}

/* what is on the ground: called for the shadows and for the reflections */

static void drawSolids(float still, int mirror)
{
    struct targetInfo * t;

    findSolids(mirror);
    glPushMatrix();
    glTranslatef(scrollX, 0, scrollZ);
    /* without the textures, nor what they cost */
    drawtrees(solids, solidCount, mainCounter, 1, itsChristmas, splitScreen() ? MAPVIEW : view);
    glPopMatrix();
    if (tanklist->next != NULL)
	drawTanks(tanklist, mainCounter, Googelon, targets, 1, view, viewW);
    drawTopples(still);
    drawAirport(still);
    for (t = targets->next; t != NULL; t = t->next)
	if ((t->monster.monster != VAPOUR) && !isHidden(&t->monster))
	    drawAMonster(t->x, t->monster, t->z, 1, view);
    if ((Googelon.monster != VAPOUR) && !isHidden(&Googelon) && !isDisguised() && (view != MONSTERVIEW))
	{
	glPushMatrix();
	glRotatef(strikeAngle(0, still), 0, 1, 0);
	drawAMonster(0, Googelon, 0, 0, view);
	glPopMatrix();
	}
}

/* the water takes its place in the stencil buffer, and the city is drawn */
/* upside down in it. Then the color of the water comes back a little     */

static void drawMirror(float still)
{
    glStencilFunc(GL_ALWAYS, MIRRORED, 3);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    drawLakes(seenTrees, seenCount, 1, scrollX, scrollZ, itsChristmas);

    glStencilFunc(GL_EQUAL, MIRRORED, 3);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glEnable(GL_DEPTH_TEST);
    glPushMatrix();
    glTranslatef(0, 2 * WATERLINE, 0);
    glScalef(1, -1, 1);
    glFrontFace(GL_CW);
    drawSolids(still, 1);
    glFrontFace(GL_CCW);
    glPopMatrix();
    glDisable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    drawLakes(seenTrees, seenCount, 0.62, scrollX, scrollZ, itsChristmas);
    glDisable(GL_BLEND);
}

/* everything is crushed on the ground, away from the sun, in the stencil */
/* buffer only: what is there is darkened once                            */

static void drawCast(float still)
{
    int i, j;
    float size = 2.0 * PLANESIZE / SHADEGRID, y = PLANEY + 0.004;
    float sx = sunNow(0), sz = sunNow(1);
    float crush[16] = {1, 0, 0, 0,  0, 0.001, 0, 0,  0, 0, 1, 0,  0, 0, 0, 1};

    crush[4] = sx;
    crush[6] = sz;
    crush[12] = -sx * PLANEY;
    crush[13] = y - 0.001 * PLANEY;
    crush[14] = -sz * PLANEY;

    glStencilFunc(GL_ALWAYS, 1, 3);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDisable(GL_CULL_FACE);
    glPushMatrix();
    glMultMatrixf(crush);
    drawSolids(still, 0);
    glPopMatrix();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);

    glStencilFunc(GL_EQUAL, 1, 3);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0.05, sunNow(2));
    glTranslatef(eyeX, 0, eyeZ);
    glBegin(GL_QUADS);
    for (i = 0; i < SHADEGRID; i++)
	for (j = 0; j < SHADEGRID; j++)
	    {
	    glVertex3f(-PLANESIZE + i * size, y, -PLANESIZE + j * size);
	    glVertex3f(-PLANESIZE + i * size, y, -PLANESIZE + (j + 1) * size);
	    glVertex3f(-PLANESIZE + (i + 1) * size, y, -PLANESIZE + (j + 1) * size);
	    glVertex3f(-PLANESIZE + (i + 1) * size, y, -PLANESIZE + j * size);
	    }
    glEnd();
    glTranslatef(-eyeX, 0, -eyeZ);
}

/* after the ground and before everything else, without any depth test */

void drawShade(float still)
{
    if (!shadeOn())
	return;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glClear(GL_STENCIL_BUFFER_BIT);
    glEnable(GL_STENCIL_TEST);
    glDisable(GL_DEPTH_TEST);
    if (lakes())
	drawMirror(still);
    if (castShadows())
	drawCast(still);
    glPopAttrib();
}
