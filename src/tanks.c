/*
 * tanks.c
 * vehicles: arrival, movements, weapons and wrecks
 */

#include "game.h"

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void quickTanks()
{
    struct tank *temptank;

    /**********************************************************/
    /* copy all vehicles everywhere into quick-access array   */
    /**********************************************************/
  
    numTanksOnPlane = 0;
    for(temptank = tanklist->next;(temptank != NULL);temptank = temptank->next)
	{
	    allTanks2OnPlane[numTanksOnPlane] = temptank;
	    allTanksOnPlane[numTanksOnPlane] = *temptank;
	    numTanksOnPlane += 1;
	    if (numTanksOnPlane >= MAXTANKSONPLANE)
		{
		showError("Too many tanks on plane");
		numTanksOnPlane -= 1;
		}
	}
	
    for(temptank = slaglist->next;(temptank != NULL);temptank = temptank->next)
	{
	    allTanks2OnPlane[numTanksOnPlane] = temptank;
	    allTanksOnPlane[numTanksOnPlane] = *temptank;
	    numTanksOnPlane += 1;
	    if (numTanksOnPlane >= MAXTANKSONPLANE)
		{
		showError("Too Many Tanks on Plane");
		numTanksOnPlane -= 1;
		}
	}
 
 }
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* determine whether a vehicle is blocked                        */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
     
int checkForBlock(struct tank * ttank, float rad, float theta, float y)
{
    register int tankCounter;

    struct tank* ttank2;
    struct tree * temptree;
    struct targetInfo * temptarget;
    float tankInRad, tankOutRad;
    float treeInRad, treeOutRad;
    float raddy;
    float angle;
    float targx;
    float targz;
    float radi2;
    float angDiff;
    int useTarg;
    int blocked;
    
    tankInRad	= rad + 0.2;
    tankOutRad	= rad - 0.8;
    treeInRad	= rad + 0.3;
    treeOutRad	= rad - 1.2;


    blocked = 0;
    
    /**********************************************/
    /* is the vehicle blocked by another vehicle? */
    /**********************************************/

    tankCounter = 0;
    while ((tankCounter < numTanksOnPlane) && (!blocked))
	{
	ttank2 = allTanks2OnPlane[tankCounter];
	radi2 = ttank2->rad;
	
	if ((ttank->goforit == ttank2->goforit) &&
	    (tankInRad >= radi2)  &&	     /* check radius */
	    (tankOutRad <= radi2) &&
	    (ttank2 != ttank)    &&		    /* not same tank */
	    (fabs(theta - ttank2->theta) < 0.22) &&   /* check angle */
	    (fabs(ttank2->y - y) <= 0.6)	    /* check altitude */
	    )
		blocked = 1;

	tankCounter += 1;
	}

    /**********************************************************/
    /* is the vehicle blocked by a structure (tree,building)? */
    /**********************************************************/
    
    useTarg = 0;
    for(temptarget = targets->next; temptarget != NULL; temptarget = temptarget->next)
	if (&(temptarget->monster) == ttank->goforit)
	    {
	    targx = temptarget->x;
	    targz = temptarget->z;
	    useTarg = 1;
	    }

	for(temptree = treelist->next;(temptree != NULL) && (!blocked); temptree = temptree->next)
	    {
	    if (useTarg) /* radius to the target */
		{
		raddy = sqrt((temptree->x - targx) * (temptree->x - targx) + (temptree->z - targz) * (temptree->z - targz));
		}
	    else
		{
		raddy = temptree->rad; /* radius and theta to the player's monster */
		}
    
	    if ((treeInRad >= raddy) && (treeOutRad <= raddy) && (y <= (temptree->height + 0.5)) && !isBridge(temptree) && (temptree->type != DRYLAKE))
		{
		if (useTarg) /* theta to the target */
		    {
		    angle = computeAngle(temptree->z, targz, temptree->x, targx);
		    }
		else
		    {
		    angle = temptree->theta;
		    }
	
		if (angle < 0)
		    angle += TWOPI;
		else if (angle >= TWOPI)
		    angle -= TWOPI;
		
		if (theta < 0)
		    theta += TWOPI;
		else if (theta >= TWOPI)
		    theta -= TWOPI;
	    
		angDiff = theta - angle;
	    
		if ((fabs(angDiff) < 0.31) || (fabs(angDiff + TWOPI) < 0.31) ||
		    (fabs(angDiff - TWOPI) < 0.31))
		    blocked = 1;
		}
	    }
	
    return (blocked);
 } 
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a new military vehicle is entering the game                   */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void addNewTank(struct targetInfo * targets, float startx, float startz, int starttype, struct tank * tanklist, 
		struct tree * treelist, int mainCounter, int firingDelay, struct monsterInfo * G)
{
    float amount,amount2;
    float xabs,zabs;
    int attempts;
    int type,  side;
    int blocked;
    int howManyOfEach;
    float minX, minZ, maxX, maxZ;
    float ttankx, ttankz;
    struct targetInfo * temptarget;
    char newtype = TANK;

    struct targetInfo * nearestTarget;
    float radToNearestTarget;
    struct monsterInfo * nearestMonster = G;
    float centerX = 0, centerZ = 0;
    float rad;
    
    struct tank * temptank,  *ttank;
    struct tree * temptree;
        
#ifdef SOUND

    ALfloat tankpos[3];
#endif
    /*********************************/
    /* decide on type of vehicle     */
    /*********************************/

/* disable the adding of vehicles in networked games */

if (netUp || client)
    return;


if ((starttype != -1) && (netUp || client))
    return;
    
    type = rand() % 100;

if (netUp)
    {
    if (type > 50)
	newtype = MASERTANK;
    }
else if (mode == PLAYMODE)
    newtype = chooseVehicle(mainCounter);
else
    {
    if ((type < 28) && (mainCounter  > 750))
	newtype = MASERTANK;
    else if ((type >= 28) && (type < 45))
	newtype	= HELO;
    else if ((type >= 45) && (type < 60))
	newtype	= LAUNCHER;
    else if ((type >= 60) && (type < 65) && (mainCounter  > 1000))
	newtype	= AIRPLANE;
    else if ((type >= 65) && (type < 70) && (mainCounter  > 750))
	newtype	= FIGHTER;
    else if ((type >= 90) && (type < 92) && (mainCounter  > 3000))
	newtype	= HERO;
    else if ((type >= 92) && (type < 97) && (mainCounter  > 2000))
	newtype	= CHH;
    else if ((type >= 97) && (mainCounter  > 1250))
	newtype	= MECHAG;
    else
	newtype = TANK;
    }
    
if ((!netUp) || (newtype == MASERTANK))
{
    /***************************************************************/
    /* ensure max of 1 bomber, 2 mechagoogelons, 2 heros on screen */
    /***************************************************************/
	    
    howManyOfEach = 0;

    if ((newtype == AIRPLANE) || (newtype == FIGHTER) || (newtype == MECHAG) || (newtype == HERO))
	{
	for(ttank = tanklist->next; ttank != NULL; ttank = ttank->next)
	    if (ttank->type == newtype)
		howManyOfEach += 1;
			
	if ((((newtype == AIRPLANE) || (newtype == FIGHTER))  && (howManyOfEach >= 1))
	|| ((newtype != AIRPLANE) && (newtype != FIGHTER) && (howManyOfEach >= 2)))
	    newtype = TANK;
	}

    /************************************/
    /* choose where vehicle will appear */
    /************************************/

    maxX = 0;
    maxZ = 0;
    minX = 0;
    minZ = 0;


    for(temptarget = targets->next;temptarget != NULL;temptarget = temptarget->next)
	{
	if (temptarget->x > maxX)
	    maxX = temptarget->x;
	if (temptarget->x < minX)
	    minX = temptarget->x;
	if (temptarget->z > maxZ)
	    maxZ = temptarget->z;
	if (temptarget->z < minZ)
	    minZ = temptarget->z;
	}

	maxX += (PLANESIZE+1);
	maxZ += (PLANESIZE+1);
	minX -= (PLANESIZE+1);
	minZ -= (PLANESIZE+1);

	if (fabs(maxX) > fabs(minX))
	    xabs = fabs(maxX);
	else
	    xabs = fabs(minX);


	if (fabs(maxZ) > fabs(minZ))
	    zabs = fabs(maxZ);
	else
	    zabs = fabs(minZ);


    blocked = 1;
    attempts = 0;

    temptank = (struct tank *) calloc(1, sizeTank);
    
    if (temptank != NULL)
	{
	while ((blocked) && (attempts < 1000))
	    {
	    attempts += 1;
	    side = rand() % 4; 
	    amount = randy(xabs);
	    amount2 = randy(zabs);
	
	    switch(side)
		{
		case 0: temptank->x = amount;
			temptank->z = minZ;
			break;

		case 1: temptank->z = amount2;
			temptank->x = minX;
			break;

		case 2: temptank->x = amount;
			temptank->z = maxZ;
			break;

		case 3: temptank->z = amount2;
			temptank->x = maxX;
			break;
		}
	
	    temptank->y = PLANEY;
	    
	    if (newtype == HERO)
		{
		temptank->x /= (2+randy(0.5));
		temptank->z /= (2+randy(0.5));		    
		}
	
	    /***********************/
	    /* check for obstacles */
	    /***********************/

	    ttankx = temptank->x;
	    ttankz = temptank->z;

	    /************************************************/
	    /* need to compute radius to the nearest target */
	    /************************************************/

	    radToNearestTarget = 10000;
	    nearestTarget = NULL;
	        
	    for(temptarget = targets->next; temptarget != NULL; temptarget = temptarget->next)
		{
		rad = sqrt((ttankx - temptarget->x) * (ttankx - temptarget->x) + (ttankz - temptarget->z) * (ttankz - temptarget->z));
		if (rad < radToNearestTarget)
		    {
		    radToNearestTarget  = rad;
		    nearestTarget	= temptarget;
		    nearestMonster	= &(nearestTarget->monster);
		    centerX		= nearestTarget->x;
		    centerZ		= nearestTarget->z;
		    }
		}
    
	    /**********************************************/
	    /* need to compute radius to player's monster */
	    /**********************************************/
    
	    rad = sqrt(ttankx * ttankx + ttankz * ttankz);
    
	    if (rad < radToNearestTarget)
		{
		radToNearestTarget  = rad;
		nearestTarget	    = NULL;
		nearestMonster	    = G;
		centerX		    = 0;
		centerZ		    = 0;
		}
    
    
	    temptank->rad = radToNearestTarget;
	    temptank->goforit = nearestMonster;
    
	    temptank->theta = computeAngle(ttankz, centerZ, ttankx, centerX);
    
	    blocked = checkForBlock(temptank, temptank->rad, temptank->theta, temptank->y);
	    
	    if (rad > 2 * PLANESIZE)
		blocked = 1;
	}

	temptank->goforit = NULL;
	

	/**************************************/
	/* set up specific vehicle attributes */
	/**************************************/

	if (attempts >= 1500)
	    {
	    showError("Nowhere to put a new vehicle");
	    free(temptank);
	    }
	else
	    {
	    temptank->finalR = (rand() % 1000) * 0.002 + 1.0;
	    temptank->type = newtype;
	    
	    if (starttype != -1)
		{
		temptank->type = (char) starttype;
		temptank->x = startx;
		temptank->z = startz;
		}
	    else
		leaveBase(temptank);

	    temptank->count = firingDelay;
	    temptank->maserCount = 0;
	    temptank->walking = 0;
	    temptank->strength = 0;
	    temptank->boss = temptank->path = 0;

	    temptank->number = currentTankNumber++;
	    
	    temptank->subtype = (char) (rand() % 2);

	    temptank->range	= vehicleTuning(temptank->type)->range;
	    temptank->minrange	= vehicleTuning(temptank->type)->nearest;
	    temptank->damage	= vehicleTuning(temptank->type)->strength;
	    if (vehicleSize(temptank) > 1)
		temptank->damage *= 2;
	    temptank->speed	= vehicleTuning(temptank->type)->speed * TANKV;

	    switch (temptank->type)
		{
		case TANK:	    break;
				    
		case LAUNCHER:	    temptank->count	= firingDelay/3;
				    break;

		case MASERTANK:	    break;

		case HELO:	    temptank->y		= PLANEY + 1.0 + randy(0.2);
				    break;
				    
		case MECHAG:	    temptank->y		= PLANEY +0.4;
				    break;
				    
		case CHH:	    temptank->y		= PLANEY + 1.0 + randy(0.2);
				    break;
				    
		case HERO:	    temptank->y		= PLANEY +0.58;
				    
				    temptree = (struct tree *) calloc(1, sizeof(struct tree));
				    if (temptree != NULL)
					{
					temptree->x		= temptank->x;
					temptree->z		= temptank->z; 
					temptree->type		= 1;
					temptree->treeshape	= 33;
					temptree->y		= PLANEY;
					temptree->deathCount	= 0;	    
					temptree->wounds = 0;
					temptree->lastHit = 0;
					temptree->death2	= -1;	    
					temptree->intact	= 1;	    
					temptree->height	= buildingHeight(temptree->type, temptree->treeshape);

					temptree->next		= treelist->next;
					treelist->next		= temptree;
					}
				    break;
				    
		case AIRPLANE:	    temptank->y		= PLANEY +2.5 + randy(0.25);
				    temptank->finalR	= -1;
				    break;

		case FIGHTER:	    temptank->y		= PLANEY + 2.0 + randy(0.2);
				    temptank->finalR	= -1;
				    temptank->count = 0;
				    break;

		default:	showError("Bogus Vehicle Type! (addNewTank)");
				break;
		}
#ifdef SOUND
		temptank->source = 0;
#endif
	    if (starttype == -1)
		specialVehicle(temptank);
	    setMotion(&temptank->motion, temptank->x, temptank->y, temptank->z);
	    temptank->oldtheta = temptank->theta;
	    temptank->oldrad = temptank->rad;

	    temptank->next = tanklist->next;
	    tanklist->next = temptank;
	    }
	}
}
}
/* a vehicle about to be freed must leave the array of the vehicles on the  */
/* plane, which is still used by checkForBlock during the same step         */

void forgetTank(struct tank * ttank)
{
    int i;

    for (i = 0; i < numTanksOnPlane; i++)
	if (allTanks2OnPlane[i] == ttank)
	    {
	    numTanksOnPlane--;
	    allTanks2OnPlane[i] = allTanks2OnPlane[numTanksOnPlane];
	    allTanksOnPlane[i] = allTanksOnPlane[numTanksOnPlane];
	    return;
	    }
}
    
void updateTanks(struct tank * allTanks, float width, float height,
		float bottom, int dead, int monster, 
		struct tank* slag, float accuracy, int firingDelay, 
		int mainCounter, struct monsterInfo * m, struct targetInfo * targets)
    {
    float xv,  yv,  zv;
    float Vplane, angle;
    int blocked, maserOn;
    struct tank *killertank,  *ttank, *temptank;
    float energyLoss;
    float tankx,  tankz;
    int tanktype;
    
    float rad;
    float radToNearestTarget;
    struct targetInfo * nearestTarget;

    int aircraft;
    struct targetInfo * temptarget;
    struct monsterInfo * nearestMonster;
    
    float centerX,  centerZ;
    float nearAngle;
    
    
    int targetCounter, targetc;
    float targetxs[MAXTARGETS+1];
    float targetzs[MAXTARGETS+1];
    struct targetInfo * targetinfs[MAXTARGETS+1];

    /****************************************/
    /* move targets into quick access array */
    /****************************************/

    targetCounter = 0;
    for(temptarget = targets->next;temptarget != NULL;temptarget = temptarget->next)
	{
	targetxs[targetCounter]	    = temptarget->x;
	targetzs[targetCounter]	    = temptarget->z;
	targetinfs[targetCounter]   = temptarget;
	targetCounter++;
	}
    
    centerX	= 0;
    centerZ	= 0;
    nearestMonster = m;
    
    maserOn	= 0;
    energyLoss	= 0;

    temptank	= allTanks;

    while(temptank->next != NULL)
	{
	ttank = temptank->next;
	ttank->count -= 1;

	tankx = ttank->x;
	tankz = ttank->z;
	tanktype = ttank->type;

	radToNearestTarget = 10000;
	nearestTarget = NULL;

	/************************************************/
	/* need to compute radius to the nearest target */
	/************************************************/
		
	for(targetc = 0; targetc < targetCounter; targetc++)
	{
	    rad = sqrt((tankx-targetxs[targetc]) * (tankx-targetxs[targetc]) + (tankz-targetzs[targetc]) * (tankz-targetzs[targetc]));
	    if (rad < radToNearestTarget)
		{
	 	    radToNearestTarget  = rad;
	 	    nearestTarget	    = targetinfs[targetc];
	 	    nearestMonster	    = &(nearestTarget->monster);
	 	    centerX		    = nearestTarget->x;
	 	    centerZ		    = nearestTarget->z;
		}
    }

	/**********************************************/
	/* need to compute radius to player's monster */
	/**********************************************/

	rad = sqrt(tankx * tankx + tankz * tankz);

	if (rad < radToNearestTarget)
    {
	    radToNearestTarget	= rad;
	    nearestTarget	= NULL;
	    nearestMonster	= m;
	    centerX		= 0;
	    centerZ		= 0;
	}

	/* it prefers the egg, or the little monster */
	{
	struct monsterInfo * egg = eggHunted(ttank, radToNearestTarget, &centerX, &centerZ);

	if (egg != NULL)
	    {
	    nearestMonster	= egg;
	    nearestTarget	= NULL;
	    radToNearestTarget	= hypot(tankx - centerX, tankz - centerZ);
	    }
	}


	ttank->rad = radToNearestTarget;
	ttank->goforit = nearestMonster;


	if (tanktype == MECHAG) /* mechaG shoots 5X as fast*/
	    ttank->count -= 4;

	if (tanktype == CHH) /* 009CHH shoots 2X as fast*/
	    ttank->count -= 1;



	if (ttank->z == 0)
	    ttank->z = NEARZERO; 

	    angle = computeAngle(tankz, centerZ, tankx, centerX);

	/**************************/
	/* deal with the aircraft */
	/**************************/

	if ((tanktype == AIRPLANE) || (tanktype == FIGHTER))
	    aircraft = 1;
	else
	    aircraft = 0;
	    
	if ((!aircraft) || (aircraft && (ttank->rad > (PLANESIZE*2.5))))
    {
	    nearAngle = angle;
	    if (fabs(ttank->theta - (angle + TWOPI)) < fabs(ttank->theta - nearAngle))
		    nearAngle = angle + TWOPI;
	    if (fabs(ttank->theta - (angle - TWOPI)) < fabs(ttank->theta - nearAngle))
		    nearAngle = angle - TWOPI;
		
	    ttank->theta = 0.8 * ttank->theta + 0.2 * nearAngle;

	    if (ttank->theta < 0)
		    ttank->theta += TWOPI;
	    else if (ttank->theta >= TWOPI)
		    ttank->theta -= TWOPI;
	}


	if (aircraft && (ttank->rad > (PLANESIZE*2.5)))
	    ttank->count = 0;
	    
	    
	if ((tanktype == MASERTANK) || (tanktype == CHH) || (tanktype == MECHAG))
    {
	    ttank->rand1 = randy(0.025);
	    ttank->rand2 = randy(0.025);
	    ttank->rand3 = randy(0.025);
	}

	/**********************************/	
	/* move vehicle                   */
	/**********************************/

	if ((ttank->strength > 0) && moveBoss(ttank))
	    ;
	else if (ttank->dazed > 0)
	    ;
	else if (ttank->perched)
	    ;
	else if (ttank->boat)
	    moveBoat(ttank);
	else if ((ttank->rad > ttank->finalR) || tooFar(ttank, nearestMonster) || (tanktype == AIRPLANE) || (tanktype == FIGHTER))
    {

	    /**********************************/
	    /* check for obstacles            */
	    /**********************************/

	    if ((tanktype == AIRPLANE) || (tanktype == FIGHTER) || (ttank->strength > 0))
		    blocked = 0;
	    else
		    blocked = checkForBlock(ttank, ttank->rad,  ttank->theta,  ttank->y);

	    if (!blocked)
		{
		    Vplane = ttank->speed * climateSpeed(tanktype) * terrainSpeed(ttank);
	    
		    ttank->walking += 1;
	    
		    ttank->zv = cos(ttank->theta) * Vplane;
		    ttank->xv = sin(ttank->theta) * Vplane;

		    ttank->x += ttank->xv;
		    ttank->z += ttank->zv;
#ifdef SOUND

            /*updates the source position*/
            //alSource3f( ttank->source, AL_POSITION, ttank->x,ttank->y,ttank->z);
#endif
		}
	    else
		goAround(ttank, ttank->speed * climateSpeed(tanktype) * terrainSpeed(ttank));
    }
  
#ifdef SOUND
    /* once the monster is dead removes the beam sound */
    if ( ( nearestMonster->monsterIsDead == 1) || (ttank->rad > sightRange(ttank, nearestMonster)) || (ttank->rad < ttank->minrange))
	{
         switch(tanktype)
         {
             case MECHAG:
             case CHH:
             case MASERTANK:
             {
                   if ( ttank->maserCount > 0)
                   {
                        ttank->maserCount = 0;
                        
                        /*stop the beam sound*/
                        stopSound(ttank->source);
                        ttank->source = 0;
                   }
             }
             break;
             
             case HERO:
             {
                   if ( ttank->maserCount > 0 && ttank->subtype==1)
                   {
                        ttank->maserCount = 0;
                        
                        /*stop the beam sound*/
                        stopSound(ttank->source);
                        ttank->source = 0;
                   }
             }
             break;
         }
	}
#endif
	
	if ((!dead) && (ttank->dazed <= 0) && (nearestMonster->monsterIsDead != 1) && (ttank->rad <= sightRange(ttank, nearestMonster)) && (ttank->rad >= ttank->minrange))
	{
	/**********************************/
	/* mechaGoogelon firing           */
	/**********************************/

	if ((ttank->strength > 0) && bossFires(ttank, centerX, centerZ))
	    ;
	else if (ttank->kind)
	    specialFires(ttank, nearestMonster);
	else if ((tanktype == MECHAG))
	    {
	    if ((ttank->count <= 0) && ((rand() % 5) == 0) )
		{	    	    
		xv = - (ttank->x-centerX) / 12;
		yv = ((height - bottom) * 0.5 + bottom - ttank->y) / 12;	    
		zv = - (ttank->z-centerZ) / 12;

#ifdef SOUND
       doSoundAt(getFreeSource(),TANKFIRE, AL_FALSE,
                 ttank->x, ttank->y, ttank->z );
#endif
	
		addProjectile( ttank->x, ttank->y, ttank->z, PROJROCKET, 
		    xv, yv, zv, accuracy*0.33, NULL);
		projectFlight->next->strong = (ttank->strength > 0);
		
		ttank->count = firingDelay;
		}

	    /* a boss without its head has no beam any more */
	    if ((ttank->count <= 0) && (ttank->maserCount <= 0) && !weakBroken(ttank) && ((rand() % 10) == 0))
		{
		ttank->maserCount = 10 + (rand() % 5);
		ttank->count = firingDelay;

#ifdef SOUND
   
            /*starts the beam sound*/
            if(ttank->source == 0 )
                ttank->source = getFreeSource();
              
            doSoundAt(ttank->source, TANKMASER, AL_TRUE,
                      ttank->x, ttank->y, ttank->z);

#endif
		
		}
	    if ( ttank->maserCount > 0 )
		{
		maserOn = 1;
		ttank->maserCount -= 1;
		
#ifdef SOUND
        /* turn off the beam when monster is alive */
        if ( ttank->maserCount == 0)
        {
           /*stop the beam sound*/
           stopSound(ttank->source);
           ttank->source = 0;
        }

#endif		
		
		takeRay(nearestMonster, ttank, 0.5);
		}					
	    }

	/**********************************/
	/* 009 CHH firing                 */
	/**********************************/

	if ((tanktype == CHH))
	    {
	    if ((ttank->count <= 0) && ((rand() % 5) == 0))
		{
		xv = - (ttank->x-centerX) / 12;
		yv = ((height - bottom) * 0.5 + bottom - ttank->y) / 12;	    
		zv = - (ttank->z-centerZ) / 12;
		
#ifdef SOUND
       doSoundAt(getFreeSource(),TANKFIRE, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
#endif	
		addProjectile( ttank->x, ttank->y, ttank->z, PROJROCKET, 
		    xv, yv, zv, accuracy*0.5, NULL);
		
		ttank->count = firingDelay;
		}
		
	    if ((ttank->count <= 0) && (ttank->maserCount <= 0) && ((rand() % 10) == 0))
		{
		ttank->maserCount = 10 + (rand() % 5);
		ttank->count = firingDelay;

#ifdef SOUND
    
        
         /*starts the beam sound*/
         if(ttank->source == 0 )
             ttank->source = getFreeSource();
                 
         doSoundAt(ttank->source, TANKMASER, AL_TRUE,
                   ttank->x, ttank->y, ttank->z);
        
#endif
		
		}
	    if ( ttank->maserCount > 0 )
		{
		maserOn = 1;
		ttank->maserCount -= 1;	
  	    	
#ifdef SOUND
        if(ttank->maserCount == 0)
        {
            /*stop the beam sound*/
            stopSound(ttank->source);
            ttank->source = 0;
        }
#endif
		
		takeRay(nearestMonster, ttank, 0.5);
		}			
	    }
	    	    
	/**********************************/
	/* tank firing shell              */
	/**********************************/

	if ((tanktype == TANK) && (ttank->count <= 0) && ((rand() % 5) == 0))
	    {
	    ttank->count = firingDelay;
	    
	    if (monster == FLUTTER)
		Vplane = sqrt(GRAVITY * ttank->rad) * 0.8071;
	    else
		Vplane = sqrt(GRAVITY * ttank->rad) * 0.7071;

	    /* farther, to reach a monster on a hill, and less from a hill */
	    float up = hillHeight(nearestMonster, 1) - (ttank->perched ? ttank->y - PLANEY : 0);
	    if (ttank->rad > 2 * up)
		Vplane /= sqrt(1 - up / ttank->rad);
	    
	    xv = sin(ttank->theta) * Vplane;
	    zv = cos(ttank->theta) * Vplane;
	    
#ifdef SOUND
       doSoundAt(getFreeSource(),TANKFIRE, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
#endif
	    addProjectile( ttank->x, ttank->y + 0.15, ttank->z, PROJTANK, 
		xv, Vplane, zv, accuracy, NULL);
	    }

	/************************************/
	/* airplane 'dropping' bomb         */
	/************************************/

	if ((tanktype == AIRPLANE) && (mainCounter % 2))
	    {	    
 
 #ifdef SOUND
       doSoundAt(getFreeSource(),TANKFIRE, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
#endif		
	    addProjectile(ttank->x, ttank->y-0.1, ttank->z, PROJTANK,  0, 0, 0,  0, NULL);  
	    }

	/************************************/
	/* fighter launchine missile        */
	/************************************/

	if ((tanktype == FIGHTER) && (ttank->count <= 0))
	    {	    		
	    ttank->count = 1000; /* way bug number */

	    xv = - (ttank->x-centerX) / 15;
	    yv = ((height - bottom) * 0.5 + bottom - ttank->y) / 15;	    
	    zv = - (ttank->z-centerZ) / 15;
	    
#ifdef SOUND
       doSoundAt(getFreeSource(),HELOROCKET, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
#endif

	    addProjectile(ttank->x, ttank->y-0.1, ttank->z, PROJROCKET, xv, yv, zv, accuracy * 0.75, NULL);  
	    addProjectile(ttank->x, ttank->y-0.1, ttank->z, PROJROCKET, xv, yv, zv, accuracy * 0.75, NULL);  
	    addProjectile(ttank->x, ttank->y-0.1, ttank->z, PROJROCKET, xv, yv, zv, accuracy * 0.75, NULL);  
	    addProjectile(ttank->x, ttank->y-0.1, ttank->z, PROJROCKET, xv, yv, zv, accuracy * 0.75, NULL);  
	    }
	
	/**********************************/
	/* helo firing rocket             */
	/**********************************/

	if ((tanktype == HELO) && !ttank->kind && (ttank->count <= 0) && ((rand() % 5) == 0))
	    {
	    ttank->count = firingDelay;

	    xv = - (ttank->x-centerX) / 15;
	    yv = ((height - bottom) * 0.5 + bottom - ttank->y) / 15;	    
	    zv = - (ttank->z-centerZ) / 15;
#ifdef SOUND
       doSoundAt(getFreeSource(),HELOROCKET, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
#endif
	    addProjectile( ttank->x, ttank->y-0.15, ttank->z, PROJROCKET, 
		xv, yv, zv, accuracy*2, NULL);
	    }

	/**********************************/
	/* launcher firing rocket         */
	/**********************************/

	if ((tanktype == LAUNCHER) && !ttank->kind && (ttank->count <= 0) && ((rand() % 5) == 0))
	    {
	    ttank->count = firingDelay/3;

	    yv = ((height - bottom) * 0.5 + bottom - ttank->y) / 15;	    

	    xv = - (ttank->x-centerX) / 15;
	    zv = - (ttank->z-centerZ) / 15;
	    
#ifdef SOUND
       doSoundAt(getFreeSource(),HELOROCKET, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
#endif
	    addProjectile( ttank->x, ttank->y+0.2, ttank->z, PROJROCKET, 
		xv, yv, zv, accuracy*0.4, NULL);
	    }
 
 	/**********************************/
	/* hero firing maser / shells     */
	/**********************************/

	if ( (tanktype == HERO))
	    {
	    if ((ttank->count <= 0) && (ttank->maserCount <= 0) && ((rand() % 5) == 0))
		{
		ttank->maserCount = 40;

#ifdef SOUND
        if(ttank->subtype == 1)
        { 
            /*starts the beam sound*/
            if(ttank->source == 0 )
                ttank->source = getFreeSource();
         
             doSoundAt(ttank->source, TANKMASER, AL_TRUE,
                  ttank->x, ttank->y, ttank->z);
         }

#endif			
	
		}

	    if (ttank->maserCount > 0)
		{
		ttank->maserCount -= 1;
		if (ttank->maserCount == 0)
		{
		    ttank->count = firingDelay;
#ifdef SOUND
        if(ttank->subtype == 1)
        {
            /*stop  beam sound*/
            stopSound(ttank->source);
            ttank->source = 0;
        }

#endif	
		
        }    	
		if ((ttank->maserCount > 10) && (ttank->maserCount < 30) && (ttank->subtype == 1))
		    {
		    maserOn = 1;

		    takeRay(nearestMonster, ttank, 0.5);
		    }
		    
		if ((ttank->maserCount > 10) && (ttank->maserCount < 30) && (ttank->subtype == 0))
		    {
		    xv = - (ttank->x-centerX) / 15;
		    yv = ((height - bottom) *0.5 + bottom - ttank->y) / 15;	    
		    zv = - (ttank->z-centerZ) / 15;

		    /* only one: a burst of pairs killed any monster at once */
		    addProjectile(ttank->x, ttank->y + 0.5, ttank->z, PROJHERO, xv, yv, zv, accuracy, NULL);
		    }
		}
	    }	    
   
	/**********************************/
	/* tank firing maser              */
	/**********************************/

	if (tanktype == MASERTANK)
    {
	    if (!client)
		{
	 	    if ((ttank->count <= 0) && (ttank->maserCount <= 0) && ((rand() % 5) == 0))
		    {
		        ttank->maserCount = 20 + (rand() % 5);
 #ifdef SOUND
         /*starts the beam sound*/
         if(ttank->source == 0 )
              ttank->source = getFreeSource();
         
         doSoundAt(ttank->source, TANKMASER, AL_TRUE,
                  ttank->x, ttank->y, ttank->z);
#endif	 
		    }
		}
		
	    if (ttank->maserCount > 0)
		{	    
	    	maserOn = 1;
		    ttank->maserCount -= 1;
		    
		    if (ttank->maserCount == 0)
		    {
		         ttank->count = firingDelay;
#ifdef SOUND
        /*stop the beam sound*/
        stopSound(ttank->source);
        ttank->source = 0;
#endif	    
            }	
            takeRay(nearestMonster, ttank, 0.3);
		}
	    }	    
	}
		    
	/**********************************/
	/* tank being crushed             */
	/**********************************/

	if ((ttank->x <= (centerX+width)) && (ttank->z <= (centerZ+width)) &&
	    (ttank->x >= (centerX-width)) && (ttank->z >= (centerZ-width)) &&
	    (ttank->y <= height) && (ttank->y >= bottom) && (!dead))
	    {
	    takeRay(nearestMonster, ttank, 0.75);

	    ttank->damage -= 1;

	    switch (tanktype)
		{
		case TANK:
		case LAUNCHER:
		case MASERTANK:
		case AIRPLANE:
		case FIGHTER:
		case HELO:	    addScore(tanktype, nearestMonster);
		
 #ifdef SOUND
        doSoundAt(getFreeSource(),EXPLOSION, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
 #endif
				    break;
				    
		case MECHAG:	    addScore(PARTIALM, nearestMonster);
				    break;
				    
		case CHH:	    addScore(PARTIALC, nearestMonster);
				    break;
				    
		case HERO:	    addScore(PARTIALH, nearestMonster);
				    break;
		}
	    }

	/**********************************/
	/* tank is dead                   */
	/**********************************/
	    
	if ((ttank->damage <= 0) && !guardSaves(ttank))
    {
 #ifdef SOUND
        /* if it was firing his beam it is needed turn it off*/
        if( (ttank->maserCount >0) && 
               (ttank->type == MASERTANK ||
                ttank->type == MECHAG    ||
                ttank->type == CHH       ||
                (ttank->type == HERO  && ttank->subtype ==1)
                )  )
        {
                stopSound(ttank->source);
                ttank->source = 0;
        }        
 #endif
	    addBoom(ttank->x, ttank->y, ttank->z, NULL);
	    smokeTank(ttank->x, ttank->y, ttank->z, ttank->strength > 0);
	    if (ttank->kind)
		specialLost(ttank);
		
	    killertank = temptank->next;
	    temptank->next = temptank->next->next;

	    switch (ttank->type)
		{
		case MECHAG:
		case CHH:
		case HERO:	    addScore(ttank->type, NULL);
		}

	    if ((ttank->damage <= -99) || (tanktype == MECHAG) || (tanktype == CHH) || (tanktype == HERO) ||
		(tanktype == AIRPLANE) || (tanktype == FIGHTER))
		{
		killertank->next = slag->next;
		slag->next = killertank;
		killertank->count = 1;
#ifdef SOUND
        switch (ttank->type)
		{
		case TANK:
		case LAUNCHER:
		case MASERTANK:
		case AIRPLANE:
		case FIGHTER:
		case HELO:
                    doSoundAt(getFreeSource(), SLAG, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
                    break;
        case MECHAG:	    
		case CHH:  
		case HERO:
                    doSoundAt(getFreeSource(), ELECTRIC, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
                    break;
        }
#endif
		}
	    else
		{
 #ifdef SOUND
        doSoundAt(getFreeSource(),EXPLOSION, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
 #endif
		forgetTank(killertank);
		free(killertank); 
		} 
    }
	else 
	    if (ttank->rad > 20 * PLANESIZE)
		{
		killertank = temptank->next;
		temptank->next = temptank->next->next;

		forgetTank(killertank);
		free(killertank);  

		}
	    else
		temptank = temptank->next;
	}   

 }
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* update all the vehicles in the process of dying               */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void updateSlagTanks(struct tank * allSlags)
{
    int i, j, k;
    float x, y, z;
    float zv,  xv;
    float Vplane;
    int dead;
    struct tank *killertank, *ttank, *temptank;
    int boom1,  boom2;
    
    temptank = allSlags;
    
    while(temptank->next != NULL)
	{
	ttank = temptank->next;
	
	ttank->count += 1;
	
	dead = 0;

	if (ttank->z == 0)
	    ttank->z = NEARZERO;

	if (((ttank->type == HELO) || (ttank->type == CHH)) && (ttank->y <= PLANEY+0.1))
	    {
	    addBoom(ttank->x, PLANEY, ttank->z, NULL);
	    dead = 1;
 #ifdef SOUND
        doSoundAt(getFreeSource(),EXPLOSION, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
 #endif
	    }

	if (((ttank->type == HELO) || (ttank->type == CHH) || (ttank->type == AIRPLANE) || (ttank->type == FIGHTER)) && (ttank->y > PLANEY))
	    {
	    ttank->y -= 0.04;
	    }
	    	    
	if ((ttank->type == AIRPLANE) || (ttank->type == FIGHTER))
    {
	    ttank->x += sin(ttank->theta) * TANKV;
	    ttank->z += cos(ttank->theta) * TANKV;

	    if (ttank->count > 5)
	    {
		     dead = 1;
#ifdef SOUND
         doSoundAt(getFreeSource(),CRASH, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
 #endif	   
        }
	}    
	    
	if ((ttank->type != HELO) && (ttank->type != CHH) && (ttank->type != AIRPLANE)
	&& (ttank->type != FIGHTER) && (ttank->count >= 40))
	    {
	    dead = 1;
	    }
	    
	x = ttank->x;
	y = ttank->y;
	z = ttank->z;
	    
	if (ttank->count % 2)
	    {
	    switch(ttank->type){
		case MECHAG:	addBoom(x + randy(0.15), y + (rand() % 1000) / 1000.0 - 0.4, 
				z + randy(0.15), NULL);
				for (i = 0; (i < 3) && (ttank->strength > 0); i++)
				    addBoom(x + randy(0.5), y + randy(0.8), z + randy(0.5), NULL);
				break;
		case AIRPLANE:
		case FIGHTER:
		case CHH:	addBoom(x + randy(0.25), y + randy(0.25), z + randy(0.25), NULL);
				break;
		}
	    }

		    
	if (((ttank->type == AIRPLANE) || (ttank->type == FIGHTER)) && (ttank->count >= 5))
    {
	    Vplane = sqrt(GRAVITY * 1.5) * 0.7071;
	    
 	
 	
		for (i=-1;i<2;i++)
		    for (j=-1;j<2;j++)
			for (k=-1;k<2;k++)
			    {
			    if ((rand() % 100) < 30)
				{
				zv = cos((rand() % 100) * 0.0628) * Vplane;
				xv = sin((rand() % 100) * 0.0628) * Vplane;
	
				addProjectile(x+i*0.2, y+(j*0.3), z+k*0.2, PROJTANK, 
					    xv,  Vplane,  zv, 75, NULL);
				}
			    }
	    }

	if ((ttank->type == HERO) && (ttank->count >= 40))
	    {
	    Vplane = sqrt(GRAVITY * 1.5) * 0.7071;
 #ifdef SOUND
        doSoundAt(getFreeSource(),EXPLOSION, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
 #endif	    
		for (i=-1;i<2;i++)
		    for (j=-1;j<2;j++)
			for (k=-1;k<2;k++)
			    {
			    zv = cos((rand() % 100) * 0.0628) * Vplane;
			    xv = sin((rand() % 100) * 0.0628) * Vplane;
	
			    if (ttank->subtype == 1)
				{
				boom1 = rand() % 3;
				boom2 = rand() % 3;
				}
			    else
				{
				boom1 = PROJTANK;
				boom2 = PROJHERO;
				}
			    
			    addProjectile(x+i*0.2, y+(j*0.3)+0.1, z+k*0.2, boom1, 
					    xv,  Vplane,  zv, 75, NULL);
			    zv = cos(rand()%100*0.0628) * Vplane;
			    xv = sin(rand()%100*0.0628) * Vplane;
	
			    addProjectile(x+i*0.2, y+(j*0.3)+0.1, z+k*0.2, boom2, 
					    xv,  Vplane,  zv, 75, NULL);
			    }
	    }

	if ((ttank->type == MECHAG) && (ttank->count >= 40))
	    {
	    Vplane = sqrt(GRAVITY * 1.5) * 1.4;
  #ifdef SOUND
        doSoundAt(getFreeSource(),CRASH, AL_FALSE,
                  ttank->x, ttank->y, ttank->z);
 #endif
		for (i=-1;i<2;i++)
		    for (j=-1;j<2;j++)
			for (k=-1;k<2;k++)
			    {
			    zv = cos((rand() % 100) * 0.0628) * Vplane;
			    xv = sin((rand() % 100) * 0.0628) * Vplane;
	
			    addProjectile(x+i*0.2, y+(j*0.3)+.1, z+k*0.2, PROJTANK, xv, Vplane, zv, 75, NULL);
			    }
	    }

	if (dead)
	    {
	    killertank = temptank->next;
	    temptank->next = temptank->next->next;
	    forgetTank(killertank);
	    free(killertank);
	    }
	else
	    temptank = temptank->next;
	}
 }
