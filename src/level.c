/*
 * level.c
 * loading of the cities, new games, difficulty, waves and boss
 */

#include "game.h"

#define ROADFILE "data/road"
#define TREEFILE "data/tree"
#define TANKFILE "data/tank"

/* how each difficulty changes the time between two arrivals of vehicles, */
/* the time between two of their shots, and their accuracy                */
static const struct
	{
	float arrival, firing, accuracy;
	} difficulties[MAXDIFFICULTY+1] = {
		{1.5,  1.5, 0.6},
		{1.0,  1.0, 1.0},
		{0.65, 0.7, 1.5}};

/* add a tree, a building, water or a hill to the city */

void addScenery(float x, float z, int type, int shape)
{
    struct tree * temptree = (struct tree *) calloc(1, sizeof(struct tree));
    struct tree unitHill;

    if (temptree == NULL)
	return;

    unitHill.type	    = 3;
    unitHill.y		    = PLANEY;
    unitHill.deathCount	    = 0;
    unitHill.death2	    = -1;
    unitHill.intact	    = 1;
    unitHill.wounds	    = 0;
    unitHill.lastHit	    = 0;

    temptree->x		    = x;
    temptree->z		    = z;
    temptree->type	    = (char) type;
    temptree->treeshape	    = (char) shape;
    temptree->y		    = PLANEY;
    temptree->deathCount    = 0;
    temptree->wounds	    = 0;
    temptree->lastHit	    = 0;
    temptree->death2	    = -1;
    temptree->intact	    = 1;
    temptree->height	    = buildingHeight(temptree->type, temptree->treeshape);
    temptree->number	    = treeID++;
    if (type == 1)
	{
	temptree->floors = chooseFloors(shape, x, z);
	temptree->height += floorsHeight(temptree);
	}

    if ((type == 1) && (shape == 31))
	addNewTank(targets, x, z, 1, tanklist, treelist, mainCounter, firingDelay, &Googelon);

    if ((type == 1) && (shape == 32))
	addNewTank(targets, x, z, 2, tanklist, treelist, mainCounter, firingDelay, &Googelon);

    /* the volcano is wide: its slopes stop the walkers */
    if ((type == 3) && (shape == VOLCANOSHAPE))
	{
	int i, j;

	for (i = -3; i <= 3; i++)
	    for (j = -3; j <= 3; j++)
		if ((i || j) && (i * i + j * j < 14))
		    buildHillPart(unitHill, SLOPESHAPE, x + 0.6 * i, z + 0.6 * j);
	}

    if ((type == 3) && (shape == 13))
	{
	/* create all the parts of the unit-hill */
	buildHillPart(unitHill, 0, x,     z);
	buildHillPart(unitHill, 2, x-0.6, z);
	buildHillPart(unitHill, 1, x,     z+0.6);
	buildHillPart(unitHill, 4, x+0.6, z);
	buildHillPart(unitHill, 3, x,     z-0.6);

	buildHillPart(unitHill, 7, x-0.6, z-0.6);
	buildHillPart(unitHill, 5, x+0.6, z+0.6);
	buildHillPart(unitHill, 8, x+0.6, z-0.6);

	*temptree = unitHill;
	temptree->treeshape = 6;
	temptree->x	    = x-0.6;
	temptree->z	    = z+0.6;
	temptree->height    = buildingHeight(temptree->type, temptree->treeshape);
	}

    /* nobody has to destroy the bridges */
    if ((type == 1) && (shape != BRIDGESHAPE))
	buildingsToDestroy += 1;

    temptree->next = treelist->next;
    treelist->next = temptree;
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* read the files of a city */

static void readCity(int level)
{
    float x, z;
    float garb1, garb2;
    int i, garb3;
    int type, shape;
    FILE * datafile;

    /* appends the level number and extension to the name of file*/
    char szLevelNumber[16];

    snprintf(szLevelNumber, sizeof(szLevelNumber), "%02u.data", level);
    
    /************************************/
    /* read in data file of roads       */
    /************************************/

    strcpy(fullPath, dataPath);
	strcat(fullPath, ROADFILE);
    strcat(fullPath, szLevelNumber);
    datafile = fopen(fullPath, "r");
  
    if (datafile == NULL)
	    showError("Could not load in road.data\n");
    else
	{

	    /* find out how many entries are in the road file */
		i = 0;
		do
	    {
	         if (fscanf(datafile,  "%f %f %d", &garb1,  &garb2, &garb3) != 3)
	         {
	             showError("road.data: the row of zeros at its end is missing\n");
	             garb1 = garb2 = garb3 = 0;
	         }
	         i += 1;
	    }
	    while (garb1 || garb2 || garb3);
	    
        fclose(datafile);
        
        roadSystem = (struct road *) calloc(i, sizeof(struct road));
        
        if (roadSystem == NULL)
            showError("Could not allocate array for road.data\n");
        else
	    {
	        roadSystem[i-1].type = NULLROAD;       
		    datafile = fopen(fullPath, "r");
		    i = i - 2;
		    
            for(; i >= 0; i--)
            {
                if (fscanf(datafile,  "%f %f %d", &garb1,  &garb2, &garb3) != 3)
                    break;
                roadSystem[i].x = garb1;
                roadSystem[i].y = garb2;
                roadSystem[i].type = (char) garb3;
            }
            fclose(datafile);
	    }
	}

	/************************************************************/
    /* read in data file of structures (trees, buildings, etc.) */
    /************************************************************/

    strcpy(fullPath, dataPath);
	strcat(fullPath, TREEFILE);
    strcat(fullPath, szLevelNumber);
    datafile = fopen(fullPath, "r");
    
    treeID = 0;
    buildingsToDestroy = 0;
    
    if (datafile == NULL)
	    showError("Could not load in tree.data\n");
    else
	{
	    do
	    {
	        if (fscanf(datafile,  "%f %f %d %d ", &x, &z, &type, &shape) != 4)
	        {
	            showError("tree.data: the row of zeros at its end is missing\n");
	            x = z = type = shape = 0;
	        }
	        if (x || z || type || shape)
	            addScenery(x, z, type, shape);
	    }
	    while (x || z || type || shape);


	/**************************************************************************/
	/* eliminate all trees that have been destroyed already in a network game */
	/**************************************************************************/
#ifdef NETPLAY
	if (netUp)
	    for (temptree = treelist->next; temptree != NULL; temptree = temptree->next)
		for(buildingNumber=0; buildingNumber< buildingBoomSoFarCounter; buildingNumber++)
		    if (temptree->number == buildingBoomSoFar[buildingNumber])
			temptree->intact = 0;
#endif

	    fclose(datafile);
	}
    
    /***********************************************/
    /* read in data file of prepositioned vehicles */
    /***********************************************/

    if (!netUp && !client)
	{
        strcpy(fullPath, dataPath);
        strcat(fullPath, TANKFILE);
        strcat(fullPath, szLevelNumber);
        datafile = fopen(fullPath, "r");
      
        if (datafile == NULL)
	        showError("Could not load in tank.data\n");
        else
	    {
	        do
            {
                if (fscanf(datafile,  "%f %f %d", &x, &z, &type) != 3)
                {
                    showError("tank.data: the row of zeros at its end is missing\n");
                    x = z = type = 0;
                }
                if (x || z || type)
                    addNewTank(targets, x, z, type, tanklist, treelist, mainCounter, firingDelay, &Googelon);
            }
            while (x || z || type);
            
            fclose(datafile);
	    }
	}
}

void loadLevel(int level)
{
    /*************************************************/
    /*clear previous trees, tanks, buidings and roads*/
    /*************************************************/
    clearLists();
    clearRoads();
    numTanksOnPlane = 0;	/* they do not exist any more */
    
    /******************************/
    /* set up the dummy head nodes*/
    /******************************/

    projectFlight = (struct projectile *) malloc(sizeProjectile);
    projectFlight->next = NULL;

    projectboom = (struct boom *) malloc(sizeBoom);
    projectboom->next = NULL;

    tanklist = (struct tank *) malloc(sizeTank);
    tanklist->next = NULL;

    slaglist = (struct tank *) malloc(sizeTank);
    slaglist->next = NULL;

    treelist = (struct tree *) calloc(1, sizeof(struct tree));
    treelist->next = NULL;

    targets = (struct targetInfo *) malloc(sizeof(struct targetInfo));
    targets->next = NULL;

#ifdef SOUND
    stopAllSounds();
    if(mode == DEMOMODE)
        playMusic(DEMO_MUSIC, AL_TRUE);
    else
        playMusic(PLAY_MUSIC, AL_TRUE);
#endif

    if (dailyGame)
	{
	treeID = buildingsToDestroy = 0;
	buildDailyCity();
	addDailyTanks();
	}
    else if (arenaGame)
	{
	treeID = buildingsToDestroy = 0;
	buildArena();
	}
    else if (training())
	{
	treeID = buildingsToDestroy = 0;
	buildTraining();
	}
    else if (ownGame)
	{
	treeID = buildingsToDestroy = 0;
	buildOwnCity();
	if (!editing)
	    addDailyTanks();
	}
    else
	readCity(level);

	/* reset position*/
    
    globalxshift	    = 0;
    globalzshift	    = 0;
    
    /* for showing the city name */
    levelStartCount = 60;
    
    /* transition between levels */
    levelEndCount = 0;

    bossState = bossBonus = bossCount = 0;
    forgetPlaces();
    startCityStats();
    forgetEffects();
    forgetBlasts();
    forgetMelee();
    resetClash();
    resetRage();
    resetRoar();
    resetDodge();
    resetJoint();
    resetClimb();
    resetHills();
    resetGrip();
    resetParry();
    resetFinish();
    resetFusion();
    resetSalvos();
    resetMutation();
    resetKongar();
    resetMorphax();
    resetMedusar();
    resetGranitor();
    resetSignature();
    resetAlert();
    loadSky(level);	/* before what depends on it */
    resetClimate();
    resetSwim();
    forgetCraters();
    resetTraces();
    resetIdle();
    placeTides(level);
    placeDomes(level);
    startTraffic(level);
    resetEvacuation(level);
    placeMountain(level);
    placeDam(level);
    placeBase();
    placeDefenses(level);
    placeMonument(level);
    placePerched(level);
    placeMetro(level);
    placeAirport(level);
    placePlants(level);
    planBlazes(level);
    placeHerds(level);
    resetSlow();
    resetTopples();
    resetTitans();
    resetCranes();
    rebuildCity(level);
    findVolcano(level);
    planDisaster(level);
    planMission(level);
    planEgg(level);
    placeRobot(level);
    placeTraps(level);
    resetMissile();
    planHand(level);
    forgetThrow();
    startObjectives(buildingsToDestroy);
    resetRadio();
    resetGeneral();
    resetConvoy();
    resetSquad();
    resetChief();
    resetFunfair();
    resetSlides();
    resetDay();

    placeSecond();
    planModes();

    /* do not blend with the previous city */
    rememberStep();
    
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void buildHillPart(struct tree unitHill, int shape, float x, float z)
    {
    struct tree * temptree;

    temptree = (struct tree *) calloc(1, sizeof(struct tree));

    if (temptree != NULL)
	{
	*temptree = unitHill;		    
	temptree->treeshape = shape;
	temptree->x	    = x;
	temptree->z	    = z;
	temptree->height    = buildingHeight(temptree->type, temptree->treeshape);
	temptree->number    = treeID++;
    
	temptree->next	    = treelist->next;
	treelist->next	    = temptree;
	}
 }
 
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* reset everything for a new game                               */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* age of the game for the enemies: they become more dangerous with time */

int danger(void)
{
    return(mainCounter + wave * WAVEDANGER);
}
void updateDifficulty(void)
{
    /* the player who commands the army wants it to be dangerous */
    int level = (defendGame && (mode == PLAYMODE)) ? MAXDIFFICULTY - difficulty : difficulty;

    /*************************************/
    /* vehicles arrive faster later on   */
    /*************************************/
  
    arrivalTime = (int) (ARRIVALRATE - (danger() * 0.0010));
    if (arrivalTime < 20)
	arrivalTime = 20;

    /*************************************/
    /* vehicles more accurate later on   */
    /*************************************/

    accuracy = (STARTACCURACY + (danger() * 0.005));
    if (accuracy > 500)
	accuracy = 500;

    /*************************************/
    /* vehicles fire faster later on     */
    /*************************************/

    firingDelay = (int) (STARTFIRINGDELAY - (danger() * 0.0010));
    if (firingDelay < 43)
	firingDelay = 43;

    arrivalTime *= difficulties[level].arrival * alertArrival() * baseArrival() * handArrival() * tacticArrival() * scenarioArrival();
    accuracy    *= difficulties[level].accuracy;
    firingDelay *= difficulties[level].firing;
}
void setPlayConditions()
{

    FILE * roadFile;
    int buildingNumber;

    /* the same game must be the same again: see replay.c */
    offsetX = 0;
    flameCount = 0;
    currentTankNumber = 1;
    resetCityStep();
    startFilm();
    moreThanOne = 0;

#ifdef NETPLAY
    setUnconnected();
#endif   


    victory = 0;
    if (mode == PLAYMODE)
	forgetMemories();
    leaveSave();
    startTutorial();

    /*********************************/
    /* load the first level          */
    /*********************************/
    if (reachedCity >= maxLevels)
	reachedCity = maxLevels - 1;
    if (startCity >= maxLevels)
	startCity = 0;

    startChallenge();
    startDefend();
    startArena();
    startModes();
    forgetEgg();
    countGame();
    warGame = 0;
    currentLevel = (mode != PLAYMODE) ? 0 : challengeGame ? challengeCity() : trekking() ? startTrek() : storyOn() ? startStory() : (gameMode == GAMEWAR) ? startWar() : ((specialGame == GAMEBOSSES) || training()) ? 0 : startCity;
    forgetFusion();
    startTourney();
    startDuo();
    startMods();
    dailyGame = isDaily(gameMode) && (mode == PLAYMODE);
    if (dailyGame)
	{
	prepareDaily();
	currentLevel = dailyChoice(3, (maxLevels < DAILYBOSSES) ? maxLevels : DAILYBOSSES);	/* its boss and the bonus */
	}
    ownGame = isOwn(gameMode) && (mode == PLAYMODE);
    if (ownGame)
	currentLevel = ownLevel();
    loadLevel(currentLevel);
    
    /*********************************/
    /* reset general game parmeters  */
    /*********************************/

    view = OMNISCIENTVIEW;

    mainCounter		    = 0;
    survivalGame	    = (gameMode == GAMESURVIVAL) && (mode == PLAYMODE);
    wave = waveCount	    = 0;
    updateDifficulty();

    killtanks = killmtanks = killhelos = 0;
    killCHHs = killheros = killmechags = 0;
    killlaunchers = killfighters = killplanes = 0;

    xrot = xsaverot	    = hiding() ? 420 : 300;
    yrot = ysaverot	    = 0;
    
    if (!netUp && !client)
	    buildingBoomSoFarCounter = 0;

    Googelon = resetMonsterParameters(Googelon);
    buildPlayer();
    shrinkMonster();
    Googelon.human = (duoGame != ONEPLAYER);
    startCampaign(0);
    resetPowers();
    resetSecond();
    resetPlants();
    resetKraken();
    resetHydrax();
    resetKongar();
    resetMorphax();
    resetMedusar();
    forgetGranitor();
    resetArmy();
    forgetChief(0);
    resetCamera();
    resetUpgrades(((mode == PLAYMODE) && !challengeGame && !defendGame && !arenaGame && !trekking()) ? currentLevel : 0);
    giveGene();
    prepareDefend();
    startGhost();
    if (isWeak())
	Googelon.energyRemaining = weakEnergy();

#ifdef SOUND
    if ((mode == PLAYMODE) && !editing)
	doSoundAt(getFreeSource(), CRY + Googelon.monster, AL_FALSE, 0, 0, 0);
#endif

    rememberStep();
    

/***********************************************************
 code to print out the state of the shared memory arena 

	{
	struct mallinfo mi;
	
	mi = amallinfo(arena);
	fprintf(stderr, "--------------------------------------------------------------------------------\n");
	fprintf(stderr, "%8d %8d %8d %8d %8d %8d %8d %8d %8d -start\n", 
	    mi.arena, mi.ordblks, mi.smblks, mi.hblkhd,  mi.hblks, 
	    mi.usmblks, mi.fsmblks, mi.uordblks, mi.fordblks);
	fprintf(stderr, "--------------------------------------------------------------------------------\n");
	fflush(stderr);
	}
	
***********************************************************/
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void addRandomTarget()
{
    struct monsterInfo newMonster;
    struct targetInfo * nother,  * temp;
    int i, j, k;
    float Vplane;

    /**************************************/
    /* is there room for another monster? */
    /**************************************/

    for (i=0, temp=targets->next; temp != NULL; i++,temp=temp->next);
    
    if (i < MAXTARGETS)
	{
	moreThanOne = 1;
    
	/******************************/
	/* generate a random monster  */
	/******************************/
    
	newMonster.monster = rand() % NUMMONSTERS;
    
	/************************************/
	/* reset general monster parmeters  */
	/************************************/
    
	newMonster.human = 0;
	newMonster = resetMonsterParameters(newMonster);
	
	newMonster.energyRemaining = MAXLIFE / 2;	
	giveTemper(&newMonster);
    
	nother = (struct targetInfo *) malloc(sizeof(struct targetInfo));
	
	if (nother != NULL)
	    {
	    nother->monster = newMonster;

	    /********************************************/
	    /* declare this is not a networked monster  */
	    /********************************************/
	    
	    nother->net_clientFrom = COMPUTER_MONSTER;
	 
	    do
		nother->x = rand() % (PLANESIZE-1);
	    while (fabs(nother->x) < 2);
	    
	    do
		nother->z = rand() % (PLANESIZE-1);
	    while (fabs(nother->z) < 2);
	 
	    setMotion(&nother->motion, nother->x, 0, nother->z);
	    nother->oldHorz = nother->monster.headHorzRotate;
	    nother->oldVert = nother->monster.headVertRotate;

#ifdef SOUND
	    if (mode == PLAYMODE)
		doSoundAt(getFreeSource(), CRY + newMonster.monster, AL_FALSE,
			  nother->x, 0, nother->z);
#endif

	    nother->next    = targets->next;
	    targets->next   = nother;
	    
	    Vplane = sqrt(GRAVITY * 1.5) * 0.7071;
	    
	    for (i=-1;i<2;i++)
		for (j=0;j<3;j++)
		    for (k=-1;k<2;k++)
			    if ((rand() % 100) < 75)
				{
				addProjectile( nother->x+i*.35, (newMonster.height * 0.5 + newMonster.bottom * 0.5)+(j*.35), nother->z+k*.35, 2, 
				    sin(randy(PI)) * Vplane, Vplane, cos(randy(PI)) * Vplane, 75, &(nother->monster));
				addProjectile( nother->x+i*.35, (newMonster.height * 0.5 + newMonster.bottom * 0.5)+(j*.35), nother->z+k*.35, 2, 
				    sin(randy(PI)) * Vplane, Vplane, cos(randy(PI)) * Vplane, 75, &(nother->monster));
				}
	    }
	}

    }
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* a new wave, bigger than the previous one; there is a limit to    */
/* the number of vehicles, but not to their efficiency              */

void addWave(void)
{
    int i, size;

    wave += 1;
    waveCount = 60;
    updateDifficulty();

    size = 3 + wave;
    if (size > 15)
	size = 15;

    for (i = 0; (i < size) && (numTanksOnPlane + i < MAXTANKSONPLANE / 2); i++)
	addNewTank(targets, 0, 0, -1, tanklist, treelist, danger(), firingDelay, &Googelon);
}
 
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/


/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* processKeyRelease                                             */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* detects when the control key is released, to turn off the beam.
*/



/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* the boss: in a campaign, a giant MechaG comes when the last      */
/* building falls, and the city ends when it is destroyed           */

static struct tank * findBoss(void)
{
    struct tank * ttank;

    for (ttank = tanklist->next; ttank != NULL; ttank = ttank->next)
	if (ttank->strength > 0)
	    return(ttank);
    return(NULL);
}
/* from 0 to 1, or -1 without any boss */

float bossHealth(void)
{
    struct tank * boss = findBoss();

    if (boss == NULL)
	return(-1);
    return((boss->damage > 0) ? (float) boss->damage / boss->strength : 0);
}
static int addBoss(void)
{
    struct tank * boss, * before = tanklist->next;
    float angle = randy(PI);

    addNewTank(targets, sin(angle) * 10, cos(angle) * 10, MECHAG, tanklist, treelist,
	       mainCounter, firingDelay, &Googelon);

    boss = tanklist->next;
    if (boss == before)
	return(0);

    boss->strength = boss->damage = BOSSSTRENGTH(currentLevel);
    startBoss(boss, bossOfCity(currentLevel));
    setMotion(&boss->motion, boss->x, boss->y, boss->z);
#ifdef SOUND
    doSoundAt(getFreeSource(), BOSSSOUND, AL_FALSE, boss->x, boss->y, boss->z);
#endif
    return(1);
}
/* the next boss of a challenge */

int callBoss(void)
{
    if (!addBoss())
	return(0);
    bossCount = 60;
    return(1);
}

void giveCityEnergy(void)
{
    Googelon.energyRemaining += CITYENERGY;
    if (Googelon.energyRemaining > maxEnergy())
	Googelon.energyRemaining = maxEnergy();
}
/* the city is destroyed: can the player leave it? */

int bossGone(void)
{
    if ((mode != PLAYMODE) || survivalGame || (specialGame && (specialGame != GAMETOUR) && (specialGame != GAMETREK)))
	return(1);

    if (bossState == 0)
	{
	giveCityEnergy();	/* it will be needed */
	if (addBoss())
	    {
	    bossState = 1;
	    bossCount = 60;
	    return(0);
	    }
	bossState = 2;
	}
    else if ((bossState == 1) && (findBoss() == NULL))
	{
	bossState = 2;
	bossBonus = BOSSBONUS;
	noteMoment(MOMENTBOSS, Googelon.monsterScore);
	}

    return(bossState == 2);
}
