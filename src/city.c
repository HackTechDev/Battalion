/*
 * city.c
 * damage of the buildings, and those which explode
 */

#include "game.h"

#define HITDELAY    6	    /* steps during which a building resists after a hit */

static int cityStep;	    /* steps since the start of the game */

void resetCityStep(void)
{
    cityStep = 0;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* hits needed to destroy a building: the big ones are stronger     */

int buildingStrength(int shape)
{
    switch (shape)
	{
	case 1:
	case 11:
	case 14:
	case 22:
	case 23:
	case 24:
	case 37:
	case NEONSHAPE:
	case PYRAMIDSHAPE:
	case WHEELSHAPE:
	case TEMPLESHAPE:   return(3);

	case BASESHAPE:	return(12);
	case TURRETSHAPE:
	case RADARSHAPE:
	case DAMSHAPE:
	case TOWERSHAPE:
	case GANTRYSHAPE:
	case CLOCKSHAPE:
	case STADIUMSHAPE:
	case OPERASHAPE:
	case GENERATORSHAPE:	return(3);
	case SITESHAPE:
	case SKYSHAPE:	return(5);
	case CARGOSHAPE:
	case POWERSHAPE:	return(4);

	case 0:
	case 2:
	case 4:
	case 8:
	case 12:
	case 18:
	case 19:
	case 20:
	case 21:
	case 30:
	case 34:
	case 36:
	case STATIONSHAPE:
	case STACKSHAPE:
	case SPIRESHAPE:
	case BIODOMESHAPE:
	case TENTSHAPE:
	case BRIDGESHAPE:   return(2);
	}
    return(1);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* what contains fuel explodes a little after its fall, and damages */
/* what is around, which may explode too                            */

#define MAXBLASTS   40
#define BLASTDELAY  8	    /* steps between two explosions of a chain */
#define BLASTRADIUS 2.3
#define BLASTPOWER  15	    /* energy taken from the vehicles and the monsters */
#define BLASTPLAYER 4

static struct
    {
    float x, z;		    /* relative to the ground */
    int delay;		    /* 0 = free */
    int mine;		    /* started by the player? */
    } blasts[MAXBLASTS];

static int explodes(struct tree * t)
{
    return((t->type == 1) && ((t->treeshape == 4) || (t->treeshape == 11) ||
			      (t->treeshape == 12) || (t->treeshape == GASTANK) || (t->treeshape == GENERATORSHAPE) || isPowerPlant(t) || (t->treeshape == BASESHAPE)));
}

/* from 0 to 3, whatever its strength is */

int shownWounds(struct tree * t)
{
    return((t->treeshape == BASESHAPE) ? (t->wounds + 3) / 4 : t->wounds);
}

static void addBlast(float x, float z, int mine)
{
    int i;

    for (i = 0; i < MAXBLASTS; i++)
	if (blasts[i].delay == 0)
	    {
	    blasts[i].x = x - globalxshift;
	    blasts[i].z = z - globalzshift;
	    blasts[i].delay = BLASTDELAY;
	    blasts[i].mine = mine;
	    return;
	    }
}

void forgetBlasts(void)
{
    memset(blasts, 0, sizeof(blasts));
}

static void explode(float x, float z, int mine)
{
    struct monsterInfo * m = mine ? &Googelon : NULL;
    struct tree * t;
    struct tank * tank;
    struct targetInfo * target;
    int i;

    for (i = 0; i < 8; i++)
	addBoom(x + 0.5 * sin(i * PI / 4), PLANEY + 0.2 + 0.15 * (i % 4), z + 0.5 * cos(i * PI / 4), m);
    smokeTank(x, PLANEY + 0.6, z, 1);
    addCrater(x, z, 0.9);
#ifdef SOUND
    doSoundAt(getFreeSource(), POWERSOUND, AL_FALSE, x, 0, z);
#endif

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type <= 1) && (t->treeshape != 33) && (hypot(t->x - x, t->z - z) < BLASTRADIUS))
	    hitTree(t, m, (hypot(t->x - x, t->z - z) < BLASTRADIUS / 2) ? 3 : 2);

    for (tank = tanklist->next; tank != NULL; tank = tank->next)
	if (hypot(tank->x - x, tank->z - z) < BLASTRADIUS)
	    hitTank(tank, BLASTPOWER, m);

    for (target = targets->next; target != NULL; target = target->next)
	if (!target->monster.monsterIsDead && (hypot(target->x - x, target->z - z) < BLASTRADIUS))
	    {
	    target->monster.energyRemaining -= BLASTPOWER;
	    if (mine)
		target->monster.hitByPlayer = 1;
	    }

    if (hypot(x, z) < BLASTRADIUS)
	Googelon.energyRemaining -= BLASTPLAYER;
}

/* what the player has sent there explodes, and what it touches takes more */

void bigBlast(float x, float z)
{
    struct tree * t;

    explode(x, z, 1);
    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && (t->treeshape != 33) && (hypot(t->x - x, t->z - z) < 1.1))
	    hitTree(t, &Googelon, 4);
}

/* a weapon of the monster m, or of nobody, hits a tree or a building; */
/* force is the number of hits which the weapon is worth               */

void hitTree(struct tree * t, struct monsterInfo * m, int force)
{
    if (!t->intact || isDisguise(t) || domeStops(t, m, force) || shieldStops(t, m))
	return;

    if (t->type == 1)
	{
	if ((t->wounds > 0) && (cityStep - t->lastHit < HITDELAY) && (force < 2))
	    return;

	leaveBuilding(t->x, t->z);
	openWall(t, m);
	t->wounds += (isStranded(t) ? 2 : 1) * force + rageForce(m);
	t->lastHit = cityStep;

	if (t->wounds < buildingStrength(t->treeshape) + floorsStrength(t))
	    {
	    smokeTank(t->x, PLANEY + 0.5, t->z, 0);
#ifdef SOUND
	    doSoundAt(getFreeSource(), SLAG, AL_FALSE, t->x, 0, t->z);
#endif
	    return;
	    }
	addScore(BUILDING, m);
	if (!isDefense(t))
	    {
	    claimLand(t, m);
	    geneMeal(m);
	    }
	}

    t->intact = 0;
    catchFire(t, m);
    rememberRuin(t);
    leaveRubble(t);
    topple(t, m);
    if ((t->type == 1) && (t->treeshape == WHEELSHAPE))
	rollWheel(t);
    if ((t->type == 1) && (t->treeshape == DAMSHAPE))
	damBreaks();
    if (isMonument(t))
	monumentFalls(t);
    if ((t->type == 1) && (t->treeshape == SKYSHAPE))
	linksBreak(t);
    if (explodes(t))
	addBlast(t->x, t->z, m == &Googelon);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* one step of the city                                             */

void updateCity(void)
{
    struct tree * t;
    int i;

    cityStep += 1;

    for (i = 0; i < MAXBLASTS; i++)
	if ((blasts[i].delay > 0) && (--blasts[i].delay == 0))
	    explode(blasts[i].x + globalxshift, blasts[i].z + globalzshift, blasts[i].mine);

    /* the damaged buildings burn */
    if (cityStep % 8 == 0)
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type == 1) && t->intact && (t->wounds > 0) &&
		(fabs(t->x) < PLANESIZE) && (fabs(t->z) < PLANESIZE))
		smokeWound(t->x, t->z, t->number);
}
