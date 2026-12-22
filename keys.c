/*
 * keys.c
 * keys of the menu and of the game
 */

#include "game.h"

 
 
 
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void demoKeys(int key)
    {
    switch(key)
	{
	case ' ':  
            showOptions = 1;
			break;
			
	case 'e':
	case 'E':	if (showOptions)
			    {
			    difficulty = (difficulty + 1) % (MAXDIFFICULTY + 1);
			    saveSettings();
			    }
			break;

	case 'v':	if (showOptions)
			    {
			    startCity = (startCity + 1) % (reachedCity + 1);
			    saveSettings();
			    }
			break;

	case 'c':	if (showOptions)
			    continueGame();
			break;

	case 'b':	if (showOptions)
			    {
			    gameMode = (gameMode + 1) % NUMGAMEMODES;
			    loadModeScores();
			    saveSettings();
			    }
			break;

	case 'o':	if (showOptions)
			    showSettings = 1;
			break;

	case 'r':	if (showOptions)
			    {
			    showControls = 1;
			    controlsWaiting = 0;
			    }
			break;

	case '6':	mode = PLAYMODE;
			    showOptions = 0;
			    Googelon.monster = GOOGELON;
			    setPlayConditions();
			    break;

	case '7':	mode = PLAYMODE;
			    showOptions = 0;
			    Googelon.monster = TECHS;
			    setPlayConditions();
			    break;

	case '8':	mode = PLAYMODE;
			    showOptions = 0;
			    Googelon.monster = VAPOUR;
			    setPlayConditions();
			    break;

	case '9':	mode = PLAYMODE;
			    showOptions = 0;
			    Googelon.monster = FLUTTER;
			    setPlayConditions();
			    break;

	case '5':	mode = PLAYMODE;
			    showOptions = 0;
			    Googelon.monster = ARACHNA;
			    setPlayConditions();
			    break;

	case '0':	mode = PLAYMODE;
			    showOptions = 0;
			    Googelon.monster = MEKAGON;
			    setPlayConditions();
			    break;
			    
	}
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void doMonsterView()
{
	view = MONSTERVIEW;
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void doOmniscientView()
{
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
	view = ARMYVIEW;
}
void doMapView()
{
	view = MAPVIEW;
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/


void releaseSpKey(int key, int x, int y)
{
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

    if ((mode == PLAYMODE) && (choicesLeft > 0))
	{
	if (key == GLUT_KEY_UP)
	    moveUpgrade(-1);
	else if (key == GLUT_KEY_DOWN)
	    moveUpgrade(1);
	return;
	}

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

    if ((mode == PLAYMODE) && (choicesLeft > 0))
	{
	if ((key == 13) || (key == ' ') || (translateKey(key, 0) == 'x'))
	    chooseUpgrade(upgradeLine);
	else if ((key >= '1') && (key <= '4'))
	    chooseUpgrade(key - '1');
	if (key != 27)
	    return;
	}

    key = translateKey(key, mode == DEMOMODE);

    if (arrowOf(key))
	{
	processSpKey(arrowOf(key), x, y);
	return;
	}

    if (mode == DEMOMODE)
	    demoKeys(key);
	    
    if ((mode == PLAYMODE) && !paused)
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

        goto1d();
        clearAll();
#ifdef SOUND
        exitSound();
        alutExit();
#endif
        exit(0); 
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

    case 'f':	startStrike();
			    break;

    case 'g':	grabOrThrow();
			    break;

    case 'c':	startPower();
			    break;

    case 'x': 
    case 'X':
                keycontrol |= KEY_FIRE; 
			    break;
	}
} 
