/****************************************************
 * game.h
 * state of the game, defined in main.c, for the files which play it:
 * main, level, world, tanks, monsters, scores, keys and view
 ****************************************************/

#ifndef GAME_H
#define GAME_H

#ifdef WIN32
	#include <windows.h>
#else
 #include <pwd.h>
 #include <sys/types.h>
 #include <sys/stat.h>
 #include <unistd.h>
#endif

#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>

#include "battalion.h"

/* openAL headers*/
#ifdef SOUND
    #include <AL/al.h>
    #include <AL/alut.h>

    extern ALfloat listenerOri[];
#endif

#define MAXBOOMSOFAR	    800
#define MAXBOOMTHISFRAME    20
extern int buildingBoomSoFarCounter;
extern int buildingBoomSoFar[MAXBOOMSOFAR];
extern int buildingBoomThisFrameCounter;
extern int buildingBoomThisFrame[MAXBOOMTHISFRAME];
extern int currentTankNumber;
extern unsigned int last_time, now_time,time_second;
extern unsigned int last_drawing;
extern int timePaused,timeMusic,timeSound,timeDetail;
extern time_t today;
extern time_t time3d;
extern int levelStartCount;
extern int levelEndCount;
extern int buildingsToDestroy;   /* number of targets to destroy for accessing next level */
extern int currentLevel; /* current level number */
extern int maxLevels;    /* number of existing levels */
extern int startCity;    /* where the next game starts, chosen by the player */
extern int reachedCity;  /* the last city which can be chosen */
extern int victory;      /* frames since the last city was destroyed, 0 = not won */
extern int gameMode;	  /* mode chosen in the menu, see enum gamemode */
extern int survivalGame; /* survival mode of the current game */
extern int wave;	  /* waves of vehicles since the start of a survival game */
extern int waveCount;	  /* for showing the number of the wave */
#define STEPTIME	40   /* milliseconds between two steps of the simulation */

#define WAVETIME    750	   /* steps between two waves */
#define WAVEDANGER  1500   /* each wave ages the enemies by as many steps */
extern int bossState;	  /* the boss of the city: 0 = not yet, 1 = here, 2 = gone */
extern int bossBonus;	  /* points earned with the boss of this city */
extern int bossCount;	  /* for announcing the boss */
#define BOSSBONUS	1000
#define BOSSSTRENGTH(level) (100 + 25 * (level))
#define CITYENERGY  50     /* energy given back when a city is destroyed */
#define CITYBONUS(level) (500 * ((level) + 1))
#define SCOREFILE "battalion_hiscore"
#define SURVIVALFILE "battalion_survival"
#define DAILYFILE    "battalion_daily"
#define SAVEFILE     "battalion_save"
#define CITYFILE     "battalion_city"
#define STATSFILE    "battalion_stats"

#define VICTORYTIME 1500   /* frames before going back to the demo */
extern char** levelNames;
extern int frames;
extern int moreThanOne;
extern int viewW,  viewH;
extern int alone;
extern int oldview,  view;
extern int showOptions;
extern int paused;
extern int noSound;
extern int no3D;
extern int mode3D;
extern int mode;
extern int backdrop;
extern int itsChristmas;
extern int mapHeight;
extern int lod;
extern int keycontrol;
#define KEY_UP       1
#define KEY_DOWN     2
#define KEY_LEFT     4
#define KEY_RIGHT    8
#define KEY_FIRE    16
//rotation of map view
#define KEY_MAPU    32
#define KEY_MAPD    64
#define KEY_MAPR   128
#define KEY_MAPL   256
//march of monster
#define KEY_FORW   512
#define KEY_BACK  1024
extern int XMAXSCREEN, YMAXSCREEN;
extern int killtanks, killmtanks, killhelos;
extern int killCHHs, killmechags, killheros, killfighters, killplanes, killlaunchers;
extern int mainCounter;
extern int totalCounter;
extern int firingDelay;
extern int arrivalTime;
extern int showframes; /* also used to filter out repetitive sounds */
extern float accuracy;
extern int difficulty;    /* 0 = easy, 1 = normal, 2 = hard */
extern int treeID;
extern long windowOriginX, windowOriginY, windowSizeX, windowSizeY;
extern long monitorType;
extern long windowWide, windowTall, windowLeft, windowTop;
extern GLuint viewL, viewR;
extern long zmax;
extern int doBigClear;
extern float lastTankY, lastTankTheta, lastTankRad;
extern int pointerGrab;
extern struct road * roadSystem;
extern struct projectile * projectFlight;
extern struct boom * projectboom;
extern struct tank * tanklist;
extern struct tank * slaglist;
extern struct tree * treelist;
extern char dataPath[MAXPATH];
extern char fullPath[MAXPATH];
extern char scorefullPath[MAXPATH];
extern char survivalFullPath[MAXPATH], dailyFullPath[MAXPATH], saveFullPath[MAXPATH], cityFullPath[MAXPATH];
extern struct monsterInfo Googelon;
extern float offsetX; /* needed global to bank flutter */
extern struct targetInfo * targets;
extern float globalxshift, globalzshift;
extern GLfloat xrot, xsaverot, yrot, ysaverot;
extern struct tree allTreesOnPlane[MAXTREESONPLANE];
extern struct tree * allTreesOnPlanePtrs[MAXTREESONPLANE];
extern int numTreesEverywhere;
extern struct tree allTreesEverywhere[MAXTREESONPLANE];
extern struct tree * allTreesEverywherePtrs[MAXTREESONPLANE];
extern int numTreesOnPlane;
extern struct fireType fires[MAXFIRESONPLANE];
extern int flameCount;
extern struct tank * allTanks2OnPlane[MAXTANKSONPLANE];
extern struct tank allTanksOnPlane[MAXTANKSONPLANE];
extern int numTanksOnPlane;
extern int frameCount;
extern int outFrameCount;
extern time_t frameTime;
extern GLuint monsterLookat, overviewLookat;
extern float textLineWidth;
extern char playerName[16];
extern char playerHome[256];
extern int cchBuff;
extern struct score G[3];
extern struct score F[3];
extern struct score V[3];
extern struct score T[3];
extern struct score M[3];
extern struct score S[3];
extern struct score W[3];
extern struct score L[3];
extern struct score K[3];
extern struct score Y[3];
extern struct score A[3];
extern struct score morphScores[3];
extern struct score jellyScores[3];
extern struct score stoneScores[3];
extern int multipleHighScores;
extern struct projectile * tproj,  *deadproj;
extern struct boom * tboom, *deadboom;
extern void * sharedmem;
extern int sizeBoom;
extern int sizeTank;
extern int sizeProjectile;
extern int netUp;
extern int client;
extern int biggestTankNumberSent;

/* in settings.c and effects.c */
extern int miniMap;
extern int medals[], cityMedal;
extern int upgrades[], choicesLeft, upgradeLine;
extern int showSettings, settingsLine;
extern int showControls, controlsLine, controlsWaiting;

/* place of the image between two steps, in view.c */
extern float blend, scrollX, scrollZ;

void clearLists(void);
void clearRoads(void);
void clearAll(void);
void loadLevel(int level);
void addScenery(float x, float z, int type, int shape);
void loadModeScores(void);
char * cityName(void);
void processSpKey(int key, int x, int y);
void releaseSpKey(int key, int x, int y);
void releaseNormalKey(unsigned char key, int x, int y);
void setMotion(struct motion * m, float x, float y, float z);
void rememberStep(void);
void saveScoreAtExit(void);
void findScoreDirectory(char * path, size_t size);
void importOldScores(char * newPath);
void loadScores(char * path);
void recordScore(void);
int danger(void);
void updateDifficulty(void);
void addWave(void);
void doDisplay(void);
void giveCityEnergy(void);
int bossGone(void);

#endif
