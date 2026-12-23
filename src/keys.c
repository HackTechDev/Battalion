/*
 * keys.c
 * keys of the menu and of the game
 */

#include "game.h"
#include <ctype.h>

 
 
 
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void demoKeys(int key)
    {
    switch(key)
	{
	case ' ':  
            showOptions = 1;
            forgetChoice();
			break;
			
	case 'e':
	case 'E':	if (showOptions)
			    {
			    difficulty = (difficulty + 1) % (MAXDIFFICULTY + 1);
			    saveSettings();
			    }
			break;

	case 'v':	if (showOptions && isOwn(gameMode))
			    openEditor();
			else if (showOptions)
			    {
			    if (gameMode == GAMECHALLENGE)
				challenge = (challenge + 1) % NUMCHALLENGES;
			    else if (gameMode == GAMETREK)
				nextGene();
			    else if (gameMode == GAMESTORY)
				storyStart = (storyStart + 1) % (storyReached + 1);
			    else
				startCity = (startCity + 1) % maxLevels;
			    saveSettings();
			    }
			break;

	/* the city before */
	case 'V':	if (showOptions && !isOwn(gameMode) && (gameMode != GAMECHALLENGE) && (gameMode != GAMETREK) && (gameMode != GAMESTORY))
			    {
			    startCity = (startCity + maxLevels - 1) % maxLevels;
			    saveSettings();
			    }
			break;

	case 'c':	if (showOptions && isOwn(gameMode))
			    nextOwnCity();
			else if (showOptions && (gameMode < FIRSTSPECIAL))
			    continueGame();
			break;

	/* the challenges are for one player */
	case 't':	if (showOptions && (gameMode != GAMECHALLENGE) && (gameMode != GAMEDEFEND) && (!soloMode(gameMode) || (gameMode == GAMEHIDE) || (gameMode == GAMETOURNEY)))
			    changePlayers();
			break;

	/* with the shift key, the previous one */
	case 'B':
	case 'b':	if (showOptions)
			    {
			    gameMode = (gameMode + ((key == 'b') ? 1 : NUMGAMEMODES - 1)) % NUMGAMEMODES;
			    if ((gameMode == GAMECHALLENGE) || (gameMode == GAMEDEFEND) || soloMode(gameMode))
				{
				players = ONEPLAYER;
				forgetChoice();
				}
			    else if ((gameMode == GAMERACE) && (players != ONEPLAYER))
				players = DUEL;
			    loadModeScores();
			    saveSettings();
			    }
			break;

	case 'o':	if (showOptions)
			    showSettings = 1;
			break;

	case 'a':	if (showOptions)
			    openTrophies();
			break;

	case 'f':	if (showOptions)
			    openSheets();
			break;

	case 'W':	if (showOptions)
			    openFilms();
			break;

	case 'w':	if (showOptions)
			    startReplay();
			break;

	case 'r':	if (showOptions)
			    {
			    showControls = 1;
			    controlsWaiting = 0;
			    }
			break;

	case '6':	chooseMonster(GOOGELON);
			    break;

	case '7':	chooseMonster(TECHS);
			    break;

	case '8':	chooseMonster(VAPOUR);
			    break;

	case '9':	chooseMonster(FLUTTER);
			    break;

	case '5':	chooseMonster(ARACHNA);
			    break;

	case '3':	chooseMonster(FLORAX);
			    break;

	case 'h':	if (showOptions)
				chooseMonster(HYDRAX);
			    break;

	case 'g':	if (showOptions)
				chooseMonster(KONGAR);
			    break;

	case 'l':	if (showOptions)
				chooseMonster(MORPHAX);
			    break;

	case 'j':	if (showOptions)
				chooseMonster(MEDUSAR);
			    break;

	case 'n':	if (showOptions)
				chooseMonster(GRANITOR);
			    break;

	case 'k':	if (showOptions)
				chooseMonster(KRAKEN);
			    break;

	case '4':	chooseMonster(VERMIS);
			    break;

	case '0':	chooseMonster(MEKAGON);
			    break;
			    
	}
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void doMonsterView()
{
	recordCall(CALLVIEW, MONSTERVIEW, 0, 0);
	view = MONSTERVIEW;
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void doOmniscientView()
{
	recordCall(CALLVIEW, OMNISCIENTVIEW, 0, 0);
	view = OMNISCIENTVIEW;
	if (oldview != OMNISCIENTVIEW)
	{
	    yrot = ysaverot;
	    xrot = xsaverot;
	}
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void doArmyView()
{
	recordCall(CALLVIEW, ARMYVIEW, 0, 0);
	view = ARMYVIEW;
}
void doMapView()
{
	recordCall(CALLVIEW, MAPVIEW, 0, 0);
	view = MAPVIEW;
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/


void releaseSpKey(int key, int x, int y)
{
    if (replayKey(key, 1, 0))
	return;
    if (editing)
	{
	editorRelease(key);
	return;
	}

    switch(key)
    {
                        	    
   	    case GLUT_KEY_LEFT:	
                    keycontrol &= ~KEY_LEFT; 
			        break;
			        
        case GLUT_KEY_RIGHT:	
                    keycontrol &= ~KEY_RIGHT; 
			        break;
			        
        case GLUT_KEY_UP:	
                    keycontrol &= ~KEY_FORW; 
                    break;
                    
        case GLUT_KEY_DOWN:	
                    keycontrol &= ~KEY_BACK; 
			        break;
     }
}
/* the side of the turn: -1, 0 or 1 */

int turningNow(int bits)
{
    return(((bits & KEY_RIGHT) != 0) - ((bits & KEY_LEFT) != 0));
}

/* the arrow which does the same as a key chosen by the player */

static int arrowOf(int code)
{
    switch (code)
	{
	case CODEFORWARD:   return(GLUT_KEY_UP);
	case CODEBACK:	    return(GLUT_KEY_DOWN);
	case CODELEFT:	    return(GLUT_KEY_LEFT);
	case CODERIGHT:	    return(GLUT_KEY_RIGHT);
	}
    return(0);
}
void releaseNormalKey(unsigned char key, int x, int y)
{
    if (replayKey(key, 0, 0))
	return;
    /* the original key of the first player, or nothing to do */
    if (hideKey(key, 0))
	return;
    if (duoKey(key, 0))
	{
	if (duoKey(key, 0) == 1)
	    return;
	key = duoKey(key, 0);
	}
    else
	key = translateKey(key, 0);

    if (arrowOf(key))
	{
	releaseSpKey(arrowOf(key), x, y);
	return;
	}

    switch(key)
    {
        /********************************************/
        /*          process pressed key             */
        case 'i':
        case 'I':	keycontrol &= ~KEY_MAPU; 
			        break;
			    
        case 'j':
        case 'J':	keycontrol &= ~KEY_MAPL; 
		       	    break;
			    
        case 'k':
        case 'K':	keycontrol &= ~KEY_MAPD; 
		       	    break;
			    
        case 'l':
	    case 'L':	keycontrol &= ~KEY_MAPR; 
		    	    break;

        case 'a':
        case 'A':	keycontrol &= ~KEY_UP; 
		    	    break;
   	    case 'z':
   	    case 'Z':	keycontrol &= ~KEY_DOWN; 
		   	   	    break;
   	    case 'x': 
   	    case 'X':
                    keycontrol &= ~KEY_FIRE; 
                    break;
    }

}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/


void processSpKey(int key, int x, int y)
{
    if (quitAsked)
	{
	quitArrow(key);
	return;
	}
    if (recallKey(13))
	return;
    if (replayKey(key, 1, 1))
	return;
    if (key == GLUT_KEY_F2)
	{
	askCapture();
	return;
	}
    if (key == GLUT_KEY_F3)
	{
	if (photoMode)
	    endPhoto();
	else if (showAlbum)
	    albumArrow(key);
	else if ((mode == DEMOMODE) && !replaying())
	    openAlbum();
	else
	    startPhoto();
	return;
	}
    if (editing)
	{
	editorArrow(key);
	return;
	}

    if (showAlbum)
	{
	albumArrow(key);
	return;
	}

    if (showSaves)
	{
	savesArrow(key);
	return;
	}

    if (showFilms)
	{
	filmArrow(key);
	return;
	}

    if (showSheets)
	{
	sheetArrow(key);
	return;
	}

    if (showTrophies)
	{
	trophiesKey(key);
	return;
	}

    if (showControls)
	{
	if (key == GLUT_KEY_UP)
	    controlsMove(-1);
	else if (key == GLUT_KEY_DOWN)
	    controlsMove(1);
	else if ((key == GLUT_KEY_LEFT) || (key == GLUT_KEY_RIGHT))
	    controlsMove((NUMACTIONS + 1) / 2);
	return;
	}

    if (showSettings)
	{
	if (key == GLUT_KEY_UP)
	    settingsMove(-1);
	else if (key == GLUT_KEY_DOWN)
	    settingsMove(1);
	else if (key == GLUT_KEY_LEFT)
	    settingsChange(-1);
	else if (key == GLUT_KEY_RIGHT)
	    settingsChange(1);
	return;
	}

    if (pageWaits())
	{
	pageArrow();
	return;
	}

    if ((mode == PLAYMODE) && newsOnAir)
	return;

    if ((mode == PLAYMODE) && offering)
	{
	moveHand();
	return;
	}

    if ((mode == PLAYMODE) && choosingRoad)
	{
	moveRoad();
	return;
	}

    if ((mode == PLAYMODE) && (choicesLeft > 0))
	{
	if (key == GLUT_KEY_UP)
	    moveUpgrade(-1);
	else if (key == GLUT_KEY_DOWN)
	    moveUpgrade(1);
	return;
	}

    if (pauseArrow(key))
	return;

    if ((mode == DEMOMODE) && showOptions)
	{
	menuArrow(key);
	return;
	}

    if (handKey(key))
	return;

    if ((mode == PLAYMODE) && !paused)
    {
        switch(key)
        {

        	 case GLUT_KEY_LEFT:	
                	keycontrol |= KEY_LEFT; 
                	break;
        	 case GLUT_KEY_RIGHT:	
                    keycontrol |= KEY_RIGHT; 
                    break;
             case GLUT_KEY_UP:	
                    keycontrol |= KEY_FORW; 
                    break;
             case GLUT_KEY_DOWN:	
                    keycontrol |= KEY_BACK; 
                    break;
          }
     }     
     else
     {
          switch(key)
          {
              case GLUT_KEY_F5:
              {
    /*
                   glutGameModeString( "640x480:16@60" );
                   glutEnterGameMode();    
    */  
              }
              break;
          }
     }
     
     
}
void processNormalKey(unsigned char key, int x, int y)
{
    if (quitAsked)
	{
	quitKey(key);
	return;
	}
    if (recallKey(key))
	return;
    if (replayKey(key, 0, 1))
	return;
    if (editing)
	{
	editorKey(key);
	return;
	}

    if (showAlbum)
	{
	albumKey(key);
	return;
	}

    if (showSaves)
	{
	savesKey(key);
	return;
	}

    if (showFilms)
	{
	filmKey(tolower(key));
	return;
	}

    if (showSheets)
	{
	sheetKey(key);
	return;
	}

    if (showTrophies)
	{
	if ((trophiesPage() == PAGECOLORS) && ((key == 13) || (key == ' ')))
	    takeColor();
	else if ((trophiesPage() == PAGEMODS) && ((key == 13) || (key == ' ')))
	    takeMod();
	else if ((key == 27) || (key == 13) || (key == 'a'))
	    showTrophies = 0;
	return;
	}

    if (showControls)
	{
	controlsKey(key);
	return;
	}

    if (showSettings)
	{
	if ((key == 27) || (key == 13) || (key == 'o'))
	    showSettings = 0;
	return;
	}

    if (pauseKey(key))
	return;

    if (pageWaits() && !paused && pageKey(key))
	return;

    if ((mode == PLAYMODE) && newsOnAir && (key != 27))
	{
	if ((key == 13) || (key == ' ') || (translateKey(key, 0) == 'x'))
	    stopNews();
	return;
	}

    if ((mode == PLAYMODE) && offering)
	{
	if ((key == 13) || (key == ' '))
	    takeSelectedHand();
	else if ((key == '1') || (key == '2'))
	    takeHand(key - '1');
	if (key != 27)
	    return;
	}

    if ((mode == PLAYMODE) && choosingRoad)
	{
	if ((key == 13) || (key == ' '))
	    takeSelectedRoad();
	else if ((key == '1') || (key == '2'))
	    takeRoad(key - '1');
	if (key != 27)
	    return;
	}

    if ((mode == PLAYMODE) && (choicesLeft > 0))
	{
	if ((key == 13) || (key == ' ') || (translateKey(key, 0) == 'x'))
	    chooseUpgrade(upgradeLine);
	else if ((key >= '1') && (key <= '4'))
	    chooseUpgrade(key - '1');
	if (key != 27)
	    return;
	}

    if ((mode == DEMOMODE) && showOptions && (key == 13))
	{
	menuEnter();
	return;
	}

    if ((mode == DEMOMODE) && showOptions && ((key == 'B') || (key == 'V') || (key == 'W')))
	{
	demoKeys(key);
	return;
	}

    if (handEnter(key) || (!paused && hideKey(key, 1)) || defendKey(key))
	return;

    if (duoKey(key, 1))
	{
	if ((duoKey(key, 1) != 1) && !paused)
	    playNoPauseKeys(duoKey(key, 1));
	return;
	}

    key = translateKey(key, mode == DEMOMODE);

    if (arrowOf(key))
	{
	processSpKey(arrowOf(key), x, y);
	return;
	}

    if (mode == DEMOMODE)
	    {
	    demoKeys(key);
	    /* the key which chooses a monster is not one of the game */
	    if (mode == PLAYMODE)
		return;
	    }
	    
    /* no monster to drive: only the mini-map */
    if ((mode == PLAYMODE) && !paused && (!defendGame || (key == 'n')))
	    playNoPauseKeys(key);

    if (mode == PLAYMODE)
	    playKeys(key);

    switch(key)
	{
	

	case 'p':
	case 'P':	    
        if (now_time -timePaused >= 1000)
				{
				paused = !paused;
				timePaused = now_time;
				}
			    break;

	case 'm':
	case 'M':	    
#ifdef SOUND
        if (now_time - timeMusic >= 1000)
				{
				toggleMusic();
				if(getMusicOn())
				{
				    if(mode == DEMOMODE)
                        playMusic(DEMO_MUSIC, AL_TRUE);
                    else
                        playMusic(PLAY_MUSIC, AL_TRUE);
                }    
                else
                    stopMusic();
				timeMusic = now_time;
				saveSettings();
				}
#endif	
              break;

	case 's':
	case 'S':
 	    
#ifdef SOUND
        if (now_time - timeSound >= 1000)
				{
				toggleSound();
				timeSound = now_time;
				saveSettings();
				}
#endif
			    break;

	case 'd':
	case 'D':	    
         if (now_time - timeDetail >=1000)
	     {
			     lod++;
				 if (lod > 2)
				    lod = -1;
				
                 timeDetail = now_time;
			
				 if (lod == -1)
				 {
				    goToLowDetail();
				 }
				 else
				 {
				    goToHighDetail();
				 }
				 saveSettings();


				}
			    break;


	case 'g':
	case 'G':	
/*
	    if (pointerGrab)
				unGrabPointer();
			    else
				grabPointer();
			    pointerGrab = !pointerGrab;
*/
			    break;

	case 'q':
	case 'Q':	    
        if (mapHeight > 1)
				mapHeight -= 1;
			    break;
			    
	case 'w':
	case 'W':	    
         if (mapHeight < 45)
				mapHeight += 1;
			    break;

//ESCAPE
	case 27:	    

	askQuit();
	break;
	}
}
void playKeys(int key)
{
    switch(key)
	{
	case '1':	doMonsterView();
			    break;

	case '2':	doOmniscientView();
			    break;

	case '3':	doArmyView();
			    break;

	case '4':	doMapView();
			    break;


/********************************************/
/*          process pressed key             */
	case 'i':
	case 'I':	keycontrol |= KEY_MAPU; 
			    break;
			    
	case 'j':
	case 'J':	keycontrol |= KEY_MAPL; 
			    break;
			    
	case 'k':
	case 'K':	keycontrol |= KEY_MAPD; 
			    break;
			    
	case 'l':
	case 'L':	keycontrol |= KEY_MAPR; 
			    break;
			    
     }
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void playNoPauseKeys(int key)
{
    switch(key)
    {    

	case 'a':
	case 'A':	keycontrol |= KEY_UP; 
			    break;

	case 'z':
	case 'Z':	keycontrol |= KEY_DOWN; 
			    break;

    case 'n':	miniMap = !miniMap;
			    saveSettings();
			    break;

    case 'f':	startStrike(0);
			    break;

    case 'g':	grabOrThrow();
			    break;

    case 'e':	climbKey();
			    break;

    case 'b':	eatHeld();
			    break;

    case 'r':	startRoar();
			    break;

    case 'h':	startDodge(0, turningNow(keycontrol));
			    break;

    case 't':	flyKey(0);
			    break;

    case 'y':	missileKey(0);
			    break;

    case 'c':	startPower();
			    break;

    case 'v':	startSecond();
			    break;

    case 'x': 
    case 'X':
                keycontrol |= KEY_FIRE; 
                clashPush(0);
			    break;
	}
} 
