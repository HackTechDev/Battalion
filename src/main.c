/***************************************************************/
/*  This file has been modified in the 2004 release.           */
/*  This is the "main" file. There are a lot of chages since   */
/*  the 1.4 version. All sound related code has been changed.  */
/*  Mouse support has been removed. Net support is temporarily */
/*  disabled. Now the Glut library is used to process keyboard */
/*  and window events. There are new functions to update the   */
/*  trees, tanks and roads every time a new level is loaded.   */
/*  And probably there are a lot of changes that i dont        */
/*  remember now                                               */
/***************************************************************/

#include "game.h"

#define MAXSTEPS	5    /* beyond, the game slows down instead of catching up */
#define MINFRAMETIME	4    /* milliseconds between two images */

/*****************/
/* network stuff */
/*****************/

int buildingBoomSoFarCounter;
int buildingBoomSoFar[MAXBOOMSOFAR];

int buildingBoomThisFrameCounter;
int buildingBoomThisFrame[MAXBOOMTHISFRAME];
int currentTankNumber;

/*********/
/* times */
/*********/
unsigned int last_time, now_time,time_second;
unsigned int last_drawing;
int timePaused,timeMusic,timeSound,timeDetail;

time_t today;
time_t time3d;

/**************/
/* indicators */
/**************/

//levels
int levelStartCount;
int levelEndCount;
int buildingsToDestroy;   /* number of targets to destroy for accessing next level */
int currentLevel; /* current level number */
int maxLevels;    /* number of existing levels */
int startCity;    /* where the next game starts, chosen by the player */
int reachedCity;  /* the last city of the campaign which was reached */
int victory;      /* frames since the last city was destroyed, 0 = not won */

int gameMode;	  /* mode chosen in the menu, see enum gamemode */
int dailyGame;	  /* the current game is in the city of the day */
int survivalGame; /* survival mode of the current game */
int wave;	  /* waves of vehicles since the start of a survival game */
int waveCount;	  /* for showing the number of the wave */

int bossState;	  /* the boss of the city: 0 = not yet, 1 = here, 2 = gone */
int bossBonus;	  /* points earned with the boss of this city */
int bossCount;	  /* for announcing the boss */

char** levelNames;

int frames;
int moreThanOne;
int viewW = 640,  viewH = 480;
int alone;
int oldview,  view;
int showOptions;
int paused;
int noSound;
int no3D;
int mode3D;
int mode;
int backdrop;
int itsChristmas;
int mapHeight;
int lod;

/************************************************/
int keycontrol = 0x00000000;

/***********************************************/
/* it would be nice to dynamically get these ... */
int XMAXSCREEN = 1280;

#ifdef SOLARIS
 int YMAXSCREEN = 1024;
#else
 int YMAXSCREEN = 1040;
#endif

/************/
/* counters */
/************/

int killtanks, killmtanks, killhelos;
int killCHHs, killmechags,  killheros,
killfighters, killplanes, killlaunchers;

int mainCounter;
int totalCounter;
int firingDelay;
int arrivalTime;
int showframes; /* also used to filter out repetitive sounds */
float accuracy;

int difficulty = 1;    /* 0 = easy, 1 = normal, 2 = hard */

int treeID;

/****************/
/* window stuff */
/****************/

long windowOriginX, windowOriginY, windowSizeX, windowSizeY;
long monitorType;
long windowWide, windowTall, windowLeft, windowTop;
GLuint viewL, viewR;
long zmax;
int doBigClear;

float lastTankY, lastTankTheta, lastTankRad;

int pointerGrab;

/*********/
/* lists */
/*********/

struct road * roadSystem;
struct projectile * projectFlight;
struct boom * projectboom;
struct tank * tanklist;
struct tank * slaglist;
struct tree * treelist;

/*********/
/* files */
/*********/

char dataPath[MAXPATH];
char fullPath[MAXPATH];
char scorefullPath[MAXPATH];
char survivalFullPath[MAXPATH], dailyFullPath[MAXPATH];

/*****************/
/* monster stuff */
/*****************/

struct monsterInfo Googelon;
float offsetX; /* needed global to bank flutter */
struct targetInfo * targets;

/*********************/
/* battlefield stuff */
/*********************/

float globalxshift, globalzshift;

GLfloat xrot, xsaverot, yrot, ysaverot;

struct tree allTreesOnPlane[MAXTREESONPLANE];
struct tree * allTreesOnPlanePtrs[MAXTREESONPLANE];

/* needed for the targets to blow up trees off the player's plane */
int numTreesEverywhere;
struct tree allTreesEverywhere[MAXTREESONPLANE];
struct tree * allTreesEverywherePtrs[MAXTREESONPLANE];

int numTreesOnPlane;

struct fireType fires[MAXFIRESONPLANE];
int flameCount;

struct tank * allTanks2OnPlane[MAXTANKSONPLANE];
struct tank allTanksOnPlane[MAXTANKSONPLANE];
int numTanksOnPlane;

int frameCount;
int outFrameCount;
time_t frameTime;

GLuint monsterLookat;
GLuint overviewLookat;

float textLineWidth;

char playerName[16];
char playerHome[256];

int cchBuff = 16;

struct score G[3];
struct score F[3];
struct score V[3];
struct score T[3];
struct score M[3];
struct score S[3];
struct score W[3];
struct score L[3];
struct score K[3];
struct score Y[3];
struct score A[3];
struct score morphScores[3];
struct score jellyScores[3];
struct score stoneScores[3];
int multipleHighScores;

struct projectile * tproj,  *deadproj;
struct boom * tboom, *deadboom;

//void * arena;
void * sharedmem;

int sizeBoom;
int sizeTank;
int sizeProjectile;

int netUp;
int client;

int biggestTankNumberSent;

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
void clearLists()
{
    struct boom * tempboom,  *tempboom2;
    struct tank * ttank,  *temptank;
    struct tree * ttree,  *temptree;
    struct projectile * killer,  *temp;
    struct targetInfo * ttarget, *temptarg;

    /******************************/
    /* reset all the linked lists */
    /******************************/

    temptank = tanklist;
    while(temptank != NULL)
    {
	    ttank = temptank;
	    temptank= temptank->next;
	    free(ttank);
	}
	numTanksOnPlane = 0;
         
    tempboom = projectboom;
    while (tempboom != NULL)
	{
	    tempboom2 = tempboom;
	    tempboom = tempboom->next;
	    free(tempboom2);
	}

    temp = projectFlight;
    while (temp != NULL)
	{
	    killer = temp;
	    temp = temp->next;
	    free(killer);
	}

    temptank = slaglist;
    while(temptank != NULL)
    {
	    ttank = temptank;
	    temptank = temptank->next;
	    free(ttank);
	}

    temptree = treelist;
    while(temptree != NULL)
	{
	    ttree = temptree;
	    temptree = temptree->next;
	    free(ttree);
	}
    numTreesOnPlane = 0;
    numTreesEverywhere = 0;

    temptarg = targets;
    while(temptarg != NULL)
	{
	    ttarget = temptarg;
	    temptarg= temptarg->next;
	    free(ttarget);
	}
}
void clearRoads()
{
    if(roadSystem != NULL)
    {
        free(roadSystem);
        roadSystem = NULL;
    }    
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
void clearNames()
{
    int i;
    
    if(levelNames != NULL)
    {
        for(i=0; i<maxLevels; i++)
                free(levelNames[i]);
        free(levelNames);
        levelNames = NULL;
    }
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void clearAll()
{
    clearLists();
    clearRoads();
    clearNames();
}
void initialization()
{
    struct passwd *password;
    struct tm* theTime;
    FILE * levelsFile;
    FILE * roadFile;
    FILE * hiScoreFile;
    int i;
    GLint gdtmp;
    GLint tmp[4];
    GLenum type;
    char textBuffer[MAXPATH + 80];
    char * dataPtr;
    char * playerPointer;
    char scoredataPath[MAXPATH - 32];
    char garbage;

    
    
    
    GLfloat fogColor[4]= {0.8f, 0.8f, 1.0f, 1.0f};

    /* init time values (milliseconds)*/
    timePaused = timeMusic = timeSound = timeDetail = 0;
    last_time = now_time = time_second = last_drawing = 0;
    /******************************/
    /* set up sone network stuff  */
    /******************************/

#ifdef NETPLAY

    setHostAddr("");
    setPortNumber(DEFAULT_PORT);

    setUnconnected();

    netUp			    = 0;
    client			    = 0;


#endif


    buildingBoomSoFarCounter	    = 0;    
    buildingBoomThisFrameCounter    = 0;
    currentTankNumber		    = 1;
    biggestTankNumberSent	    = 0;
    
    totalCounter		    = 0;

    /************************************/
    /* set up memory arena              */
    /************************************/

#ifdef SGIVERSION

    sharedmem = calloc(1, ARENASIZE);
    arena = acreate(sharedmem, ARENASIZE, 0, NULL, NULL); 
    amallopt(M_FREEHD, 1, arena);
    amallopt(M_CLRONFREE, 0, arena);
    amallopt(M_MXFAST, 16, arena);

#endif

    sizeBoom	    = sizeof(struct boom);
    sizeTank	    = sizeof(struct tank);
    sizeProjectile  = sizeof(struct projectile);

    /************************************/
    /* set up the window                */
    /************************************/
  
    
    pointerGrab = 0;

    /************************************/
    /* get information on the player    */
    /************************************/

    strcpy(playerName, "Anonymous");

 #ifndef WIN32

    password = getpwuid(getuid());

    if (password != NULL)
	    playerPointer = password->pw_name;
    else
	    playerPointer = getlogin();

    if (playerPointer != NULL)
	sscanf(playerPointer,"%9s",playerName);

    dataPtr = getenv("HOME");
    if ((dataPtr == NULL || *dataPtr == '\0') && password != NULL)
	    dataPtr = password->pw_dir;

    if (dataPtr != NULL && strlen(dataPtr) < sizeof(playerHome))
	{
	    strcpy(playerHome, dataPtr);
    }
    else
	{
	     playerHome[0] = '\0';
	}
#endif


    /************************************/
    /* set up the graphics              */
    /************************************/

    /* if line widths are integral Mesa chokes in a large window */
    glLineWidth(1.01);

    glHint(GL_LINE_SMOOTH_HINT, GL_FASTEST); 
    glHint(GL_POLYGON_SMOOTH_HINT, GL_FASTEST); 
    glHint(GL_POINT_SMOOTH_HINT, GL_FASTEST); 

    glFogi(GL_FOG_MODE,  GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fogColor);
    
    glDisable(GL_POINT_SMOOTH);
    glDisable(GL_LINE_SMOOTH);
    glDisable(GL_POLYGON_SMOOTH);

    glDisable(GL_ALPHA_TEST);
    glDisable(GL_AUTO_NORMAL);
    glDisable(GL_BLEND);
    glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_LIGHTING);
    glDisable(GL_LINE_STIPPLE);
    glDisable(GL_NORMALIZE);
    glDisable(GL_POLYGON_STIPPLE);

    glDisable(GL_FOG);
    
    glCullFace(GL_BACK);
    glEnable(GL_CULL_FACE);


    /* this helps zbuffering in mesa */

    glDepthRange(0,1);
    glDepthFunc(GL_LEQUAL);

    glPointSize(2);
    goToHighDetail();
    
    glMatrixMode(GL_MODELVIEW);

    glClearDepth(1);
    glClearColor(0.8, 0.8, 1.0, 1);
    
    glBlendFunc(GL_SRC_ALPHA,  GL_ONE_MINUS_SRC_ALPHA);

    glDrawBuffer(GL_BACK); 
    
     /**************************/
    /* stereo stuff           */
    /**************************/
 
	/* OGLXXX
	 * getsize not supported -- See Window Manager
	 * getsize(&windowSizeX, &windowSizeY);
	 */

	/* OGLXXX
	 * getorigin not supported -- See Window Manager
	 * getorigin(&windowOriginX, &windowOriginY);
	 */

	glGetIntegerv(GL_VIEWPORT, tmp);
	viewL=tmp[0];
	viewR=tmp[0]+tmp[2]-1;
   
	/* OGLXXX
	 * getmonitor not supported
	 * getmonitor()
	 */
    monitorType = 0; /*THIS IS BAD*/


    monsterLookat =  makeMonsterLookat();
    overviewLookat =  makeOverviewLookat();
   
    /*************************/
    /* initialize indicators */
    /*************************/
    
    alone	    = 0;
 
 #ifdef SOUND
 
    noSound	    = 0;
    turnSoundOn();
    turnMusicOn();
 
 #endif
 
    no3D	    = 0;
    mode3D	    = 0;
    doBigClear	    = 0;
    showOptions	    = 0;
    backdrop	    = 0;
    showframes	    = 0;
    paused	    = 0;

    lod		    = 2;


#ifdef DETAIL
    lod		    = DETAIL;
#endif

    mode	    = DEMOMODE;
    view	    = OMNISCIENTVIEW;
    oldview	    = 99;
    
    timePaused	    = 0;
    time3d	    = 0;
    
#ifdef SOUND
    timeSound	    = 0;
    timeMusic	    = 0;
#endif

    timeDetail	    = 0;
    
    mapHeight	    = 35;

    /************************************/
    /* initialize all the linked lists  */
    /************************************/

    projectFlight   = NULL;
    projectboom	    = NULL;
    tanklist	    = NULL;
    slaglist	    = NULL;
    treelist	    = NULL;

    roadSystem	    = NULL;

#ifdef SOUND
    initSound();
#endif
    /************************************/
    /* get the current date/time        */
    /************************************/

    today = time(NULL);
    theTime = localtime(&today);

    /*************************************/
    /* if its xmas use the xmas graphics */
    /*************************************/
    
    if ((theTime->tm_mday == 25) && (theTime->tm_mon == 11))
	    itsChristmas = 1;
    else
	    itsChristmas = 0;

   
    /**************************************/
    /* initialize random number generator */
    /**************************************/

    srand( (unsigned) today);
    seedDisasters(rand());
    seedMissions(rand());
    srand( (unsigned) today);	/* the games do not depend on it */

     
    /************************************/
    /* check graphics hardware          */
    /************************************/
    
    glGetIntegerv(GL_DEPTH_BITS, &gdtmp);
    if (gdtmp == GL_FALSE)
	    showError("Z-buffer not available on this machine");

    glGetIntegerv(GL_RED_BITS, &gdtmp);
    if (gdtmp == GL_FALSE)
	    showError("Double buffered RGB not available on this machine");

    glGetIntegerv(GL_STEREO, &gdtmp);
    if (gdtmp == GL_FALSE)
	    no3D = 1;

    /********************************************/
    /* find where all the data files are stored */
    /********************************************/
    roadFile = NULL;

#ifdef MACVERSION
	strcpy(dataPath, ":battalion.data:");
	strcpy(fullPath, dataPath);
	strcat(fullPath, "battalion.sho");
	roadFile = fopen(fullPath, "rb");
#else

    dataPtr = getenv("BATTALIONDATADIR");
    /* the names of the files are added to it */
    if ((dataPtr != NULL) && (strlen(dataPtr) >= sizeof(dataPath) - 64))
	{
        showError("BATTALIONDATADIR is too long: ignored\n");
        dataPtr = NULL;
	}
    if ((dataPtr != NULL) && (*dataPtr != '\0'))
	{
        strcpy(dataPath, dataPtr);
        
        if (dataPath[strlen(dataPath)-1] != '/')
            strcat(dataPath, "/");
        
        strcpy(fullPath, dataPath);
        strcat(fullPath, "battalion.sho");
        roadFile = fopen(fullPath, "rb");
	}
#endif

    if (roadFile != NULL)
	{
	     fclose(roadFile);
	}
    else
	{
/* since the Indizone version is missing Techs' sound we can't use this.

	roadFile = fopen("/usr/demos/IndiZone/.data/battalion/battalion.sho", "rb");
	if (roadFile != NULL)
	    {
	    strcpy(dataPath,  "/usr/demos/IndiZone/.data/battalion/");
	    fclose(roadFile);
	    }
	else
*/
	    {
	    roadFile = fopen("./battalion.data/battalion.sho", "rb");
	    if (roadFile != NULL)
		{
		  strcpy(dataPath, "./battalion.data/");
		  fclose(roadFile);
		}
	    else
          showError("Could not find the data files\n");
	    }
	}
	
	currentLevel = 0;
    /************************************/      
    /* read the levels file             */      
    /************************************/
    
    strcpy(fullPath, dataPath);
	strcat(fullPath, "data/battalion.levels");

    levelsFile = fopen(fullPath, "r");
  
    if (levelsFile == NULL)
	    showError("Could not load in battalion.levels\n");
    else
	{
	    /* first line must have the number of levels available*/ 
	    if (fscanf(levelsFile,  "%u", &maxLevels) != 1)
	        maxLevels = 0;
	    
	    if(maxLevels<1 || maxLevels > 99)
	    {
	       showError("error reading levels file\n");
	       maxLevels = 1;
	       levelNames = NULL;
        } 
        else  
        {
            levelNames = (char**)malloc(sizeof(char*)*maxLevels);
            for(i = 0; i<maxLevels; i++)
            {
                levelNames[i] = (char*)malloc(40);
                if (fscanf(levelsFile,  "%39s", levelNames[i]) != 1)
                    snprintf(levelNames[i], 40, "City-%d", i + 1);
#ifdef DEBUG

                printf("%s\n", levelNames[i]);            
#endif                
            }
        }
	       
	 }      
    
    /************************************/
    /* build all the objects            */
    /************************************/

    loadTuning();
    makeObjects(dataPath);


    /************************************/
    /* see if a high score file exists  */
    /* if not try and create one        */
    /************************************/

    multipleHighScores = 1;
    
    /* If BATTALIONSCOREUNIQUE is defined, only put the
       top entry for each user in the high score list.
     */

    if (getenv("BATTALIONSCOREUNIQUE"))
	{
	 multipleHighScores = 0;
	}

    hiScoreFile = NULL;

    findScoreDirectory(scoredataPath, sizeof(scoredataPath));

    snprintf(scorefullPath, sizeof(scorefullPath), "%s/%s", scoredataPath, SCOREFILE);
    importOldScores(scorefullPath);

    snprintf(survivalFullPath, sizeof(survivalFullPath), "%s/%s", scoredataPath, SURVIVALFILE);
    snprintf(saveFullPath, sizeof(saveFullPath), "%s/%s", scoredataPath, SAVEFILE);
    loadSave();
    snprintf(statsFullPath, sizeof(statsFullPath), "%s/%s", scoredataPath, STATSFILE);
    loadStats();
    snprintf(cityFullPath, sizeof(cityFullPath), "%s/%s", scoredataPath, CITYFILE);
    snprintf(dailyFullPath, sizeof(dailyFullPath), "%s/%s", scoredataPath, DAILYFILE);
    loadScores(scorefullPath);

    /************************************/
    /* pick a random monster to start   */
    /************************************/

    Googelon.monster = rand() % NUMMONSTERS;

    atexit(saveScoreAtExit);
    
#ifdef SOUND

    Googelon.source= getPlayersSource();
#endif

}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* go to 1d-video mode                                           */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void goto1d(void)
    {
    GLint gdtmp;
    
	/* OGLXXX
	 * getgdesc other posiblilties:
	 * 	glxGetConfig();
	 * 	glxGetCurrentContext();
	 * 	glxGetCurrentDrawable();
	 * GLint gdtmp;
	 */
	if ((glGetIntegerv(GL_STEREO, &gdtmp), gdtmp))
	/* OGLXXX
	 * setmonitor not supported
	 * setmonitor((short) monitorType)
	 */

	/* OGLXXX
	 * winposition not supported -- See Window Manager
	 * winposition(windowLeft, windowLeft + windowWide, windowTop, windowTop + windowTall)
	 */

	/* OGLXXX
	 * keepaspect not supported -- See Window Manager
	 * keepaspect(1280, 1000)
	 */
			    
	/* OGLXXX
	 * winconstraints not supported -- See Window Manager
	 * winconstraints()
	 */

	/* OGLXXX
	 * getgdesc other posiblilties:
	 * 	glxGetConfig();
	 * 	glxGetCurrentContext();
	 * 	glxGetCurrentDrawable();
	 * GLint gdtmp;
	 * see window manager
	 * getvaluator not supported -- See Events
	 * getvaluator(MOUSEY)
	 * setvaluator not supported -- See Events
	 * setvaluator(MOUSEY, (short) ???, 0, (short) (glGetIntegerv(XXX_YPMAX, &gdtmp), gdtmp))
	 */

 	mode3D = 0; 
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* id                                                            */
/*                                                               */
/* this is the idle function for the tk code. This is called if  */
/* there are no interrupts to process. This computes the status  */
/* for the next frame and then draws the next frame              */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
    
void stepGame(void)
{
    struct targetInfo * temptarget;
    int held;

    rememberStep();
    updateMood();
    updateAlbum();

    if (editing)
	{
	mainCounter += 1;
	updateEditor();
	return;
	}

    if (!paused)
	updateEffects();

    /* the game waits for the choice of a road or of an improvement */
    if (onHold())
	{
	updateNews();
	return;
	}

    if ((mode == PLAYMODE) && (levelStartCount > 0))
        levelStartCount -= 1;

    if (bossCount > 0)
        bossCount -= 1;

        /* after last building destroyed only projectiles are updated */
        if(levelEndCount > 0)
        {
                updateProjectiles();
                updateBooms(projectboom, tanklist);
                updateSlow();
                if (slowLeft() > 0)
                    updateSlagTanks(slaglist);
                else
                    levelEndCount -= 1;
         
                /* and next level is loaded */
                if(levelEndCount == 0)
                {
                    if (survivalGame)
                        {
                        loadLevel(currentLevel);	/* the city is rebuilt */
                        earnUpgrade();
                        }
                    else if ((specialGame == GAMETOUR) && leaveTourCity())
                        ;
                    else if (!dailyGame && !ownGame && (specialGame != GAMECHRONO) && (trekking() ? trekGoesOn() : (currentLevel < maxLevels-1)))
                    {
                        if (mode == PLAYMODE)
                            askRoad();
                        else
                            loadLevel(++currentLevel);
                    }
                    else if (mode == DEMOMODE)
                        setPlayConditions();
                    else
                    {
                        /* that was the last city: the player wins */
                        victory = 1;
                        endOfDuo();
                        forgetSave();
                        recordScore();
                        mode = DEMOMODE;
                        view = OMNISCIENTVIEW;
                    }
                }

        }
        else if (victory)
        {
            /* turn around the ruins until a new game is started */
            updateProjectiles();
            updateBooms(projectboom, tanklist);

            xrot = 300;
            yrot += 10;
            if (yrot >= 3600)
                yrot -= 3600;

            mainCounter += 1;
            victory += 1;
            if (victory > VICTORYTIME + memoryTime())
                setPlayConditions();
        }
        else
        {
            /****************************************************/
            /*             Control of keyboard                  */
            /*             check pressed keys                   */
            
            Googelon.monsterMoving = 0;

            /* the arrows move the cursor, and the computer drives the monster */
            held = keycontrol;
            if (defendGame && (mode == PLAYMODE))
                {
                if (!paused)
                    moveCursor(held);
                keycontrol &= KEY_MAPU | KEY_MAPR | KEY_MAPD | KEY_MAPL;
                }
    
            if(keycontrol & KEY_MAPU) 
                xrot -= 8;
            
            if(keycontrol & KEY_MAPR)		    
                yrot += 8;
            
            if(keycontrol & KEY_MAPD)
                xrot += 8;
            
            if(keycontrol & KEY_MAPL)
                yrot -= 8;

            offsetX = 0;    //used to bank flutter
            
            /***************************************************/
            if(keycontrol & KEY_LEFT)
            {	
                offsetX = -0.5;
                Googelon.headHorzRotate -= (int) (offsetX * Googelon.xspeed);
                Googelon.monsterMoving = 1; 
            }
            
            if(keycontrol & KEY_RIGHT)
            {	
                offsetX = 0.5;
                Googelon.headHorzRotate -= (int) (offsetX * Googelon.xspeed);
                Googelon.monsterMoving = 1;
            }
            
            applyMouse();
            
            if(keycontrol & KEY_FORW)
                Googelon.monsterGo = 1;
            else 
                Googelon.monsterGo = 0;
            
            if(keycontrol & KEY_BACK)
                Googelon.monsterBack = 1;
            else 
                Googelon.monsterBack = 0;	    
            
            if((keycontrol & KEY_FIRE) && !cannotFire())
            {    
#ifdef SOUND
                /* start the beam sound only if monster is alive*/
                if(!Googelon.monsterIsDead && Googelon.beamOn == 0 && 
                   hasBeam(Googelon.monster) 
                   )
                {       
                    doSound(Googelon.source, MONSTERBEAM,AL_TRUE); 
                }
#endif
                Googelon.beamOn = 1;
            }
            else
            {
#ifdef SOUND
                if(Googelon.beamOn == 1 && 
                    hasBeam(Googelon.monster) 
                    )
                {       
                    stopSound(Googelon.source); 
                }
#endif
                Googelon.beamOn = 0;
            }
            
            if(keycontrol & KEY_UP)	
                Googelon.headVertRotate -= 15;
            
            if(keycontrol & KEY_DOWN)
                Googelon.headVertRotate += 15;

            keycontrol = held;

/****************************************************/

            if (targets->next != NULL)
            {
	            for(temptarget = targets->next; temptarget != NULL; temptarget = temptarget->next)
	            {
	                temptarget->monster.monsterMoving	= 0;
	                temptarget->monster.monsterGo	= 0;
	                temptarget->monster.monsterBack	= 0;
	                
                    temptarget->monster.beamOn		= 0;
                 }
             }
             
             if (mode == DEMOMODE)
             {
                 Googelon.beamOn = 0;
             }
             
             /**************************************/
             /* update the frames / second counter */
             /**************************************/
             if (now_time - time_second >= 1000)
             {
                 showframes  = frames;
                 frames	    = 0;
                 time_second = now_time;
             }
             
             totalCounter += 1;
             
             if (!paused)
	                mainCounter += 1;

             if (Googelon.monsterIsDead && !arenaGame && !comesBack() && !warGame)
	                mode = DEMOMODE;
             
             oldview = view;
             
             if (view == MONSTERVIEW) /* must be before view change!!!!*/
                 yrot = (GLfloat) -Googelon.headHorzRotate;
             
             else if (view == OMNISCIENTVIEW)
             {
                 ysaverot = yrot;
                 xsaverot = xrot;
             }
             
             if (((mode == DEMOMODE) || (defendGame && !hiding())) && !Googelon.monsterIsDead && !paused)
                 {
                 Googelon = autopilot(0, 0, Googelon);
                 unblockMonster();
                 }
             
             for(temptarget = targets->next; temptarget != NULL; temptarget = temptarget->next)
                 {
                 if (temptarget->monster.human && (duoGame == ALLY))
                     driveAlly(temptarget);
                 else if (temptarget->monster.human && (specialGame == GAMELAND) && (duoGame == VERSUS))
                     {
                     if (!temptarget->monster.monsterIsDead && !paused)
                         temptarget->monster = autopilot(temptarget->x, temptarget->z, temptarget->monster);
                     }
                 else if (temptarget->monster.human && (duoGame == VERSUS))
                     {
                     if (!driveKing(temptarget))
                         driveFoe(temptarget);
                     }
                 else if (temptarget->monster.human)
                     driveSecond(&temptarget->monster);
                 else
                     {
                     temptarget->monster = autopilot(temptarget->x, temptarget->z, temptarget->monster);
                     followTemper(temptarget);
                     retaliate(temptarget);
                     holdCocoon(&temptarget->monster);
                     }
                 if (isGripped(&temptarget->monster))
                     temptarget->monster.monsterGo = temptarget->monster.monsterBack = temptarget->monster.beamOn = 0;
                 }
             
             /**********************************/
             /* update everything              */
             /**********************************/
    
#ifdef NETPLAY
            if (netUp)
	            processNetwork(now, mainCounter, totalCounter, treelist,
	                tanklist, /*arena*/0, Googelon, buildingBoomSoFarCounter,
	                buildingBoomThisFrameCounter, buildingBoomSoFar,
	                buildingBoomThisFrame);
             
             if (client)
                 processClient(now, mainCounter, totalCounter, treelist,
                     tanklist, /*arena*/0, sizeTank, Googelon,
                     buildingBoomThisFrameCounter, buildingBoomThisFrame);
#endif
             if (!paused)
             {
	             updateDefenses();
	             updateWeak();
	             updateRage();
	             updateRoar();
	             updateClimb();
	             updateClash();
	             updateDodge();
	             updateWall();
	             updateParry();
	             updateSalvos();
	             holdCocoon(&Googelon);
	             holdFinish();
	             holdFusion();
	             doUpdate();
	             updatePowers();
	             updateFeel();
	             updateDuo();
	             updateJoint();
	             updateArena();
	             updateModes();
	             updateAlert();
	             updateClimate();
	             updateArmy();
	             updateBase();
	             updateSwim();
	             updateTerrain();
	             updateTraces();
	             updateSecond();
	             updateWorms();
	             updatePlants();
	             updateKraken();
	             updateHydrax();
	             updateKongar();
	             updateMorphax();
	             updateMedusar();
	             updateGranitor();
	             updateHills();
	             updateChallenge();
	             updateDefend();
	             updateMelee();
	             updateTutorial();
	             updateThrow();
	             updateGrip();
	             updateFinish();
	             updateFusion();
	             updateMutation();
	             updateSignature();
	             updateCity();
	             updateTopples();
	             updateSlow();
	             updateSplit();
	             updateTraffic();
	             updateEvacuation();
	             updateDam();
	             updateMetro();
	             updateMonuments();
	             updateBlazes();
	             updateHerds();
	             updateAirport();
	             updateTides();
	             updateDomes();
	             updateLandmarks();
	             updateVolcano();
	             updateTitans();
	             updateCranes();
	             updateGhost();
	             updateDisaster();
	             updateMission();
	             updateEgg();
	             updateMissile();
	             updateObjectives();
	             updateRadio();
	             updateIdle();
	             updateGeneral();
	             updateConvoy();
	             updateRobot();
	             updateSquad();
	             updateChief();
	             updateStory();
	             updateTraps();
	             updateFunfair();
	             updateSlides();
	             updateGlossary();
	             updateStats();
             }
             
             /*************************************************/
             /* rotate the plane in demo mode omniscient view */
             /*************************************************/
             if ((view == OMNISCIENTVIEW) && (mode == DEMOMODE))
             {
                 if (!paused)
	    	         yrot += 10;
   	             xrot = 300;
             }
             
             /************************************************/
             /* ensure all monster variables are within range*/
             /************************************************/
             
             if (xrot > 600)
	             xrot = 600;
             
             if (xrot < 0)
	             xrot = 0;
             
             if (yrot < 0)
	             yrot += 3600;
             
             if (yrot >= 3600)
                 yrot -= 3600;
             
             if (Googelon.headHorzRotate < 0)
                 Googelon.headHorzRotate += 3600;
             
             if (Googelon.headHorzRotate >= 3600)
                 Googelon.headHorzRotate -= 3600;
             
             if (Googelon.headVertRotate < -400)
                 Googelon.headVertRotate = -400;
             
             if (Googelon.headVertRotate > 400)
	             Googelon.headVertRotate = 400;
             
             if (targets->next != NULL)
             {
	             for(temptarget = targets->next; temptarget != NULL; temptarget = temptarget->next)
	             {
	                 if (temptarget->monster.headHorzRotate < 0)
	                     temptarget->monster.headHorzRotate += 3600;
                      
                     if (temptarget->monster.headHorzRotate >= 3600)
                         temptarget->monster.headHorzRotate -= 3600;
                     
                     if (temptarget->monster.headVertRotate < -400)
                         temptarget->monster.headVertRotate = -400;
                     
                     if (temptarget->monster.headVertRotate > 400)
                         temptarget->monster.headVertRotate = 400;
                  }
              }

          }		
          
          /* is the city destroyed? */
          if( (otherGoal() ? goalReached() : (buildingsToDestroy <= 0)) &&
              !challengeGame &&
              !arenaGame &&
              !endsItself() &&
              !(defendGame && (mode == PLAYMODE)) &&
              !Googelon.monsterIsDead &&
              !victory &&
              !choosingRoad &&
              levelEndCount == 0 &&
              (otherGoal() || bossGone()))
          {
             levelEndCount = 80;

             if (mode == PLAYMODE)
             {
                 winMedal();
                 modeCityDone();
                 noteSuccess();
                 countCity(bossBonus > 0);
                 Googelon.monsterScore += bossBonus + medalPoints() +
                     (survivalGame ? CITYBONUS(0) : CITYBONUS(currentLevel));
                 Googelon.monsterScore += winRoad();
                 if (survivalGame)
                     giveCityEnergy();
             }

#ifdef SOUND
             playMusic(SUCCESS_MUSIC, AL_FALSE);
#endif
             
             /* stops beam*/
             Googelon.beamOn = 0;
#ifdef SOUND
             stopSound(Googelon.source);
#endif
          }
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* idle function: run the steps which are due, then draw an image   */

void id()
{
    unsigned int stepTime;

#ifdef WIN32
    /* Windows code milliseconds since program starts*/
    now_time = GetTickCount();
#else
   /* milliseconds, from a clock that never jumps */
   {
   struct timespec ts;

   clock_gettime(CLOCK_MONOTONIC, &ts);
   now_time = (unsigned int) (ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
   }
#endif

    updateQuit();

    /* in slow motion, a step lasts longer */
    stepTime = STEPTIME * slowness();

    /* at the beginning, or when the computer is too slow or was suspended */
    if (now_time - last_time > MAXSTEPS * stepTime)
        last_time = now_time - STEPTIME;

    while (now_time - last_time >= stepTime)
    {
        last_time += stepTime;
        runStep();
        stepTime = STEPTIME * slowness();
    }

    if (now_time - last_drawing < MINFRAMETIME)
    {
        /* leave the processor to the others */
#if defined(WIN32)
        Sleep(1);
#elif !defined(__EMSCRIPTEN__)
        usleep(1000);
#endif
        return;
    }

    last_drawing = now_time;
    blend = (float) (now_time - last_time) / stepTime;
    if (replayFrozen() || quitAsked)
	blend = 1;
    frames += 1;

    doDisplay();
}
int main(int argc, char **argv)
{
    int screen = 0;
    
	glutInit(&argc, argv);

	glutInitDisplayMode (GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH | GLUT_STENCIL);


	if(argc == 3)
	{
	  
	  if (strcmp(argv[1],"-f") == 0 )
	  {
	     glutGameModeString(argv[2]);
  	     
             // enter full screen
             if (glutGameModeGet(GLUT_GAME_MODE_POSSIBLE))
             {
		    glutEnterGameMode();
		    screen = 1;
             }
          }
	}
 
    if(screen == 0)
    {  
         glutInitWindowPosition  (100,100);
         glutInitWindowSize  (640,480);
         glutCreateWindow    ("Battalion-2004");
    }
    watchClose();

#ifdef __EMSCRIPTEN__
    startWeb();
#endif


#ifndef __EMSCRIPTEN__
    glutIdleFunc(id);
#endif
    glutReshapeFunc(reshape);		/* llamada para eventos de reshape de ventana*/

    //normal keys
    glutKeyboardFunc(processNormalKey);		/* llamada para eventos de kbd*/
    glutKeyboardUpFunc(releaseNormalKey);
    glutDisplayFunc(doDisplay);		        /* drawing function*/

	//special keys (ESCAPE close)
	glutSpecialFunc(processSpKey);
	glutSpecialUpFunc(releaseSpKey);

	glutIgnoreKeyRepeat(1);
	startInput();

#ifdef SOUND
    /* openAL initialization */
    alutInit(NULL,0);
#endif

    // Init openGL and game parameters
	initialization();
	loadSettings();
	welcomeBack();
	loadModeScores();
	setPlayConditions();
	

	
     // start the main loop
#ifdef __EMSCRIPTEN__
	runWeb();
#endif
	glutMainLoop();
	
	return(0);
}

