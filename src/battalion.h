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
/* this file was modified in the 2004 release                          */
/* from header file v 1.4b2                                            */
/***********************************************************************/

#ifndef BATTALION_H
#define BATTALION_H


#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <math.h>


#ifdef SOUND
  
  #include <AL/al.h>
 
#endif

#ifdef DEBUG
   

    #define MEMWATCH
    #define MEMWATCH_STDIO
    
    #include "memwatch.h"

#endif

#define RECONNECT_TIME		15
#define IM_NOT_DEAD_YET_TIME	60
#define IM_NOT_DEAD_SEND_TIME	19
#define MAXLINE			256
#define COMPUTER_MONSTER	-1
#define MONSTER_UPDATE_RATE	5
#define DEFAULT_PORT 		6000
#define MAXCLIENTS	    	10

#define MESG_BUILDING		      "bld"
#define MESG_UPDATE		          "upd"
#define MESG_REQUEST		      "req"
#define MESG_NOTDEADYET		      "Iliv"
#define MESG_REAQUIRE		      "yo"
#define MESG_ACKNOWLEDGE	      "ack"
#define MESG_NEW_TANK		      "newTank"
#define MESG_UPDATE_TANK	      "updateTank"
#define MESG_CLIENT_CLIENT_UPDATE "client"

/* stuff to try and get the Mac version to compile and run */
/* #define MACVERSION */
/* #define DEBUG */


#include <GL/gl.h>



#include <unistd.h>

#include <sys/types.h>
#include <sys/time.h>


#include <fcntl.h>
#include <time.h>

#ifdef WIN32

    #include <winsock.h>
    #include <winerror.h>
    #include <wininet.h>

#endif

/*
#ifndef MACVERSION
#include <malloc.h>
#include <pwd.h>
#endif


#ifndef MACVERSION

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/param.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>
#include <sys/uio.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/errno.h>
#include <signal.h>

#endif
*/




/* audio routines */
/*****************/




/* added for the OpenGL version */

#ifndef TRUE
    # define TRUE 1
#endif

#ifndef FALSE
    # define FALSE 0
#endif

#define ENGLISH 0
#define JAPANESE 1

#define MAXTARGETS	    3

/************************************/
/* to try and speed up computations */
/************************************/

#define amalloc(x,y)	malloc(x)
#define afree(x,y)	free(x)
#define acalloc(n,x,y)	calloc(n,x)


/**********************/
/* monster ID numbers */
/**********************/

#define GOOGELON	    0
#define VAPOUR		    1
#define	TECHS		    2
#define FLUTTER		    3
#define MEKAGON		    4
#define ARACHNA		    5
#define VERMIS		    6
#define FLORAX		    7
#define KRAKEN		    8
#define HYDRAX		    9
#define KONGAR		    10
#define MORPHAX		    11
#define MEDUSAR		    12
#define GRANITOR	    13
#define NUMMONSTERS	    14

/**********************/
/* misc stuff         */
/**********************/

#ifndef PI
	#define PI	    3.14159265
#endif

#define TWOPI		    6.2831853


    #define	CYLINDERSIDES	    6
    #define	MORECYLINDERSIDES   12


#define CYLINDER_EPSILON    0.0001
#define NEARZERO	    0.0001
#define BIGNUM		    99999

#define ARMCOUNT	    8
#define NULLROAD	    10

#define MAXSTRING	    256

/**********************/
/* game stuff         */
/**********************/



    #define MAXTRIBUTES	    25



#define ARRIVALRATE	    62
#define STARTACCURACY	    300
#define STARTFIRINGDELAY    40
#define MAXDIFFICULTY	    2

#define GRAVITY		    (0.01 * gravity())
#define BEAMKILL	    0.31

#define BLASTR		    0.5
#define TREEBLASTR	    0.25
#define TREEBLASTHEIGHTR    1
#define BLASTRX2	    1
#define BLASTRX04	    0.2
#define BLASTRX05	    0.25
#define BLASTRX06	    0.3
#define BLASTRX07	    0.35
#define BLASTRX075	    0.375

/*some parameters modified in the 2004 release*/
#define TANKV		    0.05
#define MAXLIFE		    100
#define BLASTPOINTS	    3
#define FLAMEPOINTS	    0.05    /* at each step, for each flame */

/**********************/
/* stereo stuff       */
/**********************/

#define YMAXSTEREO	    491
#define YOFFSET		    532

/**********************/
/* battlefield stuff  */
/**********************/

#ifdef MESAVERSION

    #define PLANESIZE	    6

#else

    #define PLANESIZE	    30

#endif	    



/******************/
/* set up the fog */
/******************/

    #define MONSTERFOGSTART	    2.5
    #define MONSTERFOGEND	    PLANESIZE

    #define ARMYFOGSTART	    4
    #define ARMYFOGEND		    PLANESIZE

    #define OVERVIEWFOGSTART	    6
    #define OVERVIEWFOGEND	    PLANESIZE



				    /* height of the battlefield */
#define PLANEY		    -1
				    /* PLANEY + 0.003 */
#define SHADOWS		    -0.997
				    /* PLANEY + 0.001 */
#define ROADS		    -0.999

#define MAXROADSONPLANE	    1000
#define ROADLINETHICKNESS   0.04
#define ROADLINELENGTH	    0.13   

/**********************/
/* views              */
/**********************/

#define OMNISCIENTVIEW	    0
#define MONSTERVIEW	    1
#define ARMYVIEW	    2
#define MAPVIEW		    4

#define NOTANKONPLANE	    -9999

/**********************/
/* shape of a building */
/**********************/

#define GASTANK		    35

/**********************/
/* modes              */
/**********************/

#define DEMOMODE	    0
#define PLAYMODE	    1

/**********************/
/* sounds             */
/**********************/

#define TANKMASER	    0
#define EXPLOSION	    1
#define CRASH		    2
#define MONSTERBEAM	    3
#define HELOROCKET	    4
#define SLAG		    5
#define TANKFIRE	    6
#define TECHSHOOT	    7
#define ELECTRIC        8
#define TELEPORTER      9
#define HEAVYSTEP           10
#define METALSTEP      11
#define FLAP           12
#define POWERSOUND     13
#define ITEMSOUND      14
#define BOSSSOUND      15
#define SWIPE	       16
#define CLAWSTEP       17
#define SIREN	       18
#define RADIOSOUND     19
#define CRY            20	/* + number of the monster */

/************************/
/*   music              */
/************************/ 
#define ID_MUSIC        1
#define ID_CALM         2
#define ID_TENSE        3
#define ID_THEME        4
#define FIRSTFREE       5

#define MUSIC_OFFSET   (CRY + NUMMONSTERS)

#define PLAY_MUSIC      0
#define DEMO_MUSIC      1
#define DEFEAT_MUSIC    2
#define SUCCESS_MUSIC   3
#define CALM_MUSIC      4
#define TENSE_MUSIC     5
#define THEME_MUSIC     6	/* + number of the monster */



#define MUSIC		    8	

/* #define MAXMUSIC 36 */
#define MAXMUSIC 2
#define MAXDEADMUSIC 2

#define MAXSOUNDS 25

#define MAXVOLUME 10

/**********************/
/*limits              */
/**********************/
	    
#define DAILYBOSSES	    5	    /* those of the city of the day: another number changes every city */
#define BOSSSCALE	    2	    /* size of a boss, compared to a MechaG */
#define MAXTREESONPLANE	    1200
#define MAXFIRESONPLANE	    1200
#define MAXTANKSONPLANE	    200

#define ARENASIZE	    100000

#ifdef AIXVERSION

#ifdef MAXPATH
#undef MAXPATH
#endif 

#define MAXPATH             400

#endif
#define MAXPATH		    400
#define MAXBEAMS	     50

/**********************/
/* conversions        */
/**********************/

#define BIG_DEG_TO_RAD	    0.0017453292
			    /* (2 x pi) / 3600 */
#define RAD_TO_BIG_DEG	    572.9577951
			    /* 360 / (2 x pi) */
#define RAD_TO_SMALL_DEG    57.29577951
			    /* 3600 / (2 x pi) */
#define DEG_TO_RAD	    0.0174532925
			    /* Pi / 180 */

/**********************/
/* vehicles           */
/**********************/

#define TANK	    0
#define MASERTANK   1
#define HELO	    2
#define MECHAG	    3
#define CHH	    4
#define HERO	    5
#define AIRPLANE    6
#define LAUNCHER    7
#define FIGHTER     8

#define PARTIALM  100
#define PARTIALH  101
#define PARTIALC  102

#define BUILDING    99
#define MONSTER     75
#define DEADMONSTER 76

/**********************/
/* projectiles        */
/**********************/

#define PROJTANK    0
#define PROJROCKET  1
#define PROJTECHS   2
#define PROJFIRE    3
#define PROJHERO    4
#define PROJSCAR    5
#define PROJWATER   6

#define  computeAngle(x, y, z, w) (atan2( (z - w) ,  (x - y)) + PI)

/* the random numbers of the game, see replay.c */
#define  rand	gameRand
#define  srand	gameSrand
int   gameRand(void);
void  gameSrand(unsigned int seed);
int   drawRand(void);

#define  randy(x) (((rand() % 2001) - 1000) * x * 0.001)


/* Positions at the previous step of the simulation, to draw the images in  */
/* between, and at the current one, to restore it once the image is drawn   */
struct motion
	{
	float oldx, oldy, oldz;
	float curx, cury, curz;
	};

struct projectile
	{
	int strong;		    /* of a boss: it goes through the resistance */
	struct motion motion;
	struct projectile * next;   /* pointer to next projectile */
	struct monsterInfo * mine;  /* pointer to ownder of projectile */
	float x, y, z;		    /* location of projectile */
	float xv, yv, zv;	    /* velocity of projectile */
	char count;		    /* time after launch before arming */
	char type;		    /* type of projectile */
	};

struct boom
	{
	struct motion motion;
	struct boom * next;	    /* pointer to next explosion */
	struct monsterInfo * mine;  /* pointer to ownder of boom */
	float x, y, z;		    /* location of explosion */
	int count;		    /* explosion timer */
	};

struct tree
	{
	struct tree * next;	    /* pointer to next structure */
	float x, y, z;		    /* location of structure */
	float rad,  theta;
	float height;
	int deathCount;
	int death2;
	int number;
	char type; 
	char treeshape; 
	char intact;		    /* is structure intact? */
	char wounds;		    /* hits received by a building */
	char opened;		    /* the wall which has a hole, see inside.c */
	signed char floors;	    /* more than the usual ones, see floors.c */
	int  lastHit;		    /* step of the last one, see city.c */
	};

struct tank
	{
	struct motion motion;
	float oldtheta, curtheta;
	float oldrad, currad;
	struct tank * next;
	struct monsterInfo* goforit;
	float x, y, z;		    /* location of vehicle */
	float xv, zv;		    /* velocity of vehicle */
	float range;		    /* distance from vehicle to monster */
	float minrange;		    /* minimum range vehicle can fire */
	float finalR;		    /* final range vehicle is attempting */
	float rad, theta;
	float speed;		    /* speed of vehicle */
	float rand1, rand2, rand3;
	int count; 
	int maserCount;
	int damage;		    /* amount of damage vehicle can take */
	int strength;		    /* damage of a boss at first, 0 = no boss */
	int boss;		    /* which boss, see bosses.c */
	int weak;		    /* hits on its weak point, see weak.c */
	int broken;		    /* it has lost it */
	float path;		    /* distance covered by a boss, or heading of a boat */
	int boat;		    /* a patrol boat, see swim.c */
	int kind;		    /* a special vehicle, see convoy.c */
	int busy;		    /* steps, see squad.c */
	int perched;		    /* posted on a hill, see perch.c */
	float goalx, goalz;	    /* where it goes, relative to the ground */
	int dazed;		    /* steps before it forgets the cry, see roar.c */
	int stuck;		    /* steps before it gets out of a web */
	float stuckx, stuckz;	    /* where, relative to the ground */
	int walking;
	int number;
	char type;		    /* type of vehicle */
	char subtype;		    /* sub type (for hero) */
	
#ifdef SOUND
    ALuint source;
#endif

	};

struct road
	{
	float x, y;		    /* location of road */
	char type;		    /* type: 0 vert, 1 horz, 2 cross */
	};

struct monsterInfo
	{
	float a[MAXTRIBUTES][5];    /* vapour particles */
	float energyRemaining;	    /* amount of energy remaining */
	float rot1,rot2;
	float speed;		    /* movement speed */
	float xspeed;		    /* turning rate */
	float moveCost;		    /* energy loss from moving */
	float height;		    /* height of monster */
	float width;		    /* width of monster */
	float bottom;		    /* bottom of monster */
	float regenRate;	    /* rate of energy gain */
	int moveCount;		    /* for leg and wing rotation */
	int monsterID;		    /* code # of monster */
	int headHorzRotate;	    /* horizontal head angle */
	int headVertRotate;	    /* vertical head angle */
	int monsterScore;	    /* monster's score */
	int deadCount;		    /* time monster is dying */
	int timeDead;		    /* time monster has been dead */
	int monster;		    /* type of monster */
	int monsterIsDead;	    /* is monster alive or dead? */
	int beamOn;		    /* is the energy weapon on */
	int monsterGo;		    /* is the monster going forward? */
	int monsterBack;	    /* is the monster going backward? */
	int monsterMoving;	    /* is the monster moving? */
	int hitByPlayer;	    /* has the player hit this rival? */
	float dig, oldDig;	    /* Vermis: 1 when it is under the ground; Hydrax and Mekagon: when it flies */
	int burst;		    /* it is going to come out; Mekagon: its jets are on; Kongar: it wears the Glove (dig: how far) */
	float root, oldRoot;	    /* Florax: 1 when it is rooted; Kongar: when it stands up */
	int vine;		    /* steps before another lash */
	float vineX, vineY, vineZ;  /* what it hits, relative to the monster */
	int regrown, sprout;	    /* it grows again once in each city; Morphax: its stage, what it ate */
	int angry;		    /* steps during which a rival answers, see clash.c */
	int human;		    /* 1 or 2 for the players of duo.c, else 0 */
	float hill, oldHill;	    /* height of the hill under it, see hills.c */
	int temper;		    /* of a rival, see temper.c */
#ifdef SOUND
    ALuint source;
#endif
	};

struct targetInfo
	{
	struct motion motion;	    /* y is not used */
	int oldHorz, curHorz;	    /* head angles */
	int oldVert, curVert;
	struct monsterInfo monster;
	struct targetInfo * next;
	float x,z;
	float net_energyRemaining;
	float net_x,  net_z;
	long net_clientFrom;
	int net_headHorzRotate;
	int net_headVertRotate;
	int net_beamOn;
	int lastUpdateFrame;
	};

struct fireType
	{
	float x, z;		    /* location of flame */
	float xwid, zwid;	    /* width of flame */
	float height;		    /* height of flame */
	float col;		    /* color of flame */
	};

struct aSound
	{
	short *sampleBuffer;
	long samplesPerFrame;
	long numberSamples;
	long samplesPerBuffer;
	long audioRate;
	};

struct sound
{

	struct sound * next;
	int type;
};

struct enemy
	{
	float r;		    /* range to enemy */
	float y;		    /* height of enemy */
	float ang;		    /* angle to enemy */
	};
	
struct score
    	{
	int number;
	char name[256];
    	};

/***************************
 * tk.c
 * 
 ***************************/

#ifndef MACVERSION

/*
Now in glut.h


void tkCloseWindow(void);
static GLenum DoNextEvent(void);
void tkExec(void);
void tkGetMouseLoc(int *x, int *y);
static XVisualInfo *FindVisual(GLenum type);
static int MakeVisualType(XVisualInfo *vi);
static int WaitForMapNotify(Display *d, XEvent *e, char *arg);
void tkInitPosition(int x, int y, int width, int height);
void tkInitDisplayMode(GLenum type);
GLenum tkInitWindow(char *title);
static int Ignore(Display *parm1, XErrorEvent *parm2);
void tkSetRGBMap(int size, float *rgb);
void tkSwapBuffers(void);

*/


void unGrabPointer(void);
void grabPointer(void);

#else
void updateMonsterMenu(int);
void updateDetailMenu(int);
void enableViewMenu(void);
void disableViewMenu(void);

#endif

/***************************
 * font.c
 * holds the font routines
 ***************************/

GLenum CreateStrokeFont(GLuint);
void DrawStr(GLuint, char *);

/***************************
 * update.c
 * holds the update routines
 ***************************/

void showError(char *);
float buildingHeight(int,  int);
struct monsterInfo resetMonsterParameters(struct monsterInfo);

int same(char *, char *);
int different(char *, char *);


float centerText(char *,  float);

void updateGun(float, float, int, int, int,struct monsterInfo *);
void updateVap(float, float, int,struct monsterInfo *);
void updateMissiles(float, float, int, int, int,struct monsterInfo *);
int hasBeam(int);
void updatetrees(struct tree *, int);
void updateBeam(struct monsterInfo *, struct targetInfo *, float, float, struct tank *, struct tree **, int, struct monsterInfo *);
void updateTanks(struct tank *, float, float, float, int, int, struct tank *, 
		float, int, int, struct monsterInfo *, struct targetInfo *);
void updateSlagTanks(struct tank *);
void updateBooms(struct boom *, struct tank *);
int tankHit(struct tank *, float, float, float);
void addNewTank(struct targetInfo *, float,  float,  int, struct tank *, struct tree *, int, int, struct monsterInfo *);


/****************************************************
 * audio.c
 * holds audio routines for battalion
 ****************************************************/


void turnSoundOff(void);
void turnSoundOn(void);
void toggleSound(void);
int  getSoundOn(void);
void setVolumes(void);
int  doStepSound(int monster);
void turnMusicOff(void);
void turnMusicOn(void);
void toggleMusic(void);
int  getMusicOn(void);


int initSound(void);
void exitSound(void);
 
#ifdef SOUND
int doSound(ALuint nsource, int nbuffer, ALboolean loop);
int doSoundAt(ALuint nsource, int nbuffer, ALboolean loop,
               float x, float y, float z);
int stopSound(ALuint source);
int stopAllSounds(void);
ALuint getPlayersSource(void);
ALuint getFreeSource(void);

int playMusic(int source, ALboolean loop);
int stopMusic(void);
#endif

/****************************************************
 * battalion.c
 * holds everything that hasnt been put somewhere else
 ****************************************************/

void newPlayerName(char *);
GLenum mouseKey(int, GLenum);


void doMonsterView(void);
void doOmniscientView(void);
void doArmyView(void);
void doMapView(void);
	
void goToHighDetail(void);
void goToLowDetail(void);

void updateScores(char *, int, int, int, char *);

void quickTanks(void);

int checkForBlock(struct tank *, float rad, float theta, float y);

void addScore(int, struct monsterInfo *);
void addBoom(float x, float y, float z,struct monsterInfo *);
float bossHealth(void);
void addProjectile( float x, float y, float z, int type, 
		    float xv, float yv, float zv, float accuracy,struct monsterInfo *);
void updateProjectiles(void);
void updatetrees(struct tree *, int);
void updateTanks(struct tank *, float, float, float, int, int, 
		struct tank*, float, int, int,
		struct monsterInfo *, struct targetInfo *);
void updateSlagTanks(struct tank *);
void addNewTank(struct targetInfo *, float, float, int, struct tank *, 
		struct tree *, int, int, struct monsterInfo *);
void updateBooms(struct boom *, struct tank *);

void buildHillPart(struct tree, int, float, float);

void setPlayConditions(void);
void addRandomTarget(void);

void initialization(void);

void goto3d(void);
void goto1d(void);

void checkInput (void);
GLenum MouseDown(int, int, GLenum);
GLenum MouseUp(int, int, GLenum);
void demoKeys(int);
void playKeys(int);
void playNoPauseKeys(int);
void processNormalKey(unsigned char key, int x, int y);
void processKey(int key, int x, int y);
void processKeyRelease(int key, int x, int y);
void checkInput (void);

void updateDeadMonster(float, float, struct monsterInfo * );
void updateVapourLook(float a[MAXTRIBUTES][5], int);
void updateTargets(void);

void doUpdate (void);

void goToMonsterView(int);
void goToArmyView(int);
void goToMapView(void);
void goToOverView(int);

void drawAMonster(float, struct monsterInfo, float, int, int);

void doDrawing (int);

struct monsterInfo autopilot(float, float, struct monsterInfo);

void reshape( int, int);
void doDisplay(void);
void id(void);

void showCommands(char *);

/****************************************************
 * settings.c
 * remembers the choices of the player
 ****************************************************/

int makeDirectories(char *);
void loadSettings(void);

/* what the player can do with a key of their choice; same order as */
/* bindings in settings.c and str_actions in language.h             */
enum action
	{
	ACTFORWARD, ACTBACK, ACTLEFT, ACTRIGHT,
	ACTFIRE, ACTSPECIAL, ACTSECOND, ACTMELEE, ACTGRAB, ACTLOOKUP, ACTLOOKDOWN,
	ACTVIEWUP, ACTVIEWDOWN, ACTVIEWLEFT, ACTVIEWRIGHT,
	ACTZOOMIN, ACTZOOMOUT,
	ACTPAUSE, ACTDETAIL, ACTSOUND, ACTMUSIC, ACTMINIMAP, ACTCLIMB, ACTROAR, ACTEAT, ACTDODGE, ACTFLY, ACTMISSILE,
	NUMACTIONS
	};

/* internal codes of the keys which act like the arrows */
#define CODEFORWARD	1
#define CODEBACK	2
#define CODELEFT	3
#define CODERIGHT	4

/* keys of the menus, which cannot be changed */
#define MENUKEYS	" ervboctafwkhgljn"

int  translateKey(int key, int menu);
int  actionKey(int action);
void controlsKey(int key);
void controlsMove(int change);
void saveSettings(void);

/* lines of the screen of the options, see settings.c and text.c */
enum option { OPTDIFFICULTY, OPTDETAIL, OPTSHADE, OPTMINIMAP, OPTSOUND, OPTMUSIC, OPTTUTORIAL, OPTMOUSE, OPTCOLORS, OPTTEXT, OPTSHAKE, OPTFEEL, OPTSLOW, OPTFLASH, OPTHAND, OPTSTYLE, OPTLANGUAGE, NUMOPTIONS };

#define OPTIONTOP   1.85	    /* first line of the screen, and distance between two */
#define OPTIONSTEP  0.35
#define MAXSHAKING  2

extern int safeColors, bigText, shaking;

/* colors which mean something: they change for the color-blind */
enum sign { SIGNFOE, SIGNGOOD, SIGNWARNING, SIGNITEM, SIGNSHIELD, SIGNRIVAL, NUMSIGNS };
void signColor(int sign);

int  optionValue(int option);
void settingsMove(int change);
void settingsChange(int change);

/****************************************************
 * powers.c
 * what makes the player's monster stronger
 ****************************************************/

#define FULLPOWER   100
#define WAVEDAMAGE  15	    /* energy lost by a rival or a big vehicle */

float powerGauge(void);
void fillPower(int building);
int  startPower(void);
int  getWave(float, float *, float *, float *, float *, float *);
void forgetPlaces(void);

int  buildingStrength(int shape);
void hitTree(struct tree * t, struct monsterInfo * m, int force);
void updateCity(void);

enum boss { BOSSMECHAG, BOSSTRAIN, BOSSHERO, BOSSSHIP, BOSSUFO, BOSSGOLEM, BOSSBREAKER, BOSSNEON, NUMBOSSES };

int  bossOfCity(int city);
void startBoss(struct tank * t, int kind);
int  moveBoss(struct tank * t);
int  bossFires(struct tank * t, float centerX, float centerZ);
void bossSize(struct tank * t, float * wide, float * high);
int  bossHit(struct tank * t, float x, float y, float z);
void aimBoss(struct tank * t, float x, float z, float dirX, float dirZ, float * px, float * pz);
int  drawBoss(struct tank * t, int counter, float back, int wreck);

enum gamemode { GAMECAMPAIGN, GAMESURVIVAL, GAMEDAILY, GAMECHALLENGE, GAMEDEFEND, GAMEOWN, GAMEARENA,
    GAMECALM, GAMECHRONO, GAMEBOSSES, GAMELAND, GAMEWEEK, GAMETOUR, GAMEGOLF, GAMERACE, GAMEHILL, GAMETREK, GAMEWAR, GAMESTORY, GAMEHIDE, GAMETRAINING, GAMETOURNEY, NUMGAMEMODES };
#define FIRSTSPECIAL	GAMECALM	/* those of modes.c */

/* short missions, see challenge.c */
#define NUMCHALLENGES	6
extern int challenge, challengesDone, challengeGame, challengeSpent;
char * challengeName(int i);
char * challengeRule(int i);
int   challengeCity(void);
void  startChallenge(void);
void  updateChallenge(void);
int   challengeWon(void);
int   challengeTime(void);
void  challengeProgress(char * line, int size);
int   cannotFire(void);
int   isWeak(void);
float weakEnergy(void);
int   underSiege(void);
int   rushBoss(void);
int   callBoss(void);
void  giveCityEnergy(void);

/* the city of the day, see daily.c */
extern int dailyDate, dailyGame;
void prepareDaily(void);
char * dailyName(void);
int  dailyChoice(int use, int n);
void buildDailyCity(void);
void addDailyTanks(void);

/* what the player has done, see stats.c */
enum statistic { STATGAMES, STATTIME, STATBUILDINGS, STATVEHICLES, STATTRAINS, STATCARS, STATBOSSES,
	    STATRIVALS, STATCITIES, STATCOMBO, STATBEST, NUMSTATS };
/* same order as the texts ach_ */
enum achievement { ACH100BUILDINGS, ACH1000BUILDINGS, ACHVEHICLES, ACHTRAIN, ACHBOSSES, ACHWEAK,
		   ACHRIVALS, ACHDUEL, ACHCOMBO, ACHRAGE, ACHCLIMB, ACHGOLD, ACHROAD, ACHWAVES,
		   ACHDEFENSE, ACHSCORE, ACHMONSTERS, ACHBABY, NUMACHIEVEMENTS };
enum trophypage { PAGESTATS, PAGEACHIEVEMENTS, PAGEMODS, PAGECOLORS, NUMPAGES };

/* mods.c: same order as the texts mod_; new ones at the end */
enum modifier { LOWGRAVITY, GIANTARMY, TINYMONSTER, NUMMODS };	/* the next bit of modGame: see workshop.c */
extern int modifiers, modGame;
int   countMods(void);
void  startMods(void);
float gravity(void);
float monsterSize(struct monsterInfo * m);
float modSpeed(void);
float modWound(struct monsterInfo * m);
void  shrinkMonster(void);
float vehicleSize(struct tank * t);
void  scaleVehicle(struct tank * t);
void  moveMod(int change);
void  takeMod(void);
void  clickMod(float y);
void  showMods(void);
extern char statsFullPath[MAXPATH];
extern int showTrophies, achievements;
void  loadStats(void);
void  saveStats(void);
void  countStat(int stat, int amount);
long  totalStat(int stat);
long  cityStat(int stat);
void  startCityStats(void);
void  countGame(void);
void  countCity(int boss);
void  achieve(int which);
void  updateStats(void);
void  openTrophies(void);
void  trophiesKey(int key);
int   trophiesPage(void);
char * monsterName(int monster);
void  showTrophiesScreen(void);
void  showTitle(float y, char * line);

#ifdef __EMSCRIPTEN__
/* the version for the browser, see web.c */
void  startWeb(void);
void  runWeb(void);
void  lockPointer(int lock);
int   pointerLocked(void);
#endif

/* the values of the monsters and of the vehicles, see tuning.c */
struct monsterTuning { float speed, turn, cost, energy, wound, beam; };
struct vehicleTuning { float speed, range, nearest, strength; };
void  loadTuning(void);
const struct monsterTuning * monsterTuning(int monster);
const struct vehicleTuning * vehicleTuning(int type);

/* the city of the player, see editor.c */
extern int editing, ownGame;
#define OWNCITIES   5
int   ownBoss(void);
int   placeOwnDefenses(void);
void  buildDefense(float x, float z, int shape);
extern int ownSlot;
char * ownCityName(void);
char * ownCityNumber(void);
void  receiveCity(const char * path);
void  cityLinked(void);
void  shareCity(const char * path);	/* web.c */
void  nextOwnCity(void);
void  loadOwnCity(void);
int   ownBuildings(void);
int   ownSky(void);
int   ownLevel(void);
void  buildOwnCity(void);
void  openEditor(void);
void  editorArrow(int key);
void  editorRelease(int key);
void  editorKey(int key);
void  updateEditor(void);
void  editorButton(int button, int down, int px, int py);
void  editorDrag(int px, int py);
float editorDistance(void);
void  centerEditor(void);
void  drawEditor(void);
void  showEditor(void);
void  isolateTrees(void);
void  textPlace(int px, int py, float * x, float * y);
void  rememberCamera(void);
int   groundAt(int px, int py, float * x, float * z);

/* the giant plant, see plant.c */
int   isRooted(struct monsterInfo * m);
float plantWound(struct monsterInfo * m);
void  resetPlants(void);
void  growAgain(void);
void  updateVines(float x, float z, int horz, struct monsterInfo * m);
void  updatePlants(void);
void  addBramble(int number, float x, float z);
void  updateGarden(int step);
void  drawFlorax(struct monsterInfo m, int counter, int detail, int body);
void  drawPlants(float now);

/* the monsters changed by the player, see workshop.c */
#define MAXBUILD    14640	/* four levels of eleven values */
extern int showWorkshop;
extern int builds[], tints[];
struct monsterTuning builtTuning(int monster);
struct monsterTuning playerTuning(void);
int   canBuild(void);
void  buildPlayer(void);
void  beginPlayerColor(int monster);
void  openWorkshop(void);
void  workshopArrow(int key);
int   workshopKey(int key);
void  clickWorkshop(float x, float y);
void  showWorkshopScreen(void);

/* the colors of the player's monster, see colors.c */
#define NUMCOLORS 9
extern int monsterColor;
int   colorWon(int which);
int   currentColor(void);
void  beginColor(int which);
void  beginTint(float r, float g, float b, float part);
void  endColor(void);
void  openColors(void);
void  moveColor(int change);
void  takeColor(void);
void  clickColor(float y);
void  showColors(void);

/* the news between two cities, see tv.c */
extern int newsOnAir;
void  startNews(void);
void  setNews(int which);
void  stopNews(void);
void  updateNews(void);
void  showNews(void);
void  showFitted(float x, float y, float width, char * line);

/* the player commands the army, see defend.c */
extern int defendGame;
#define DEFENDSIGHT 2.2	    /* farther vehicles do not turn the monster away from the city */
void  startDefend(void);
void  prepareDefend(void);
int   defendResult(void);
int   savedBuildings(void);
int   spareBuildings(void);
int   defendTime(void);
int   defendMoney(void);
float defendWound(struct monsterInfo * m);
void  moveCursor(int held);
void  cursorPlace(float * x, float * z);
void  setCursor(float x, float z);
void  placeUnit(void);
void  chooseUnit(int which);
void  nextUnit(void);
int   defendKey(int key);
void  clickGround(int px, int py);
void  updateDefend(void);
void  unblockMonster(void);
float defendDistance(void);
void  centerDefend(void);
void  drawCursor(void);
void  showShop(void);
void  showPanel(float left, float right, float bottom, float top, int detail);
void  showSmall(float x, float y, char * line);
void  buildTurret(float x, float z);

/* the weak points of the bosses, see weak.c */
int   hitWeak(struct tank * t, float x, float y, float z);
int   weakBroken(struct tank * t);
void  weakPlace(struct tank * t, float * x, float * y, float * z);
void  updateWeak(void);
void  drawWeak(void);

/* the map of the campaign, see campaign.c */
extern int choosingRoad, hardRoad;
void  startCampaign(int hard);
int   onHold(void);
int   roadCity(int which);
void  askRoad(void);
void  moveRoad(void);
void  takeRoad(int which);
void  takeSelectedRoad(void);
int   winRoad(void);
int   roadBonus(void);
void  showMap(int detail);
void  showMapTexts(int road, int detail);
void  showMapName(float x, float y, char * name);

/* turrets and shields, see defense.c */
#define TURRETSHAPE	    40
#define GENERATORSHAPE	    41
#define RADARSHAPE	    49	/* see missile.c */
/* those of landmarks.c */
#define HUTSHAPE	42
#define TEMPLESHAPE	43
#define IGLOOSHAPE	44
#define STATIONSHAPE	45
#define NEONSHAPE	46
#define SPIRESHAPE	47
#define BIODOMESHAPE	48
#define STILTSHAPE	52
#define PYRAMIDSHAPE	53
#define ADOBESHAPE	54
#define WHEELSHAPE	55
#define TENTSHAPE	56
#define CAROUSELSHAPE	57
/* for a hill: the volcano, and what stops the walkers around it */
#define DAMSHAPE	58	/* see dam.c */
#define CLOCKSHAPE	59	/* see monuments.c */
#define STADIUMSHAPE	60
#define OPERASHAPE	61
#define TOWERSHAPE	62	/* see airport.c */
#define CARGOSHAPE	63	/* see tide.c */
#define GANTRYSHAPE	64
#define STACKSHAPE	65
#define SKYSHAPE	66	/* see sky.c */
#define SITESHAPE	67	/* see robot.c */
#define DRYLAKE		4	/* a type of scenery: water which the tide has left */
#define TIDECITY	11	/* it has a tide */
#define MEGACITY	14	/* it has all the infrastructures, and a tide too */
#define VOLCANOSHAPE	20
#define SLOPESHAPE	21
#define MOUNTAINSHAPE	22	/* and its rocks, see mountain.c */
#define CRAGSHAPE	23
#define PALMSHAPE	2	/* for a tree */
void  drawLandmark(int shape, int counter, int floors);
void  lightLandmark(struct tree * t, float x, float z);
void  drawPalm(float x, float y, float z);
void  drawVolcano(void);
void  updateLandmarks(void);
void  paintGround(int ash);
void  groundLight(float x, float z, float radius, float r, float g, float b);
void  halo(float x, float y, float z, float radius, float r, float g, float b);
int   isDefense(struct tree * t);
void  placeDefenses(int city);
int   isShielded(struct tree * t);
int   shieldStops(struct tree * t, struct monsterInfo * m);
void  defenseFalls(struct tree * t);
void  updateDefenses(void);
void  drawTurret(float x, float z, int down);
void  drawGenerator(int counter);
void  drawShields(float now);
int   freePlace(float x, float z, float room);

/* the tall buildings on which the monster climbs, see climb.c */
void  resetClimb(void);
void  updateClimb(void);
void  climbKey(void);
int   canClimb(int monster);
int   climbing(void);
int   onTop(void);
float climbHeight(float now);
float footOf(struct monsterInfo * m);

/* the last weapon of the army, see missile.c */
void  resetMissile(void);
int   missileTime(void);
int   radarPlace(float * x, float * z);
void  prepareMissile(void);
void  radarFalls(struct tree * t);
void  updateMissile(void);
void  drawRadar(int counter);
void  drawMissile(float still);

/* the egg and the little monster, see egg.c */
void  forgetEgg(void);
void  planEgg(int city);
int   babyEnergy(void);
int   eggState(void);
void  giveBaby(int energy);
void  giveEgg(void);
void  ageEgg(int steps);
struct monsterInfo * eggHunted(struct tank * t, float d, float * x, float * z);
int   eggPlace(float * x, float * z);
void  updateEgg(void);
char * eggText(void);
void  drawEgg(float still);

/* a surprise in each city, see missions.c */
void  seedMissions(unsigned int value);
void  planMission(int city);
int   currentMission(void);
int   missionDone(void);
void  giveMission(int which);
void  updateMission(void);
char * missionText(void);
void  drawMission(float still);
int   cowsEaten(void);

/* a fight of two monsters, see arena.c */
#define ARENAHALF   4.0	    /* from the first monster to the center of the ring */
extern int arenaGame;
int   arenaDuo(void);
void  startArena(void);
int   arenaWins(int who);
char * roundName(void);
void  buildArena(void);
void  updateArena(void);
void  driveFoe(struct targetInfo * t);
void  drawArena(void);

/* the disasters, see disaster.c */
enum disaster { QUAKE = 1, TORNADO, ERUPTION };
void  seedDisasters(unsigned int value);
void  planDisaster(int city);
int   currentDisaster(void);
void  startDisaster(int which);
void  updateDisaster(void);
void  drawDisaster(float still);

/* the volcano, see volcano.c */
/* titans.c */
void  resetTitans(void);
int   isTitan(struct tank * t);
void  startTitan(struct tank * t);
int   moveTitan(struct tank * t);
void  titanFires(struct tank * t, float centerX, float centerZ);
void  updateTitans(void);
int   touchesTitan(struct tank * t, float x, float y, float z);
void  titanWeakPlace(struct tank * t, float * x, float * y, float * z);
void  drawTitan(struct tank * t, int counter, float back, int wreck);
void  drawTitanMarks(void);
void  lightTitans(void);
void  bossShell(float x, float z, float centerX, float centerZ);
void  bossRocket(struct tank * t, float up, float centerX, float centerZ, int sound);

/* sheet.c */
extern int showSheets;
void  openSheets(void);
int   shownSheet(void);
void  sheetArrow(int key);
void  sheetKey(int key);
void  clickSheet(float x, float y);
void  showSheetScreen(void);

int   driveState(void);		/* input.c */

/* modes.c */
extern int specialGame;
void  startModes(void);
int   withoutArmy(void);
char * modeRule(void);
int   soloMode(int which);
int   bestTime(int city);
void  writeTime(int city, int steps);
int   endsItself(void);
enum { SCENARIOGOAL, SCENARIOTIME, SCENARIOARMY, NUMSCENARIO };	    /* scenario.c */
void  clearScenario(void);
int   hasScenario(void);
void  changeScenario(int which);
void  readScenario(const char * line);
void  writeScenario(FILE * f);
char * scenarioText(int which);
void  startScenario(void);
int   scenarioTime(void);
int   otherGoal(void);
int   goalReached(void);
void  scenarioKill(void);
void  updateScenario(void);
char * scenarioRule(void);
char * scenarioScore(void);
int   scenarioPeace(void);
float scenarioArrival(void);
int   scenarioSends(int type);
extern int oneHand, flashes;	    /* onehand.c */
void  helpHand(void);
int   handKey(int key);
int   handEnter(int key);
float flashLight(void);
float flashTime(float time);
void  resetCamera(void);	    /* camera.c */
int   cameraButton(int button, int down, int x, int y);
int   cameraMoved(int x, int y);
void  swapFree(int on);
float freeZoom(void);
float cameraYaw(void);
int   pauseMenu(void);		    /* pause.c */
int   pauseKey(int key);
int   pauseArrow(int key);
int   pausePointer(float x, float y, int click);
void  showPause(void);
extern int mode, showSettings, showControls;
extern int warGame, research[];
int   warFirst(void);	    /* war.c */
int   startWar(void);
int   battleNow(void);
int   battlesWon(void);
int   battlesInAll(void);
int   warBest(void);
int   warRecord(void);
float warIncome(void);
float warShells(void);
int   warArmor(void);
float warPrice(void);
int   warGoesOn(int won);
int   trekking(void);		    /* trek.c */
int   startTrek(void);
int   trekDone(void);
int   trekLegs(void);
int   trekGoesOn(void);
int   trekCity(int which);
char * trekReward(int which);
void  trekLeaves(int which);
int   trekBest(void);
int   trekBestScore(void);
int   trekRecord(void);
void  endTrek(void);
int   summiting(void);		    /* summit.c */
void  planSummit(void);
float summitHeight(float x, float z);
int   summitPlace(float * x, float * z);
int   summitTime(int who);
void  leaveSummit(int who);
int   updateSummit(void);
int   driveKing(struct targetInfo * t);
void  drawSummit(void);
int   comesBack(void);
int   racing(void);		    /* race.c */
void  planRace(void);
int   gatesPassed(int who);
int   gatesInAll(void);
int   nextGate(int who, float * x, float * z);
int   raceBest(int city);
int   raceRecord(int spent);
int   updateRace(void);
void  drawRace(void);
int   golfing(void);		    /* golf.c */
void  planGolf(void);
void  golfStroke(int n);
int   golfStrokes(void);
int   golfPar(void);
int   golfBest(int city);
int   golfRecord(void);
int   updateGolf(void);
void  drawGolf(void);
char * showTime(int steps);
int   modeClock(void);
int   modeRecord(void);
char * modeBest(void);
int   isDaily(int which);
int   isOwn(int which);
void  startTour(void);		/* editor.c */
int   nextOfTour(int from);
int   leaveTourCity(void);
int   storyLength(void);
int   showStory(void);
extern int weekDate;		/* daily.c */
int   dailyDay(void);
char * dailyPath(void);
int   weekMods(void);
char * modNames(int bits);	/* mods.c */
int   bossesBeaten(void);
void  modeCityDone(void);
void  modeLost(void);
int   facesFoe(int which);
int   territory(int who);
void  claimLand(struct tree * t, struct monsterInfo * m);
void  drawLand(void);
char * modeResult(void);
void  planModes(void);
void  updateModes(void);

/* hurt.c */
float hurtLevel(struct monsterInfo * m, int isTarget);
float limpAngle(struct monsterInfo * m, int isTarget, float now);
void  drawHurt(struct monsterInfo * m, int isTarget, float now);

/* dodge.c */
void  resetDodge(void);
int   dodgeRest(void);
float dodgeWound(struct monsterInfo * m);
int   turningNow(int bits);		/* keys.c */
void  startDodge(int who, int turning);
void  updateDodge(void);
float dodgeHeight(int who, float still);

/* split.c */
extern struct tree * seenTrees;
extern int seenCount;
extern float eyeX, eyeZ;
void  updateSplit(void);
int   splitScreen(void);
void  lookAt(int half);
void  drawBorder(void);
int   watching(void);		/* replay.c */

/* replay.c */
enum call { CALLKEYS, CALLSECOND, CALLPAUSE, CALLDETAIL, CALLMOUSE, CALLCHECK, CALLCLASH, CALLGRAB, CALLPOWER, CALLSECONDPOWER,
	    CALLEAT, CALLCLIMB, CALLROAR, CALLSTRIKE, CALLUNIT, CALLNEXTUNIT, CALLPLACE, CALLCURSOR, CALLNEWS, CALLHAND,
	    CALLROAD, CALLUPGRADE, CALLCONTINUE, CALLVIEW, CALLDODGE, CALLJOINT, CALLFLY, CALLMISSILE, CALLPAGE, CALLHIDER };

/* the attacks of two monsters together, see joint.c */
void  resetJoint(void);
int   jointsMade(void);
float secondGauge(void);
void  fillSecond(void);
void  feedSecond(struct monsterInfo * m, float value);
void  noteSpecial(void);
void  startSecondSpecial(void);
void  updateJoint(void);
void  drawJoint(float still);
void  addShake(float x, float z, float strength);	/* effects.c */
void  feedPower(struct monsterInfo * m, int building);	/* powers.c */
int   replaying(void);
int   canReplay(void);
int   replayStep(void);
int   replayBroken(void);
void  recordCall(int call, int a, float x, float z);
void  recordTurn(int turn, int up);
void  replayTurn(int * turn, int * up);
void  startFilm(void);
void  resetCityStep(void);	/* city.c */
void  startReplay(void);
void  endReplay(void);
void  runStep(void);
void  stepGame(void);
int   replayFrozen(void);
int   replayKey(int key, int special, int down);
void  swapCamera(int on);
float replayZoom(void);
void  centerReplay(void);
void  showReplay(void);
struct monsterInfo secondMonster(void);	/* duo.c */
void  chooseSecond(struct monsterInfo m);
int   secondKeys(int bits);
void  forgetKeys(void);
unsigned int disasterSeed(void);
unsigned int missionSeed(void);
void  keepStats(void);		/* stats.c */
void  returnStats(void);
void  takeSaved(int film);	/* savegame.c */

/* shade.c */
extern int shadows;
int   shadeOn(void);
int   castShadows(void);
void  drawShade(float still);
void  drawLakes(struct tree * trees, int n, float part, float dx, float dz, int white);
void  drawAMonster(float x, struct monsterInfo monster, float z, int isTarget, int view);

/* slow.c */
extern int slowMotion;
void  resetSlow(void);
int   slowLeft(void);
void  slowTower(float x, float z);
void  updateSlow(void);
float slowness(void);
float slowZoom(float still);
void  centerSlow(float still);

/* topple.c */
float tallHeight(struct tree * t);	/* climb.c */
int   chooseFloors(int shape, float x, float z);	/* floors.c */
float floorsHeight(struct tree * t);
int   floorsStrength(struct tree * t);
void  resetTopples(void);
int   toppleCount(void);
void  topple(struct tree * t, struct monsterInfo * m);
void  updateTopples(void);
void  drawTopples(float still);

/* hand.c */
extern int failedCity, defeats, offering, helping;
void  noteFailure(void);
void  noteSuccess(void);
void  planHand(int city);
void  moveHand(void);
void  takeHand(int which);
void  takeSelectedHand(void);
float handWound(struct monsterInfo * m);
float handArrival(void);
void  showHand(void);

/* mood.c */
void  updateMood(void);
float wantedMood(int tense);
#ifdef SOUND
void  setMood(float calm, float tense);
#endif

/* capture.c */
void  askCapture(void);
char * lastCapture(void);
int   writePng(char * path, const unsigned char * pixels, int width, int height);
unsigned char * readPng(const char * path, int * width, int * height);
unsigned char * shrinkPicture(const unsigned char * pixels, int * width, int * height, int widest);
void  capture(void);
void  besideScores(char * path, int size, const char * name);
#ifdef __EMSCRIPTEN__
void  giveFile(const char * path, const char * name);	/* web.c */
#endif

/* album.c; the kinds are in the order of the moment_ texts, the best at the end */
enum moments { MOMENTCOMBO, MOMENTMONUMENT, MOMENTRAZED, MOMENTBOSS, NUMMEMORIES };
int   albumPlace(void);
void  noteMoment(int kind, long value);
void  forgetMemories(void);
int   memoriesKept(void);
int   memoryTime(void);
int   showMemory(int score);
void  updateAlbum(void);
void  keepMoment(void);
void  openAlbum(void);
int   albumCount(void);
int   albumShown(void);
void  albumKey(int key);
void  albumArrow(int key);
void  clickAlbum(float x, float y);
void  showAlbumScreen(void);
void  showFittedSmall(float x, float y, float width, char * line);

/* wall.c */
void  forgetWall(void);
void  takeWall(void);
int   wallLeft(void);
int   wallBlocks(void);
int   givesWall(struct tree * t);
int   wallStops(struct monsterInfo * m, float x, float z, float energy);
void  updateWall(void);
void  drawWall(int hits);
void  loseHeld(void);			/* melee.c */

/* finish.c */
void  resetFinish(void);
int   finishing(void);
int   bossesFinished(void);
int   finishKey(void);
void  holdFinish(void);
void  updateFinish(void);
void  finishPose(struct tank * t);
void  slowScene(float x, float z, int steps);	/* slow.c */

/* fusion.c */
int   fusionLeft(void);
int   fusionsMade(void);
float fusionSize(void);
float fusionWound(struct monsterInfo * m);
float rideHeight(struct monsterInfo * m, float now);
void  resetFusion(void);
void  forgetFusion(void);
int   startFusion(struct targetInfo * t);
void  holdFusion(void);
void  updateFusion(void);
void  drawFusion(float still);

/* inside.c */
void  openWall(struct tree * t, struct monsterInfo * m);
void  drawInside(struct tree * t, float x, float y, float z);
int   buildingWalls(struct tree * t, float * x, float * z, int * rows, float * first, float * step);	/* lights.c */

/* airport.c */
void  placeAirport(int city);
int   airportCities(void);		/* tuning.c, one bit each */
int   onRunway(float x, float z, float room);
int   airportHere(float * x, float * z);
int   planesLost(void);
void  towerFalls(struct tree * t);
float airShare(int type);
int   planePlace(float * x, float * y, float * z);
void  takePlane(void);
void  updateAirport(void);
void  callPlane(int landing);
void  drawRunway(void);
void  drawAirliner(void);
void  drawAirport(float still);
void  drawControlTower(int counter);
void  lightAirport(float still);
int   craterNear(float x, float z, float room);	/* terrain.c */

/* tide.c */
int   tideHere(void);
float tideLevel(void);
void  placeTides(int city);
int   isStranded(struct tree * t);
int   shipPlaceNow(float * x, float * z);
void  updateTides(void);
void  setTide(int steps);
int   isUnder(struct tank * t);
void  perhapsSubmarine(struct tank * t);
void  submarineFires(struct tank * t, struct monsterInfo * m);
void  drawSubmarine(struct tank * t, int model);
void  drawHarbour(struct tree * t);
void  drawContainer(int color);
void  drawMud(void);
void  drawFreighter(float still);

/* sky.c */
struct tree * nextRoof(struct tree * from, int horz);
int   countLinks(void);
void  linksBreak(struct tree * t);
void  drawSkyscraper(int number, int lit);
void  drawLinks(void);
int   roofsCrossed(void);		/* climb.c */

/* medusar.c */
void  resetMedusar(void);
int   puppetCount(void);
int   puppetsTaken(void);
void  updateShock(float x, float z, struct monsterInfo * m);
void  electricStorm(int step);
void  releaseBabies(void);
void  updateMedusar(void);
void  drawMedusar(struct monsterInfo m, int counter, int detail);
void  drawPuppets(float still);

/* granitor.c */
int   isStone(struct monsterInfo * m);
int   stoneCount(void);
int   rubbleCount(void);
float stoneSize(void);
float stoneWound(struct monsterInfo * m);
void  resetGranitor(void);
void  forgetGranitor(void);
void  leaveRubble(struct tree * t);
void  updateGranitor(void);
void  updateSmash(float x, float z, int horz, struct monsterInfo * m);
void  throwStones(int step);
void  gatherStones(void);
void  drawGranitor(struct monsterInfo m, int counter, int detail);
void  drawRubble(void);

/* ghost.c */
void  startGhost(void);
void  updateGhost(void);
void  keepGhost(void);
int   ghostPlace(float * x, float * z);
int   ghostLead(int * lead);
void  drawGhost(float still);

/* crane.c */
#define CRANESHAPE	    50

/* the one who commands the army, see general.c */
int   generalHere(void);
int   tacticNow(void);
float tacticShare(int type);
float tacticArrival(void);
void  resetGeneral(void);
void  generalLoses(void);
void  updateGeneral(void);

float lyingPart(struct monsterInfo * m);	/* hydrax.c */
void  startDive(int who);		    /* hydrax.c */

/* the character of the rivals, see temper.c */
enum temper { BOLD = 1, SHY, ALLIED };
void  giveTemper(struct monsterInfo * m);
int   isAllied(struct monsterInfo * m);
void  followTemper(struct targetInfo * t);
int   temperColor(struct monsterInfo * m, float * color);

/* three keys in the right order, see signature.c */
enum move { MOVESTRIKE, MOVEGRAB, MOVEFIRE };
void  resetSignature(void);
int   signaturesMade(void);
void  noteMove(int move);
void  updateSignature(void);
void  drawSignature(float still);

/* the waste of the power plants, see mutation.c */
void  resetMutation(void);
int   mutationNow(void);
float mutantWound(struct monsterInfo * m);
float mutantSpeed(void);
float mutantRange(struct monsterInfo * m);
int   eatWaste(void);
int   takeWaste(float range);	    /* power.c */
void  drawWaste(void);
const char * mutationName(void);
void  updateMutation(void);
void  drawMutation(float still);

/* the shells which a strike sends back, see parry.c */
void  resetParry(void);
int   parriesMade(void);
int   parrying(struct monsterInfo * m);
void  takeRay(struct monsterInfo * m, struct tank * t, float energy);
void  updateParry(void);
int   strikeStep(int who);	    /* melee.c */

/* a rival lifted and thrown, see grip.c */
void  resetGrip(void);
int   gripping(void);
int   isGripped(struct monsterInfo * m);
float gripHeight(struct monsterInfo * m, float now);
int   gripKey(void);
void  updateGrip(void);
int   holding(void);
int   gunShots(void);		    /* melee.c */
void  waveOfDish(void);		    /* roar.c */

/* the hills under the monsters, see hills.c */
int   climbsHills(struct monsterInfo * m);
int   isHill(struct tree * t);
int   walkedOn(struct tree * t);
float hillHeight(struct monsterInfo * m, float now);
void  updateHills(void);
float slopeSpeed(void);
int   runningDown(void);
void  smokeFeet(float x, float z);	    /* effects.c */
void  resetHills(void);

/* before leaving the game, see quit.c and xclose.c */
extern int quitAsked;
void  askQuit(void);
int   isSaved(void);		    /* savegame.c */
void  updateQuit(void);
void  quitKey(int key);
void  quitArrow(int key);
void  quitPointer(float x, float y, int click);
void  showQuit(void);
void  watchClose(void);
int   closeClicked(void);

/* Kongar, see kongar.c */
void  resetKongar(void);
void  updateKongar(void);
void  updatePound(float x, float z, int horz, struct monsterInfo * m);
void  beatChest(int step);
void  rollBoulder(void);
int   boulderTime(void);
int   hasGlove(struct monsterInfo * m);
float gloveSpeed(void);
void  gloveKey(struct monsterInfo * m);
int   specialTime(void);	/* powers.c */
void  drawKongar(struct monsterInfo m, int counter, int detail);
void  drawKongarThings(float still);

void hurtRival(struct targetInfo * r, int energy, struct monsterInfo * m);
int   sweep(float x, float z, int horz, struct monsterInfo * m, float reach, float angle, float height, int energy, int force, int dazed);

/* Morphax, see morphax.c */
void  resetMorphax(void);
void  updateMorphax(void);
void  holdCocoon(struct monsterInfo * m);
int   inCocoon(struct monsterInfo * m);
int   isButterfly(struct monsterInfo * m);
int   morphStage(void);
float cocoonWound(struct monsterInfo * m);
void  updateJaws(float x, float z, int horz, struct monsterInfo * m);
void  spreadCloud(int step);
void  bloom(void);
void  drawMorphax(struct monsterInfo m, int counter, int detail);

/* Hydrax, see hydrax.c */
void  resetHydrax(void);
void  updateHydrax(void);
float flyHeight(struct monsterInfo * m, float now);
void  flyKey(int who);
void  drawJets(struct monsterInfo * m, int counter);
int   nearTower(void);	    /* climb.c */
int   isFlying(struct monsterInfo * m);
float wingSpeed(void);
void  updateBolts(float x, float z, int horz, struct monsterInfo * m);
int   boltsOut(void);
void  skyBolt(float x, float z);
void  updateSpin(int step, int length);
void  drawBolts(float still);
void  drawSpin(float t, int length);
void  drawHydrax(struct monsterInfo m, int counter, int detail);
int   overWater(float x, float z);  /* swim.c */

/* the Kraken, see kraken.c */
void  resetKraken(void);
void  updateKraken(void);
void  updateTentacles(float x, float z, int horz, struct monsterInfo * m);
void  riseArm(float x, float z);
void  updateTide(int step, int length);
int   armsOut(void);
float krakenSwim(float usual);
int   isSwimming(void);		    /* swim.c */
void  drawStem(const float * a, float ra, const float * b, float rb, const float * color);	/* plant.c */
void  drawKraken(struct monsterInfo m, int counter, int detail);
void  drawKrakenArms(float still);

/* the big wheel which rolls, see funfair.c */
/* the vehicles on the hills, see perch.c */
void  placePerched(int city);
int   perchedLeft(void);
void  throwDown(float x, float z, struct monsterInfo * m);
void  drawSandbags(void);

/* those whose fall does something, see monuments.c */
void  placeMonument(int city);
int   isMonument(struct tree * t);
void  resetSalvos(void);	    /* salvo.c */
void  cutRoads(float x, float z, float halfX, float halfZ);	/* terrain.c */
void  placeMetro(int city);	    /* metro.c */
int   metroThere(float * x, float * z);
int   metroStation(int which, float * x, float * z);
int   metroHoles(void);
int   metroRuns(void);
int   metroTroops(void);
void  updateMetro(void);
void  drawMetroGround(float still);
void  drawMetro(float still);
void  missileKey(int who);
void  updateSalvos(void);
int   salvoLeft(void);
int   missileRest(void);
void  drawRocket(float xv, float yv, float zv, int counter);
void  launchMissile(float x, float z, int horz, int vert, float side, struct monsterInfo * m);	/* update.c */
int   cityRemembers(int city);	    /* crane.c */
void  rebuildCity(int city);
void  monumentFalls(struct tree * t);
float lastNote(void);
void  updateMonuments(void);
void  drawMonument(int shape, int counter);
void  drawNote(float still);

/* the dam and its flood, see dam.c */
void  placeDam(int city);
int   damThere(float * x, float * z);
float floodFront(void);
void  damBreaks(void);
void  updateDam(void);
void  drawDamPart(void);
void  drawFlood(float still);

/* the mountain, see mountain.c */
void  placeMountain(int city);
int   mountainPlace(float * x, float * z);
int   hasTunnel(void);
float mountainHeight(float x, float z);
int   cliffStops(struct monsterInfo * m, float x, float z, float angle);
float mountainUnder(struct monsterInfo * m, float x, float z);
void  drawMountain(void);
void  goAround(struct tank * t, float speed);

/* what falls from the hills, see slide.c */
void  resetSlides(void);
int   rocksRolling(void);
void  startSlide(struct monsterInfo * m, float x, float z);
void  updateSlides(void);
void  drawSlides(float still);

void  resetFunfair(void);
void  updateFunfair(void);
void  drawFunfair(float still);
void  rollWheel(struct tree * t);
int   wheelsRolling(void);
void  drawWheel(float angle);	    /* landmarks.c */
float stormForce(void);		    /* climate.c */
float stormSpeed(void);

/* what the player has met, see glossary.c */
extern int metOnes, knownWeaks;	    /* one bit for each */
extern int showGlossary;
void  updateGlossary(void);
void  meetOne(int which);
void  glossaryArrow(int change);
int   glossaryShown(void);
void  showGlossaryScreen(void);
#define VEHICLEMODELS 100   /* then the special vehicles, from the robot */
void  drawVehicleModel(int which, int counter);
void  drawBossModel(int kind, int counter);
void  statsChanged(void);

/* the special vehicles, see convoy.c */
enum special { AIRSHIP = 1, DECOY, SUBMARINE, ROBOT, GUARD, MECHANIC, SPOTTER, COMMANDER };
int   noneOf(int kind);
int   typeOfSpecial(int kind);
void  drawSpecialModel(struct tank * t, int counter, int c);
void  resetConvoy(void);
void  makeSpecial(struct tank * t, int kind);
void  specialVehicle(struct tank * t);
void  specialFires(struct tank * t, struct monsterInfo * m);
void  specialLost(struct tank * t);
int   fakeCount(void);
int   fakePlace(int i, float * x, float * z);
int   numFakes(void);
int   underNet(void);
void  updateConvoy(void);
void  drawConvoy(float still);
void  drawAirship(struct tank * t, int counter);
void  drawDecoy(struct tank * t);
void  drawPlainTank(void);
void  breakCombo(void);
int   armouredTrain(void);
void  sendTrain(void);

/* what an expedition leaves, see gene.c */
#define NUMGENES    6
extern int genes, gene;
void  startGene(void);
void  nextGene(void);
char * geneName(int which);
char * geneMenu(void);
void  giveGene(void);
void  givePower(void);
float geneWound(struct monsterInfo * m);
float geneSpeed(void);
float geneGauge(void);
int   geneGift(void);
void  geneMeal(struct monsterInfo * m);
void  secondHeart(void);
void  bringGene(int done);
char * newGene(void);

/* at the bottom of the sea, see sea.c */
#define SEACITY	13	/* the only one which has domes */
int   underSea(void);
float seaSpeed(struct monsterInfo * m);
float seaVehicle(int flies);
void  placeDomes(int city);
int   inAir(float x, float z);
int   domesLeft(void);
float floodLevel(void);
int   domeStops(struct tree * t, struct monsterInfo * m, int force);
int   glassStops(struct monsterInfo * m, float x, float z, float angle);
void  updateDomes(void);
void  drawDomeFloors(void);
void  drawDomes(float now);
void  drawSeaPlant(float x, float y, float z, int coral);
void  drawPocketSubmarine(int fast);
void  drawRuinBubbles(float x, float z);

/* after a long absence, see recall.c */
extern int lastDay;
void  welcomeBack(void);
int   recalling(void);
int   recallKey(int key);
void  showRecall(void);

/* what a monster does when nobody plays, see idle.c */
void  resetIdle(void);
int   idleAct(void);
void  updateIdle(void);
void  idlePose(struct monsterInfo * m, int isTarget, float still);
void  drawIdle(struct monsterInfo * m, int isTarget, float still);
void  drawToyCar(int color);

/* what stays on the ground and on the walls, see traces.c */
void  resetTraces(void);
int   tracesLeft(void);
int   sootyWalls(void);
void  updateTraces(void);
void  drawTraces(void);
void  drawSoot(void);

/* the look of the game, see style.c */
#define NUMSTYLES   4
extern int style;
void  applyStyle(void);

/* the tournament, see tourney.c */
#define MAXENTRANTS 4
extern int entrants, picked;
int   touring(void);
void  changeEntrants(void);
void  forgetEntrants(void);
int   pickEntrant(int monster);
int   firstPick(void);
char * entrantTitle(void);
char * entrantCount(void);
int   tourneyDuo(void);
int   tourneyWins(void);
void  startTourney(void);
int   tourneyGoesOn(int won);
int   tourneyTitles(void);
int   tourneyRound(void);
int   tourneyWaits(void);
void  leaveBracket(void);
char * tourneyResult(void);
char * tourneyMatch(void);
void  showBracket(void);
void  setSecond(int monster);

/* the training room, see train.c */
enum drill { DRILLBLOW, DRILLCOMBO, DRILLPOWER, DRILLSECOND, DRILLTHROW, DRILLDODGE };
int   training(void);
void  buildTraining(void);
void  planTraining(void);
void  noteDrill(int which);
int   drillsMade(void);
int   trainingDamage(void);
int   trainingBest(void);
void  updateTraining(void);
void  drawTraining(float still);
void  showTraining(void);
int   signatureMove(int i);
int   signatureProgress(void);

/* hide and seek, see hide.c */
int   hiding(void);
int   isDisguised(void);
int   isDisguise(struct tree * t);
int   hideEaten(void);
int   hideLives(void);
void  planHide(void);
void  hideCursor(float * x, float * z);
void  keepInDistrict(float * x, float * z);
void  hideFire(void);
void  hideProbe(void);
void  setHider(int keys);
int   hideKey(int key, int down);
int   updateHide(void);
float hideDistance(void);
void  hideCenter(float * x, float * z);
void  drawHide(float still);
void  showHide(void);
char * hideResult(void);

/* the story, see story.c, and its screens, see pages.c */
#define NUMCHAPTERS 10
extern int storyStart, storyReached, storyEnds, pageLine;
int   storyOn(void);
int   startStory(void);
void  planStory(void);
int   storyChapter(void);
int   storyWaits(void);
int   storyChooses(void);
void  storyLoss(void);
int   storySiege(void);
void  storyAnswer(int which);
void  updateStory(void);
char * chapterLine(void);
char * storyResult(void);
char * storyMenu(void);
void  showStoryPage(void);
float wrapText(float x, float y, const char * text, int length);
int   pageWaits(void);
void  takePage(int which);
void  pageArrow(void);
int   pageKey(int key);
void  clickPage(float y);
void  showPage(void);
void  winMode(void);
int   chiefBeaten(void);

/* the general in person, see chief.c */
void  forgetChief(int away);
void  resetChief(void);
int   chiefAway(void);
void  callChief(void);
void  updateChief(void);
void  startChief(struct tank * t);
void  chiefFires(struct tank * t, struct monsterInfo * m);
void  chiefLost(void);
void  drawChief(struct tank * t, int counter, int c);

/* the vehicles which work together, see squad.c */
void  resetSquad(void);
void  startSquad(struct tank * t);
int   squadKind(int type);
int   guardSaves(struct tank * t);
void  updateSquad(void);
int   inTheLight(void);
float lightAccuracy(void);
void  drawSquad(struct tank * t, int counter, int wreck);
void  drawSquads(void);

/* mines, nets and pits, see traps.c */
void  placeTraps(int city);
void  putTrap(int which, float x, float z);
int   trapsLeft(void);
int   inPit(void);
float pitDepth(float now);
void  updateTraps(void);
void  drawTraps(void);
void  catchInNet(void);

/* the giant of the army, see robot.c */
void  placeRobot(int city);
void  siteFalls(struct tree * t);
float robotWork(void);
int   sitePlace(float * x, float * z);
void  addWork(int percent);
void  updateRobot(void);
void  startRobot(struct tank * t);
void  robotFires(struct tank * t, struct monsterInfo * m);
void  robotLost(void);
void  drawRobot(struct tank * t, int c);
void  drawSite(int counter);
void  generalSays(int text);

/* the commentator, see radio.c */
void  sayRadio(const char * text, int who);
int   radioCount(void);
void  resetRadio(void);
void  updateRadio(void);
void  showRadio(void);

/* the photo mode, see photo.c */
extern int photoMode;
int   photoHour(void);
int   photoFilter(void);
void  startPhoto(void);
void  endPhoto(void);
void  photoKey(int key);
void  applyFilter(void);
void  showPhoto(void);
int   freezeReplay(int on);		/* replay.c */
void  aimPhoto(void);
void  releaseCamera(void);

/* the replay in a file, see replay.c and film.c */
extern int showFilms, showSaves, showAlbum;
void  continueAgain(void);	    /* savegame.c */
void  savesKey(int key);
void  savesArrow(int key);
void  clickSaves(float x, float y);
void  showSaveScreen(void);
int   filmAlone(void);
int   filmMonster(void);
void  writeFilm(FILE * f);
int   readFilm(FILE * f);
void  openFilms(void);
void  exportFilm(void);
void  toggleVideo(void);
void  filmEnds(int whole);
void  filmKey(int key);
void  filmArrow(int key);
void  clickFilms(float x, float y);
char * filmText(void);
int   filming(void);
void  showFilmScreen(void);
void  recordVideo(int on);		/* web.c */

/* the vibrations, see feel.c */
extern int vibration;
int   shocksFelt(void);
void  feelShock(float strength, int time);
void  updateFeel(void);

/* the scenery as a weapon, see melee.c */
void  rememberDestroyed(int number);	/* world.c */
int   clubLeft(void);
int   tanksRolling(void);
void  bigBlast(float x, float z);		/* city.c */

/* the fires which spread, see blaze.c */
#define MAXBLAZES   10
void  planBlazes(int city);
int   blazeCount(void);
int   firemenHere(void);
void  startBlaze(float x, float z, int mine);
void  catchFire(struct tree * t, struct monsterInfo * m);
void  updateBlazes(void);
void  drawBlazes(float now);
void  lightBlazes(void);
int   blazePlace(int i, float * x, float * z);
int   windNow(float * x, float * z);
int   hurtAt(float x, float z, float size);	/* traffic.c */

/* the electricity, see power.c */
#define POWERSHAPE	    51
int   isPowerPlant(struct tree * t);
int   hasPower(float x, float z);
void  placePlants(int city);
void  plantFalls(struct tree * t);
int   darkDistricts(void);
void  drawPlant(int counter);
void  resetCranes(void);
int   craneCount(void);
void  rememberRuin(struct tree * t);
void  craneFalls(struct tree * t);
void  updateCranes(void);
void  drawCrane(float x, float z, int counter);

void  findVolcano(int city);
int   volcanoHere(void);
int   erupting(void);
void  startEruption(void);
void  updateVolcano(void);
void  drawVolcanoFire(float still);
void  lightVolcano(void);
void  shakeGround(float x, float z, float strength);

/* the cows, see herd.c */
void  placeHerds(int city);
void  updateHerds(void);
int   countCows(void);
float nearestCow(int * which);
void  takeCow(int which);
void  drawCow(int spots);
void  drawHerds(float still);
void  eatHeld(void);
int   eating(void);

/* the cry of the player's monster, see roar.c */
void  resetRoar(void);
void  startRoar(void);
void  updateRoar(void);
int   roarRest(void);
int   frightened(void);
void  drawRoar(float still);

/* the last strength of the player's monster, see rage.c */
void  resetRage(void);
void  updateRage(void);
int   rageTime(void);
float rageSpeed(void);
float rageWound(struct monsterInfo * m);
int   rageForce(struct monsterInfo * m);
void  drawRage(float still);

/* the beams which meet, see clash.c */
void  resetClash(void);
void  updateClash(void);
int   clashing(void);
float clashBalance(void);
void  clashPush(int who);
void  provoke(struct monsterInfo * m);
void  retaliate(struct targetInfo * t);
int   turnTowards(struct monsterInfo * m, float x, float z);
float beamOf(struct monsterInfo * m);
void  drawClash(void);
void  showClash(void);
void  scrollWorld(float x, float z);

/* the mouse and the gamepad, see input.c */
extern int mouse, menuMonster;
void startInput(void);
void applyMouse(void);
void mouseMoved(int x, int y);
void mouseButton(int button, int state, int x, int y);
void padMoved(unsigned int buttons, int x, int y, int z);
void menuArrow(int key);
void menuEnter(void);
int  chosenMonster(void);
void menuShows(int monster);
void showMonsters(void);
void showName(float x, float y, int monster, int chosen);	/* text.c */
void showPreview(int monster);	/* sheet.c */

/* two players, see duo.c */
enum duo { ONEPLAYER, COOPERATION, DUEL, ALLY, NUMDUOS, VERSUS = NUMDUOS };  /* the last one only in the arena */
extern int players, duoGame, winner;
void changePlayers(void);
int  secondChooses(void);
void forgetChoice(void);
void chooseMonster(int monster);
struct targetInfo * secondPlayer(void);
int  friends(struct monsterInfo * a, struct monsterInfo * b);
void startDuo(void);
void placeSecond(void);
void driveSecond(struct monsterInfo * m);
void lendEnergy(struct monsterInfo * poor, struct monsterInfo * rich);
void updateDuo(void);
void endOfDuo(void);
int  secondScore(void);
int  duoHelp(void);
int  twoHumans(void);
float allyWound(struct monsterInfo * m);
void driveAlly(struct targetInfo * t);
int  duoKey(int key, int down);
void duoPad(int bits);
float duoDistance(void);
void centerDuo(void);
void drawMarks(void);
void showDuoHelp(int detail);

/* advice for the first games, see tutorial.c; same order as the hint_ texts */
enum hint { HINTMOVE, HINTTURN, HINTFIRE, HINTBUILDINGS, HINTVEHICLES, HINTENERGY,
	    HINTSTRIKE, HINTGRAB, HINTITEMS, HINTPOWER, NUMHINTS };
extern int tutorial;
void startTutorial(void);
void updateTutorial(void);
int  currentHint(void);
void showHint(int hint, int detail);

/* the saved campaign, see savegame.c */
void loadSave(void);
void saveGame(void);
void leaveSave(void);
void forgetSave(void);
int  canContinue(void);
char * savedCity(void);
int  savedScore(void);
void continueGame(void);

/* the web of Arachna, see powers.c */
void updateGlue(void);
void drawWeb(float still);

/* the inhabitants who leave the city, see evacuate.c */
void resetEvacuation(int city);
void updateEvacuation(void);
void drawEvacuation(float still);
int  evacuating(float * x, float * z);
int  evacueePlace(int n, float * x, float * z);
int  peopleSaved(void);
int  busesStopped(void);
void calmAlert(float loss);	    /* alert.c */
int  roadGoes(float x, float z, int dirx, int dirz);	    /* traffic.c */

/* cars, passers-by and trains, see traffic.c */
void startTraffic(int city);
void updateTraffic(void);
int  trafficCount(int kind, float * x, float * z);
void drawTraffic(float still);
void lightTraffic(float still);
void leaveBuilding(float x, float z);
void drawTrainPart(int part, int civil);
void groundLight(float x, float z, float radius, float r, float g, float b);
void halo(float x, float y, float z, float radius, float r, float g, float b);

/* attacks of the body, see melee.c */
void  forgetMelee(void);
void  startStrike(int who);
void  updateMelee(void);
float strikeAngle(int who, float still);
void  drawStrike(int who, float x, float z, int heading, float still);
void  forgetThrow(void);
int   holding(void);
void  grabOrThrow(void);
void  updateThrow(void);
void  drawThrow(float still);
void  drawVehicle(int type);
void  forgetTank(struct tank * t);

/* secondary objectives, see objectives.c */
enum medal { NOMEDAL, BRONZE, SILVER, GOLD };

#define MAXMEDALS 99

void startObjectives(int buildings);
void updateObjectives(void);
int  timeLeft(void);
int  stillUnhurt(void);
void winMedal(void);
int  medalPoints(void);

/* energy lost by a monster for a hit of the army or of a debris, see update.c */
float woundOf(struct monsterInfo * m, float energy);
float strongWound(struct monsterInfo * m);

/* effects of the weather on the game, see climate.c; same order as skies[] */
/* the hour changes in the clear cities, see climate.c */
extern int dayTime;
int   nextSky(float * part);
void  setSky(int which);
void  resetDay(void);

enum sky { SKYDAY, SKYSUNSET, SKYNIGHT, SKYRAIN, SKYSNOW, SKYASH, SKYSAND, SKYSEA, NUMSKIES };

void  resetClimate(void);
void  updateClimate(void);
float climateSpeed(int type);
float sightRange(struct tank * t, struct monsterInfo * m);
int   tooFar(struct tank * t, struct monsterInfo * m);
float rainOnFire(struct monsterInfo * owner);

/* the giant worm, see worm.c */
int   goesThrough(struct monsterInfo * m);
int   isBuried(struct monsterInfo * m);
int   isHidden(struct monsterInfo * m);
void  updateWorms(void);
float digDepth(struct monsterInfo * m, float now);
void  updateAcid(float x, float z, int horz, int vert, int counter, struct monsterInfo * m);
void  drawVermis(struct monsterInfo m, int counter, int detail);
void  drawMound(float x, float z, struct monsterInfo * m, float now);

/* second special attack, see second.c */
char * keyName(int action);
void  resetSecond(void);
int   secondReady(void);
int   secondTime(void);
void  startSecond(void);
void  updateSecond(void);
void  drawSecond(float now);
int   inMist(struct monsterInfo * m);
int   spendPower(void);
void  giveEffect(int item, int time);

/* craters and bridges, see terrain.c */
#define BRIDGESHAPE	    39

void  forgetCraters(void);
void  addCrater(float x, float z, float radius);
int   craterCount(void);
int   roadsLeft(void);
float terrainSpeed(struct tank * t);
int   isBridge(struct tree * t);
void  bridgeFalls(float x, float z);
void  updateTerrain(void);
void  drawCraters(void);
void  drawBridge(void);

/* lakes, diving and patrol boats, see swim.c */
void  resetSwim(void);
void  updateSwim(void);
int   canSwim(struct monsterInfo * m);
int   isDiving(struct monsterInfo * m);
int   breathLeft(void);
float swimSpeed(void);
float swimDepth(struct monsterInfo * m, int isTarget, float x, float z, float now);
void  moveBoat(struct tank * b);
void  drawSwim(float now);
void  drawBoat(struct tank * b);

/* the military base of the city, see base.c */
#define BASESHAPE	    38

void  placeBase(void);
void  updateBase(void);
void  baseFalls(struct tree * t);
int   basePlace(float * x, float * z);
int   inRespite(void);
float baseArrival(void);
void  leaveBase(struct tank * t);
void  drawBase(int counter, int detail);
float railwayPlace(void);
int   shownWounds(struct tree * t);

/* the army adapts itself to the player, see army.c */
void  resetArmy(void);
void  updateArmy(void);
void  noteLoss(int type);
void  noteStrike(void);
int   chooseVehicle(int age);
float vehicleInterest(int type);
void  announce(const char * text);
const char * currentNews(void);

/* the alert of the army, see alert.c */
#define MAXALERT 5

void  resetAlert(void);
int   alertLevel(void);
void  raiseAlert(int building);
void  updateAlert(void);
float alertArrival(void);
int   armyAge(void);

/* what they change in the look of the monster, see growth.c */
int  hasUpgrades(struct monsterInfo * m, int isTarget);
void growMonster(void);
void drawGrowth(struct monsterInfo m, int counter);

/* improvements of the player's monster, see evolution.c */
enum upgrade { UPENERGY, UPSPEED, UPRANGE, UPGAUGE, NUMUPGRADES };

#define MAXUPGRADE	3
#define UPGRADEENERGY	25

void  resetUpgrades(int choices);
void  earnUpgrade(void);
void  moveUpgrade(int change);
void  chooseUpgrade(int which);
float maxEnergy(void);
float upgradeSpeed(void);
float upgradeRange(void);
float upgradeGauge(void);
float beamLength(int vert, struct monsterInfo * m);
void forgetBlasts(void);
void hitTank(struct tank * t, int damage, struct monsterInfo * m);
int  weaponForce(struct monsterInfo * m);


enum item { ITEMENERGIZER, ITEMSPEED, ITEMSHIELD, NUMITEMS };

void  addItem(float x, float z, int type);
void  dropItem(float x, float z);
int   getItem(int, float *, float *, int *, int *);
int   itemEffect(int type);
float speedFactor(void);
float shieldEnergy(float energy);
int  comboFactor(void);
int  comboPoints(int points);
void resetPowers(void);
void updatePowers(void);

/****************************************************
 * effects.c
 * what is only drawn to help or please the player
 ****************************************************/

void aimMiniMap(void);
void showMiniMap(void);
void smokeBuilding(float x, float z, float height);
void smokeTank(float x, float y, float z, int big);
void shakeCamera(float blend);
void forgetEffects(void);
int  isNight(void);
void darkenWorld(void);
void drawLights(float scrollX, float scrollZ);
void leanBuilding(struct tree * t);
void smokeWound(float x, float z, int number);
void updateEffects(void);
void drawSmoke(float scrollX, float scrollZ, float blend);

#define SKYFILE "data/battalion.skies"

int  currentSky(void);
void loadSky(int level);
void paintSky(void);
int  groundIsWhite(void);
void drawWeather(float blend);

/*******************************
 * net.c
 * holds the network primitives
 *******************************/

#ifdef NETPLAY
void turnBeamOnSinceLast(void);
void setUnconnected(void);
void setPortNumber(int);
void setHostAddr(char *);

void addNewNetworkTank(char *, struct tank *, void *, int);
void updateNetworkTank(char *, struct tank *);
void tellAboutAllTanks(struct sockaddr_in *, int, struct tank *);

void updateClientMonster(char *, void *);


int setUpClient(void);
int setUpNetwork(void);
void updateNetworkBuildings(char *, struct tree *);
void updateNetworkMonsters(char *, long, void *);
int sendMessage(char *, struct sockaddr_in *, int);
void processClient(time_t, int, int, struct tree *, struct tank *,
    void * arena, int sizeTank, struct monsterInfo, int, int *);
void tellAboutAllDeadBuildings(struct sockaddr_in *, int, int, int *);
void processNetwork(time_t, int, int, struct tree *, struct tank *,
    void *, struct monsterInfo, int, int, int *, int *);
void addNetworkTarget(long, int, float, float, float, float, float,
    int, void *);
#endif
/*******************************
 * gprim.c
 * holds the graphics primitives
 *******************************/

void drawCylinder(float *, float *, float, int,  int, int);
void drawClosedCylinder(float *, float *,  int, int);

void drawCone(float *, float *, float, int,  int);
void drawClosedCone(float *, float *,  int);

void maker(float tail2[8][3], float,  float,  float,
		float,  float,  float, 
		float c[4],  float,  float,  float,  float);

void makerVapour(float, float, float, float, float, float);

void makerP(float tail2[8][3], float c[4], float,  float,  float,
		float,  float,  float);

void makerFire(float c[4], float, float, float, float, float, float);

void makeitd(int,  float *,  float,  float,  float,
		float,  float,  float);

void makeitPyr(int,  float *,  float,  float,  float,
		float,  float,  float);

void makercube(float x,  float y,  float z,
		float u,  float v,  float w, 
		float c[4]);

void makerbluecube(float x,  float y,  float z,
		float u,  float v,  float w, 
		float c[4]);

void makercubenobacknotop(float x,  float y,  float z,
		float u,  float v,  float w, 
		float c[4]);

void makerlogo(float x,  float y,  float z,
		float u,  float v,  float w, int, int, int);
		
void makercubeTopBack(float x,  float y,  float z,
		float u,  float v,  float w, 
		float c[4]);

void makercubenobtm(float x,  float y,  float z,
		float u,  float v,  float w, 
		float c[4]);

void makercubenobtmnotop(float x,  float y,  float z,
		float u,  float v,  float w, 
		float c[4]);

void makercubenobtmnotopTEX(float x,  float y,  float z,
		float u,  float v,  float w, 
		float c[4]);

void makerrotcubexy(float u,  float v,  float w, 
		float theta, float c[4]);
		
void makerrotcubexyflat(float u,  float v,  float w, 
		float theta, float c[4]);


/*****************************************
 * objects.c
 * holds the objects for the graphics routines
 *****************************************/

GLuint makeMonsterLookat(void);
GLuint makeOverviewLookat(void);

GLuint makeshell2(void);
GLuint makeHeroShell(void);
GLuint makeWaterShell(void);

GLuint makeTankShadow(void);
GLuint makeFighterShadow(void);
GLuint makePlaneShadow(void);

GLuint makeTank(void);
GLuint makeSlagTank(void);
GLuint makeLauncherTank(void);
GLuint makeSlagLauncherTank(void);
GLuint makeMaserTank(void);
GLuint makeSlagMaserTank(void);

GLuint makeHelo(void);
GLuint makeSlagHelo(void);
GLuint makeBigRotor(void);
GLuint makeSmallRotor(void);
GLuint makePropeller(void);
GLuint makeAirplaneBody(void);
GLuint makeFighterBody(void);

GLuint makeLeg(void);
GLuint makeHead(void);
GLuint makeTail(void);
GLuint makeSimpleHead(void);
GLuint makeSimpleTail(void);
GLuint makeBody(void);
GLuint makeArm(int side);

GLuint makeFlutterHead(void);
GLuint makeFlutterShadow(void);
GLuint makeFlutterXMas(void);
GLuint makeFlutterBody(void);
GLuint makeFlutterWing1(void);
GLuint makeFlutterWing2(void);

GLuint makeTechsBody(void);
GLuint makeTechsHead(void);
GLuint makeTechsSimpleBody(void);
GLuint makeTechsSimpleHead(void);
GLuint makeTechsShadow(void);

GLuint makeMekagonHead(void);
GLuint makeMekagonBody(void);
GLuint makeMekagonFlyLeg(void);
GLuint makeMekagonLeg(void);
GLuint makeMekagonArm(int side);
GLuint makeMekagonTail(void);
GLuint makeSpiderBody(void);
GLuint makeSpiderHead(void);
GLuint makeSpiderLeg(void);

GLuint makePowerTower(void);
GLuint makeGenericWindows(void);
GLuint makebuilding1(int, int);
GLuint makebuilding2(int);
GLuint makebuilding5(int);
GLuint makebuilding7(void);
GLuint makebuilding9(int);
GLuint makebuilding10(void);
GLuint makebuilding12(int);
GLuint makebuilding14(void);
GLuint makebuilding19(int);
GLuint makebuilding20(int);
GLuint makebuilding21(int);
GLuint makebuilding31(void);
GLuint makebuilding32(void);
GLuint makeStrip1(int);
GLuint makeStrip2(int);
GLuint makeStrip3(int);

GLuint makeTitles(int);

GLuint makeLowDPlane(void);
GLuint makeHighDPlane(void);
GLuint makeBigPlane(void);
GLuint makePlaneDots(int);

GLuint makeRoundTreeShadow(void);

/*****************************************
 * text.c
 * holds the textual overlay routines
 *****************************************/

void initFonts(void);
void showText(struct targetInfo *, float,  int,  long, int, int, int);
void showText2(long, int, int, int, int, int, int, int, int, int);
void showText3(int);
void showText4(void);
void showControlsScreen(int, int, int);
void showUpgrades(int);
void showSettingsScreen(int, int);
void showWave(int, int, int);
void showGhostLead(void);
void showModeTitle(void);
void showEffects(void);
void showBossMessage(int, int);
void showMessage(char *, char *, int);
void showCityDestroyed(char *, int, int);

void doOptions(struct monsterInfo, long, int, int, float, int);
void doSummary(int,  int, long, int,
		int, int, int,
		int, int, int, int, int, int, int,int, int, int);

void showScores(int, struct score*, struct score*, struct score*, struct score*, struct score*, struct monsterInfo, int,float, int);

/*****************************************
 * graphics.c
 * holds the higher level graphics routines
 *****************************************/

void doTexStuff(char *, char *, int, int, GLuint *, int, int);

void makeObjects(char *);

void drawShadow (float, float, float, float);

void makeCHH(int);
void drawHelo(float, int);
void drawAirplane(int);
void drawFighter(void);

void drawMonster(struct monsterInfo, int, int, int);
void drawSimpleMonster(struct monsterInfo, int, int, int);

void drawVapour(struct monsterInfo, int, int);

void drawFlutter(struct monsterInfo, int, int, float, int, int);
void drawTechs(struct monsterInfo, int);
void drawMekagon(struct monsterInfo, int, int);
void drawArachna(struct monsterInfo, int);
void drawSimpleTechs(struct monsterInfo, int);
void drawHeroDude(int, int,  int, int, int);
void drawHeroDude2(int, int,  int, int, int);
void drawMechaMonster(int, int, int);

void wzminus(float,  float,  float,  float,  float);
void wzplus(float,  float,  float,  float,  float);
void wxplus(float,  float,  float,  float,  float);
void wxminus(float,  float,  float,  float,  float);


void makeBooms(void);

void drawBuilding0(float *, int);
void drawBuilding6(int, float *,  float *, int);
void drawBuilding8(float *,float *, int);
void drawBuilding11(int);
void drawBuilding15(float *,  float *, int);
void drawOffices(float *, int);
void drawBuilding25(void);
void drawBuilding26(int, int);
void drawBuilding29(int,int);
void drawBuilding33(int, int);
void drawBuilding35(int);
void drawBuilding37(float *, int, int);


void drawTower(int, int);
void drawCoolingTower(int);

void drawHills(int,int);
void drawWater(int,int);

void drawBattlefield(struct road *, float, float, int, int,int);

void drawLake0(int);
void drawLake1(int);
void drawHill0(int);
void drawHill1(int, int);
void drawHill2(int, int);
void drawHill3(int, int);

void drawtrees(struct tree *, int, int, int, int,int);

void drawSlagTanks(struct tank *, int, int);
void drawTanks(struct tank *, int, struct monsterInfo, struct targetInfo *, int, int,int);

void drawMaser(float, float, float, int, float, float, float, float, float, float, float, int, int, int);
void drawHeroWeapon(float, float, float, float, float, float *, float, float);

void drawBooms(struct boom *, int);
void drawWave(float, float, float, float, float, int);
void drawItems(float, float, int, int);
void drawShield(float height, float foot, int time, int detail);
void drawBeam(float, float, int,  int, int, int, float);

void drawRoads(struct road *,  float,  float, int, int, int);
void drawProjectiles(struct projectile *, int, struct fireType*, int, int, int);

void andysphdraw(float loc[4], int);

#endif
