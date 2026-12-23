/*
 * effects.c
 * what is only drawn to help or please the player: the mini-map,
 * the smoke, the trembling of the ground and the weather
 */

#include "battalion.h"

extern int mainCounter;
extern int mode;
extern struct tank * tanklist;
extern struct tree * treelist;
extern struct targetInfo * targets;
extern struct monsterInfo Googelon;
extern float globalxshift, globalzshift;
extern int lod, viewW, viewH;
extern char dataPath[];
extern float colorwhite[], coloryellow[];

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* mini-map: what remains of the city and the enemies, turned like  */
/* the view. What is too far is drawn on the edge                   */

#define MAPX	    3.9
#define MAPY	    -3.9
#define MAPSIZE	    1.1
#define MAPRANGE    20	    /* size of the area, in the units of the world */

int miniMap = 1;	    /* chosen by the player */

static float mapSin, mapCos;	/* direction of the right of the screen */

/* called when the camera is ready to draw the world */

void aimMiniMap(void)
{
    GLfloat m[16];
    float length;

    glGetFloatv(GL_MODELVIEW_MATRIX, m);

    length = sqrt(m[0] * m[0] + m[8] * m[8]);
    if (length > 0)
	{
	mapCos = m[0] / length;
	mapSin = m[8] / length;
	}
}

/* the second line of each one can be told apart by the color-blind (palette */
/* of Okabe and Ito, lighter on the map)                                     */

void signColor(int sign)
{
    static const float colors[NUMSIGNS][2][3] = {
	{{1, 0.25, 0.1},	{0.9, 0.38, 0}},	/* SIGNFOE */
	{{0.2, 0.5, 0},		{0, 0.45, 0.8}},	/* SIGNGOOD */
	{{0.6, 0.4, 0.2},	{0.95, 0.85, 0.2}},	/* SIGNWARNING */
	{{0.2, 1, 0.3},		{0.35, 0.75, 1}},	/* SIGNITEM */
	{{0.3, 0.9, 1},		{1, 1, 1}},		/* SIGNSHIELD */
	{{1, 0.3, 1},		{0.85, 0.6, 0.75}}};	/* SIGNRIVAL */

    glColor3fv(colors[sign][safeColors]);
}

static void mapPoint(float x, float z, float size)
{
    float mapx = (x * mapCos + z * mapSin) * MAPSIZE / MAPRANGE;
    float mapy = (x * mapSin - z * mapCos) * MAPSIZE / MAPRANGE;
    float radius = sqrt(mapx * mapx + mapy * mapy);

    if (radius > MAPSIZE)
	{
	mapx *= MAPSIZE / radius;
	mapy *= MAPSIZE / radius;
	}

    glVertex2f(MAPX + mapx - size, MAPY + mapy - size);
    glVertex2f(MAPX + mapx + size, MAPY + mapy - size);
    glVertex2f(MAPX + mapx + size, MAPY + mapy + size);
    glVertex2f(MAPX + mapx - size, MAPY + mapy + size);
}

void showMiniMap(void)
{
    struct tank * tank;
    struct tree * tree;
    struct targetInfo * target;
    float x, z, angle;
    int i, type, time;

    glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_BLEND);

    glColor4f(0, 0.1, 0, 0.55);
    glBegin(GL_POLYGON);
    for (i = 0; i < 32; i++)
	glVertex2f(MAPX + cos(i * TWOPI / 32) * (MAPSIZE + 0.08), MAPY + sin(i * TWOPI / 32) * (MAPSIZE + 0.08));
    glEnd();
    glDisable(GL_BLEND);

    glColor3fv(colorwhite);
    glBegin(GL_LINE_LOOP);
    for (i = 0; i < 32; i++)
	glVertex2f(MAPX + cos(i * TWOPI / 32) * (MAPSIZE + 0.08), MAPY + sin(i * TWOPI / 32) * (MAPSIZE + 0.08));
    glEnd();

    glBegin(GL_QUADS);

    glColor3f(0.8, 0.8, 0.8);
    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if ((tree->type == 1) && (tree->treeshape != 33) && (tree->treeshape != BASESHAPE) && !isDefense(tree) && !isBridge(tree) && tree->intact)
	    mapPoint(tree->x, tree->z, 0.022);

    for (tree = treelist->next; tree != NULL; tree = tree->next)
	if (isDefense(tree) && tree->intact)
	    {
	    if (tree->treeshape == TURRETSHAPE)
		glColor3f(1, 0.5, 0.1);
	    else if (isPowerPlant(tree))
		glColor3f(1, 1, 0.3);
	    else
		signColor(SIGNSHIELD);
	    mapPoint(tree->x, tree->z, 0.045);
	    }

    if (defendGame && (mode == PLAYMODE))
	{
	glColor3f(1, 1, 1);
	cursorPlace(&x, &z);
	mapPoint(x, z, 0.06);
	}

    if (basePlace(&x, &z))
	{
	glColor3f(1, 0.75, 0);
	mapPoint(x, z, 0.07);
	}

    glColor3f(1, 0.45 + 0.03 * (mainCounter % 10), 0);
    for (i = 0; i < MAXBLAZES; i++)
	if (blazePlace(i, &x, &z))
	    mapPoint(x, z, 0.05);

    if (radarPlace(&x, &z) && (mainCounter % 20 < 12))
	{
	glColor3f(1, 0.1, 0.1);
	mapPoint(x, z, 0.1);
	}

    glColor3f(0.4, 1, 0.5);
    for (i = 0; evacueePlace(i, &x, &z); i++)
	mapPoint(x, z, 0.045);
    if (eggPlace(&x, &z))
	{
	glColor3f(1, 1, 0.8);
	mapPoint(x, z, 0.06);
	}

    for (i = 0; getItem(i, &x, &z, &type, &time); i++)
	if (time > 0)
	    {
	    signColor(SIGNITEM);
	    mapPoint(x, z, 0.035);
	    }

    if (summitPlace(&x, &z))
	{
	glColor3f(1, 1, 1);
	mapPoint(x, z, 0.12);
	}
    if (nextGate(0, &x, &z))
	{
	glColor3f(1, 0.85, 0.1);
	mapPoint(x, z, 0.09);
	}
    if (ghostPlace(&x, &z))
	{
	glColor3f(0.5, 0.95, 1);
	mapPoint(x, z, 0.055);
	}
    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	{
	signColor(SIGNFOE);
	mapPoint(tank->x, tank->z, (tank->strength > 0) ? 0.08 : 0.03);
	}
    /* the false tanks look like the others */
    for (i = 0; i < numFakes(); i++)
	if (fakePlace(i, &x, &z))
	    {
	    signColor(SIGNFOE);
	    mapPoint(x, z, 0.03);
	    }

    glColor3f(1, 0.3, 1);
    for (target = targets->next; target != NULL; target = target->next)
	{
	if (target->monster.human)
	    glColor3f(0.2, 0.7, 1);
	else
	    signColor(SIGNRIVAL);
	mapPoint(target->x, target->z, target->monster.human ? 0.08 : 0.055);
	}

    glEnd();

    /* the wind, as long as something burns */
    if (windNow(&x, &z))
	{
	angle = x * mapCos + z * mapSin;
	z = x * mapSin - z * mapCos;
	x = angle;
	glColor3f(0.7, 0.9, 1);
	glBegin(GL_TRIANGLES);
	    glVertex2f(MAPX + x * (MAPSIZE + 0.05), MAPY + z * (MAPSIZE + 0.05));
	    glVertex2f(MAPX + x * (MAPSIZE - 0.2) - z * 0.08, MAPY + z * (MAPSIZE - 0.2) + x * 0.08);
	    glVertex2f(MAPX + x * (MAPSIZE - 0.2) + z * 0.08, MAPY + z * (MAPSIZE - 0.2) - x * 0.08);
	glEnd();
	}

    /* the player's monster, pointed at where it looks */

    angle = Googelon.headHorzRotate * BIG_DEG_TO_RAD;
    x = sin(angle) * mapCos + cos(angle) * mapSin;
    z = sin(angle) * mapSin - cos(angle) * mapCos;
    glColor3fv(coloryellow);
    glBegin(GL_TRIANGLES);
	glVertex2f(MAPX + x * 0.18, MAPY + z * 0.18);
	glVertex2f(MAPX - x * 0.08 - z * 0.08, MAPY - z * 0.08 + x * 0.08);
	glVertex2f(MAPX - x * 0.08 + z * 0.08, MAPY - z * 0.08 - x * 0.08);
    glEnd();

    glColor3fv(colorwhite);
    glPopAttrib();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* smoke and dust of what is destroyed                              */

#define MAXPUFFS    400

/* the places are relative to the ground */
static struct
    {
    float x, y, z;
    float xv, yv, zv;
    float size, growth, grey;
    int age, life;		/* steps; life 0 = free */
    } puffs[MAXPUFFS];

static int nextPuff;
static int weatherTime;		/* in steps: the rain stops with the game */

static void addPuff(float x, float y, float z, float spread, float rise, float size, float grey, int life)
{
    /* when there are too many, the oldest one disappears */
    int i = nextPuff;

    nextPuff = (nextPuff + 1) % MAXPUFFS;

    puffs[i].x = x - globalxshift + randy(0.2);
    puffs[i].y = y;
    puffs[i].z = z - globalzshift + randy(0.2);
    puffs[i].xv = randy(spread);
    puffs[i].yv = rise * (0.6 + 0.4 * randy(1.0));
    puffs[i].zv = randy(spread);
    puffs[i].size = size;
    puffs[i].growth = size * 0.025;
    puffs[i].grey = grey + randy(0.08);
    puffs[i].age = 0;
    puffs[i].life = life + rand() % 20;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the ground trembles when something big falls near the monster     */

#define SHAKETIME   15

static float shake;		/* from 0 to 1 */
static int shakeAge;

void addShake(float x, float z, float strength)
{
    strength *= 1 - sqrt(x * x + z * z) / 10;
    if (strength > 0.6)
	feelShock(0.5 * strength, 200);

    if (strength > shake)
	shake = (strength > 1) ? 1 : strength;
}

void shakeGround(float x, float z, float strength)
{
    addShake(x, z, strength);
}

/* moves the camera for the image between two steps */

void shakeCamera(float blend)
{
    float time = shakeAge + blend;

    float force = shake * shaking / MAXSHAKING;

    if (force > 0)
	glTranslatef(sin(time * 2.6) * force * 0.07, sin(time * 3.7) * force * 0.05, 0);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a building falls: dust on the ground and smoke above it           */

void smokeBuilding(float x, float z, float height)
{
    int i;

    for (i = 0; i < 5; i++)
	addPuff(x, PLANEY + 0.1, z, 0.035, 0.005, 0.32, 0.75, 35);
    for (i = 0; i < 6; i++)
	addPuff(x, PLANEY + 0.3 + i * 0.18, z, 0.008, 0.022, 0.3, 0.2, 90);

    addShake(x, z, 0.5 + 0.4 * (height - PLANEY));
}

/* the dust behind a monster which runs */

void smokeFeet(float x, float z)
{
    addPuff(x, PLANEY + 0.05, z, 0.02, 0.006, 0.16, 0.7, 20);
}

/* a vehicle burns */

/* a damaged building smokes, always from the same place */

void smokeWound(float x, float z, int number)
{
    addPuff(x + 0.15 * sin(number), PLANEY + 0.5, z + 0.15 * cos(number), 0.004, 0.02, 0.16, 0.2, 40);
}

void smokeTank(float x, float y, float z, int big)
{
    int i;

    for (i = 0; i < (big ? 15 : 3); i++)
	addPuff(x, y + (big ? randy(0.8) : 0), z, big ? 0.03 : 0.006, 0.02, big ? 0.5 : 0.2, 0.15, 60);

    if (big)
	addShake(x, z, 1.5);
}

/* another city is loaded */

void forgetEffects(void)
{
    memset(puffs, 0, sizeof(puffs));
    shake = 0;
}

/* called at each step of the simulation */

void updateEffects(void)
{
    int i;

    for (i = 0; i < MAXPUFFS; i++)
	if (puffs[i].life > 0)
	    {
	    puffs[i].x += puffs[i].xv;
	    puffs[i].y += puffs[i].yv;
	    puffs[i].z += puffs[i].zv;
	    puffs[i].xv *= 0.95;
	    puffs[i].zv *= 0.95;
	    puffs[i].size += puffs[i].growth;
	    puffs[i].age += 1;
	    if (puffs[i].age >= puffs[i].life)
		puffs[i].life = 0;
	    }

    weatherTime += 1;
    shakeAge += 1;
    shake -= 1.0 / SHAKETIME;
    if (shake < 0)
	shake = 0;
}

/* each puff is a disc facing the camera, transparent at its edge */

void drawSmoke(float scrollX, float scrollZ, float blend)
{
    GLfloat m[16];
    float x, y, z, size, right, up, back = 1 - blend;
    int i, j;

    glGetFloatv(GL_MODELVIEW_MATRIX, m);

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glEnable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);

    for (i = 0; i < MAXPUFFS; i++)
	{
	if (puffs[i].life == 0)
	    continue;

	x = puffs[i].x + globalxshift + scrollX - puffs[i].xv * back;
	y = puffs[i].y - puffs[i].yv * back;
	z = puffs[i].z + globalzshift + scrollZ - puffs[i].zv * back;
	if ((fabs(x) > PLANESIZE) || (fabs(z) > PLANESIZE))
	    continue;

	size = puffs[i].size - puffs[i].growth * back;

	glBegin(GL_TRIANGLE_FAN);
	glColor4f(puffs[i].grey, puffs[i].grey, puffs[i].grey,
		  0.85 * (1 - (puffs[i].age - back) / puffs[i].life));
	glVertex3f(x, y, z);
	glColor4f(puffs[i].grey, puffs[i].grey, puffs[i].grey, 0);
	for (j = 0; j <= 10; j++)
	    {
	    right = cos(j * TWOPI / 10) * size;
	    up = sin(j * TWOPI / 10) * size;
	    glVertex3f(x + m[0] * right + m[1] * up, y + m[4] * right + m[5] * up,
		       z + m[8] * right + m[9] * up);
	    }
	glEnd();
	}

    glPopAttrib();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* hour and weather of the city                                     */

enum weather { WEATHERNONE, WEATHERRAIN, WEATHERSNOW, WEATHERSAND, WEATHERSEA };

static const struct
    {
    const char * name;
    float sky[4];		/* also the color of the fog */
    float light[4];		/* laid over the image */
    int weather;
    } skies[] = {
	{"day",	    {0.8,  0.8,  1.0,  1}, {0,	 0,   0,    0},	   WEATHERNONE},
	{"sunset",  {0.98, 0.6,  0.42, 1}, {1.0, 0.35, 0.1, 0.17}, WEATHERNONE},
	{"night",   {0.1,  0.12, 0.28, 1}, {0,	 0,   0.15, 0.45}, WEATHERNONE},
	{"rain",    {0.5,  0.54, 0.6,  1}, {0.2, 0.25, 0.35, 0.25}, WEATHERRAIN},
	{"snow",    {0.84, 0.86, 0.9,  1}, {0.9, 0.92, 1,   0.1},  WEATHERSNOW},
	{"ash",	    {0.62, 0.4,  0.34, 1}, {0.6, 0.15, 0.05, 0.13}, WEATHERNONE},
	{"sand",    {0.95, 0.85, 0.66, 1}, {1, 0.75, 0.35, 0.08}, WEATHERSAND},
	{"sea",	    {0.04, 0.3,  0.45, 1}, {0,	 0.25, 0.5,  0.24}, WEATHERSEA},
	{NULL}};

static int sky;

int currentSky(void)
{
    return(sky);
}

void setSky(int which)
{
    sky = which;
}

/* the colors of the hour, between those of two skies */

static const float * skyColor(int light)
{
    static float mix[2][4];
    const float * from = light ? skies[sky].light : skies[sky].sky, * to;
    float part;
    int i, next = nextSky(&part);

    if (next < 0)
	return(from);
    to = light ? skies[next].light : skies[next].sky;
    for (i = 0; i < 4; i++)
	mix[light][i] = from[i] + (to[i] - from[i]) * part;
    return(mix[light]);
}

/* find the sky of a city, the first one being 0 */

void loadSky(int level)
{
    char path[MAXPATH + 32], word[32];
    FILE * f;
    int i;

    sky = 0;
    if (dailyGame)
	{
	sky = dailyChoice(4, SKYASH);
	return;
	}

    if (ownGame)
	{
	sky = ownSky();
	return;
	}

    snprintf(path, sizeof(path), "%s%s", dataPath, SKYFILE);
    f = fopen(path, "r");
    if (f == NULL)
	return;

    for (i = 0; i <= level; i++)
	if (fscanf(f, "%31s", word) != 1)
	    word[0] = '\0';
    fclose(f);

    for (i = 0; skies[i].name != NULL; i++)
	if (strcmp(word, skies[i].name) == 0)
	    sky = i;
}

/* called before clearing the image; the vector mode always has day */

void paintSky(void)
{
    const float * color = (lod == -1) ? skies[0].sky : skyColor(0);

    paintGround((lod == -1) ? 0 : (sky == SKYASH) ? 1 : (sky == SKYSAND) ? 2 : (sky == SKYSEA) ? 3 : 0);
    glClearColor(color[0], color[1], color[2], 1);
    glFogfv(GL_FOG_COLOR, color);
}

int groundIsWhite(void)
{
    return((lod != -1) && (skies[sky].weather == WEATHERSNOW));
}

/* a number from 0 to 1, always the same for a given drop */

static float dropValue(int i, int which)
{
    float v = sin(i * 12.9898 + which * 78.233) * 43758.5453;

    return(v - floor(v));
}

int isNight(void)
{
    float part;

    /* the lights are already on when it falls */
    return((lod != -1) && ((sky == SKYNIGHT) || (nextSky(&part) == SKYNIGHT)));
}

/* the darkness covers the world before its lights are drawn */

void darkenWorld(void)
{
    glPushAttrib(GL_ENABLE_BIT | GL_TRANSFORM_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glColor4fv(skyColor(1));
    glRectf(-1, -1, 1, 1);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
    glColor3f(1, 1, 1);
}

/* light and weather, in front of the world and behind the texts */

void drawWeather(float blend)
{
    float time = weatherTime + blend;
    float aspect = (float) viewW / viewH;
    float width = 5.4 * ((aspect > 1) ? aspect : 1);
    float height = 5.4 * ((aspect < 1) ? 1 / aspect : 1);
    float x, y, speed;
    int i, j, drops, weather = skies[sky].weather;

    if ((lod == -1) || (skyColor(1)[3] == 0))
	return;

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LINE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);

    glColor4fv(skyColor(1));
    if (!isNight())
	glRectf(-width, -height, width, height);

    drops = (lod == 0) ? 80 : 220;

    if (weather == WEATHERRAIN)
	{
	glLineWidth(1.01);
	glColor4f(0.8, 0.85, 1, 0.4);
	glBegin(GL_LINES);
	for (i = 0; i < drops; i++)
	    {
	    speed = 0.05 + 0.03 * dropValue(i, 1);
	    y = dropValue(i, 2) - fmod(time * speed, 1);
	    if (y < 0)
		y += 1;
	    x = (dropValue(i, 3) * 2.2 - 1.1) * width + y * 0.6;
	    y = (y * 2.2 - 1.1) * height;
	    glVertex2f(x, y);
	    glVertex2f(x + 0.04, y + 0.45);
	    }
	glEnd();
	}
    else if ((weather == WEATHERSAND) && (stormForce() > 0))
	{
	/* the sand flies across the image, and hides what is far */
	glColor4f(0.85, 0.68, 0.4, 0.5 * stormForce());
	glRectf(-width, -height, width, height);
	glLineWidth(1.51);
	glBegin(GL_LINES);
	for (i = 0; i < drops * stormForce(); i++)
	    {
	    speed = 0.03 + 0.04 * dropValue(i, 1);
	    x = (fmod(dropValue(i, 3) + time * speed, 1) * 2.2 - 1.1) * width;
	    y = (dropValue(i, 2) * 2.2 - 1.1) * height + 0.15 * sin(time * 0.1 + i);
	    glColor4f(0.95, 0.82, 0.55, 0.3 + 0.4 * dropValue(i, 4));
	    glVertex2f(x, y);
	    glVertex2f(x + 0.3 + 0.5 * dropValue(i, 4), y - 0.04);
	    }
	glEnd();
	}
    else if (weather == WEATHERSEA)
	{
	/* the light of the surface, then the bubbles */
	glBegin(GL_QUADS);
	for (i = 0; i < 6; i++)
	    {
	    x = (dropValue(i, 1) * 2 - 1) * width + 0.4 * sin(time * 0.012 + i);
	    speed = 0.15 + 0.3 * dropValue(i, 2);
	    glColor4f(0.7, 1, 1, 0.07 + 0.04 * sin(time * 0.03 + 2 * i));
	    glVertex2f(x, height);
	    glVertex2f(x + speed, height);
	    glColor4f(0.7, 1, 1, 0);
	    glVertex2f(x + 3 * speed - 1.2, -0.3 * height);
	    glVertex2f(x - 1.2, -0.3 * height);
	    }
	glEnd();
	glLineWidth(1.01);
	for (i = 0; i < drops / 5; i++)
	    {
	    speed = 0.004 + 0.006 * dropValue(i, 1);
	    y = (fmod(dropValue(i, 2) + time * speed, 1) * 2.2 - 1.1) * height;
	    x = (dropValue(i, 3) * 2.2 - 1.1) * width + 0.08 * sin(time * 0.1 + i);
	    speed = 0.02 + 0.045 * dropValue(i, 4);
	    glColor4f(0.8, 1, 1, 0.35);
	    glBegin(GL_LINE_LOOP);
	    for (j = 0; j < 8; j++)
		glVertex2f(x + speed * cos(j * TWOPI / 8), y + speed * sin(j * TWOPI / 8));
	    glEnd();
	    }
	}
    else if (weather == WEATHERSNOW)
	{
	glColor4f(1, 1, 1, 0.8);
	glBegin(GL_QUADS);
	for (i = 0; i < drops; i++)
	    {
	    speed = 0.005 + 0.004 * dropValue(i, 1);
	    y = dropValue(i, 2) - fmod(time * speed, 1);
	    if (y < 0)
		y += 1;
	    x = (dropValue(i, 3) * 2.2 - 1.1) * width + sin(time * 0.05 + i) * 0.2;
	    y = (y * 2.2 - 1.1) * height;
	    speed = 0.02 + 0.025 * dropValue(i, 4);
	    glVertex2f(x - speed, y);
	    glVertex2f(x, y - speed);
	    glVertex2f(x + speed, y);
	    glVertex2f(x, y + speed);
	    }
	glEnd();
	}

    glPopAttrib();
    glColor3f(1, 1, 1);
}
