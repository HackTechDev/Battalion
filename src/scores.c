/*
 * scores.c
 * points and high scores
 */

#include "game.h"

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
void recordScore(void);

/* record the score of a game interrupted by the player, whether    */
/* with ESCAPE or by closing the window                             */

void saveScoreAtExit(void)
{
    if ((mode == PLAYMODE) && !Googelon.monsterIsDead && (Googelon.monsterScore > 0))
	recordScore();
    saveStats();
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* initialize everything at the start of battalion               */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* where the scores are kept: BATTALIONSCOREDIR if it is defined, else the  */
/* user's data directory, else (or on Windows) the current directory        */

void findScoreDirectory(char * path, size_t size)
{
    char * dir = getenv("BATTALIONSCOREDIR");
    int length = -1;

    if (dir != NULL && *dir != '\0')
	length = snprintf(path, size, "%s", dir);

#ifndef WIN32
    else
	{
	dir = getenv("XDG_DATA_HOME");

	if (dir != NULL && *dir == '/')
	    length = snprintf(path, size, "%s/battalion", dir);
	else if (playerHome[0] != '\0')
	    length = snprintf(path, size, "%s/.local/share/battalion", playerHome);

	if (length > 0 && length < (int) size)
	    {
	    if (!makeDirectories(path))
		length = -1;
	    }
	}
#endif

    if (length < 0 || length >= (int) size)
	strcpy(path, ".");
}
/* the first time, start from the scores of the versions which kept them in */
/* the current directory                                                    */

void importOldScores(char * newPath)
{
    FILE * from, * to;
    int c;

    to = fopen(newPath, "r");
    if (to != NULL)
	{
	fclose(to);
	return;
	}

    from = fopen(SCOREFILE, "r");
    if (from == NULL)
	return;

    to = fopen(newPath, "w");
    if (to != NULL)
	{
	while ((c = getc(from)) != EOF)
	    putc(c, to);
	fclose(to);
	}

    fclose(from);
}
/* the scores of each monster, in the order of the file; those of Mekagon */
/* are missing from the older files                                       */

static struct score * scoreTables[] = {G, V, F, T, M, S, W, L, K, Y, A, morphScores, jellyScores, stoneScores, NULL};

static int readScores(char * path)
{
    FILE * f;
    char garbage;
    int i, c, good = 1;

    for (i = 0; scoreTables[i] != NULL; i++)
	for (c = 0; c < 3; c++)
	    {
	    scoreTables[i][c].number = -1;
	    strcpy(scoreTables[i][c].name, "-");
	    }

    f = fopen(path, "r");
    if (f == NULL)
	return(0);

    /* an older file is shorter */
    for (i = 0; good && (scoreTables[i] != NULL); i++)
	for (c = 0; good && (c < 3); c++)
	    good = (fscanf(f, "%d%c%255s", &(scoreTables[i][c].number), &garbage, scoreTables[i][c].name) == 3);

    fclose(f);
    return(1);
}
/* read the scores, or create the file */

void loadScores(char * path)
{
    char textBuffer[MAXPATH + 80];
    FILE * f;
    int i;

    if (readScores(path))
	return;

    f = fopen(path, "w");
    if (f == NULL)
	{
	snprintf(textBuffer, sizeof(textBuffer), "Couldn't create high score file: %s", path);
	showError(textBuffer);
	return;
	}

    for (i = 0; i < 3 * NUMMONSTERS; i++)
	fprintf(f, "-1 -\n");
    fclose(f);

# ifdef SOLARIS

    /* Make hiscore file read/writeable for everyone */
    if (chmod(path, 0666))
	{
	snprintf(textBuffer, sizeof(textBuffer), "Couldn't change permission of high score file: %s", path);
	showError(textBuffer);
	}
# endif
}
/* record the score of the game which ends, in the table of its mode, then */
/* show the table of the mode chosen in the menu                           */

/* the scores of the mode chosen in the menu */

void loadModeScores(void)
{
    if (isDaily(gameMode))
	prepareDaily();
    loadScores((gameMode == GAMESURVIVAL) ? survivalFullPath :
	       isDaily(gameMode) ? dailyPath() : scorefullPath);
}

void recordScore(void)
{
    if (replaying())
	return;
    saveStats();
    if (specialGame != GAMECHRONO)
	keepGhost();

    /* the score of two players cannot be compared with those of one */
    if (duoGame || challengeGame || defendGame || ownGame || arenaGame || (modGame && (gameMode != GAMEWEEK)) || specialGame)
	{
	loadModeScores();
	return;
	}

    updateScores(survivalGame ? survivalFullPath : dailyGame ? dailyPath() : scorefullPath, Googelon.monster,
		 Googelon.monsterScore, mode, playerName);
    loadModeScores();
}
    
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* increase monster's score based on kill                        */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void addScore(int tank, struct monsterInfo * m)
{ 
    int before = (m != NULL) ? m->monsterScore : 0;

    switch(tank){
	case TANK:	killtanks += 1;
			if (m!= NULL)
			    m->monsterScore += 5;
			break;

	case LAUNCHER:	killlaunchers += 1;
			if (m!= NULL)
			    m->monsterScore += 10;
			break;
			
	case MASERTANK: killmtanks += 1;
			if (m!= NULL)
			    m->monsterScore += 15;
			break;
			
	case HELO:	killhelos += 1;
			if (m!= NULL)
			    m->monsterScore += 8;
			break;
			
	case MECHAG:	killmechags += 1;
			break;
			
	case CHH:	killCHHs += 1;
			break;
			
	case HERO:	killheros += 1;
			break;
			
	case AIRPLANE:	killplanes += 1;
			if (m!= NULL)
			    m->monsterScore += 25;
			break;

	case FIGHTER:	killfighters += 1;
			if (m!= NULL)
			    m->monsterScore += 20;
			break;
			
	case BUILDING:	if (m!= NULL)
			    m->monsterScore += 50;
			break;
			
	case PARTIALM:	if (m!= NULL)
			    m->monsterScore += 4;
			break;

	case PARTIALH:	if (m!= NULL)
			    m->monsterScore += 5;
			break;

	case PARTIALC:	if (m!= NULL)
			    m->monsterScore += 3;
			break;

	case MONSTER:	if (m!= NULL)
			    m->monsterScore += 1;
			break;

	case DEADMONSTER: if (m!= NULL)
			    m->monsterScore += 200;
			break;
			
	default:	showError("Bogus Score! (addScore)");
			break;
	}

    if ((m != NULL) && ((m == &Googelon) || m->human) && ((tank == BUILDING) || (tank < MONSTER)))
	{
	raiseAlert(tank == BUILDING);
	noteLoss(tank);
	}

    if ((m == &Googelon) && (tank == DEADMONSTER))
	countStat(STATRIVALS, 1);

    if ((m != NULL) && (m != &Googelon) && m->human && ((tank == BUILDING) || (tank < MONSTER)))
	feedPower(m, tank == BUILDING);

    if ((m != NULL) && ((m == &Googelon) || m->human) && (tank != BUILDING) && (tank < MONSTER))
	scenarioKill();

    /* wounds are not enough for a combo */
    if ((m == &Googelon) && ((tank == BUILDING) || (tank < MONSTER)))
	{
	m->monsterScore += comboPoints(m->monsterScore - before);
	fillPower(tank == BUILDING);
	countStat((tank == BUILDING) ? STATBUILDINGS : STATVEHICLES, 1);
	}
 }	    
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void updateScores(char * scorefullPath, int monster, int monsterScore, int mode, char * playerName)
{
    char thaName[MAXSTRING];
    FILE * hiScoreFile;
    struct score * currentOne = G;
    int i, c;
    int position = -1;    /* -1 = not a high score */
    int current;

    if (mode == DEMOMODE)
	strcpy(thaName, "demo");
    else
	strcpy(thaName, playerName);
    
    if (readScores(scorefullPath))
	{
	switch (monster){
	    case GOOGELON:	currentOne = G;
				break;
				
	    case TECHS:		currentOne = T;
				break;
				
	    case VAPOUR:	currentOne = V;
				break;
				
	    case FLUTTER:	currentOne = F;
				break;				

	    case MEKAGON:	currentOne = M;
				break;
	    case ARACHNA:	currentOne = S;
				break;
	    case VERMIS:	currentOne = W;
				break;
	    case FLORAX:	currentOne = L;
				break;
	    case KRAKEN:	currentOne = K;
				break;
	    case HYDRAX:	currentOne = Y;
				break;
	    case KONGAR:	currentOne = A;
				break;
	    case MORPHAX:	currentOne = morphScores;
				break;
	    case MEDUSAR:	currentOne = jellyScores;
				break;
	    case GRANITOR:	currentOne = stoneScores;
				break;
	    } 
    
	/* where does the new score belong */
	/***********************************/
    
	if (monsterScore > currentOne[0].number)
	    position = 0;
	    
	else if (monsterScore > currentOne[1].number)
	    position = 1;
	    
	else if (monsterScore > currentOne[2].number)
	    position = 2;
    
	    
	if (multipleHighScores)
	    {
	    switch (position) {
		case 0: currentOne[2].number = currentOne[1].number;
			strcpy(currentOne[2].name, currentOne[1].name);
			
			currentOne[1].number = currentOne[0].number;
			strcpy(currentOne[1].name, currentOne[0].name);
			
			currentOne[0].number = monsterScore;
			strcpy(currentOne[0].name, thaName);
			break;
			
		case 1: currentOne[2].number = currentOne[1].number;
			strcpy(currentOne[2].name, currentOne[1].name);
			
			currentOne[1].number = monsterScore;
			strcpy(currentOne[1].name, thaName);
			break;
			
		case 2: currentOne[2].number = monsterScore;
			strcpy(currentOne[2].name, thaName);
			break;
		}
	    }
	else
	    {
	    /* does the player currently have a score for this monster */
	    /***********************************************************/
	
	    current = -1;
	    
	    if (same(thaName, currentOne[0].name))
		current = 0;		
	    else if(same(thaName, currentOne[1].name))
		current =  1;		
	    else if (same(thaName, currentOne[2].name))
		current =  2;

	    switch (position) {
		case 0: switch (current)
			    {
			    case 0:	currentOne[0].number = monsterScore;
					strcpy(currentOne[0].name, thaName);
					break;
			    
			    case 1:	currentOne[1].number = currentOne[0].number;
					strcpy(currentOne[1].name, currentOne[0].name);
					
					currentOne[0].number = monsterScore;
					strcpy(currentOne[0].name, thaName);
					break;
    
			    case -1:    
			    case 2:	currentOne[2].number = currentOne[1].number;
					strcpy(currentOne[2].name, currentOne[1].name);
					
					currentOne[1].number = currentOne[0].number;
					strcpy(currentOne[1].name, currentOne[0].name);
			
					currentOne[0].number = monsterScore;
					strcpy(currentOne[0].name, thaName);
					break;
			    }
			    
			    
			break;
			
		case 1: switch (current)
			    {
			    case 0:	break;
			    
			    case 1:	currentOne[1].number = monsterScore;
					strcpy(currentOne[1].name, thaName);
					break;
    
			    case -1:
			    case 2:	currentOne[2].number = currentOne[1].number;
					strcpy(currentOne[2].name, currentOne[1].name);
			
					currentOne[1].number = monsterScore;
					strcpy(currentOne[1].name, thaName);
					break;
			    }
			    
			    
			break;
			
		case 2: switch (current)
			    {
			    case 0:	break;
			    
			    case 1:	break;
			    
			    case -1:
			    case 2:	currentOne[2].number = monsterScore;
					strcpy(currentOne[2].name, thaName);
					break;
			    }
		
			break;
		}
	    }
    
	hiScoreFile = fopen(scorefullPath, "w");

	if (hiScoreFile == NULL)
	    {
	    showError("Couldn't write high score file");
	    return;
	    }
    
	for (i = 0; scoreTables[i] != NULL; i++)
	    for (c = 0; c < 3; c++)
		fprintf(hiScoreFile, "%d %s\n", scoreTables[i][c].number, scoreTables[i][c].name);

	fclose(hiScoreFile);
	}
}
