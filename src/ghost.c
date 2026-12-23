/*
 * ghost.c
 * in the city of the day and in a time trial, the monster of the best game
 * walks again beside the player, as it did. It touches nothing
 */

#include "game.h"
#include "language.h"

#define EVERYSTEPS  5	    /* steps between two places */
#define MAXPLACES   6000    /* 20 minutes */

struct place
    {
    float x, z;		    /* relative to the ground */
    int angle, score;
    };

static struct place mine[MAXPLACES], best[MAXPLACES];
static int mineCount, bestCount, bestMonster, bestScore, steps, running;

/* the games where the ghost is the one of the best time */

static int timed(void)
{
    return((specialGame == GAMECHRONO) || (specialGame == GAMERACE));
}

static void ghostPath(char * path, int size)
{
    char name[40];

    if (!timed())
	{
	snprintf(path, size, "%s_ghost", dailyPath());
	return;
	}
    snprintf(name, sizeof(name), (specialGame == GAMERACE) ? "battalion_race_ghost%02d" : "battalion_chrono_ghost%02d", currentLevel);
    besideScores(path, size, name);
}

/* a ghost is the one of a day, or of a city */

static int subject(void)
{
    return(timed() ? currentLevel : dailyDay());
}

static void readGhost(void)
{
    char path[MAXPATH + 32];
    FILE * f;
    int date, count, i;

    bestCount = bestScore = 0;
    ghostPath(path, sizeof(path));
    f = fopen(path, "r");
    if (f == NULL)
	return;
    if ((fscanf(f, "%d %d %d %d", &date, &bestMonster, &bestScore, &count) == 4) && (date == subject()) &&
	(bestMonster >= 0) && (bestMonster < NUMMONSTERS))
	for (i = 0; (i < count) && (i < MAXPLACES) &&
		    (fscanf(f, "%f %f %d %d", &best[i].x, &best[i].z, &best[i].angle, &best[i].score) == 4); i++)
	    bestCount += 1;
    else
	bestScore = 0;
    fclose(f);
}

static void writeGhost(void)
{
    char path[MAXPATH + 32];
    FILE * f;
    int i;

    ghostPath(path, sizeof(path));
    f = fopen(path, "w");
    if (f == NULL)
	{
	showError("Could not save the ghost\n");
	return;
	}
    fprintf(f, "%d %d %d %d\n", subject(), Googelon.monster, Googelon.monsterScore, mineCount);
    for (i = 0; i < mineCount; i++)
	fprintf(f, "%.2f %.2f %d %d\n", mine[i].x, mine[i].z, mine[i].angle, mine[i].score);
    fclose(f);
}

/* a game starts */

void startGhost(void)
{
    running = (dailyGame || timed()) && !duoGame && (mode == PLAYMODE);
    mineCount = steps = bestCount = 0;
    if (running)
	readGhost();
}

void updateGhost(void)
{
    if (!running || (mode != PLAYMODE) || Googelon.monsterIsDead)
	return;
    if ((steps % EVERYSTEPS == 0) && (mineCount < MAXPLACES))
	{
	mine[mineCount].x = -globalxshift;
	mine[mineCount].z = -globalzshift;
	mine[mineCount].angle = Googelon.headHorzRotate;
	mine[mineCount].score = Googelon.monsterScore;
	mineCount += 1;
	}
    steps += 1;
}

/* the score is recorded: is it a better game? */

void keepGhost(void)
{
    if (!running)
	return;
    running = 0;
    if ((mineCount > 0) && (timed() ? modeRecord() : Googelon.monsterScore > bestScore))
	writeGhost();
}

/* the place at this moment, on the plane; returns 0 when the ghost is gone */

static int ghostNow(float still, float * x, float * z, int * angle)
{
    float t = (steps - 1 + still) / EVERYSTEPS, part;
    int i, turn;

    if (!running || (mode != PLAYMODE) || (t < 0))
	return(0);
    i = t;
    part = t - i;
    if (i + 1 >= bestCount)
	return(0);
    *x = best[i].x + (best[i + 1].x - best[i].x) * part + globalxshift;
    *z = best[i].z + (best[i + 1].z - best[i].z) * part + globalzshift;
    turn = (best[i + 1].angle - best[i].angle + 5400) % 3600 - 1800;
    *angle = ((int) (best[i].angle + turn * part) + 3600) % 3600;
    return(1);
}

int ghostPlace(float * x, float * z)
{
    int angle;

    return(ghostNow(1, x, z, &angle));
}

/* what the player has more than the ghost at the same moment */

int ghostLead(int * lead)
{
    int i = steps / EVERYSTEPS;

    if (!running || (bestCount == 0) || (specialGame == GAMERACE) || (mode != PLAYMODE))
	return(0);
    *lead = Googelon.monsterScore - ((i < bestCount) ? best[i].score : bestScore);
    return(1);
}

/* it is added to the image, all in blue */

void drawGhost(float still)
{
    static const float blue[4] = {0.05, 0.3, 0.45, 1};
    struct monsterInfo m = Googelon;
    float x, z;
    int angle;

    if (!ghostNow(still, &x, &z, &angle))
	return;
    /* the player would see nothing any more */
    if (hypot(x, z) < 0.5)
	return;
    m.monster = bestMonster;
    m.energyRemaining = 100;
    m.monsterIsDead = m.deadCount = m.human = m.beamOn = 0;
    m.hill = m.oldHill = m.dig = m.oldDig = m.root = m.oldRoot = 0;
    m.headVertRotate = 0;
    m.headHorzRotate = angle;
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_FOG_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, blue);
    glFogf(GL_FOG_START, -9000);
    glFogf(GL_FOG_END, 1000);
    drawAMonster(x + scrollX, m, z + scrollZ, 2, OMNISCIENTVIEW);
    glPopAttrib();
}
