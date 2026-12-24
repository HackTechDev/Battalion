/****************************************************************/
/* code copyright 1995-1996 Andrew Johnson - ALL RIGHTS RESERVED*/
/*                          ajohnson@eecs.uic.edu               */
/*                                                              */
/*                      Electronic Visualization Lab (M/C 154)  */
/*                      University of Illinois at Chicago       */
/*                      851 South Morgan St. Room 1120 SEO      */
/*                      Chicago, IL 60607-7053                  */
/*                                                              */
/*                      (312) 996-3002     (312) 413-7585 FAX   */
/***********************************************************************/
/* update.c  v 1.2                                                     */
/* update routines for battalion                                       */
/***********************************************************************/

#include "battalion.h"

extern int upgrades[];
extern struct monsterInfo Googelon;

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* output an error message                                       */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void showError(char * theString)
    {
    fprintf(stderr, "BATTALION ERROR: %s\n", theString);
    fflush(stderr);
    }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* compute height of a building                                  */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

float buildingHeight(int type,  int shape)
    {
    float height = 0;
    
    switch(type){
	case 0:	    height = 0.5;
		    break;
		    
	case 1:	    switch(shape){
			case 1:	
			case 11:
			case 14:
			case 22:
			case 23:
			case 24:
			case POWERSHAPE:
			case NEONSHAPE:
			case PYRAMIDSHAPE:
			case WHEELSHAPE:
			case SPIRESHAPE:
			case TOWERSHAPE:
			case CARGOSHAPE:
			case SKYSHAPE:
			case SITESHAPE:
			case GANTRYSHAPE:
			case 37:    height = 0.8;
				    break;
				    
			case 9:	    height = 0.2;
				    break; 
				     
			case 5:
			case 6:
			case 13:
			case HUTSHAPE:
			case ADOBESHAPE:
			case STADIUMSHAPE:
			case CAROUSELSHAPE:
			case IGLOOSHAPE:
			case 28:    height = -0.2;
				    break;
				    
			case 31:
			case 32:    height = -0.4;
				    break;
				    
			default:    height = 0.0;
				    break;
		    }
		    break;
		    
	case DRYLAKE:
	case 2:	    height = -0.8;
		    break;
		    
	case 3:	    if ((shape == VOLCANOSHAPE) || (shape == SLOPESHAPE) || (shape == MOUNTAINSHAPE) || (shape == CRAGSHAPE))
			height = 0.8;
		    else if (shape == 0)
			height = -0.4;   
		    else
			height = -0.6;
		    break;
		    
	default:    showError("invalid building type (buildingHeight)");
		    break;
	}
	
    return(height);
    }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

int same(char * first,  char * second)
    {
    if (strcmp(first, second) == 0)
	return(1);
    else
	return(0);
    }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

int different(char * first,  char * second)
    {
    if (strcmp(first, second) != 0)
	return(1);
    else
	return(0);
    }
    

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* The slow monsters resist better, and the debris go through the Vapour, */
/* which must touch what it burns. The values come from tests/balance.sh.  */

float woundOf(struct monsterInfo * m, float energy)
{
    energy *= plantWound(m) * dodgeWound(m) * fusionWound(m);
    if (defendGame && (m == &Googelon))
	return(energy * defendWound(m) * rageWound(m));
    return(energy * ((m == &Googelon) ? playerTuning().wound : monsterTuning(m->monster)->wound) * rageWound(m) * allyWound(m) * modWound(m) * handWound(m) * mutantWound(m) * cocoonWound(m) * stoneWound(m) * geneWound(m));
}

/* a shot of a boss: the resistance does not help */

float strongWound(struct monsterInfo * m)
{
    float energy = woundOf(m, BLASTPOINTS);

    if (energy < BLASTPOINTS)
	energy = BLASTPOINTS;
    return(energy * handWound(m) * dodgeWound(m));
}

struct monsterInfo resetMonsterParameters(struct monsterInfo Googelon)
    {
    register int i;

    /************************************/
    /* reset general monster parmeters  */
    /************************************/

    Googelon.monsterScore	= 0;
    Googelon.monsterIsDead	= 0;
    Googelon.deadCount		= 0;
    Googelon.timeDead		= 0;
    Googelon.hitByPlayer	= 0;
    Googelon.angry		= 0;
    Googelon.hill = Googelon.oldHill = 0;
    Googelon.temper		= 0;

    Googelon.energyRemaining	= MAXLIFE;

    Googelon.moveCount		= 0;

    Googelon.headHorzRotate	= 0;
    Googelon.headVertRotate	= 150;
    Googelon.beamOn		= 0;

    Googelon.monsterID		= rand();

    for(i=0; i<MAXTRIBUTES; i++)
	{	
	Googelon.a[i][0] = randy(0.2);
	Googelon.a[i][1] = PLANEY + 0.55 + randy(0.5);
	Googelon.a[i][2] = randy(0.2);

	Googelon.a[i][3] = 0;

	Googelon.a[i][4] = (rand() % 32) * 0.1;
	}

    /*************************************/
    /* reset specific monster parameters */
    /*************************************/

    Googelon.speed	= monsterTuning(Googelon.monster)->speed;
    Googelon.xspeed	= monsterTuning(Googelon.monster)->turn;
    Googelon.moveCost	= monsterTuning(Googelon.monster)->cost;
    Googelon.regenRate	= monsterTuning(Googelon.monster)->energy;
    
    switch(Googelon.monster){
	case GOOGELON:	Googelon.height	    = PLANEY + 1.3;
			Googelon.width	    = 0.3;
			Googelon.bottom	    = PLANEY;
			break;
			
	case VAPOUR:	Googelon.height	    = PLANEY + 1.3;
			Googelon.width	    = 0.3;
			Googelon.bottom	    = PLANEY;
			break;
			
	case TECHS:	Googelon.height	    = PLANEY + 1.3;
			Googelon.width	    = 0.3;
			Googelon.bottom	    = PLANEY;
			break;
			
	case FLUTTER:	Googelon.height	    = PLANEY + 1.4;
			Googelon.width	    = 0.5;
			Googelon.bottom	    = PLANEY + 0.9;
			break;
			
	case MEKAGON:	Googelon.height	    = PLANEY + 1.3;
			Googelon.width	    = 0.3;
			Googelon.bottom	    = PLANEY;
			Googelon.dig = Googelon.oldDig = Googelon.burst = 0;
			break;
			
	case ARACHNA:	Googelon.height	    = PLANEY + 1.4;
			Googelon.width	    = 0.35;
			Googelon.bottom	    = PLANEY;
			break;
			
	case VERMIS:	Googelon.height	    = PLANEY + 1.3;
			Googelon.width	    = 0.3;
			Googelon.bottom	    = PLANEY;
			Googelon.dig = Googelon.oldDig = Googelon.burst = 0;
			break;
			
	case FLORAX:	Googelon.height	    = PLANEY + 1.3;
			Googelon.width	    = 0.3;
			Googelon.bottom	    = PLANEY;
			Googelon.root = Googelon.oldRoot = 0;
			Googelon.vine = Googelon.sprout = Googelon.regrown = 0;
			break;
			
	case HYDRAX:	Googelon.height	    = PLANEY + 1.7;
			Googelon.width	    = 0.35;
			Googelon.bottom	    = PLANEY;
			Googelon.dig = Googelon.oldDig = Googelon.burst = 0;
			Googelon.vine = 0;
			break;
			
	case MORPHAX:	Googelon.height	    = PLANEY + 1.4;
			Googelon.width	    = 0.35;
			Googelon.bottom	    = PLANEY;
			Googelon.dig = Googelon.oldDig = Googelon.burst = Googelon.vine = 0;
			Googelon.regrown = Googelon.sprout = 0;
			break;
			
	case MEDUSAR:
	case GRANITOR:	Googelon.height	    = PLANEY + 1.4;
			Googelon.width	    = 0.35;
			Googelon.bottom	    = PLANEY;
			Googelon.dig = Googelon.oldDig = Googelon.burst = Googelon.vine = 0;
			Googelon.regrown = Googelon.sprout = 0;
			break;
			
	case KONGAR:	Googelon.height	    = PLANEY + 1.4;
			Googelon.width	    = 0.35;
			Googelon.bottom	    = PLANEY;
			Googelon.dig = Googelon.oldDig = Googelon.burst = Googelon.vine = 0;
			Googelon.root = Googelon.oldRoot = 1;
			break;
			
	case KRAKEN:	Googelon.height	    = PLANEY + 1.4;
			Googelon.width	    = 0.35;
			Googelon.bottom	    = PLANEY;
			Googelon.vine = 0;
			break;
			
	default:	showError("Bogus Monster! (setPlayConditions)");
			break;
    }
    
    return(Googelon);
    }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* techs is firing a projectile                                  */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void updateGun(float xhead, float zhead, int horz, int vert, int counter, struct monsterInfo *m)
    {
    float x, y, z;
    
    if (counter % 2)
	{
	x = 0.2* -cos((900+horz) * BIG_DEG_TO_RAD);
	y = 0.2*  cos((900+vert) * BIG_DEG_TO_RAD);
	z = 0.2*  sin((900+horz) * BIG_DEG_TO_RAD);

	/* a faster shell goes farther before it falls */
	if (m == &Googelon)
	    {
	    x *= upgradeRange();
	    z *= upgradeRange();
	    }

	addProjectile(xhead, PLANEY+1.2*monsterSize(m)+footOf(m), zhead, PROJTECHS, x, y, z, 1000, m);
	}
    }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the computer's mekagon launches a missile, from each hand in turn; the players have a key, see salvo.c */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void updateMissiles(float x, float z, int horz, int vert, int counter, struct monsterInfo *m)
    {
    if ((counter % 8) == 0)
	launchMissile(x, z, horz, vert, (counter % 16) ? 0.3 : -0.3, m);
    }

/* side: of the hand which launches it */

void launchMissile(float x, float z, int horz, int vert, float side, struct monsterInfo * m)
    {
    float xdir, zdir;

    xdir = sin(horz * BIG_DEG_TO_RAD);
    zdir = cos(horz * BIG_DEG_TO_RAD);

    /* the hands are lower than the eyes: the missiles go down slower than */
    /* the beam, to reach the same place                                   */

    addProjectile(x + xdir * 0.3 + zdir * side,  PLANEY + 0.7 * monsterSize(m) + footOf(m),  z + zdir * 0.3 - xdir * side,
		  PROJTECHS, 0.2 * xdir,  -0.12 * sin(vert * BIG_DEG_TO_RAD),  0.2 * zdir, 1000, m);
    }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* does this kind of monster fire an energy beam?                */

int hasBeam(int monster)
    {
    return((monster == GOOGELON) || (monster == FLUTTER) || (monster == MEKAGON) || (monster == ARACHNA));
    }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the vapour is leaving a fire trail                            */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

#define VAPGUST 0.05	/* speed of the flames which the Vapour blows */

void updateVap(float x,  float z, int counter, struct monsterInfo *m)
    {
    int i, extra = (m == &Googelon) ? upgrades[UPRANGE] : 0;
    float angle = m->headHorzRotate * BIG_DEG_TO_RAD;

    /* a tongue of fire runs on the ground in front of it */
    if (counter % 3 == 0)
	addProjectile( x + 0.3 * sin(angle), PLANEY+0.12, z + 0.3 * cos(angle), PROJFIRE,
		       VAPGUST * sin(angle), -0.0005, VAPGUST * cos(angle), 10000, m);

    if (counter % 2)
	addProjectile( x, PLANEY+0.12, z, PROJFIRE, 0, -0.0005, 0, 10000, m);

    /* the range of the vapour: other flames around it */
    else
	for (i = 0; i < extra; i++)
	    {
	    angle = counter * 0.7 + i * TWOPI / extra;
	    addProjectile( x + 0.45 * sin(angle), PLANEY+0.12, z + 0.45 * cos(angle),
			   PROJFIRE, 0, -0.0005, 0, 10000, m);
	    }
    }


/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* googelon/flutter is firing their energy beam                  */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void updateBeam(struct monsterInfo * g,  struct targetInfo * t, float x, float z, struct tank * allTanks,  
		struct tree ** allTreePtrs, int numTrees, struct monsterInfo * m)
    {
    struct targetInfo * temptarget;
    struct tank * ttank, * temptank;
    struct tree * ttree;
    float loc1[3],  loc3[3];
    float rtankhorz,  rtankvert;
    float atankhorz,  atankvert;
    float abeamhorz,  abeamvert;
    float rbeamhorz,  rbeamvert;
    float hdiff,  vdiff;
    float tankx,  tanky,  tankz;
    float beamx,  beamy,  beamz;
    float height;
    float wide, high;
    float aimX, aimZ;
    float R;
    int itsDead;
    int i;
    int horz, vert;
    
    
    horz = m->headHorzRotate;
    vert = m->headVertRotate;

    R = beamOf(m);
	
    loc3[0] = x + R * -cos((900 + horz) * BIG_DEG_TO_RAD);
    loc3[2] = z + R * sin((900 + horz) * BIG_DEG_TO_RAD);

    if (vert < 0)
	loc3[1] = PLANEY+1.2*monsterSize(m) + R * sin(fabs(vert* BIG_DEG_TO_RAD));
    else
	loc3[1] = PLANEY+1.2*monsterSize(m) - R * sin(fabs(vert* BIG_DEG_TO_RAD));
    loc3[1] += footOf(m);


    loc1[0] = x;
    loc1[1] = PLANEY + 1.2 * monsterSize(m) + footOf(m);
    loc1[2] = z;


    /**********************************/
    /* does beam touch ground         */
    /**********************************/

    if (loc3[1] <= PLANEY + 0.1)
	{
	addProjectile(loc3[0], PLANEY + 0.175, loc3[2], PROJSCAR, 0, -0.0075, 0, 0, NULL);
	}
	
    /******************************/
    /* what does beam hit         */
    /******************************/
    
    if ((loc3[2] - loc1[2]) == 0)
	loc1[2] += NEARZERO;
	    
    rbeamhorz = fabs(sqrt(pow(loc3[0] - loc1[0], 2) + pow(loc3[2] - loc1[2], 2)));
    abeamhorz = atan((loc3[0] - loc1[0]) / (loc3[2] - loc1[2]));

    if ((loc3[2] - loc1[2]) < 0)
	abeamhorz += PI;

    hdiff = - abeamhorz;

    beamx = 0;		/* rbeamhorz * sin(abeamhorz + hdiff); */
    beamz = rbeamhorz;	/* rbeamhorz * cos(abeamhorz + hdiff); */
    
    if (beamz == 0)
	beamz = NEARZERO;

    rbeamvert = fabs(sqrt(pow(loc3[1] - loc1[1], 2) + beamz*beamz));
    abeamvert = atan( (loc3[1] - loc1[1]) / beamz);

    vdiff = -abeamvert;
    beamy = 0;		/* rbeamvert * sin(abeamvert + vdiff); */
    beamz = rbeamvert;	/* rbeamvert * cos(abeamvert + vdiff); */
    
    if (beamz < 0)
	abeamvert += PI;

    /**********************************/
    /* does beam touch a tank         */
    /**********************************/
	    
    temptank	= allTanks;

    while(temptank->next != NULL)
	{
	ttank = temptank->next;
	aimX = ttank->x;
	aimZ = ttank->z;
	if (ttank->strength > 0)
	    aimBoss(ttank, loc1[0], loc1[2], sin(horz * BIG_DEG_TO_RAD), cos(horz * BIG_DEG_TO_RAD), &aimX, &aimZ);

	if ((aimZ - loc1[2]) == 0)
	    loc1[2] += NEARZERO; 

	rtankhorz = fabs(sqrt((pow(aimX - loc1[0], 2) + pow(aimZ - loc1[2], 2))));
	atankhorz = atan( (aimX - loc1[0]) / (aimZ - loc1[2]));

	if ((aimZ - loc1[2]) < 0)
	    atankhorz += PI;
    
	tankx = rtankhorz * sin(atankhorz + hdiff);
	tankz = rtankhorz * cos(atankhorz + hdiff);

	if (tankz == 0)
	    tankz = NEARZERO;

	if ((ttank->type == HELO) || (ttank->type == CHH))
	    {
	    rtankvert = fabs(sqrt(pow(ttank->y - loc1[1], 2) + tankz*tankz));
	    atankvert = atan( (ttank->y - loc1[1]) / tankz);
	    }
	else /* tanks are positioned IN the ground so raise them up a bit */
	    {
	    rtankvert = fabs(sqrt(pow(ttank->y+0.2 - loc1[1], 2) + tankz*tankz));
	    atankvert = atan( (ttank->y+0.2 - loc1[1]) / tankz);
	    }

	if (tankz < 0)
	    atankvert += PI;

	tanky = rtankvert * sin(atankvert + vdiff);
	tankz = rtankvert * cos(atankvert + vdiff);

	itsDead = 0;

	wide = 0.25;
	high = 0.55;
	if (ttank->strength > 0)
	    bossSize(ttank, &wide, &high);

	switch(ttank->type){
	    case TANK:
	    case LAUNCHER:
	    case MASERTANK: if ((fabs(ttank->z - loc3[2]) <= BEAMKILL * vehicleSize(ttank)) &&
				(fabs(ttank->y - loc3[1]) <= 0.3 * vehicleSize(ttank)) &&
				(fabs(ttank->x - loc3[0]) <= BEAMKILL * vehicleSize(ttank)))
				itsDead = 1;
			    break;
			    
	    case HELO:
	    case CHH:	    if (ttank->kind)
				wide = 0.45;
			    else
				wide = 0.15;
			    if ((tankz >= 0) && (tankz <= (beamz + 0.2)) &&
				(fabs(tankx) < wide) && (fabs(tanky) < ((wide > 0.2) ? 0.3 : 0.15)))  
				itsDead = 1;
			    break;

	    case AIRPLANE: if ((tankz >= 0) && (tankz <= (beamz + 0.2)) &&
				(fabs(tankx) < 0.50) && (fabs(tanky) < 0.40))
				itsDead = 1;
			    break;

	    case FIGHTER: if ((tankz >= 0) && (tankz <= (beamz + 0.2)) &&
				(fabs(tankx) < 0.40) && (fabs(tanky) < 0.30))
				itsDead = 1;
			    break;
		    
	    case MECHAG:    if ((tankz >= 0) && (tankz <= (beamz+0.2)) &&
				(fabs(tankx) < wide) && (fabs(tanky) < high))
				itsDead = 1;
			    break;

	    case HERO:	    if ((tankz >= 0) && (tankz <= (beamz+0.2)) &&
				(fabs(tankx) < 0.2) && (fabs(tanky) < 0.55))
				itsDead = 1;
			    break;
			        
	    default:	    showError("Bogus Vehicle in Tank List! (updateBeam)");
			    break;
	    }

	if (itsDead)
	    {
	    ttank->damage -= 1 + hitWeak(ttank, aimX, ttank->y + 0.2 - tanky, aimZ);

	    switch (ttank->type)
		{
		case TANK:
		case LAUNCHER:
		case MASERTANK:
		case AIRPLANE:
		case FIGHTER:
		case HELO:	    addScore(ttank->type, m);
				    break;
				    
		case MECHAG:	    addScore(PARTIALM, m);
				    break;
				    
		case CHH:	    addScore(PARTIALC, m);
				    break;
				    
		case HERO:	    addScore(PARTIALH, m);
				    break;
		}
	    
	    if (ttank->damage <= 0)
		{
		/**********************************/
		/* if so, slag it!                */
		/**********************************/

		ttank->damage = -99;

		}		
	    }
	    
	temptank = temptank->next;
	}

/***********************/
/* check other targets */
/***********************/

    temptarget = t->next;

    while(temptarget != NULL)
	{
	if ((temptarget->monster.monsterID != m->monsterID) && !friends(m, &temptarget->monster) && !isHidden(&temptarget->monster))
	    {
	    if ((temptarget->z - loc1[2]) == 0)
		loc1[2] += NEARZERO; 
    
	    rtankhorz = fabs(sqrt((pow(temptarget->x - loc1[0], 2) + pow(temptarget->z - loc1[2], 2))));
	    atankhorz = atan( (temptarget->x - loc1[0]) / (temptarget->z - loc1[2]));
    
	    if ((temptarget->z - loc1[2]) < 0)
		atankhorz += PI;
	
	    tankx = rtankhorz * sin(atankhorz + hdiff);
	    tankz = rtankhorz * cos(atankhorz + hdiff);
    
	    if (tankz == 0)
		tankz = NEARZERO;
    
	    rtankvert = fabs(sqrt(pow(((temptarget->monster.height * 0.5 + temptarget->monster.bottom * 0.5) - loc1[1]), 2) + tankz*tankz));
	    atankvert = atan( ((temptarget->monster.height * 0.5 + temptarget->monster.bottom * 0.5) - loc1[1]) / tankz);


    
	    if (tankz < 0)
		atankvert += PI;
    
	    tanky = rtankvert * sin(atankvert + vdiff);
	    tankz = rtankvert * cos(atankvert + vdiff);
    
	    itsDead = 0;
    
	    switch(temptarget->monster.monster){
    
		case FLUTTER: if ((tankz >= 0) && (tankz <= (beamz + 0.2)) &&
				    (fabs(tankx) < 0.40) && (fabs(tanky) < 0.30))
				    itsDead = 1;
				break;
			
		case GOOGELON:
		case VAPOUR:
		case MEKAGON:
		case ARACHNA:
		case VERMIS:
		case FLORAX:
		case KRAKEN:
		case KONGAR:
		case MORPHAX:
		case MEDUSAR:
		case GRANITOR:
		case HYDRAX:
		case TECHS:    if ((tankz >= 0) && (tankz <= (beamz+0.2)) &&
				    (fabs(tankx) < 0.25) && (fabs(tanky) < 0.55))
				    itsDead = 1;
				break;
    				    
		default:	    showError("Bogus Monster in Target List! (updateBeam)");
				break;
		}
    
	    if (itsDead)
		{
		if ((m == g) && (temptarget->monster.energyRemaining > 0))
		    {
		    addScore(MONSTER, m);
		    temptarget->monster.hitByPlayer = 1;
		    provoke(&temptarget->monster);
		    }
		temptarget->monster.energyRemaining -= 1;
		}
		
	    }
	    temptarget = temptarget->next;
	}


/**************************/
/* check player's monster */
/**************************/

	if ((g != m) && !friends(g, m) && !isHidden(g))
	    {
	    if ((0 - loc1[2]) == 0)
		loc1[2] += NEARZERO; 
    
	    rtankhorz = fabs(sqrt(loc1[0]*loc1[0] + loc1[2]*loc1[2]));
	    atankhorz = atan( loc1[0] / loc1[2]);
    
	    if (-loc1[2] < 0)
		atankhorz += PI;
	
	    tankx = rtankhorz * sin(atankhorz + hdiff);
	    tankz = rtankhorz * cos(atankhorz + hdiff);
    
	    if (tankz == 0)
		tankz = NEARZERO;
    
	    rtankvert = fabs(sqrt(pow(((g->height * 0.5 + g->bottom * 0.5) - loc1[1]), 2) + tankz*tankz));
	    atankvert = atan( ((g->height * 0.5 + g->bottom * 0.5) - loc1[1]) / tankz);


    
	    if (tankz < 0)
		atankvert += PI;
    
	    tanky = rtankvert * sin(atankvert + vdiff);
	    tankz = rtankvert * cos(atankvert + vdiff);
    
	    itsDead = 0;
    
	    switch(g->monster){
    
		case FLUTTER: if ((tankz >= 0) && (tankz <= (beamz + 0.2)) &&
				    (fabs(tankx) < 0.40) && (fabs(tanky) < 0.30))
				    itsDead = 1;
				break;
			
		case GOOGELON:
		case VAPOUR:
		case MEKAGON:
		case ARACHNA:
		case VERMIS:
		case FLORAX:
		case KRAKEN:
		case KONGAR:
		case MORPHAX:
		case MEDUSAR:
		case GRANITOR:
		case HYDRAX:
		case TECHS:    if ((tankz >= 0) && (tankz <= (beamz+0.2)) &&
				    (fabs(tankx) < 0.25) && (fabs(tanky) < 0.55))
				    itsDead = 1;
				break;
    				    
		default:	    showError("Bogus Monster in Target List! (updateBeam)");
				break;
		}
    
	    if (itsDead)
		{
		addScore(MONSTER, m);
		g->energyRemaining -= 1;
		}
		
	    }





	
        /**********************************/
        /* does beam touch a tree         */
        /**********************************/
 
    for (i=0;i<numTrees;i++)
	{
	ttree = allTreePtrs[i];
	
	if ((ttree->z - loc1[2]) == 0)
	    loc1[2] += NEARZERO; 

	rtankhorz = fabs(sqrt(pow(ttree->x - loc1[0], 2) + pow(ttree->z - loc1[2], 2)));
	atankhorz = atan( (ttree->x - loc1[0]) / (ttree->z - loc1[2]));

	if ((ttree->z - loc1[2]) < 0)
	    atankhorz += PI;
    
	tankx = rtankhorz * sin(atankhorz + hdiff);
	tankz = rtankhorz * cos(atankhorz + hdiff);
	
	/* y of building is located on the plane*/

	if (ttree->type == 1)
	    switch(ttree->treeshape){
		case 1:	
		case 11:
		case 14:
		case 22:
		case 23:
		case 24:    height = 0.8;
			    break;
		case 5:
		case 6:
		case 13:
		case 28:
		case 31:
		case 32:    height = 0.3;
			    break;
		default:    height = 0.5;
			    break;
		}
	else
	    height = 0.5;
	
	if (tankz == 0)
	    tankz = NEARZERO;

	rtankvert = fabs(sqrt(pow(ttree->y + height - loc1[1], 2) + tankz * tankz));
	atankvert = atan( (ttree->y + height - loc1[1]) / tankz);

	if (tankz < 0)
	    atankvert += PI;

	tanky = rtankvert * sin(atankvert + vdiff);
	tankz = rtankvert * cos(atankvert + vdiff);

	if ((tankz >= 0) && (tankz <= (beamz + 0.2)) &&
	    (fabs(tankx) < 0.4) && (fabs(tanky) < height))
		hitTree(ttree, m, 1);
	}
    }


/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* decide whether a vehicle has been hit                         */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

int tankHit(struct tank * ttank, float xloc, float yloc, float zloc)
    {
    float blastx = 0, blasty = 0, blastz = 0;

    if (ttank->strength > 0)
	return(bossHit(ttank, xloc, yloc, zloc));
    if (isUnder(ttank))
	return(0);
    
     switch(ttank->type){
	case TANK:
	case LAUNCHER:
	case MASERTANK:	    blastx = blasty = blastz = BLASTRX05;
			    break;

	case HELO:	    blastx = blastz = BLASTRX075;
			    blasty = BLASTRX07;
			    break;

	case AIRPLANE:	    blastx = blastz = BLASTR;
			    blasty = BLASTRX07;
			    break;

	case FIGHTER:	    blastx = blastz = BLASTR;
			    blasty = BLASTRX05;
			    break;

	case CHH:	    blastx = blastz = BLASTRX06;
			    blasty = BLASTRX04;
			    break;

	case MECHAG:	    blastx = blastz = BLASTR;
			    blasty = BLASTRX2;
			    break;

	case HERO:	    blastx = blastz = BLASTRX04;
			    blasty = BLASTRX2;
			    break;

	default:	    showError("Bogus Vehicle in Tank List! (tankHit)");
			    break;
	}
		
    blastx *= vehicleSize(ttank);
    blasty *= vehicleSize(ttank);
    blastz *= vehicleSize(ttank);
    if ((fabs(ttank->x - xloc) < blastx) &&
	(fabs(ttank->z - zloc) < blastz) &&
	(fabs(ttank->y - yloc) < blasty))
	    return(1);
    else
	    return(0);
    }


