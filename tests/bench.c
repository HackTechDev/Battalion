/*
 * Test bench: plays a scenario in the real game, and checks its state.
 *
 * It is linked with the game (see run.sh), whose clock, random seed and main
 * loop it replaces, so that a scenario always gives the same result and does
 * not have to be played in real time.
 *
 * The file named by BENCH_SCENARIO has one command per line, preceded by the
 * step of the simulation (40 ms) at which it is run. See tests/README.md.
 */

#include "battalion.h"
#include <time.h>
#include <GL/glut.h>
#include <GL/glx.h>
#include <ctype.h>

extern int medals[];
extern int mainCounter, mode, view, buildingsToDestroy, currentLevel, maxLevels;
extern int levelEndCount, paused, lod, difficulty, arrivalTime, victory;
extern int keycontrol, numTanksOnPlane;
extern int startCity, reachedCity, gameMode, survivalGame, wave, miniMap, language, soundVolume, musicVolume;
extern int killtanks, showOptions, showSettings;
extern int upgrades[], choicesLeft, cityMedal, firingDelay;
extern struct monsterInfo Googelon;
extern struct score G[3], S[3], W[3], L[3];
extern struct tree * treelist;
extern struct targetInfo * targets;
extern struct tank * tanklist;
extern struct projectile * projectFlight;
extern float globalxshift, globalzshift;

void loadLevel(int);
void addScenery(float, float, int, int);
void releaseNormalKey(unsigned char, int, int);
void releaseSpKey(int, int, int);
void processSpKey(int, int, int);
void __real_glutSwapBuffers(void);
void __real_glutIdleFunc(void (*)(void));
void __real_gameSrand(unsigned int);

#define STEP 40

static void (*gameIdle)(void);
static long fakeTime = 1000000;	/* milliseconds */
static int step, stepsPerImage = 4;
static int failures, checks;
static char lines[500][120];
static int lineCount, nextLine;
static char picture[100];

#include "bot.h"

/*-----------------------------------------------------------------------*/
/* what the scenarios can read or change                                 */

static double tankCount(void)
{
    struct tank * t;
    int n = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	n++;
    return(n);
}

static double rivalCount(void)
{
    struct targetInfo * t;
    int n = 0;

    for (t = targets->next; t != NULL; t = t->next)
	n++;
    return(n);
}

static double rivalEnergy(void)
{
    return(targets->next ? targets->next->monster.energyRemaining : -1);
}

/* distance of the last vehicle, and how far it sees; the flames */

static int watchedTank;	    /* chosen by the command watch */

static double lastDistance(void)
{
    return(tanklist->next ? hypot(tanklist->next->x, tanklist->next->z) : -1);
}

static double watchedDistance(void)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (t->number == watchedTank)
	    return(hypot(t->x, t->z));
    return(-1);
}

static double lastSight(void)
{
    return(tanklist->next ? sightRange(tanklist->next, &Googelon) : -1);
}

static double fireCount(void)
{
    struct projectile * p;
    int n = 0;

    for (p = projectFlight->next; p != NULL; p = p->next)
	n += (p->type == PROJFIRE);
    return(n);
}

/* has the player already wounded the last rival? */

static double rivalHit(void)
{
    return(targets->next ? targets->next->monster.hitByPlayer : -1);
}

static double moved(void)
{
    return(fabs(globalxshift) + fabs(globalzshift));
}

static double p2(int what)
{
    struct targetInfo * t = secondPlayer();

    if (t == NULL)
	return -1;
    return (what == 0) ? t->monster.energyRemaining : (what == 1) ? hypot(t->x, t->z) :
	   (what == 2) ? t->monster.headHorzRotate : t->monster.beamOn;
}

static double energy2Now(void)
{
    return p2(0);
}

static double distance2Now(void)
{
    return p2(1);
}

static double heading2Now(void)
{
    return p2(2);
}

static double beam2Now(void)
{
    return p2(3);
}

static double tankInterest(void)
{
    return vehicleInterest(TANK);
}

static double heloInterest(void)
{
    return vehicleInterest(HELO);
}

static double newsNow(void)
{
    return currentNews() != NULL;
}

static double boatsNow(void)
{
    struct tank * t;
    int n = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	n += t->boat;
    return(n);
}

static double depthNow(void)
{
    return swimDepth(&Googelon, 0, 0, 0, 1);
}

static double cratersNow(void)
{
    return craterCount();
}

static double roadsNow(void)
{
    return roadsLeft();
}

/* pieces of water of the city */

static double waterNow(void)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	n += (t->type == 2);
    return(n);
}

static double secondNow(void)
{
    return secondReady() ? secondTime() : -1;
}

static double baseNow(void)
{
    float x, z;

    return basePlace(&x, &z) ? hypot(x, z) : 0;
}

static double respiteNow(void)
{
    return inRespite();
}

static double alertNow(void)
{
    return alertLevel();
}

static double hintNow(void)
{
    return currentHint();
}

static double savedNow(void)
{
    return canContinue() ? savedScore() : -1;
}

static double stuckNow(void)
{
    struct tank * t;
    int count = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	count += (t->stuck > 0);
    return count;
}

static double carsNow(void)
{
    float x, z;

    return trafficCount(0, &x, &z);
}

static double peopleNow(void)
{
    float x, z;

    return trafficCount(1, &x, &z);
}

static double trainNow(void)
{
    float x, z;

    return trafficCount(2, &x, &z);
}

static double holdingNow(void)
{
    return holding();
}

static double timeLeftNow(void)
{
    return timeLeft();
}

static double maxEnergyNow(void)
{
    return maxEnergy();
}

static double razedNow(void)
{
    return totalStat(STATBUILDINGS);
}

static double gamesNow(void)
{
    return totalStat(STATGAMES);
}

static double moneyNow(void)
{
    return defendMoney();
}

static double defendedNow(void)
{
    return defendResult();
}

static double vehiclesNow(void)
{
    struct tank * t;
    int n = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	n++;
    return n;
}

static double brokenNow(void)
{
    struct tank * t;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (t->strength > 0)
	    return t->broken ? 100 : t->weak;
    return -1;
}

static double turretsNow(void)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	n += isDefense(t) && (t->treeshape == TURRETSHAPE);
    return n;
}

static double generatorsNow(void)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	n += isDefense(t) && (t->treeshape == GENERATORSHAPE);
    return n;
}

static double shieldedNow(void)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	n += isShielded(t);
    return n;
}

static int television;		/* nor the news */
static int easyRoads = 1;	/* the scenarios do not see the map, unless they ask for it */

static double rocksNow(void)
{
    return(rocksRolling());
}

static double perchedNow(void)
{
    return(perchedLeft());
}

static double mountainNow(void)
{
    float x, z;

    return(mountainPlace(&x, &z) + hasTunnel());
}

static double evacuatingNow(void)
{
    float x, z;

    return(evacuating(&x, &z));
}

static double escapedNow(void)
{
    return(peopleSaved());
}

static double stoppedNow(void)
{
    return(busesStopped());
}

static double holesNow(void)
{
    return(metroHoles());
}

static double troopsNow(void)
{
    return(metroTroops());
}

static double metroNow(void)
{
    return(metroRuns());
}

static double floodNow(void)
{
    return(floodFront());
}

static double damNow(void)
{
    float x, z;

    return(damThere(&x, &z));
}

static double noteNow(void)
{
    return(lastNote());
}

static double chargingNow(void)
{
    return(runningDown());
}

static double hill2Now(void)
{
    return((secondPlayer() != NULL) ? secondPlayer()->monster.hill : -1);
}

static double gripNow(void)
{
    return(gripping());
}

static double shotsNow(void)
{
    return(gunShots());
}

static double parriesNow(void)
{
    return(parriesMade());
}

static double mutationValue(void)
{
    return(mutationNow());
}

static double blowsNow(void)
{
    return(signaturesMade());
}

static double rivalDistance(void)
{
    return(targets->next ? hypot(targets->next->x, targets->next->z) : -1);
}

static double boulderNow(void)
{
    return(boulderTime());
}

static double stageNow(void)
{
    return(morphStage());
}

static double riseNow(void)
{
    return climbHeight(1);
}

static double heldNow(void)
{
    return holding();
}

static double roarNow(void)
{
    return roarRest();
}

static double dazedNow(void)
{
    struct tank * t;
    int n = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	n += (t->dazed > 0);
    return n;
}

static double cowsNow(void)
{
    return countCows();
}

static double eruptionNow(void)
{
    return erupting();
}

static double disasterNow(void)
{
    return currentDisaster();
}

static double winsNow(void)
{
    return arenaWins(0);
}

static double losesNow(void)
{
    return arenaWins(1);
}

static double missionNow(void)
{
    return currentMission();
}

static double missionDoneNow(void)
{
    return missionDone();
}

static double eggNow(void)
{
    return eggState();
}

static double babyNow(void)
{
    return babyEnergy();
}

/* what the player has more than the ghost, -99999 without any */

static double ghostGap(void)
{
    int lead;

    return(ghostLead(&lead) ? lead : -99999);
}

/* thousandths */

static double mySpeedNow(void)
{
    return(floor(1000 * Googelon.speed + 0.5));
}

static double airportNow(void) { float x, z; return(airportHere(&x, &z)); }
static double planesNow(void) { return(planesLost()); }
static double linksNow(void) { return(countLinks()); }
static double crossedNow(void) { return(roofsCrossed()); }
static double tideNow(void) { return(100 * tideLevel()); }
static double puppetsNow(void) { return(puppetCount()); }
static double stonesNow(void) { return(stoneCount()); }
static double rubbleNow(void) { return(rubbleCount()); }
static double floorsNow(void)
{
    struct tree * t;
    int most = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	if (t->floors > most)
	    most = t->floors;
    return most;
}
static double wallNow(void) { return(wallLeft()); }
static double blockedNow(void) { return(wallBlocks()); }
static double finishedNow(void) { return(bossesFinished()); }
static double fusionNow(void) { return(fusionLeft()); }
static double fusionsNow(void) { return(fusionsMade()); }
static double sizeNow(void) { return(floor(100 * monsterSize(&Googelon) + 0.5)); }

static double albumNow(void)
{
    return(albumCount());
}

static double albumCityNow(void)
{
    return(albumShown());
}

/* the size of the last picture of the key F2, in kilobytes */

static double captureSize(void)
{
    FILE * f = fopen(lastCapture(), "rb");
    long size;

    if (f == NULL)
	return(-1);
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fclose(f);
    return(size / 1024);
}

static double calmNow(void)
{
    return(wantedMood(0));
}

static double tenseNow(void)
{
    return(wantedMood(1));
}

static double topplesNow(void)
{
    return(toppleCount());
}

static double slowNow(void)
{
    return(slowLeft());
}

static double shadeNow(void)
{
    return(shadeOn() + castShadows());
}

static double filterNow(void)
{
    return(photoFilter());
}

static double metNow(void)
{
    int i, count = 0;

    for (i = 0; i < 31; i++)
	count += (metOnes >> i) & 1;
    return(count);
}

static double boltsNow(void)
{
    return(boltsOut());
}

static double strokesNow(void) { return(golfStrokes()); }
static double parNow(void) { return(golfPar()); }
static double bestGolfNow(void) { return(golfBest(0)); }
static double gatesNow(void) { return(gatesPassed(0)); }
static double gates2Now(void) { return(gatesPassed(1)); }
static double summit1Now(void) { return(summitTime(0)); }
static double summit2Now(void) { return(summitTime(1)); }
static double legsNow(void) { return(trekDone()); }
static double cameraNow(void) { return(cameraYaw()); }
static double driveNow(void) { return(driveState()); }
static double goalTime(void) { return(scenarioTime()); }
static double savesNow(void) { return(canContinue()); }
static double battleValue(void) { return(battleNow()); }
static double salvoNow(void) { return(salvoLeft()); }
static double flyingNow(void)
{
    return(isFlying(&Googelon));
}

static double armsNow(void)
{
    return(armsOut());
}

static double swimmingNow(void)
{
    return(isSwimming());
}

static double wheelsNow(void)
{
    return(wheelsRolling());
}

static double stormNow(void)
{
    return(stormForce());
}

static double fakesNow(void)
{
    return(fakeCount());
}

static double netNow(void)
{
    return(underNet());
}

static double armourNow(void)
{
    return(armouredTrain());
}

static double tacticValue(void)
{
    return(tacticNow());
}

static double radioNow(void)
{
    return(radioCount());
}

static double shocksNow(void)
{
    return(shocksFelt());
}

static double clubNow(void)
{
    return(clubLeft());
}

static double rollingNow(void)
{
    return(tanksRolling());
}

static double jointsNow(void)
{
    return(jointsMade());
}

static double power2Now(void)
{
    return(secondGauge());
}

static double blazesNow(void)
{
    return(blazeCount());
}

static double firemenNow(void)
{
    return(firemenHere());
}

static double darkNow(void)
{
    return(darkDistricts());
}

static double plantsNow(void)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	n += isPowerPlant(t);
    return(n);
}

static double land1Now(void)
{
    return(territory(0));
}

static double land2Now(void)
{
    return(territory(1));
}

static double beatenNow(void)
{
    return(bossesBeaten());
}

static double clockNow(void)
{
    return(modeClock());
}

static double bestTimeNow(void)
{
    return(bestTime(currentLevel));
}

static double hurtNow(void)
{
    return(hurtLevel(&Googelon, 0));
}

static double dodgeNow(void)
{
    return(dodgeRest());
}

static double replayNow(void)
{
    return(replaying());
}

static double replayBrokenNow(void)
{
    return(replayBroken());
}

static double canReplayNow(void)
{
    return(canReplay());
}

static double replayStepNow(void)
{
    return(replayStep());
}

static double splitNow(void)
{
    return(splitScreen());
}

static double kindsNow(void)	/* bits of the special vehicles */
{
    struct tank * t;
    int bits = 0;

    for (t = tanklist->next; t != NULL; t = t->next)
	if (t->kind)
	    bits |= 1 << t->kind;
    return(bits);
}
static double drillsNow(void) { return(drillsMade()); }
static double damageNow(void) { return(trainingDamage()); }
static double roundNow(void) { return(tourneyRound()); }
static double titlesNow(void) { return(tourneyTitles()); }
static double printsNow(void) { return(tracesLeft()); }
static double sootNow(void) { return(sootyWalls()); }
static double idleNow(void) { return(idleAct()); }
static double memoriesNow(void) { return(memoriesKept()); }
static double recallNow(void) { return(recalling()); }
static double monumentsNow(void)
{
    struct tree * t;
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	n += isMonument(t);
    return(n);
}
/* the different buildings of the city, and the different heights of all of them */
static double shapesNow(void)
{
    struct tree * t;
    char seen[256] = {0};
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && !seen[t->treeshape & 255])
	    n += seen[t->treeshape & 255] = 1;
    return(n);
}
static double heightsNow(void)
{
    struct tree * t;
    char seen[256][16] = {{0}};
    int n = 0;

    for (t = treelist->next; t != NULL; t = t->next)
	if ((t->type == 1) && !seen[t->treeshape & 255][t->floors + 4])
	    n += seen[t->treeshape & 255][t->floors + 4] = 1;
    return(n);
}
static double railwayNow(void) { return(fabs(railwayPlace()) < 100); }
static double domesNow(void) { return(domesLeft()); }
static double floodedNow(void) { return(floodLevel()); }
static double hideLivesNow(void) { return(hideLives()); }
static double hideEatenNow(void) { return(hideEaten()); }
static double pageNow(void) { return(pageWaits()); }
static double chapterNow(void) { return(storyChapter()); }
static double awayNow(void) { return(chiefAway()); }
static double lightNow(void) { return(inTheLight()); }
/* what is left to the last ordinary vehicle */
static double lastLeft(void)
{
    struct tank * t;

    for (t = tanklist->next; (t != NULL) && (t->kind || (hypot(t->x, t->z) > 3)); t = t->next)
	;
    return((t != NULL) ? t->damage : 0);
}
static double trapsNow(void) { return(trapsLeft()); }
static double pitNow(void) { return(inPit()); }
static double robotNow(void) { return(robotWork()); }

static double cranesNow(void)
{
    return(craneCount());
}

static double missileNow(void)
{
    return missileTime();
}

static double rageNow(void)
{
    return rageTime();
}

static double clashNow(void)
{
    return clashing() ? clashBalance() : -2;
}

static double skyNow(void)
{
    return(currentSky());
}

static double bossNow(void)
{
    return(bossHealth());
}

static double itemsNow(void)
{
    float x, z;
    int i, type, time, n = 0;

    for (i = 0; getItem(i, &x, &z, &type, &time); i++)
	n += (time > 0);
    return(n);
}

static double shieldNow(void)
{
    return(itemEffect(ITEMSHIELD));
}

static double speedNow(void)
{
    return(itemEffect(ITEMSPEED));
}

static double powerNow(void)
{
    return(powerGauge());
}

static double comboNow(void)
{
    return(comboFactor());
}

static const struct
    {
    const char * name;
    int * i;
    float * f;
    double (*get)(void);
    } variables[] = {
	{"mode", &mode},		{"view", &view},
	{"buildings", &buildingsToDestroy}, {"level", &currentLevel},
	{"levels", &maxLevels},		{"leveldone", &levelEndCount},
	{"paused", &paused},		{"detail", &lod},
	{"difficulty", &difficulty},	{"arrival", &arrivalTime},
	{"victory", &victory},		{"counter", &mainCounter},
	{"score", &Googelon.monsterScore}, {"dead", &Googelon.monsterIsDead},
	{"monster", &Googelon.monster},	{"beam", &Googelon.beamOn},
	{"heading", &Googelon.headHorzRotate}, {"tilt", &Googelon.headVertRotate},
	{"energy", NULL, &Googelon.energyRemaining},
	{"tanks", NULL, NULL, tankCount}, {"rivals", NULL, NULL, rivalCount},
	{"rivalenergy", NULL, NULL, rivalEnergy},
	{"rivalhit", NULL, NULL, rivalHit},
	{"moved", NULL, NULL, moved},
#include "bench_extra.h"
	{NULL}};

static int find(const char * name)
{
    int i;

    for (i = 0; variables[i].name != NULL; i++)
	if (strcmp(name, variables[i].name) == 0)
	    return(i);

    printf("FAIL unknown variable %s\n", name);
    failures++;
    return(-1);
}

static double value(int i)
{
    if (variables[i].i != NULL)
	return(*variables[i].i);
    if (variables[i].f != NULL)
	return(*variables[i].f);
    return(variables[i].get());
}

/*-----------------------------------------------------------------------*/

static void check(const char * name, const char * op, double expected)
{
    int i = find(name), ok = 0;
    double v;

    if (i < 0)
	return;

    v = value(i);
    if (!strcmp(op, "="))	ok = fabs(v - expected) < 0.01;
    else if (!strcmp(op, "!="))	ok = fabs(v - expected) >= 0.01;
    else if (!strcmp(op, "<"))	ok = v < expected;
    else if (!strcmp(op, ">"))	ok = v > expected;

    checks++;
    if (!ok)
	{
	failures++;
	printf("FAIL step %d: %s %s %g, but it is %g\n", step, name, op, expected, v);
	}
}

/* save the image which is about to be shown */

static void savePicture(void)
{
    char path[300];
    unsigned char * pixels;
    int size[4], y;
    FILE * f;

    glGetIntegerv(GL_VIEWPORT, size);
    pixels = malloc(size[2] * size[3] * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, size[2], size[3], GL_RGB, GL_UNSIGNED_BYTE, pixels);

    snprintf(path, sizeof(path), "%s.ppm", picture);
    f = fopen(path, "wb");
    if (f != NULL)
	{
	fprintf(f, "P6 %d %d 255\n", size[2], size[3]);
	for (y = size[3] - 1; y >= 0; y--)
	    fwrite(pixels + y * size[2] * 3, 3, size[2], f);
	fclose(f);
	}
    free(pixels);
    picture[0] = '\0';
}

static int keyCode(const char * s)
{
    if (strcmp(s, "space") == 0)
	return(' ');
    if (strcmp(s, "enter") == 0)
	return(13);
    if (strcmp(s, "escape") == 0)
	return(27);
    if (strcmp(s, "tab") == 0)
	return('\t');
    if (strcmp(s, "backspace") == 0)
	return(8);
    return((unsigned char) s[0]);
}

static int arrowCode(const char * s)
{
    return(!strcmp(s, "left") ? GLUT_KEY_LEFT : !strcmp(s, "right") ? GLUT_KEY_RIGHT :
	   !strcmp(s, "pageup") ? GLUT_KEY_PAGE_UP : !strcmp(s, "pagedown") ? GLUT_KEY_PAGE_DOWN : !strcmp(s, "home") ? GLUT_KEY_HOME :
	   !strcmp(s, "end") ? GLUT_KEY_END : !strcmp(s, "insert") ? GLUT_KEY_INSERT : !strcmp(s, "f2") ? GLUT_KEY_F2 : !strcmp(s, "f3") ? GLUT_KEY_F3 : !strcmp(s, "up") ? GLUT_KEY_UP : !strcmp(s, "down") ? GLUT_KEY_DOWN : 0);
}

static void finish(void)
{
    reportBot(step);
    printf("%s %d checks, %d failures, %d steps\n", failures ? "FAILED" : "PASSED",
	   checks, failures, step);
    fflush(stdout);
    exit(failures ? 1 : 0);
}

static void run(char * line)
{
    char cmd[40] = "", a[40] = "", b[40] = "", c[40] = "";
    struct tree * t;
    struct tank * tank;
    int i, at;

    sscanf(line, "%d %39s %39s %39s %39s", &at, cmd, a, b, c);

    if (!strcmp(cmd, "check"))
	check(a, b, atof(c));
    else if (!strcmp(cmd, "set"))
	{
	i = find(a);
	if (i >= 0 && variables[i].i != NULL)
	    *variables[i].i = atoi(b);
	else if (i >= 0 && variables[i].f != NULL)
	    *variables[i].f = atof(b);
	}
    else if (!strcmp(cmd, "press"))
	arrowCode(a) ? processSpKey(arrowCode(a), 0, 0) : processNormalKey(keyCode(a), 0, 0);
    else if (!strcmp(cmd, "release"))
	arrowCode(a) ? releaseSpKey(arrowCode(a), 0, 0) : releaseNormalKey(keyCode(a), 0, 0);
    else if (!strcmp(cmd, "city"))
	{
	currentLevel = atoi(a);
	loadLevel(currentLevel);
	}
    else if (!strcmp(cmd, "raze"))
	{
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type == 1) && (t->treeshape != BASESHAPE) && !isDefense(t) && !isBridge(t))
		t->intact = 0;
	}
    else if (!strcmp(cmd, "build"))	/* build <shape> <x> <z>: a building near the player */
	{
	t = (struct tree *) calloc(1, sizeof(struct tree));
	t->type = 1;
	t->treeshape = atoi(a);
	t->x = atof(b);
	t->z = atof(c);
	t->y = PLANEY;
	t->height = buildingHeight(t->type, t->treeshape);
	t->intact = 1;
	t->death2 = -1;
	t->next = treelist->next;
	treelist->next = t;
	buildingsToDestroy += 1;
	}
    else if (!strcmp(cmd, "army"))	/* army <type> <x> <z>: a vehicle which attacks */
	addNewTank(targets, atof(b), atof(c), atoi(a), tanklist, treelist, mainCounter, firingDelay, &Googelon);
    else if (!strcmp(cmd, "bringbus"))	/* bringbus <x> <z>: one of those which leave the city */
	{
	float x, z;

	if (evacuating(&x, &z))
	    scrollWorld(x - atof(a), z - atof(b));
	}
    else if (!strcmp(cmd, "heat"))	/* heat <n>: as many buildings destroyed, for the army */
	{
	int n = atoi(a);

	while (n-- > 0)
	    raiseAlert(1);
	}
    else if (!strcmp(cmd, "bringmetro") || !strcmp(cmd, "bringstation"))	/* <x> <z>: the middle of the line, or a station */
	{
	float x, z;

	if (!strcmp(cmd, "bringmetro") ? metroThere(&x, &z) : (metroStation(0, &x, &z) || metroStation(1, &x, &z)))
	    scrollWorld(x - atof(a), z - atof(b));
	}
    else if (!strcmp(cmd, "togate"))	/* togate <d>: at this distance of the next gate */
	{
	float x, z;

	if (nextGate(0, &x, &z))
	    scrollWorld(x, z - atof(a));
	}
    else if (!strcmp(cmd, "togate2"))	/* the second player, on its next gate */
	{
	float x, z;

	if (secondPlayer() && nextGate(1, &x, &z))
	    {
	    secondPlayer()->x = x;
	    secondPlayer()->z = z;
	    }
	}
    else if (!strcmp(cmd, "bringsummit"))	/* bringsummit <x> <z> */
	{
	float x, z;

	if (summitPlace(&x, &z))
	    scrollWorld(x - atof(a), z - atof(b));
	}
    else if (!strcmp(cmd, "bringdam"))	/* bringdam <x> <z>: the middle of the dam */
	{
	float x, z;

	if (damThere(&x, &z))
	    scrollWorld(x - atof(a), z - atof(b));
	}
    else if (!strcmp(cmd, "watch"))	/* watch: the last vehicle, for watcheddistance */
	watchedTank = tanklist->next ? tanklist->next->number : -1;
    else if (!strcmp(cmd, "trap"))	/* trap <1 mine | 2 net | 3 pit> <x> <z> */
	putTrap(atoi(a), atof(b), atof(c));
    else if (!strcmp(cmd, "notanks"))	/* notanks: the vehicles go away */
	{
	struct tank * v;

	while ((v = tanklist->next) != NULL)
	    {
	    tanklist->next = v->next;
	    free(v);
	    }
	quickTanks();
	}
    else if (!strcmp(cmd, "wound"))	/* wound <n>: the ordinary vehicles which are near */
	{
	struct tank * v;

	for (v = tanklist->next; v != NULL; v = v->next)
	    if (!v->kind && (hypot(v->x, v->z) < 3))
		v->damage -= atoi(a);
	}
    else if (!strcmp(cmd, "still"))	/* still: the last vehicle does not move */
	{
	if (tanklist->next != NULL)
	    tanklist->next->speed = 0;
	}
    else if (!strcmp(cmd, "chief"))	/* chief: the general comes */
	callChief();
    else if (!strcmp(cmd, "strikekind"))	/* strikekind <kind> <n>: hurts these special vehicles */
	{
	struct tank * v;

	for (v = tanklist->next; v != NULL; v = v->next)
	    if (v->kind == atoi(a))
		hitTank(v, atoi(b), &Googelon);
	}
    else if (!strcmp(cmd, "work"))	/* work <percent>: more of the robot of the army */
	addWork(atoi(a));
    else if (!strcmp(cmd, "bringsite"))	/* bringsite <x> <z>: its yard */
	{
	float x, z;

	if (sitePlace(&x, &z))
	    scrollWorld(x - atof(a), z - atof(b));
	}
    else if (!strcmp(cmd, "bringmonument"))	/* bringmonument <x> <z> */
	{
	for (t = treelist->next; t != NULL; t = t->next)
	    if (isMonument(t))
		{
		scrollWorld(t->x - atof(a), t->z - atof(b));
		break;
		}
	}
    else if (!strcmp(cmd, "medal"))	/* medal <city> <n>: the one already won there */
	medals[atoi(a)] = atoi(b);
    else if (!strcmp(cmd, "bringmountain"))	/* bringmountain <x> <z>: its middle */
	{
	float x, z;

	if (mountainPlace(&x, &z))
	    scrollWorld(x - atof(a), z - atof(b));
	}
    else if (!strcmp(cmd, "bringperched"))	/* bringperched <x> <z>: the first vehicle posted on a hill */
	{
	struct tank * v;

	for (v = tanklist->next; v != NULL; v = v->next)
	    if (v->perched)
		{
		scrollWorld(v->x - atof(a), v->z - atof(b));
		break;
		}
	}
    else if (!strcmp(cmd, "tank"))	/* tank <type> <x> <z>: a vehicle which does not move */
	{
	addNewTank(targets, atof(b), atof(c), atoi(a), tanklist, treelist, mainCounter, firingDelay, &Googelon);
	if (tanklist->next != NULL)
	    {
	    tanklist->next->x = atof(b);
	    tanklist->next->z = atof(c);
	    tanklist->next->speed = 0;
	    tanklist->next->range = 0;
	    }
	}
    else if (!strcmp(cmd, "special"))	/* special <kind> <x> <z>: see enum special */
	{
	addNewTank(targets, atof(b), atof(c), typeOfSpecial(atoi(a)), tanklist, treelist, mainCounter, firingDelay, &Googelon);
	if (tanklist->next != NULL)
	    makeSpecial(tanklist->next, atoi(a));
	}
    else if (!strcmp(cmd, "cross"))	/* cross: the button of the window which closes it */
	{
	Display * d = glXGetCurrentDisplay();
	XEvent e;

	memset(&e, 0, sizeof(e));
	e.xclient.type = ClientMessage;
	e.xclient.window = glXGetCurrentDrawable();
	e.xclient.message_type = XInternAtom(d, "WM_PROTOCOLS", False);
	e.xclient.format = 32;
	e.xclient.data.l[0] = XInternAtom(d, "WM_DELETE_WINDOW", False);
	XSendEvent(d, e.xclient.window, False, NoEventMask, &e);
	XFlush(d);
	}
    else if (!strcmp(cmd, "boat"))	/* boat <x> <z>: a patrol boat which stays there */
	{
	addNewTank(targets, atof(a), atof(b), LAUNCHER, tanklist, treelist, mainCounter, firingDelay, &Googelon);
	if (tanklist->next != NULL)
	    {
	    tanklist->next->boat = 1;
	    tanklist->next->goalx = atof(a) - globalxshift;
	    tanklist->next->goalz = atof(b) - globalzshift;
	    }
	}
    else if (!strcmp(cmd, "sendtrain"))	/* sendtrain: an armoured one */
	sendTrain();
    else if (!strcmp(cmd, "bomb"))	/* bomb <0 car | 1 passer-by | 2 train | 3 cow | 4 false tank> */
	{
	float x = 99, z = 99;

	if (atoi(a) == 4)	/* a false tank */
	    fakePlace(0, &x, &z);
	else
	    trafficCount(atoi(a), &x, &z);
	if (x < 99)
	    addBoom(x, PLANEY + 0.1, z, NULL);
	else
	    printf("FAIL step %d: nothing to bomb\n", step), failures++;
	}
    else if (!strcmp(cmd, "second"))	/* second <energy>: that of the second player */
	{
	if (secondPlayer() != NULL)
	    secondPlayer()->monster.energyRemaining = atof(a);
	}
    else if (!strcmp(cmd, "tree"))	/* tree <x> <z> */
	{
	t = (struct tree *) calloc(1, sizeof(struct tree));
	t->x = atof(a);
	t->z = atof(b);
	t->y = PLANEY;
	t->height = buildingHeight(0, 0);
	t->intact = 1;
	t->next = treelist->next;
	treelist->next = t;
	}
    else if (!strcmp(cmd, "hit"))	/* hit <shape> <force>: every building of this shape */
	{
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type == 1) && (t->treeshape == atoi(a)))
		hitTree(t, &Googelon, atoi(b));
	}
    else if (!strcmp(cmd, "leave"))	/* leave: the game is over, and the menu comes back */
	{
	mode = DEMOMODE;
	showOptions = 1;
	runStep();
	setPlayConditions();
	}
    else if (!strcmp(cmd, "bring"))	/* bring <shape> <x> <z>: moves the world so that such a building is there */
	{

	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type == 1) && (t->treeshape == atoi(a)))
		{
		scrollWorld(t->x - atof(b), t->z - atof(c));
		break;
		}
	}
    else if (!strcmp(cmd, "bringhill"))	/* bringhill <x> <z>: the same for the top of the first hill */
	{
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type == 3) && (t->treeshape == 0))
		{
		scrollWorld(t->x - atof(a), t->z - atof(b));
		break;
		}
	}
    else if (!strcmp(cmd, "secondhill"))	/* secondhill: the second player goes to the top of the first hill */
	{
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type == 3) && (t->treeshape == 0) && (secondPlayer() != NULL))
		{
		secondPlayer()->x = t->x;
		secondPlayer()->z = t->z;
		break;
		}
	}
    else if (!strcmp(cmd, "base"))	/* base <x> <z>: brings the military base there */
	{
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type == 1) && (t->treeshape == BASESHAPE))
		{
		t->x = atof(a);
		t->z = atof(b);
		}
	}
    else if (!strcmp(cmd, "water"))	/* water <n>: a square lake of n x n pieces around the monster */
	{
	int j, n = atoi(a);

	for (i = 0; i < n; i++)
	    for (j = 0; j < n; j++)
		addScenery((i - n / 2) * 0.6, (j - n / 2) * 0.6, 2, 0);
	}
    else if (!strcmp(cmd, "evolve"))	/* evolve <n>: n improvements, one of each kind */
	{
	for (i = 0; (i < atoi(a)) && (i < NUMUPGRADES); i++)
	    upgrades[i] = 1;
	}
    else if (!strcmp(cmd, "boss"))	/* boss <x> <z>: move it */
	{
	for (tank = tanklist->next; tank != NULL; tank = tank->next)
	    if (tank->strength > 0)
		{
		tank->x = atof(a);
		tank->z = atof(b);
		}
	}
    else if (!strcmp(cmd, "tireboss"))	/* tireboss <n>: what is left to it */
	{
	for (tank = tanklist->next; tank != NULL; tank = tank->next)
	    if (tank->strength > 0)
		tank->damage = atoi(a);
	}
    else if (!strcmp(cmd, "bringboss"))	/* bringboss <x> <z>: the world moves so that the boss is there */
	{
	for (tank = tanklist->next; tank != NULL; tank = tank->next)
	    if (tank->strength > 0)
		{
		scrollWorld(tank->x - atof(a), tank->z - atof(b));
		break;
		}
	}
    else if (!strcmp(cmd, "bringcow"))	/* bringcow <x> <z>: the world moves so that the nearest cow is there */
	{
	extern int cowPlace(float *, float *);
	float x, z;

	if (cowPlace(&x, &z))
	    scrollWorld(x - atof(a), z - atof(b));
	}
    else if (!strcmp(cmd, "toairport"))	/* toairport <x> <z>: the world moves so that the runway is there */
	{
	float x, z;

	if (airportHere(&x, &z))
	    scrollWorld(x - atof(a), z - atof(b));
	}
    else if (!strcmp(cmd, "airliner"))	/* 1: it lands, 0: it waits in the middle of the runway */
	callPlane(atoi(a));
    else if (!strcmp(cmd, "go"))	/* go <x> <z>: the player is at this place of the city */
	scrollWorld(atof(a) + globalxshift, atof(b) + globalzshift);
    else if (!strcmp(cmd, "tide"))	/* tide <steps>: 600 = low, 1800 = high */
	setTide(atoi(a));
    else if (!strcmp(cmd, "submarine"))	/* the first boat becomes one */
	{
	for (tank = tanklist->next; tank != NULL; tank = tank->next)
	    if (tank->boat)
		{
		makeSpecial(tank, SUBMARINE);
		break;
		}
	}
    else if (!strcmp(cmd, "tovolcano"))	/* tovolcano <x> <z>: the world moves so that it is there */
	{
	for (t = treelist->next; t != NULL; t = t->next)
	    if ((t->type == 3) && (t->treeshape == VOLCANOSHAPE))
		{
		scrollWorld(t->x - atof(a), t->z - atof(b));
		break;
		}
	}
    else if (!strcmp(cmd, "disaster"))	/* 1: earthquake, 2: tornado, 3: eruption */
	startDisaster(atoi(a));
    else if (!strcmp(cmd, "mission"))
	giveMission(atoi(a));
    else if (!strcmp(cmd, "fill2"))	/* the gauge of the second monster */
	fillSecond();
    else if (!strcmp(cmd, "blaze"))	/* blaze <x> <z>: a fire of the player */
	startBlaze(atof(a), atof(b), 1);
    else if (!strcmp(cmd, "egg"))
	giveEgg();
    else if (!strcmp(cmd, "hatch"))	/* hatch <steps>: the egg is older */
	ageEgg(atoi(a));
    else if (!strcmp(cmd, "baby"))	/* baby <energy> */
	giveBaby(atoi(a));
    else if (!strcmp(cmd, "missile"))
	prepareMissile();
    else if (!strcmp(cmd, "killboss"))
	{
	for (tank = tanklist->next; tank != NULL; tank = tank->next)
	    if (tank->strength > 0)
		tank->damage = -99;
	}
    else if (!strcmp(cmd, "mouse"))	/* mouse <pixels to the right> <pixels down>: it moves */
	mouseMoved(glutGet(GLUT_WINDOW_WIDTH) / 2 + atoi(a), glutGet(GLUT_WINDOW_HEIGHT) / 2 + atoi(b));
    else if (!strcmp(cmd, "click"))	/* click <button> <x> <y>, up <button>: x and y in thousandths */
	mouseButton(atoi(a), GLUT_DOWN, atoi(b) * glutGet(GLUT_WINDOW_WIDTH) / 1000, atoi(c) * glutGet(GLUT_WINDOW_HEIGHT) / 1000);
    else if (!strcmp(cmd, "up"))
	mouseButton(atoi(a), GLUT_UP, 0, 0);
    else if (!strcmp(cmd, "pad"))	/* pad <buttons, one bit each> <x> <y>: the gamepad */
	padMoved(atoi(a), atoi(b), atoi(c), 0);
    else if (!strcmp(cmd, "bot"))	/* bot <0 or 1>: a simulated player, see bot.h */
	bot = atoi(a);
    else if (!strcmp(cmd, "comeback"))	/* comeback <days>: the game starts after an absence */
	{
	lastDay = time(NULL) / 86400 - atoi(a);
	welcomeBack();
	}
    else if (!strcmp(cmd, "noitems"))	/* neither on the ground nor taken */
	resetPowers();
    else if (!strcmp(cmd, "item"))	/* item <type> <x> <z> */
	addItem(atof(b), atof(c), atoi(a));
    else if (!strcmp(cmd, "fillpower"))
	{
	for (i = 0; i < 20; i++)
	    fillPower(1);
	}
    else if (!strcmp(cmd, "points"))	/* as if the player had destroyed this */
	addScore(atoi(a), &Googelon);
    else if (!strcmp(cmd, "rival"))	/* rival <monster> <x> <z> */
	{
	addRandomTarget();
	targets->next->monster.monster = atoi(a);
	targets->next->monster = resetMonsterParameters(targets->next->monster);
	targets->next->monster.energyRemaining = MAXLIFE / 2;
	targets->next->monster.speed = targets->next->monster.xspeed = 0;
	targets->next->x = atof(b);
	targets->next->z = atof(c);
	}
    else if (!strcmp(cmd, "weaken"))	/* weaken <energy>: what is left to the last rival */
	{
	if (targets->next != NULL)
	    targets->next->monster.energyRemaining = atof(a);
	}
    else if (!strcmp(cmd, "shell"))	/* shell <x> <z>: a shell which comes from there to the player */
	addProjectile(atof(a), PLANEY + 0.6, atof(b), PROJROCKET, -0.2 * atof(a) / hypot(atof(a), atof(b)), 0,
		      -0.2 * atof(b) / hypot(atof(a), atof(b)), 0, NULL);
    else if (!strcmp(cmd, "temper"))	/* temper <n>: the character of the last rival, which can walk */
	{
	if (targets->next != NULL)
	    {
	    targets->next->monster.temper = atoi(a);
	    targets->next->monster.speed = 0.06;
	    targets->next->monster.xspeed = 60;
	    }
	}
    else if (!strcmp(cmd, "roads"))	/* roads 1: the player chooses its road */
	easyRoads = !atoi(a);
    else if (!strcmp(cmd, "tv"))	/* tv 1: the news are shown, tv 2 <n>: this report */
	{
	television = 1;
	if (atoi(a) == 2)
	    setNews(atoi(b));
	}
    else if (!strcmp(cmd, "cursor"))	/* cursor <x> <z>: that of the player who defends the city */
	setCursor(atof(a), atof(b));
    else if (!strcmp(cmd, "commander"))	/* commander 1: a simulated player buys the vehicles, 2: nothing is drawn, 3: nor bought */
	commander = atoi(a);
    else if (!strcmp(cmd, "provoke"))	/* the rivals turn and fire at the player */
	{
	struct targetInfo * r;

	for (r = targets->next; r != NULL; r = r->next)
	    {
	    r->monster.xspeed = 30;
	    provoke(&r->monster);
	    }
	}
    else if (!strcmp(cmd, "window"))
	glutReshapeWindow(atoi(a), atoi(b));
    else if (!strcmp(cmd, "picture"))
	snprintf(picture, sizeof(picture), "%s", a);
    else if (!strcmp(cmd, "speed"))	/* steps between two images, 1 to 5 */
	stepsPerImage = atoi(a);
    else if (!strcmp(cmd, "show"))
	{
	i = find(a);
	if (i >= 0)
	    printf("step %d: %s = %g\n", step, a, value(i));
	}
    else if (!strcmp(cmd, "end"))
	finish();
    else
	{
	printf("FAIL unknown command: %s\n", line);
	failures++;
	}
    fflush(stdout);
}

/*-----------------------------------------------------------------------*/
/* replacements of the functions called by the game                      */

static void benchIdle(void)
{
    static int begun;
    int n;

    /* a scenario counts the steps: they must all last the same time */
    if (!begun)
	slowMotion = shadows = 0;	/* and the image is not what most of them check */
    begun = 1;

    /* before the commands of this step, as if the next city came by itself */
    if (newsOnAir && !television)
	stopNews();
    if (choosingRoad && easyRoads && !newsOnAir)
	takeRoad(0);

    while (nextLine < lineCount && atoi(lines[nextLine]) <= step)
	run(lines[nextLine++]);

    if ((nextLine >= lineCount) || botOver())
	finish();
    chooseForBot();

    /* do not jump over the next command */
    n = atoi(lines[nextLine]) - step;
    if (n > stepsPerImage)
	n = stepsPerImage;
    if (n < 1)
	n = 1;

    step += n;
    fakeTime += n * STEP;
    gameIdle();
}

void __wrap_glutIdleFunc(void (*f)(void))
{
    FILE * file = fopen(getenv("BENCH_SCENARIO") ? getenv("BENCH_SCENARIO") : "", "r");

    if (file == NULL)
	{
	printf("FAILED no scenario\n");
	exit(1);
	}
    while (lineCount < 500 && fgets(lines[lineCount], sizeof(lines[0]), file))
	if (isdigit((unsigned char) lines[lineCount][0]))
	    {
	    lines[lineCount][strcspn(lines[lineCount], "\n")] = 0;
	    lineCount++;
	    }
    fclose(file);

    gameIdle = f;
    __real_glutIdleFunc(benchIdle);
}

int __wrap_clock_gettime(clockid_t id, struct timespec * t)
{
    t->tv_sec = fakeTime / 1000;
    t->tv_nsec = (fakeTime % 1000) * 1000000;
    return(0);
}

void __wrap_gameSrand(unsigned int seed)
{
    __real_gameSrand(getenv("BENCH_SEED") ? atoi(getenv("BENCH_SEED")) : 1);
}

void __wrap_glutSwapBuffers(void)
{
    if (picture[0] != '\0')
	savePicture();
    __real_glutSwapBuffers();
}
