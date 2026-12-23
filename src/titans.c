/*
 * titans.c
 * the bosses of the last three cities: the golem of Volcania, the icebreaker
 * of Base-Polaire and the neon robot of Neopolis. Their movements, weapons
 * and drawing are called by bosses.c
 */

#include "game.h"
#include "language.h"

#define POOLS	    6	    /* lava which the golem leaves */
#define POOLTIME    200
#define POOLRADIUS  0.6
#define HEARTTIME   90	    /* the heart of the golem opens and closes */
#define HEARTOPEN   40

#define CRACKS	    48	    /* open water behind the icebreaker */
#define CRACKTIME   300
#define AIMTIME	    60
#define CHARGETIME  90
#define CHARGE	    0.15

#define JUMPTIME    110	    /* between two jumps of the robot */
#define FADETIME    12

struct mark
    {
    float x, z, angle;	    /* relative to the ground */
    int time;
    };

static struct mark pools[POOLS], cracks[CRACKS];
static int nextCrack, clockTime, charging, struck;
static float ghostX, ghostZ;	/* where the robot was, relative to the ground */

/* at the beginning of a city */

void resetTitans(void)
{
    memset(pools, 0, sizeof(pools));
    memset(cracks, 0, sizeof(cracks));
    nextCrack = clockTime = charging = struck = 0;
}

int isTitan(struct tank * t)
{
    return((t->strength > 0) && (t->boss >= BOSSGOLEM));
}

void startTitan(struct tank * t)
{
    resetTitans();
    switch (t->boss)
	{
	case BOSSGOLEM:	    t->y = PLANEY + 0.4 * BOSSSCALE;
			    t->speed *= 0.9;
			    t->range = 8;
			    break;
	case BOSSBREAKER:   t->y = PLANEY + 0.35;
			    t->range = 16;
			    t->path = atan2(-t->x, -t->z);
			    break;
	case BOSSNEON:	    t->y = PLANEY + 0.4 * BOSSSCALE;
			    t->speed *= 1.6;
			    t->range = 7;
			    break;
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static void hurtNear(float x, float z, float radius, float energy)
{
    struct targetInfo * target;

    if ((hypot(x, z) < radius) && (Googelon.bottom < PLANEY + 0.4) && !Googelon.monsterIsDead && !isHidden(&Googelon))
	Googelon.energyRemaining -= woundOf(&Googelon, energy);
    for (target = targets->next; target != NULL; target = target->next)
	if ((hypot(target->x - x, target->z - z) < radius) && (target->monster.bottom < PLANEY + 0.4) &&
	    !target->monster.monsterIsDead && !isHidden(&target->monster))
	    target->monster.energyRemaining -= woundOf(&target->monster, energy);
}

/* the golem throws a ball of lava, which leaves a pool where the monster is */

static void addPool(float x, float z)
{
    int i, best = 0;

    for (i = 1; i < POOLS; i++)
	if (pools[i].time < pools[best].time)
	    best = i;
    pools[best].x = x - globalxshift;
    pools[best].z = z - globalzshift;
    pools[best].time = POOLTIME;
}

/* it turns while it takes aim, then goes straight ahead through the ice */

static void moveBreaker(struct tank * t)
{
    float d = hypot(t->x, t->z), turn = atan2(-t->x, -t->z) - t->path, most, speed;

    while (turn > PI)
	turn -= TWOPI;
    while (turn < -PI)
	turn += TWOPI;

    clockTime += 1;
    if (!charging && (clockTime > AIMTIME) && (fabs(turn) < 0.15))
	{
	charging = CHARGETIME;
	struck = 0;
	announce(T(breakercharge));
#ifdef SOUND
	doSoundAt(getFreeSource(), BOSSSOUND, AL_FALSE, t->x, t->y, t->z);
#endif
	}
    /* it has gone past the monster */
    if (charging && (cos(turn) < 0) && (d > 3.5))
	charging = 1;
    if (charging)
	{
	charging -= 1;
	if (charging == 0)
	    clockTime = 0;
	}

    most = charging ? 0.008 : 0.06;
    t->path += (turn > most) ? most : (turn < -most) ? -most : turn;
    speed = !charging ? 0.03 : weakBroken(t) ? 0.4 * CHARGE : CHARGE;
    t->x += speed * sin(t->path);
    t->z += speed * cos(t->path);
    t->y = PLANEY + 0.35;

    if (charging)
	{
	shakeGround(t->x, t->z, 0.3);
	if (!struck && (d < 0.95))
	    {
	    struck = 1;
	    hurtNear(t->x, t->z, 0.95, weakBroken(t) ? 5 : 10);
	    shakeGround(t->x, t->z, 1);
#ifdef SOUND
	    doSoundAt(getFreeSource(), CRASH, AL_FALSE, t->x, t->y, t->z);
#endif
	    }
	}
    if (clockTime % 4 == 0)
	{
	cracks[nextCrack].x = t->x - globalxshift - 0.8 * sin(t->path);
	cracks[nextCrack].z = t->z - globalzshift - 0.8 * cos(t->path);
	cracks[nextCrack].angle = t->path;
	cracks[nextCrack].time = CRACKTIME;
	nextCrack = (nextCrack + 1) % CRACKS;
	}
}

/* the robot runs like the giant hero, and jumps to another side */

static void jump(struct tank * t)
{
    float a = atan2(t->x, t->z) + ((clockTime / JUMPTIME) % 2 ? 2.1 : -1.7);
    int i;

    ghostX = t->x - globalxshift;
    ghostZ = t->z - globalzshift;
    t->x = 3 * sin(a);
    t->z = 3 * cos(a);
    t->theta = a + ((a < PI) ? PI : -PI);
    setMotion(&t->motion, t->x, t->y, t->z);
    for (i = 0; i < 3; i++)
	addBoom(t->x + randy(0.4), PLANEY + 0.4 + 0.4 * i, t->z + randy(0.4), NULL);
#ifdef SOUND
    doSoundAt(getFreeSource(), HELOROCKET, AL_FALSE, t->x, t->y, t->z);
#endif
}

/* returns 0 if it moves like a vehicle */

int moveTitan(struct tank * t)
{
    if (t->boss == BOSSBREAKER)
	{
	moveBreaker(t);
	return(1);
	}
    clockTime += 1;
    if ((t->boss == BOSSNEON) && (clockTime % JUMPTIME == 0) && !weakBroken(t) && (hypot(t->x, t->z) < 8))
	jump(t);
    return(0);
}

static int heartOpen(void)
{
    return(clockTime % HEARTTIME < HEARTOPEN);
}

void titanFires(struct tank * t, float centerX, float centerZ)
{
    float dx = centerX - t->x, dz = centerZ - t->z, a;
    int i;

    switch (t->boss)
	{
	/* the ball leaves when the heart is open */
	case BOSSGOLEM:	    if (clockTime % HEARTTIME == HEARTOPEN / 2)
				{
				bossShell(t->x, t->z, centerX, centerZ);
				if (!weakBroken(t))
				    addPool(centerX, centerZ);
				}
			    else if ((clockTime % 15 == 0) && !heartOpen())
				bossShell(t->x, t->z, centerX, centerZ);
			    break;

	case BOSSBREAKER:   if (!charging && (clockTime % 12 == 0))
				bossShell(t->x, t->z, centerX, centerZ);
			    break;

	/* three rays of light, like a fan */
	case BOSSNEON:	    if (clockTime % 28 == 0)
				for (i = -1; i <= 1; i++)
				    {
				    a = i * 0.22;
				    bossRocket(t, 0.5, t->x + dx * cos(a) + dz * sin(a), t->z - dx * sin(a) + dz * cos(a), i == 0);
				    }
			    break;
	}
}

/* called at each step */

void updateTitans(void)
{
    int i;

    for (i = 0; i < CRACKS; i++)
	if (cracks[i].time > 0)
	    cracks[i].time -= 1;
    for (i = 0; i < POOLS; i++)
	if (pools[i].time > 0)
	    {
	    pools[i].time -= 1;
	    /* the time to leave */
	    if (pools[i].time < POOLTIME - 25)
		hurtNear(pools[i].x + globalxshift, pools[i].z + globalzshift, POOLRADIUS, 0.3);
	    }
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* weak points, see weak.c                                          */

int touchesTitan(struct tank * t, float x, float y, float z)
{
    float dx = x - t->x, dz = z - t->z;

    switch (t->boss)
	{
	/* its heart, when it opens */
	case BOSSGOLEM:	    return(heartOpen());

	/* the propeller: a beam aims at the middle, so look where it comes from */
	case BOSSBREAKER:   if (hypot(dx, dz) < 0.05)
				{
				dx = -t->x;
				dz = -t->z;
				}
			    return(dx * sin(t->path) + dz * cos(t->path) < 0);

	/* the visor */
	case BOSSNEON:	    return(y > t->y + 0.8);
	}
    return(0);
}

void titanWeakPlace(struct tank * t, float * x, float * y, float * z)
{
    switch (t->boss)
	{
	case BOSSGOLEM:	    *y = t->y + 0.2;
			    break;
	case BOSSBREAKER:   *x = t->x - 0.95 * sin(t->path);
			    *z = t->z - 0.95 * cos(t->path);
			    *y = PLANEY + 0.3;
			    break;
	case BOSSNEON:	    *y = t->y + 1.25;
			    break;
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* drawing: everything looks towards +z, with the feet at 0         */

static float rock[4]  = {0.27, 0.2, 0.18, 1};
static float ash[4]   = {0.4, 0.31, 0.27, 1};
static float magma[4] = {1, 0.45, 0.05, 1};
static float core[4]  = {1, 0.9, 0.35, 1};
static float black[4] = {0.07, 0.07, 0.12, 1};
static float cyan[4]  = {0.1, 1, 0.95, 1};
static float pink[4]  = {1, 0.15, 0.8, 1};
static float orange[4] = {0.85, 0.3, 0.1, 1};
static float white[4] = {0.9, 0.92, 0.95, 1};
static float gray[4]  = {0.35, 0.38, 0.42, 1};
static float glass[4] = {0.2, 0.45, 0.6, 1};

static int onlyLights;	    /* at night, what shines is drawn again */

static void cube(float x, float y, float z, float u, float v, float w, float * color)
{
    if (!onlyLights || (color == magma) || (color == core) || (color == cyan) || (color == pink))
	makercube(x, y, z, u, v, w, color);
}

/* angle is the one of a limb, which turns at the height y */

static void limb(float x, float y, float angle, float width, float length, float * color, float * joint)
{
    glPushMatrix();
    glTranslatef(x, y, 0);
    glRotatef(angle, 1, 0, 0);
    cube(0, -length * 0.25, 0, width, length * 0.24, width, color);
    cube(0, -length * 0.5, 0, width * 0.7, length * 0.06, width * 0.7, joint);
    cube(0, -length * 0.76, 0.02, width * 1.15, length * 0.24, width * 1.2, color);
    glPopMatrix();
}

static void drawGolem(struct tank * t, float walk, int broken, int wreck)
{
    float swing = 24 * sin(walk * 0.18), open = heartOpen() && !broken && !wreck;
    float lift = (open && (clockTime % HEARTTIME < HEARTOPEN / 2)) ? -clockTime % HEARTTIME * 8 : swing;

    limb(-0.24, 0.75, swing, 0.15, 0.75, rock, magma);
    limb(0.24, 0.75, -swing, 0.15, 0.75, rock, magma);
    cube(0, 0.82, 0, 0.36, 0.12, 0.22, ash);
    cube(0, 0.96, 0, 0.3, 0.03, 0.18, magma);
    cube(0, 1.25, 0, 0.45, 0.27, 0.27, rock);
    cube(-0.3, 1.5, -0.03, 0.2, 0.1, 0.25, ash);
    cube(0.3, 1.5, -0.03, 0.2, 0.1, 0.25, ash);
    /* veins, and the heart between two plates */
    cube(-0.28, 1.2, 0.27, 0.02, 0.2, 0.01, magma);
    cube(-0.2, 1.3, -0.27, 0.025, 0.2, 0.01, magma);
    cube(0.17, 1.2, -0.27, 0.025, 0.24, 0.01, magma);
    cube(0, 1.33, -0.27, 0.2, 0.025, 0.01, magma);
    cube(0.28, 1.25, 0.27, 0.02, 0.17, 0.01, magma);
    cube(0, 1.27, 0.265, 0.12, 0.13, 0.02, wreck ? black : broken ? gray : core);
    cube(open ? -0.2 : -0.07, 1.27, 0.3, 0.07, 0.16, 0.02, ash);
    cube(open ? 0.2 : 0.07, 1.27, 0.3, 0.07, 0.16, 0.02, ash);
    limb(-0.6, 1.5, -swing, 0.14, 0.95, rock, magma);
    limb(0.6, 1.5, lift, 0.14, 0.95, rock, magma);
    cube(0, 1.72, 0.05, 0.17, 0.15, 0.17, rock);
    cube(-0.07, 1.75, 0.22, 0.035, 0.025, 0.01, wreck ? black : core);
    cube(0.07, 1.75, 0.22, 0.035, 0.025, 0.01, wreck ? black : core);
    cube(0, 1.64, 0.22, 0.09, 0.015, 0.01, magma);
    cube(0, 1.88, 0.03, 0.1, 0.02, 0.1, magma);
}

static void drawBreaker(int counter, int broken, int wreck)
{
    float turn = wreck || broken ? 0 : counter * (charging ? 50 : 20);

    cube(0, 0.22, -0.2, 0.36, 0.22, 0.65, orange);
    cube(0, 0.24, 0.55, 0.27, 0.2, 0.14, orange);
    cube(0, 0.28, 0.78, 0.17, 0.16, 0.12, orange);
    /* the bow which breaks the ice */
    cube(0, 0.2, 0.93, 0.08, 0.2, 0.06, gray);
    cube(0, 0.06, 0.1, 0.38, 0.05, 0.78, black);
    cube(0, 0.45, -0.1, 0.32, 0.015, 0.7, gray);
    cube(0, 0.62, 0.05, 0.27, 0.17, 0.24, white);
    cube(0, 0.87, 0.1, 0.22, 0.09, 0.17, white);
    cube(0, 0.88, 0.275, 0.2, 0.045, 0.01, glass);
    cube(0, 0.98, 0.1, 0.25, 0.02, 0.19, orange);
    cube(0, 1.13, 0.04, 0.015, 0.14, 0.015, gray);
    cube(-0.13, 0.75, -0.35, 0.07, 0.25, 0.08, orange);
    cube(0.13, 0.75, -0.35, 0.07, 0.25, 0.08, orange);
    cube(-0.13, 0.95, -0.35, 0.075, 0.05, 0.085, black);
    cube(0.13, 0.95, -0.35, 0.075, 0.05, 0.085, black);
    /* its gun */
    cube(0, 0.54, 0.52, 0.12, 0.08, 0.11, gray);
    cube(0, 0.57, 0.72, 0.03, 0.03, 0.16, black);
    glPushMatrix();
    glTranslatef(0, 0.3, -0.92);
    cube(0, 0, 0.03, 0.04, 0.04, 0.06, black);
    glRotatef(turn, 0, 0, 1);
    cube(0, 0, 0, 0.27, 0.05, 0.02, broken ? black : gray);
    cube(0, 0, 0, 0.05, 0.27, 0.02, broken ? black : gray);
    glPopMatrix();
}

static void drawNeon(float walk, int counter, int broken, int wreck)
{
    float swing = 32 * sin(walk * 0.3);
    float * light = wreck ? gray : ((counter / 5) % 2) ? cyan : pink, * other = wreck ? gray : ((counter / 5) % 2) ? pink : cyan;

    limb(-0.17, 0.9, swing, 0.09, 0.9, black, light);
    limb(0.17, 0.9, -swing, 0.09, 0.9, black, light);
    cube(0, 0.93, 0, 0.25, 0.07, 0.15, black);
    cube(0, 1.02, 0, 0.21, 0.02, 0.13, light);
    cube(0, 1.27, 0, 0.33, 0.22, 0.17, black);
    cube(0, 1.36, 0.175, 0.26, 0.015, 0.01, other);
    cube(0, 1.27, 0.175, 0.19, 0.015, 0.01, light);
    cube(0, 1.18, 0.175, 0.12, 0.015, 0.01, other);
    cube(0, 1.27, -0.175, 0.02, 0.18, 0.01, light);
    cube(0, 1.36, -0.175, 0.24, 0.015, 0.01, other);
    cube(-0.42, 1.44, 0, 0.12, 0.05, 0.14, light);
    cube(0.42, 1.44, 0, 0.12, 0.05, 0.14, light);
    limb(-0.43, 1.4, -swing, 0.08, 0.8, black, other);
    limb(0.43, 1.4, -50, 0.08, 0.8, black, other);
    cube(0, 1.68, 0, 0.16, 0.15, 0.15, black);
    cube(0, 1.7, 0.155, 0.14, 0.05, 0.01, (broken || wreck) ? gray : light);
    cube(-0.18, 1.8, 0, 0.015, 0.16, 0.05, other);
    cube(0.18, 1.8, 0, 0.015, 0.16, 0.05, other);
}

static void drawBody(struct tank * t, float x, float z, int counter, float back, int wreck)
{
    float angle = (t->boss == BOSSBREAKER) ? t->path : t->theta;

    glPushMatrix();
    glTranslatef(x, PLANEY, z);
    glRotatef(angle * RAD_TO_SMALL_DEG, 0, 1, 0);
    if (wreck)
	{
	glTranslatef(0, 0.15, 0);
	glRotatef((t->boss == BOSSBREAKER) ? 24 : 80, (t->boss == BOSSBREAKER) ? 0.4 : 1, 0, (t->boss == BOSSBREAKER) ? 1 : 0.1);
	}
    switch (t->boss)
	{
	case BOSSGOLEM:	    glScalef(1.15, 1.15, 1.15);
			    drawGolem(t, t->walking - back, t->broken, wreck);
			    break;
	case BOSSBREAKER:   if (!wreck)
				glRotatef(charging ? -5 + 3 * sin(counter * 0.7) : 0, 1, 0, 0);
			    glScalef(1.3, 1.3, 1.3);
			    drawBreaker(counter, t->broken, wreck);
			    break;
	case BOSSNEON:	    glScalef(1.15, 1.15, 1.15);
			    drawNeon(t->walking - back, counter, t->broken, wreck);
			    break;
	}
    glPopMatrix();
}

void drawTitan(struct tank * t, int counter, float back, int wreck)
{
    glColor3f(0, 0, 0);
    if ((lod > 0) && (t->boss != BOSSBREAKER))
	drawShadow(t->x, t->z, 0.45, 0.45);
    drawBody(t, t->x, t->z, counter, back, wreck);

    /* the light which the robot leaves when it jumps */
    if ((t->boss == BOSSNEON) && !wreck && (clockTime >= JUMPTIME) && (clockTime % JUMPTIME < FADETIME))
	{
	float left = 1 - (clockTime % JUMPTIME) / (float) FADETIME;

	glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	glDisable(GL_CULL_FACE);
	glColor4f(0.4, 0.9, 1, left);
	glPushMatrix();
	glTranslatef(ghostX + globalxshift + scrollX, PLANEY, ghostZ + globalzshift + scrollZ);
	glRotatef(counter * 20, 0, 1, 0);
	glBegin(GL_QUADS);
	glVertex3f(-0.4 * left, 0, 0);
	glVertex3f(0.4 * left, 0, 0);
	glVertex3f(0.4 * left, 3, 0);
	glVertex3f(-0.4 * left, 3, 0);
	glVertex3f(0, 0, -0.4 * left);
	glVertex3f(0, 0, 0.4 * left);
	glVertex3f(0, 3, 0.4 * left);
	glVertex3f(0, 3, -0.4 * left);
	glEnd();
	glPopMatrix();
	glPopAttrib();
	}
}

/* what they leave on the ground */

void drawTitanMarks(void)
{
    float x, z, r, part;
    int i, j;

    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    for (i = 0; i < CRACKS; i++)
	if (cracks[i].time > 0)
	    {
	    part = (cracks[i].time < 80) ? cracks[i].time / 80.0 : 1;
	    glPushMatrix();
	    glTranslatef(cracks[i].x + globalxshift + scrollX, SHADOWS + 0.004 + 0.0001 * i, cracks[i].z + globalzshift + scrollZ);
	    glRotatef(cracks[i].angle * RAD_TO_SMALL_DEG, 0, 1, 0);
	    glColor3f(0.12, 0.3, 0.45);
	    glBegin(GL_TRIANGLE_FAN);
	    glVertex3f(0, 0, 0);
	    for (j = 0; j <= 8; j++)
		{
		r = (0.38 + 0.12 * ((i * 5 + (j % 8) * 7) % 3)) * part;
		glVertex3f(r * sin(j * PI / 4), 0, r * cos(j * PI / 4));
		}
	    glEnd();
	    glPopMatrix();
	    }
    for (i = 0; i < POOLS; i++)
	if (pools[i].time > 0)
	    {
	    /* a dark ring warns before the lava comes */
	    part = (POOLTIME - pools[i].time) / 25.0;
	    if (part > 1)
		part = 1;
	    if (pools[i].time < 40)
		part = pools[i].time / 40.0;
	    x = pools[i].x + globalxshift + scrollX;
	    z = pools[i].z + globalzshift + scrollZ;
	    for (j = 0; j < 2; j++)
		{
		int k;

		if (j == 0)
		    glColor3f(0.3, 0.07, 0.03);
		else
		    glColor3f(1, 0.45 + 0.15 * sin(mainCounter * 0.3 + i), 0.05);
		glBegin(GL_TRIANGLE_FAN);
		glVertex3f(x, SHADOWS + 0.012 + 0.004 * j, z);
		for (k = 0; k <= 12; k++)
		    {
		    r = POOLRADIUS * (1 - 0.1 * ((k % 12) % 3)) * (j ? 0.85 * part : 1);
		    glVertex3f(x + r * sin(k * PI / 6), SHADOWS + 0.012 + 0.004 * j, z + r * cos(k * PI / 6));
		    }
		glEnd();
		}
	    }
    glPopAttrib();
}

/* called by drawLights(), at night */

void lightTitans(void)
{
    struct tank * t;
    int i;

    for (i = 0; i < POOLS; i++)
	if (pools[i].time > 0)
	    groundLight(pools[i].x + globalxshift + scrollX, pools[i].z + globalzshift + scrollZ, 1.2, 0.5, 0.2, 0.03);
    for (t = tanklist->next; t != NULL; t = t->next)
	if (isTitan(t) && (t->boss == BOSSNEON))
	    {
	    onlyLights = 1;
	    drawBody(t, t->x, t->z, mainCounter, 0, 0);
	    onlyLights = 0;
	    halo(t->x, PLANEY + 1.95, t->z, 0.45, 0.1, 0.5, 0.5);
	    halo(t->x, PLANEY + 1.4, t->z, 0.7, 0.45, 0.07, 0.35);
	    groundLight(t->x, t->z, 1.3, 0.3, 0.15, 0.4);
	    }
}
