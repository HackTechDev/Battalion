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
/* text.c v 1.3                                                        */
/* routines to display all the textual overlays for battalion          */
/***********************************************************************/

#include "battalion.h"

#include "language.h"

#define TEXTROW(name, es, fr, en) {es, fr, en},
char * texts[NUMTEXTS][NUMLANGUAGES] = { TEXTS(TEXTROW) };

/* the one of the system, unless one was chosen when compiling */
#if defined(SPANISHLANG)
int language = LANGSPANISH;
#elif defined(FRENCHLANG)
int language = LANGFRENCH;
#else
int language = -1;
#endif


    /*************/
    /* colours   */
    /*************/

extern float colorolive[4];
extern float  planeGreen[4];
extern float  planeGreen2[4];
extern float  planeGreen3[4];
extern float  colorgreen[4];

extern float  colorblack[4];

extern float  colorred[4];
extern float  colorred_50[4];
extern float  colorred2[4];
extern float  colorred3[4];

extern float  colormaserblue[4];
extern float  colormaserblue2[4];

extern float  colorwhite[4];
extern float  colorwhite2[4];

extern float  colorsnow[4];
extern float  colorsnow2[4];

extern float  colorgrey1[4];
extern float  colorgrey1_50[4];
extern float  colorgrey2[4];
extern float  colorgrey3[4];
extern float  colorgrey3_50[4];
extern float  colorgrey4[4];

extern float  colorbrown[4];
extern float  colorbeige[4];

extern float  colorblue[4];
extern float  colorwater[4];

extern float  colorsnowvapour[4];

extern float  coloryellow[4];
extern float  colormaseryellow[4];
extern float  colororange[4];

extern float  healthGreen[4];

extern float  treeColor[4];
extern float  treeColor2[4];



extern GLuint titleObj;
extern GLuint titleObjOO;
extern GLuint titleObjOOO;

extern GLuint plaintank;
extern GLuint masertank;  
extern GLuint launchertank;

extern int difficulty, startCity, gameMode, mode;
extern int upgrades[], upgradeLine;
extern int currentLevel;
extern int medals[], cityMedal;
extern struct score S[3];
extern struct score W[3];
extern struct score L[3];
extern struct score K[3];
extern struct score Y[3];
extern struct score A[3];
extern struct score morphScores[3];
extern struct score jellyScores[3];
extern struct score stoneScores[3];
extern char ** levelNames;

    GLuint strokeBase;
    char textline[80];

#define CHARWIDTH 0.27		/* a character of the stroke font */
#define BOXDEPTH  7.1		/* the boxes are drawn in front of the text... */
#define BOXSCALE  (1.9/9.0)	/* ...the eye being at a distance of 9 */

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void initFonts(void)
    {
    strokeBase = glGenLists(256);
    if (CreateStrokeFont(strokeBase) == GL_FALSE)
	{
	showError("Can't create font");
	exit(1);
	}
    }
 

/* the name of the key chosen by the player for an action */

char * keyName(int action)
{
    static char name[2];
    int key = actionKey(action);

    if (key == ' ')
	return(T(spacekey));
    if (key == 0)
	return((action <= ACTRIGHT) ? T(arrows) : "-");

    name[0] = key;
    return(name);
}

/* draw the background of a box, in the units of the text */

static void drawBox(float left, float right, float bottom, float top, int detail)
{
    glPushAttrib(GL_POLYGON_BIT);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glColor4fv(colorbrown);

    if (detail > 0)
	glEnable(GL_BLEND);

    /* the box is nearer than the text: it needs smaller coordinates */
    glBegin(GL_QUADS);
	glVertex3f(left  * BOXSCALE, top    * BOXSCALE, BOXDEPTH);
	glVertex3f(left  * BOXSCALE, bottom * BOXSCALE, BOXDEPTH);
	glVertex3f(right * BOXSCALE, bottom * BOXSCALE, BOXDEPTH);
	glVertex3f(right * BOXSCALE, top    * BOXSCALE, BOXDEPTH);
    glEnd();

    glDisable(GL_BLEND);
    glPopAttrib();
}

#define BIGTEXT 1.3

static float textSize = 1;	/* larger during the game, if the player wants it */

static void drawTextAt(float x, float y, char * text)
{
    glPushMatrix();
	glTranslatef(x, y, 0);
	glScalef(textSize, textSize, 1);
	DrawStr(strokeBase, text);
    glPopMatrix();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* draw status display (energy and score)                        */
/* the scores of a monster, at the bottom of the table */

static void showColumn(struct score * scores, float x)
{
    char line[300];
    int i;

    for (i = 0; i < 3; i++)
	{
	if (scores[i].number > -1)
	    snprintf(line, sizeof(line), "%5d %s", scores[i].number, scores[i].name);
	else if (i == 0)
	    snprintf(line, sizeof(line), " %s", T(none));
	else
	    continue;
	drawTextAt(x, -3.5 - 0.5 * i, line);
	}
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

static void healthColor(int sign, const float * usual)
{
    if (safeColors)
	signColor(sign);
    else
	glColor3fv(usual);
}

void showText(struct targetInfo * targets, float energy, int score,
	    long winX, int paused,  int grabbed, int buildings)
    {
    char duoText[40];
    float pixtoSpace;
    struct targetInfo * temptarget;
    float drop;
    int full = 0;

    
static float energyBar[4][3] = {
	-4.0, 4.81, 0.0, 
	-4.0, 4.39, 0.0, 
	 0.0, 4.39, 0.0, 
	 0.0, 4.81, 0.0};

    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    
    glDisable(GL_DEPTH_TEST);

    pixtoSpace = 10.0 / winX;

    /* draw the energy bar */


    if (energy > (MAXLIFE / 3))
	healthColor(SIGNGOOD, healthGreen);
    else if (energy > (MAXLIFE / 10))
	healthColor(SIGNWARNING, colorbrown); 
    else
	healthColor(SIGNFOE, colorred); 
	
    energyBar[2][0] = energyBar[3][0] = energy / maxEnergy() * 3 - 4;

    glPushAttrib(GL_POLYGON_BIT);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); 


   glBegin(GL_QUADS);
	glVertex3fv(energyBar[0]);
	glVertex3fv(energyBar[1]);
	glVertex3fv(energyBar[2]);
	glVertex3fv(energyBar[3]);
    glEnd(); 

    energyBar[2][0] = energyBar[3][0] = -1;


    glColor3fv(colorwhite);	
	
    glBegin(GL_LINE_LOOP);
	glVertex3fv(energyBar[0]);
	glVertex3fv(energyBar[1]);
	glVertex3fv(energyBar[2]);
	glVertex3fv(energyBar[3]);
    glEnd(); 

    /************************************************/
    /* draw energy bar for any target on the screen */
    /************************************************/

    drop = -0.25;	/* under the gauge */

    if (targets->next != NULL)
	{
	for(temptarget = targets->next; temptarget != NULL; temptarget = temptarget->next)
	    if ((fabs(temptarget->x) <= PLANESIZE) && (fabs(temptarget->z) <= PLANESIZE))
	    {
	    drop -=0.6;
    
	    glPushMatrix();
		glTranslatef(0, drop, 0);
    
		energy = temptarget->monster.energyRemaining;
    
		if (energy > (MAXLIFE / 3))
		    healthColor(SIGNGOOD, healthGreen);
		else if (energy > (MAXLIFE / 10))
		    healthColor(SIGNWARNING, colorbrown); 
		else
		    healthColor(SIGNFOE, colorred); 
		    
		if (energy > MAXLIFE)
		    energy = MAXLIFE;
		energyBar[2][0] = energyBar[3][0] = energy / MAXLIFE * 3 - 4;
	    

		glBegin(GL_QUADS);
		    glVertex3fv(energyBar[0]);
		    glVertex3fv(energyBar[1]);
		    glVertex3fv(energyBar[2]);
		    glVertex3fv(energyBar[3]);
		glEnd(); 

		energyBar[2][0] = energyBar[3][0] = -1;
	    
		glColor3fv(colorwhite);	
		    
		glBegin(GL_LINE_LOOP);
		    glVertex3fv(energyBar[0]);
		    glVertex3fv(energyBar[1]);
		    glVertex3fv(energyBar[2]);
		    glVertex3fv(energyBar[3]);
		glEnd(); 
    
	    glPopMatrix();
    
	    glPushMatrix();
		glTranslatef(-3.8,  4.4+drop,  0);
		
		if (temptarget->monster.human)
		    {
		    if (duoGame == DUEL)
			snprintf(duoText, sizeof(duoText), "%s: %d", T(player2), temptarget->monster.monsterScore);
		    else
			snprintf(duoText, sizeof(duoText), "%s", (duoGame == VERSUS) ? T(computer) : (duoGame == ALLY) ? T(ally) : T(player2));
		    DrawStr(strokeBase, duoText);
		    }
		else switch(temptarget->monster.monster)
		    {
		    case GOOGELON:  DrawStr(strokeBase,"Googelon");
				    break;
		    case TECHS:	    DrawStr(strokeBase,"Techs");
				    break;
		    case VAPOUR:    DrawStr(strokeBase,"Vapour");
				    break;
		    case FLUTTER:   DrawStr(strokeBase,"Flutter");
				    break;
		    case MEKAGON:   DrawStr(strokeBase,"Mekagon");
				    break;
		    case ARACHNA:   DrawStr(strokeBase,"Arachna");
				    break;
		    case FLORAX:    DrawStr(strokeBase,"Florax");
				    break;
		    case HYDRAX:    DrawStr(strokeBase,"Hydrax");
				    break;
		    case KONGAR:    DrawStr(strokeBase,"Kongar");
				    break;
		    case MORPHAX:   DrawStr(strokeBase,"Morphax");
				    break;
		    case MEDUSAR:   DrawStr(strokeBase,"Medusar");
				    break;
		    case GRANITOR:  DrawStr(strokeBase,"Granitor");
				    break;
		    case KRAKEN:    DrawStr(strokeBase,"Kraken");
				    break;
		    case VERMIS:    DrawStr(strokeBase,"Vermis");
				    break;
		    }
		glPopMatrix();
	    }	
	}
	
    /***************************/
    /* and the one of the boss */
    /***************************/

    if (bossHealth() >= 0)
	{
	drop -= 0.6;
	healthColor(SIGNFOE, colorred);
	glRectf(-4, 4.39 + drop, -4 + 3 * bossHealth(), 4.81 + drop);
	glColor3fv(colorwhite);
	glBegin(GL_LINE_LOOP);
	    glVertex2f(-4, 4.39 + drop);
	    glVertex2f(-1, 4.39 + drop);
	    glVertex2f(-1, 4.81 + drop);
	    glVertex2f(-4, 4.81 + drop);
	glEnd();
	drawTextAt(-3.8, 4.4 + drop, texts[TEXT_bossname + bossOfCity(currentLevel)][language]);
	}

    /*************************************/
    /* draw the gauge of special attacks */
    /*************************************/

    if (mode == PLAYMODE)
	{
	full = (powerGauge() >= FULLPOWER);
	glColor3fv(full ? coloryellow : colorblue);
	glRectf(-4, 4.17, -4 + 3 * powerGauge() / FULLPOWER, 4.31);
	glColor3fv(colorwhite);
	glBegin(GL_LINE_LOOP);
	    glVertex2f(-4, 4.17);
	    glVertex2f(-1, 4.17);
	    glVertex2f(-1, 4.31);
	    glVertex2f(-4, 4.31);
	glEnd();
	}

    /* the one of the second monster of the team, thinner */
    if (secondGauge() >= 0)
	{
	glColor3fv((secondGauge() >= FULLPOWER) ? coloryellow : colorblue);
	glRectf(-4, 4.07, -4 + 3 * secondGauge() / FULLPOWER, 4.13);
	glColor3fv(colorwhite);
	}

    glPopAttrib(); /* polygon drawing */

    if ((mode == PLAYMODE) && full)
	{
	glColor3fv(coloryellow);
	drawTextAt(-0.8, 4.1, keyName(ACTSPECIAL));
	if (secondReady())
	    drawTextAt(-0.4, 4.1, keyName(ACTSECOND));
	glColor3fv(colorwhite);
	}
 
    glPushMatrix();
	glTranslatef(-3.8,  4.45,  0);
	DrawStr(strokeBase, T(energy));
    glPopMatrix();

    /***********************/
    /* print out the score */
    /***********************/


    sprintf(textline, "%s:%1d", T(score), score);
    
    glPushMatrix();
	glTranslatef(1.8,  4.35,  0);
	DrawStr(strokeBase, textline);
    glPopMatrix();


    /*****************************************/
    /* print out the buildings left (-1=none) */
    /*****************************************/

    if (buildings >= 0)
	{
	sprintf(textline, "%s:%1d", T(buildings), buildings);

	glPushMatrix();
	    glTranslatef(1.8,  3.8,  0);
	    DrawStr(strokeBase, textline);
	glPopMatrix();
	}

    /**********************************************/
    /* print out the factor of the current combo  */
    /**********************************************/

    if ((buildings >= 0) && (comboFactor() > 1))
	{
	glColor3fv(coloryellow);
	sprintf(textline, "%s x%d", T(combo), comboFactor());
	drawTextAt(1.8, 3.25, textline);
	glColor3fv(colorwhite);
	}

    /****************************/
    /* print out the frame rate */
    /****************************/

#ifdef DEBUG
    sprintf(textline,  "%ld",  winX);

    glPushMatrix();
	glTranslatef(0,  4.4,  0);
	DrawStr(strokeBase, textline);
    glPopMatrix();
#endif

    if (paused && !pauseMenu() && !showSettings && !showControls)
	{
	glPushMatrix();
	    glTranslatef(-0.7,  4.6,  0);	
	    DrawStr(strokeBase, T(paused));
	glPopMatrix();

	}
	
    if (grabbed)
	{
	glPushMatrix();
	    glTranslatef(-0.85,  4.2,  0);	
	    DrawStr(strokeBase, T(grabbed));
	glPopMatrix();

	}
	
    glPopAttrib();
    }   

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void showScores(int itsChristmas, struct score* gscore, struct score* vscore,
		struct score* tscore, struct score* fscore, struct score* mscore,
		struct monsterInfo monster, int counter,
		float offsetX, int detail)
    {
    char textString[300];
    struct monsterInfo tempMonster;
    GLfloat lineWidthNow;
    int i;

static    float scoreBox[4][3] = {
	-1,  0.42, 7.1,
	-1, -1.0, 7.1,
	 1, -1.0, 7.1, 
	 1,  0.42, 7.1};

glPushAttrib(GL_DEPTH_BUFFER_BIT);

    /***********************************/
    /* these monsters are always alive */
    /***********************************/
   
    tempMonster 		= monster;
    tempMonster.energyRemaining = 100;
    tempMonster.monsterIsDead 	= 0;
    tempMonster.deadCount 	= 0;
        	
    /*************************************/
    /* draw transparent brown background */
    /*************************************/

    glColor4fv(colorbrown);

    glDisable(GL_DEPTH_TEST);

    if (detail == -1)
	{
	glBegin(GL_QUADS);
	    glVertex3fv(scoreBox[0]);
	    glVertex3fv(scoreBox[1]);
	    glVertex3fv(scoreBox[2]);
	    glVertex3fv(scoreBox[3]);
	glEnd();		
 	}
    else  if (detail == 0)
	{

	glBegin(GL_QUADS);
	    glVertex3fv(scoreBox[0]);
	    glVertex3fv(scoreBox[1]);
	    glVertex3fv(scoreBox[2]);
	    glVertex3fv(scoreBox[3]);
	glEnd();		
 	}
    else

	{
	glEnable(GL_BLEND);
	
	glBegin(GL_QUADS);
	    glVertex3fv(scoreBox[0]);
	    glVertex3fv(scoreBox[1]);
	    glVertex3fv(scoreBox[2]);
	    glVertex3fv(scoreBox[3]);
	glEnd();		
     
	glDisable(GL_BLEND);
	}

    /*****************/
    /* draw monsters */
    /*****************/

    if (detail != -1)
	glEnable(GL_DEPTH_TEST);

    glGetFloatv(GL_LINE_WIDTH, &lineWidthNow);
    glLineWidth(2.01);

	    
    glPushMatrix();
	glTranslatef(-0.8,  0.14,  7.2);
	glScalef(.2,  .2,  .2);
	drawMonster(tempMonster, counter, itsChristmas, detail);
    glPopMatrix();

    glPushMatrix();
	glTranslatef(-0.8,  -0.23,  7.2);
	glScalef(.2,  .2,  .2);
	drawVapour(tempMonster, itsChristmas, detail);
    glPopMatrix();
	
    glPushMatrix();
	glTranslatef(+.14,  0.1,  7.2);
	glScalef(.2,  .2,  .2);
	drawTechs(tempMonster, detail);
    glPopMatrix();

    glPushMatrix();
	glTranslatef(+.14,  -0.26,  7.2);
	glScalef(.2,  .2,  .2);
	drawFlutter(tempMonster, counter, itsChristmas, offsetX, OMNISCIENTVIEW, detail);
    glPopMatrix();

    glPushMatrix();
	glTranslatef(-0.8,  -0.62,  7.2);
	glScalef(.2,  .2,  .2);
	drawMekagon(tempMonster, counter, detail);
    glPopMatrix();

    glPushMatrix();
	glTranslatef(+.06,  -0.58,  7.2);
	glScalef(.12,  .12,  .12);
	drawArachna(tempMonster, detail);
    glPopMatrix();

    glLineWidth(lineWidthNow);


    /*************/
    /* draw text */
    /*************/

    glColor3fv(colorwhite); 

   glDisable(GL_DEPTH_TEST);

    glPushMatrix();
	glTranslatef(-2,  1.4,  0);
	DrawStr(strokeBase, T(highscores));
    glPopMatrix();


    /*************************************/


    if (gscore[0].number > -1)
        {
	sprintf(textString, "%5d %s", gscore[0].number, gscore[0].name); 
	glPushMatrix();
	    glTranslatef(-4,  0.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
        }
    else
	{
	sprintf(textString, " %s", T(none)); 	
 
    glPushMatrix();
	    glTranslatef(-4,  0.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
    
    if (gscore[1].number > -1)
        {
	sprintf(textString, "%5d %s", gscore[1].number, gscore[1].name); 
	glPushMatrix();
	    glTranslatef(-4,  0,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
       }
    
    if (gscore[2].number > -1)
        {
	sprintf(textString, "%5d %s", gscore[2].number, gscore[2].name); 
	glPushMatrix();
	    glTranslatef(-4,  -0.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
        }

    /*************************************/

    if (vscore[0].number > -1)
        {
	sprintf(textString, "%5d %s", vscore[0].number, vscore[0].name); 
	glPushMatrix();
	    glTranslatef(-4,  -1.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
    else
	{
	sprintf(textString, " %s", T(none));
	glPushMatrix();
	    glTranslatef(-4,  -1.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
	
    if (vscore[1].number > -1)
        {
	sprintf(textString, "%5d %s", vscore[1].number, vscore[1].name); 
	glPushMatrix();
	    glTranslatef(-4,  -2,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}

    if (vscore[2].number > -1)
        {
	sprintf(textString, "%5d %s", vscore[2].number, vscore[2].name); 
	glPushMatrix();
	    glTranslatef(-4,  -2.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
	
    /*************************************/

    if (tscore[0].number > -1)
        {
	sprintf(textString, "%5d %s", tscore[0].number, tscore[0].name); 
	glPushMatrix();
	    glTranslatef(0.6,  0.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
    else
	{
	sprintf(textString, " %s", T(none));
	glPushMatrix();
	    glTranslatef(0.6,  0.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
	
   if (tscore[1].number > -1)
        {
	sprintf(textString, "%5d %s", tscore[1].number, tscore[1].name); 
	glPushMatrix();
	    glTranslatef(0.6,  0,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
	
   if (tscore[2].number > -1)
        {
	sprintf(textString, "%5d %s", tscore[2].number, tscore[2].name); 
	glPushMatrix();
	    glTranslatef(0.6,  -0.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
	
    /*************************************/

    showColumn(mscore, -4);
    showColumn(S, 0.6);

    /* no room for more than its best one */
    if (W[0].number > -1)
	{
	snprintf(textString, sizeof(textString), "Vermis: %d %s", W[0].number, W[0].name);
	showSmall(-4, -4.7, textString);
	}
    if (L[0].number > -1)
	{
	snprintf(textString, sizeof(textString), "Florax: %d %s", L[0].number, L[0].name);
	showSmall(-4, -5.02, textString);
	}
    if (Y[0].number > -1)
	{
	snprintf(textString, sizeof(textString), "Hydrax: %d %s", Y[0].number, Y[0].name);
	showSmall(-0.3, -5.02, textString);
	}
    if (A[0].number > -1)
	{
	snprintf(textString, sizeof(textString), "Kongar: %d %s", A[0].number, A[0].name);
	showSmall(3.4, -4.7, textString);
	}
    if (morphScores[0].number > -1)
	{
	snprintf(textString, sizeof(textString), "Morphax: %d %s", morphScores[0].number, morphScores[0].name);
	showSmall(3.4, -5.02, textString);
	}
    if (jellyScores[0].number > -1)
	{
	snprintf(textString, sizeof(textString), "Medusar: %d %s", jellyScores[0].number, jellyScores[0].name);
	showSmall(-4, -5.34, textString);
	}
    if (stoneScores[0].number > -1)
	{
	snprintf(textString, sizeof(textString), "Granitor: %d %s", stoneScores[0].number, stoneScores[0].name);
	showSmall(-0.3, -5.34, textString);
	}
    if (K[0].number > -1)
	{
	snprintf(textString, sizeof(textString), "Kraken: %d %s", K[0].number, K[0].name);
	showSmall(-0.3, -4.7, textString);
	}

    /*************************************/

    if (fscore[0].number > -1)
        {
	sprintf(textString, "%5d %s", fscore[0].number, fscore[0].name); 
	glPushMatrix();
	    glTranslatef(0.6,  -1.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
    else
	{
	sprintf(textString, " %s", T(none));
	glPushMatrix();
	    glTranslatef(0.6,  -1.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}

    if (fscore[1].number > -1)
        {
	sprintf(textString, "%5d %s", fscore[1].number, fscore[1].name); 
	glPushMatrix();
	    glTranslatef(0.6,  -2,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}
	
    if (fscore[2].number > -1)
        {	
	sprintf(textString, "%5d %s", fscore[2].number, fscore[2].name); 
	glPushMatrix();
	    glTranslatef(0.6,  -2.5,  0);
	    DrawStr(strokeBase, textString);
	glPopMatrix();
	}

    glPopAttrib();
    }
    
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* draw one or two centered lines of text in a box; line2 may be NULL */

static void showLines(char ** lines, int count, int detail)
{
    float width, height;
    int i, longest = 0;

    for (i = 0; i < count; i++)
	if ((int) strlen(lines[i]) > longest)
	    longest = strlen(lines[i]);

    width  = longest * CHARWIDTH * 0.5 + 0.7;
    height = count * 0.4 + 0.5;

    glPushAttrib(GL_DEPTH_BUFFER_BIT);

    glDisable(GL_DEPTH_TEST);

    drawBox(-width, width, -height, height, detail);

    glColor3fv(colorwhite);

    for (i=0; i<count; i++)
	{
	glPushMatrix();
	    glTranslatef(strlen(lines[i]) * CHARWIDTH * -0.5,
			 (count - 1) * 0.4 - i * 0.8 - 0.18,  0);
	    DrawStr(strokeBase, lines[i]);
	glPopMatrix();
	}

    glPopAttrib();
}

void showMessage(char * line1, char * line2, int detail)
{
    char * lines[2];

    lines[0] = line1;
    lines[1] = line2;
    showLines(lines, (line2 != NULL) ? 2 : 1, detail);
}

/* a medal as big as a letter */

static void drawMedal(int medal, float x, float y)
{
    static const float colors[][3] = {{0, 0, 0}, {0.75, 0.42, 0.15}, {0.8, 0.82, 0.86}, {1, 0.82, 0.1}};
    int i;

    if (medal == NOMEDAL)
	return;

    glColor3f(0.8, 0.1, 0.1);
    glBegin(GL_TRIANGLES);
	glVertex2f(x - 0.15, y + 0.42);
	glVertex2f(x, y + 0.12);
	glVertex2f(x + 0.15, y + 0.42);
    glEnd();

    glColor3fv(colors[medal]);
    glBegin(GL_TRIANGLE_FAN);
	glVertex2f(x, y + 0.08);
	for (i = 0; i <= 12; i++)
	    glVertex2f(x + 0.17 * cos(i * TWOPI / 12), y + 0.08 + 0.17 * sin(i * TWOPI / 12));
    glEnd();
}

/* the city has just been destroyed */

void showCityDestroyed(char * name, int bonus, int detail)
{
    char line1[80], line2[40], line3[60];
    char * lines[3];

    snprintf(line1, sizeof(line1), "%s %s", name, T(citydestroyed));
    snprintf(line2, sizeof(line2), "%s +%d", T(bonus), bonus);

    if (cityMedal == NOMEDAL)
	{
	showMessage(line1, line2, detail);
	return;
	}

    snprintf(line3, sizeof(line3), (medalPoints() > 0) ? "%s +%d" : "%s",
	     texts[TEXT_medal_bronze + cityMedal - BRONZE][language], medalPoints());
    lines[0] = line1;
    lines[1] = line2;
    lines[2] = line3;
    showLines(lines, 3, detail);

    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_ENABLE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    drawMedal(cityMedal, strlen(line3) * CHARWIDTH * -0.5 - 0.35, -0.96);
    glPopAttrib();
}

/* the number of the wave, in a box when it starts or below the score */

/* in the city of the day, compared with the best game */

void showGhostLead(void)
{
    char line[40];
    int lead;

    if (!ghostLead(&lead))
	return;
    snprintf(line, sizeof(line), "%s: %s%d", T(ghost), (lead > 0) ? "+" : "", lead);
    if (lead >= 0)
	glColor3f(0.5, 0.95, 1);
    else
	glColor3f(1, 0.7, 0.5);
    drawTextAt(1.8, 2.7, line);
    glColor3fv(colorwhite);
}

void showWave(int wave, int starts, int detail)
{
    char line[40];

    snprintf(line, sizeof(line), "%s %d", T(wave), wave);

    if (starts)
	showMessage(line, NULL, detail);
    else
	{
	glColor3fv(colorwhite);
	if (mode == PLAYMODE)
	    drawTextAt(1.8, 2.7, line);
	else
	    drawTextAt(-4.25, -5, line);
	}
}

void showBossMessage(int boss, int detail)
{
    showMessage(texts[TEXT_boss + boss][language], texts[TEXT_weak + boss][language], detail);
}

/* the effects of the items, with the seconds left */

/* one star for each level of the alert, under the time */

static void showAlert(void)
{
    float x, r;
    int i, j;

    for (i = 0; i < MAXALERT; i++)
	{
	x = -0.5 + 0.42 * i;
	if (i < alertLevel())
	    glColor3f(1, 0.75, 0);
	else
	    glColor3f(0.45, 0.45, 0.5);

	glBegin((i < alertLevel()) ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
	if (i < alertLevel())
	    glVertex2f(x, 4.0);
	for (j = 0; j <= 10; j++)
	    {
	    r = (j % 2) ? 0.075 : 0.18;
	    glVertex2f(x + r * sin(j * PI / 5), 4.0 + r * cos(j * PI / 5));
	    }
	glEnd();
	}
    glColor3fv(colorwhite);
}

static void showPlayerEffects(void);

/* two beams push each other: who is ahead, and what to do */

void showClash(void)
{
    char line[60];

    if (!clashing())
	return;
    snprintf(line, sizeof(line), T(clash), !twoHumans() ? keyName(ACTFIRE) : "...");
    glColor3fv(coloryellow);
    drawTextAt(strlen(line) * CHARWIDTH * -0.5, 2.0, line);
    glColor3f(0.2, 0.5, 1);
    glRectf(-3, 1.4, 3 * clashBalance(), 1.7);
    glColor3f(0.9, 0.2, 0.1);
    glRectf(3 * clashBalance(), 1.4, 3, 1.7);
    glColor3fv(colorwhite);
    glBegin(GL_LINE_LOOP);
	glVertex2f(-3, 1.4);
	glVertex2f(3, 1.4);
	glVertex2f(3, 1.7);
	glVertex2f(-3, 1.7);
    glEnd();
}

static void drawDisc(float x, float y, int full)
{
    int i;

    glColor3fv(full ? coloryellow : colorwhite);
    glBegin(full ? GL_POLYGON : GL_LINE_LOOP);
    for (i = 0; i < 12; i++)
	glVertex2f(x + 0.13 * cos(i * TWOPI / 12), y + 0.13 * sin(i * TWOPI / 12));
    glEnd();
    glColor3fv(colorwhite);
}

void showEffects(void)
{
    char line[40];

    /* what is left for the secondary objectives of the city */
    if (timeLeft() > 0)
	{
	snprintf(line, sizeof(line), "%d:%02d", timeLeft() / 60, timeLeft() % 60);
	glColor3fv(colorwhite);
	drawTextAt(-0.7, 4.4, line);
	}
    if (modeClock() >= 0)
	drawTextAt(-0.7, 4.4, showTime(modeClock()));
    if (scenarioScore() != NULL)
	drawTextAt(-0.7, 3.3, scenarioScore());
    if (trekking())
	{
	snprintf(line, sizeof(line), "%d/%d", trekDone() + 1, trekLegs());
	drawTextAt(-0.7, 4.4, line);
	}
    if (racing())
	{
	snprintf(line, sizeof(line), "%d/%d", gatesPassed(0), gatesInAll());
	drawTextAt(-0.7, 3.85, line);
	}
    if (golfing())
	{
	snprintf(line, sizeof(line), T(golfscore), golfStrokes());
	drawTextAt(-0.9, 4.4, line);
	snprintf(line, sizeof(line), "par %d", golfPar());
	drawTextAt(-0.9, 3.85, line);
	}
    if (comesBack())
	{
	glColor3f(1, 0.85, 0.1);
	snprintf(line, sizeof(line), "%d", summiting() ? summitTime(0) : territory(0));
	drawTextAt(-0.2 - strlen(line) * CHARWIDTH, 3.85, line);
	glColor3f(0.3, 0.7, 1);
	snprintf(line, sizeof(line), "%d", summiting() ? summitTime(1) : territory(1));
	drawTextAt(0.4, 3.85, line);
	glColor3fv(colorwhite);
	}
    if (stillUnhurt())
	{
	glColor3fv(coloryellow);
	glBegin(GL_LINES);
	    glVertex2f(-2.5, 4.39);
	    glVertex2f(-2.5, 4.81);
	glEnd();
	}
    glColor3fv(colorwhite);

    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    if (!withoutArmy())
	showAlert();
    showClash();
    showShop();
    showTraining();
    glPopAttrib();

    /* a disc for each round which was won */
    if (arenaGame)
	{
	int i;

	for (i = 0; i < 4; i++)
	    drawDisc(-0.4 + 0.4 * (i % 2), (i < 2) ? 4.55 : 4.1, arenaWins(i / 2) > (i % 2));
	}

    textSize = bigText ? BIGTEXT : 1;
    showPlayerEffects();
    if (challengeGame)
	{
	challengeProgress(line, sizeof(line));
	glColor3fv(coloryellow);
	drawTextAt(-4.8, 3.1, line);
	glColor3fv(colorwhite);
	}

    if ((chapterLine() != NULL) && !onHold())
	{
	glColor3fv(coloryellow);
	drawTextAt(-4.8, bigText ? 3.2 : 3.1, chapterLine());
	glColor3fv(colorwhite);
	}
    if ((missionText() != NULL) && !onHold())
	{
	glColor3fv(coloryellow);
	drawTextAt(-4.8, bigText ? 3.2 : 3.1, missionText());
	glColor3fv(colorwhite);
	}

    if ((eggText() != NULL) && !onHold())
	{
	glColor3f(0.6, 1, 0.6);
	drawTextAt(-4.8, 2.2, eggText());
	glColor3fv(colorwhite);
	}

    if (missileTime() > 0)
	{
	snprintf(line, sizeof(line), T(missilein), missileTime());
	glColor3f(1, (missileTime() < 10) && (missileTime() % 2) ? 1 : 0.2, 0.1);
	drawTextAt(strlen(line) * CHARWIDTH * textSize * -0.5, bigText ? 2.1 : 2.3, line);
	glColor3fv(colorwhite);
	}

    if (breathLeft() > 0)
	{
	snprintf(line, sizeof(line), "%s %d%%", T(air), breathLeft());
	glColor3f(0.5, 0.8, 1);
	drawTextAt(-4.8, 3.6, line);
	glColor3fv(colorwhite);
	}

    if ((currentNews() != NULL) && !onHold())
	{
	glColor3f(1, 0.75, 0);
	drawTextAt(strlen(currentNews()) * CHARWIDTH * textSize * -0.5, 2.7, (char *) currentNews());
	glColor3fv(colorwhite);
	}
    textSize = 1;
}

static void showPlayerEffects(void)
{
    char line[40];
    int seconds = (itemEffect(ITEMSPEED) + 24) / 25;

    if (seconds > 0)
	{
	snprintf(line, sizeof(line), "%s %d", T(speed), seconds);
	glColor3fv(coloryellow);
	drawTextAt(1.8, 2.15, line);
	}

    seconds = (itemEffect(ITEMSHIELD) + 24) / 25;
    if (seconds > 0)
	{
	snprintf(line, sizeof(line), "%s %d", T(shield), seconds);
	glColor3f(0.4, 0.8, 1);
	drawTextAt(1.8, 1.6, line);
	}

    if (mutationName() != NULL)
	{
	glColor3f(0.4, 1, 0.2);
	drawTextAt(1.8, 0.5, (char *) mutationName());
	}

    seconds = (rageTime() + 24) / 25;
    if (seconds > 0)
	{
	snprintf(line, sizeof(line), "%s %d", T(rage), seconds);
	glColor3f(1, 0.3, 0.1);
	drawTextAt(1.8, 1.05, line);
	}

    glColor3fv(colorwhite);
}

/* the keys of both players, at the beginning of the game */

void showDuoHelp(int detail)
{
    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    drawBox(-5, 2.6, -4.9, -3.1, detail);
    glColor3f(1, 0.9, 0.1);
    drawTextAt(-4.8, -3.55, T(duohelp1));
    drawTextAt(-4.8, -4.0, T(duohelp2));
    glColor3f(0.4, 0.8, 1);
    drawTextAt(-4.8, -4.7, T(duohelp3));
    glColor3fv(colorwhite);
    glPopAttrib();
}

/* an advice for the first games, at the bottom left; | ends a line */

void showHint(int hint, int detail)
{
    static const int keys[NUMHINTS][2] = {
	{ACTFORWARD}, {ACTLEFT, ACTRIGHT}, {ACTFIRE}, {0}, {0}, {0}, {ACTMELEE}, {ACTGRAB}, {0}, {ACTSPECIAL}};
    char text[160], names[64], * second;
    int length;

    /* two keys, or the arrows if the player has chosen none */
    snprintf(names, sizeof(names), "%s", keyName(keys[hint][0]));
    if ((keys[hint][1] != 0) && (actionKey(keys[hint][1]) != 0))
	{
	length = strlen(names);
	snprintf(names + length, sizeof(names) - length, ", %s", keyName(keys[hint][1]));
	}
    snprintf(text, sizeof(text), texts[TEXT_hint_move + hint][language], names);

    second = strchr(text, '|');
    if (second != NULL)
	*second++ = '\0';
    length = strlen(text);
    if ((second != NULL) && ((int) strlen(second) > length))
	length = strlen(second);

    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glPushMatrix();
    if (bigText)
	{
	glTranslatef(-5, -4.9, 0);
	glScalef(BIGTEXT, BIGTEXT, 1);
	glTranslatef(5, 4.9, 0);
	}
    drawBox(-5, -4.6 + length * CHARWIDTH, -4.9, (second != NULL) ? -3.7 : -4.2, detail);
    glColor3fv(coloryellow);
    drawTextAt(-4.8, (second != NULL) ? -4.15 : -4.7, text);
    if (second != NULL)
	drawTextAt(-4.8, -4.7, second);
    glPopMatrix();
    glColor3fv(colorwhite);
    glPopAttrib();
}

/* the scores on the screen are not those of the campaign */

void showModeTitle(void)
{
    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glColor3fv(coloryellow);
    drawTextAt(strlen(texts[TEXT_campaign + gameMode][language]) * CHARWIDTH * -0.5, -4.9,
	       texts[TEXT_campaign + gameMode][language]);
    glColor3fv(colorwhite);
    glPopAttrib();
}

/* the value of an option, as text */

static char * optionText(int option)
{
    static char volume[16];
    int value = optionValue(option);

    switch (option)
	{
	case OPTSOUND:
	case OPTMUSIC:
#ifdef SOUND
	    snprintf(volume, sizeof(volume), "%d", value);
	    return(volume);
#else
	    return("-");
#endif
	case OPTDIFFICULTY: return(TDIFFICULTY(value));
	case OPTDETAIL:	    return((value == -1) ? T(vectors) : (value == 0) ? T(low) :
				   (value == 1) ? T(medium) : T(high));
	case OPTSTYLE:	    return(texts[TEXT_style_none + value][language]);
	case OPTLANGUAGE:   return(T(languagename));
	case OPTFLASH:	    return(value ? T(yes) : T(weakshake));
	case OPTSHAKE:	    return((value == 0) ? T(no) : (value < MAXSHAKING) ? T(weakshake) : T(yes));
	}
    return(value ? T(yes) : T(no));
}

/* the screen where the player changes the options */

void showSettingsScreen(int selected, int detail)
{
    char line[80];
    int i;

    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);

    drawBox(-5, 5, -4.6, 3, detail);

    glColor3fv(colorwhite);
    drawTextAt(strlen(T(settings)) * CHARWIDTH * -0.5, 2.3, T(settings));

    for (i = 0; i < NUMOPTIONS; i++)
	{
	if ((i == OPTDIFFICULTY) && (mode == PLAYMODE))
	    glColor3fv(colorgrey2);
	else
	    glColor3fv((i == selected) ? coloryellow : colorwhite);
	drawTextAt(-4.5, OPTIONTOP - OPTIONSTEP * i, texts[TEXT_option_difficulty + i][language]);
	snprintf(line, sizeof(line), (i == selected) ? "< %s >" : "  %s", optionText(i));
	drawTextAt(0.8, OPTIONTOP - OPTIONSTEP * i, line);
	}

    glColor3fv(colorwhite);
    drawTextAt(strlen(T(settingshelp)) * CHARWIDTH * -0.5, -4.35, T(settingshelp));

    glPopAttrib();
}

/* the two roads of the map, under it */

void showMapTexts(int road, int detail)
{
    char line[80];
    int i;

    drawBox(-5, 5, -3.2, 3.1, detail);
    glColor3fv(colorwhite);
    drawTextAt(strlen(T(map)) * CHARWIDTH * -0.5, 2.4, T(map));

    for (i = 0; i < 2; i++)
	{
	glColor3fv((i == road) ? coloryellow : colorwhite);
	snprintf(line, sizeof(line), "%d %s: %s", i + 1, i ? T(hardroad) : T(easyroad), levelNames[roadCity(i)]);
	drawTextAt(-4.6, -0.6 - 0.95 * i, line);
	glColor3fv((i == road) ? colorwhite : colorgrey2);
	if (trekking())
	    drawTextAt(-4.1, -1.02 - 0.95 * i, trekReward(i));
	else
	    drawTextAt(-4.1, -1.02 - 0.95 * i, i ? T(hardreward) : T(easyreward));
	}
    glColor3fv(colorwhite);
    drawTextAt(strlen(T(maphelp)) * CHARWIDTH * -0.5, -2.8, T(maphelp));
}

/* what the texts of the shop are written on */

void showPanel(float left, float right, float bottom, float top, int detail)
{
    drawBox(left, right, bottom, top, detail);
}

/* in the middle of the screen */

void showTitle(float y, char * line)
{
    drawTextAt(strlen(line) * CHARWIDTH * -0.5, y, line);
}

/* centered, and narrower if it is too long */

void showFitted(float x, float y, float width, char * line)
{
    float full = strlen(line) * CHARWIDTH, size = (full > width) ? width / full : 1;

    glPushMatrix();
	glTranslatef(x - full * size / 2, y, 0);
	glScalef(size, (size + 1) / 2, 1);
	DrawStr(strokeBase, line);
    glPopMatrix();
}

/* smaller than the other texts */

void showSmall(float x, float y, char * line)
{
    glPushMatrix();
	glTranslatef(x, y, 0);
	glScalef(0.7, 0.7, 1);
	DrawStr(strokeBase, line);
    glPopMatrix();
}

/* narrower if it is too long */

void showFittedSmall(float x, float y, float width, char * line)
{
    float full = 0.7 * strlen(line) * CHARWIDTH;

    glPushMatrix();
	glTranslatef(x, y, 0);
	glScalef(0.7 * ((full > width) ? width / full : 1), 0.7, 1);
	DrawStr(strokeBase, line);
    glPopMatrix();
}

/* centered, and small enough for its neighbours */

void showMapName(float x, float y, char * name)
{
    glPushMatrix();
	glTranslatef(x - strlen(name) * CHARWIDTH * 0.225, y, 0);
	glScalef(0.45, 0.55, 1);
	DrawStr(strokeBase, name);
    glPopMatrix();
}

/* the improvements offered between two cities */

void showUpgrades(int detail)
{
    char line[80];
    int i, j;

    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);

    drawBox(-5, 5, -3.2, 2.6, detail);

    glColor3fv(colorwhite);
    snprintf(line, sizeof(line), "%s", warGame ? T(warstudy) : T(evolution));
    drawTextAt(strlen(line) * CHARWIDTH * -0.5, 1.9, line);

    for (i = 0; i < NUMUPGRADES; i++)
	{
	float y = 0.9 - 0.7 * i;

	int level = warGame ? research[i] : upgrades[i];

	if (level >= MAXUPGRADE)
	    glColor3fv(colorgrey2);
	else
	    glColor3fv((i == upgradeLine) ? coloryellow : colorwhite);
	snprintf(line, sizeof(line), "%d %s", i + 1, texts[(warGame ? TEXT_study_money : TEXT_upgrade_energy) + i][language]);
	drawTextAt(-4.6, y, line);

	/* one square for each level, filled when it is acquired */
	for (j = 0; j < MAXUPGRADE; j++)
	    {
	    glBegin((j < level) ? GL_QUADS : GL_LINE_LOOP);
	    glVertex2f(3.2 + j * 0.55, y);
	    glVertex2f(3.6 + j * 0.55, y);
	    glVertex2f(3.6 + j * 0.55, y + 0.4);
	    glVertex2f(3.2 + j * 0.55, y + 0.4);
	    glEnd();
	    }
	}

    glColor3fv(colorwhite);
    drawTextAt(strlen(T(evolutionhelp)) * CHARWIDTH * -0.5, -2.7, T(evolutionhelp));

    glPopAttrib();
}

/* the screen where the player chooses the keys */

void showControlsScreen(int selected, int waiting, int detail)
{
    char line[80];
    int i, rows = (NUMACTIONS + 1) / 2;

    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);

    drawBox(-5, 5, -4.6, 3, detail);

    glColor3fv(colorwhite);
    drawTextAt(strlen(T(choosekeys)) * CHARWIDTH * -0.5, 2.3, T(choosekeys));

    for (i = 0; i < NUMACTIONS; i++)
	{
	snprintf(line, sizeof(line), "%s: %s", TACTION(i),
		 (waiting && (i == selected)) ? "?" : keyName(i));
	glColor3fv((i == selected) ? coloryellow : colorwhite);
	drawTextAt((i < rows) ? -4.7 : 0.4, 1.65 - 0.365 * (i % rows), line);
	}

    glColor3fv(colorwhite);
    drawTextAt(strlen(T(keyshelp1)) * CHARWIDTH * -0.5, -3.7, T(keyshelp1));
    drawTextAt(strlen(T(keyshelp2)) * CHARWIDTH * -0.5, -4.25, T(keyshelp2));

    glPopAttrib();
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* draw list of views/options/controls)                          */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void showText2(long winX, int soundOn, int noSound, int musicOn, 
		int mode3D, int no3D, int detail, int paused,
		int itsChristmas, int ptrGrab)
    {
    float pixtoSpace;
    float right;
    int garbage;



    glPushAttrib(GL_DEPTH_BUFFER_BIT);
    
    pixtoSpace = 3.0/ winX;
          
    glDisable(GL_DEPTH_TEST);


    if (itsChristmas)
	glColor3fv(planeGreen); 
    else
	glColor3fv(coloryellow); 

    /*********/
    /* views */
    /*********/

    glPushMatrix();
	glTranslatef(-5.0,  +0.7,  0);
	DrawStr(strokeBase, T(views));
    glPopMatrix();

    glPushMatrix();
	glTranslatef(-4.8,  0.2,  0);
	DrawStr(strokeBase, "1");
	
	glTranslatef(0.2,  0,  0);
	DrawStr(strokeBase, T(views1));
    glPopMatrix();
    
    glPushMatrix();
	glTranslatef(-4.8,  -0.3,  0);
	DrawStr(strokeBase, "2");
	
	glTranslatef(0.2,  0,  0);	
	DrawStr(strokeBase, T(views2));
    glPopMatrix();    
    
    glPushMatrix();
	glTranslatef(-4.8,  -0.8,  0);
	DrawStr(strokeBase, "3");
	
	glTranslatef(0.2,  0,  0);
	DrawStr(strokeBase, T(views3));
    glPopMatrix();    



    /************/
    /* controls */
    /************/

    if (mode3D)
	right = 0.2;
    else
	right = -1.0;


    glPushMatrix();
	glTranslatef(right+0.3,  -2,  0);
	DrawStr(strokeBase, T(controls));
    glPopMatrix();

    glPushMatrix();
	glTranslatef(right + 0.5,  -2.5,  0);
	DrawStr(strokeBase, T(mouse_keys));
    glPopMatrix();
    glPushMatrix();
	glTranslatef(right + 4.1,  -2.5,  0);
	DrawStr(strokeBase, T(move));
    glPopMatrix();
	

    glPushMatrix();
	glTranslatef(right + 0.5,  -3,  0);
	DrawStr(strokeBase, keyName(ACTFIRE));
    glPopMatrix();
    glPushMatrix();
	glTranslatef(right + 4.1,  -3,  0);
	DrawStr(strokeBase, T(attack));
    glPopMatrix();
   

    glPushMatrix();
	glTranslatef(right+0.5,  -3.5,  0);
	snprintf(textline, sizeof(textline), "%s ", keyName(ACTLOOKUP));
	strcat(textline, keyName(ACTLOOKDOWN));
	DrawStr(strokeBase, textline);
    glPopMatrix();
    glPushMatrix();
	glTranslatef(right + 3.25,  -3.5,  0);
	DrawStr(strokeBase, T(tilthead));
    glPopMatrix();


    glPushMatrix();
	glTranslatef(right+0.5,  -4,  0);
	for (garbage = ACTVIEWUP, textline[0] = 0; garbage <= ACTVIEWRIGHT; garbage++)
	    strcat(textline, keyName(garbage));
	DrawStr(strokeBase, textline);
    glPopMatrix();
    glPushMatrix();
	glTranslatef(right+1.5,  -4,  0);
	DrawStr(strokeBase,  T(rotate));
    glPopMatrix();

    /***********/
    /* options */
    /***********/


    glPushMatrix();
	glTranslatef(-5,  -2,  0);
	DrawStr(strokeBase, T(options));
    glPopMatrix();



    glPushMatrix();
	glTranslatef(-4.8,  -2.5,  0);
	DrawStr(strokeBase, keyName(ACTDETAIL));

	glTranslatef(0.2,  0,  0);
	DrawStr(strokeBase,  T(detail));
    glPopMatrix();
    glPushMatrix();
	glTranslatef(-2.65,  -2.5,  0);
	switch (detail) {
	case -1:
	    DrawStr(strokeBase, T(linstring));
	    break;
	case 0:
	    DrawStr(strokeBase, T(lowstring));
	    break;
	case 1:
	    DrawStr(strokeBase, T(medstring));
	    break;
	case 2:
	    DrawStr(strokeBase, T(highstring));
	    break;
	}
    glPopMatrix();
    
    


    glPushMatrix();
	glTranslatef(-4.8,  -3,  0);
	DrawStr(strokeBase, keyName(ACTSOUND));

	glTranslatef(0.2,  0,  0);
	DrawStr(strokeBase,  T(sound));
    glPopMatrix();

    glPushMatrix();
	glTranslatef(-2.65,  -3,  0);

	if (noSound)
	    DrawStr(strokeBase,T(unavailablestring));
	else
	    soundOn ? DrawStr(strokeBase,T(onstring)) : DrawStr(strokeBase,T(offstring));
    glPopMatrix();


    glPushMatrix();
	glTranslatef(-4.8,  -3.5,  0);
	DrawStr(strokeBase, keyName(ACTMUSIC));

	glTranslatef(0.2,  0,  0);
	DrawStr(strokeBase,  T(music));
    glPopMatrix();

    glPushMatrix();
	glTranslatef(-2.65,  -3.5,  0);

	if (noSound)
	    DrawStr(strokeBase,T(unavailablestring));
	else
	    musicOn ? DrawStr(strokeBase,T(onstring)) : DrawStr(strokeBase,T(offstring));
    glPopMatrix();
	
	
    glPushMatrix();
	glTranslatef(-4.8,  -4,  0);
	DrawStr(strokeBase, keyName(ACTPAUSE));

	glTranslatef(0.2,  0,  0);
	DrawStr(strokeBase,  T(pause));
    glPopMatrix();

    glPushMatrix();
	glTranslatef(-2.65,  -4,  0);
	paused ? DrawStr(strokeBase,T(onstring)) : DrawStr(strokeBase,T(offstring));
    glPopMatrix();


    glPushMatrix();
	glTranslatef(-4.8,  -4.5,  0);
	DrawStr(strokeBase, "g");

	glTranslatef(0.2,  0,  0);
	DrawStr(strokeBase,  T(grab));
    glPopMatrix();

    glPushMatrix();
	glTranslatef(-2.65,  -4.5,  0);

#ifdef MACVERSION
	    DrawStr(strokeBase,T(unavailablestring));
#else
	ptrGrab ? DrawStr(strokeBase,T(onstring)) :
		  DrawStr(strokeBase,T(offstring));
#endif
    glPopMatrix();

    garbage = no3D;
/* someday the 3D from the Original GL version will return in
 * the OpenGL version ... but not yet

    glPushMatrix();
	glTranslatef(-4.8,  -4.5,  0);
	DrawStr(strokeBase, "v");

	glTranslatef(0.2,  0,  0);
	DrawStr(strokeBase,  str_video);
    glPopMatrix();

    glPushMatrix();
	glTranslatef(-2.65, -4.5,  0);

	if (no3D)
	    DrawStr(strokeBase,T(unavailablestring));
	else
	    mode3D ? DrawStr(strokeBase,T(onstring)) : DrawStr(strokeBase,T(offstring));

    glPopMatrix();
*/

    glPushMatrix();
	glTranslatef(-4.8,  -5,  0);
	DrawStr(strokeBase, "h");

	glTranslatef(0.2,  0,  0);
	DrawStr(strokeBase,  T(showcase));
    glPopMatrix();

#ifndef SGIVERSION
    glPushMatrix();
	glTranslatef(-2.65,  -5,  0);

	DrawStr(strokeBase,T(unavailablestring));

    glPopMatrix();
#endif

    glPopAttrib();
    }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* draw the 'andy johnson's battalion' title                     */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void showText3(int detail)
    {


    /************************/
    /* print battalion logo */
    /************************/

    if (detail > 0)
	glCallList(titleObj);
    else if (detail == 0)
	glCallList(titleObjOO);
    else if (detail == -1)
	{
	glPushAttrib(GL_POLYGON_BIT);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	
	glCallList(titleObjOOO);
	
	glPopAttrib();
	}
	
    glColor3fv(colorwhite); 

    /**************************/
    /* print "andy johnsons'" */
    /**************************/

    glPushMatrix();
	glTranslatef(1.6 ,  +3.85,  0);
	glScalef(0.57, 0.83, 1);
	DrawStr(strokeBase,  T(andy));
    glPopMatrix();

    /************************/
    /* print version number */
    /************************/

	    glPushAttrib(GL_DEPTH_BUFFER_BIT);
		glDisable(GL_DEPTH_TEST);

    glPushMatrix();
	glTranslatef(3.5,  -5.1,  0);
	glScalef(0.75, 0.75, 1);
	DrawStr(strokeBase,  T(version));
    glPopMatrix();

glPopAttrib();
   }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* draw 'press spacebar to begin'                                */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void showText4()
    {


    glColor3fv(colorwhite); 

    glPushMatrix();
	glTranslatef(-3.85,  2.3,  0);
	DrawStr(strokeBase,  T(space));
    glPopMatrix();
    }

/* a monster in the list, with its key */

void showName(float x, float y, int monster, int chosen)
{
    static const int names[NUMMONSTERS] = {TEXT_googelon, TEXT_vapour, TEXT_techs, TEXT_flutter, TEXT_mekagon,
	TEXT_arachna, TEXT_vermis, TEXT_florax, TEXT_kraken, TEXT_hydrax, TEXT_kongar, TEXT_morphax, TEXT_medusar, TEXT_granitor};

    glColor3fv(chosen ? coloryellow : colorwhite);
    glPushMatrix();
	glTranslatef(x, y, 0);
	glScalef(0.88, 0.88, 1);
	DrawStr(strokeBase, texts[names[monster]][language]);
    glPopMatrix();
    glColor3fv(colorwhite);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* draw option menu for choosing monster                         */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void doOptions(struct monsterInfo monster, long xWin, int counter,
		int itsChristmas, float offsetX, int detail)
    {
    static float optionsBox[4][3] = {
	-0.97,  0.5,  7.1,
	-0.97, -1.09, 7.1,
	 0.97, -1.09, 7.1, 
	 0.97,  0.5,  7.1};

    glPushAttrib(GL_DEPTH_BUFFER_BIT);
 
    /*************************************/
    /* draw transparent brown background */
    /*************************************/

    glDisable(GL_DEPTH_TEST);

    glColor4fv(colorbrown);

    if (detail <= 0)
	{
	glBegin(GL_QUADS);
	    glVertex3fv(optionsBox[0]);
	    glVertex3fv(optionsBox[1]);
	    glVertex3fv(optionsBox[2]);
	    glVertex3fv(optionsBox[3]);
	glEnd();		
	}
    else
	{
	glEnable(GL_BLEND);
	
	glBegin(GL_QUADS);
	    glVertex3fv(optionsBox[0]);
	    glVertex3fv(optionsBox[1]);
	    glVertex3fv(optionsBox[2]);
	    glVertex3fv(optionsBox[3]);
	glEnd();		
    
	glDisable(GL_BLEND);
	}


    /*************/
    /* draw text */
    /*************/

    glColor3fv(colorwhite); 

    glPushMatrix();
	glTranslatef(-4.4,  1.75,  0);	
	DrawStr(strokeBase, (gameMode == GAMETOURNEY) ? entrantTitle() : ((gameMode == GAMEDEFEND) || (gameMode == GAMEWAR) || (gameMode == GAMEHIDE)) ? T(choosefoe) : (secondChooses() && (facesFoe(gameMode)) && (arenaDuo() == VERSUS)) ? T(choosefoe) : secondChooses() ? ((players == ALLY) ? T(chooseally) : T(choosesecond)) : T(choosemonster));
    glPopMatrix();

    showSmall(3.15, 1.8, T(sheetsmenu));
    glColor3f(0.8, 0.8, 0.8);
    showSmall(-4.4, 2.5, T(filmsmenu));
    showSmall(-0.8, 2.5, T(albummenu));
    glColor3fv(colorwhite);
    if (canReplay())
	{
	glColor3fv(coloryellow);
	showSmall(1.5, 2.5, T(replaymenu));
	glColor3fv(colorwhite);
	}

    showMonsters();

    snprintf(textline, sizeof(textline), "e-%s: %s", T(difficulty),
	     TDIFFICULTY(difficulty));
    drawTextAt(-4.4, -3.45, textline);
    if (isOwn(gameMode))
	snprintf(textline, sizeof(textline), "v-%s: %s", T(owncity), T(edit));
    else if (gameMode == GAMECHALLENGE)
	snprintf(textline, sizeof(textline), "v-%s: %s", T(challenge), challengeName(challenge));
    else if (gameMode == GAMESTORY)
	snprintf(textline, sizeof(textline), "v-%s", storyMenu());
    else if ((gameMode == GAMETREK) && genes)
	snprintf(textline, sizeof(textline), "%s", geneMenu());
    else if ((gameMode == GAMEBOSSES) || (gameMode == GAMETRAINING) || (gameMode == GAMETREK) || (gameMode == GAMEWAR))
	textline[0] = '\0';
    else
	snprintf(textline, sizeof(textline), "v-%s: %s", isDaily(gameMode) ? T(city) : T(startcity),
		 isDaily(gameMode) ? dailyName() : levelNames[startCity]);
    drawTextAt(-4.4, -3.9, textline);
    if (gameMode == GAMECAMPAIGN)
	drawMedal(medals[startCity], -4.1 + strlen(textline) * CHARWIDTH, -3.9);
    if ((gameMode == GAMECHALLENGE) && (challengesDone & (1 << challenge)))
	drawMedal(GOLD, -4.1 + strlen(textline) * CHARWIDTH, -3.9);
    if (countMods() && ((gameMode == GAMECAMPAIGN) || (gameMode == GAMESURVIVAL) || (gameMode == GAMEOWN)))
	snprintf(textline, sizeof(textline), "b-%s: %s +%d", T(mode), texts[TEXT_campaign + gameMode][language], countMods());
    else
	snprintf(textline, sizeof(textline), "b-%s: %s", T(mode), texts[TEXT_campaign + gameMode][language]);
    drawTextAt(-4.4, -4.35, textline);

    if (isOwn(gameMode))
	{
	snprintf(textline, sizeof(textline), "c-%s: %s", ownCityNumber(), ownCityName());
	glColor3fv(coloryellow);
	drawTextAt(-4.4, -4.8, textline);
	glColor3fv(colorwhite);
	}
    else if (gameMode >= FIRSTSPECIAL)
	{
	if (modeBest() != NULL)
	    {
	    glColor3fv(coloryellow);
	    drawTextAt(-4.4, -4.8, modeBest());
	    glColor3fv(colorwhite);
	    }
	}
    else if (canContinue())
	{
	if (canContinue() > 1)
	    snprintf(textline, sizeof(textline), T(continueone), canContinue());
	else
	    snprintf(textline, sizeof(textline), "c-%s: %s, %d", T(continuegame), savedCity(), savedScore());
	glColor3fv(coloryellow);
	drawTextAt(-4.4, -4.8, textline);
	glColor3fv(colorwhite);
	}

    if (gameMode == GAMETOURNEY)
	snprintf(textline, sizeof(textline), "%s", entrantCount());
    else
	snprintf(textline, sizeof(textline), "t-%s", texts[TEXT_oneplayer + (!facesFoe(gameMode) ? players : (arenaDuo() == DUEL) ? DUEL : ONEPLAYER)][language]);
    drawTextAt(2.0, -4.35, textline);
    snprintf(textline, sizeof(textline), "r-%s", T(keys));
    drawTextAt(2.0, -3.45, textline);
    snprintf(textline, sizeof(textline), "o-%s", T(settings));
    drawTextAt(2.0, -3.9, textline);
    snprintf(textline, sizeof(textline), "a-%s", T(trophies));
    drawTextAt(2.0, -4.8, textline);


    glPopAttrib();
    }

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* draw summary of kills                                         */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void doSummary(int monster,  int deadTime, long winX, int killtanks,
		int killmtanks, int killhelos,
		int killCHHs, int killmechags,
		int killheros, int killplanes, int killlaunchers,
		int killfighters,
		int counter, int detail, int moreThanOne,
		int victory, int score)
    {    
    int angle;
    float pixtoSpace;
    char resultString[15];
    char monsterString[80];
    GLfloat lineWidthNow;

static    float summaryBox[4][3] = {
	-0.97,  0.25,  7.0,
	-0.97, -1.05,  7.0,
	 0.97, -1.05,  7.0, 
	 0.97,  0.25,  7.0};

    glPushAttrib(GL_DEPTH_BUFFER_BIT);

    pixtoSpace = 2.0 / winX;

    angle = (deadTime * 10) % 3600;

    glDisable(GL_DEPTH_TEST);

    glColor4fv(colorbrown);
    
    if (detail <= 0)
	{
	glBegin(GL_QUADS);
	    glVertex3fv(summaryBox[0]);
	    glVertex3fv(summaryBox[1]);
	    glVertex3fv(summaryBox[2]);
	    glVertex3fv(summaryBox[3]);
	glEnd();		
	}
    else 
	{
	glEnable(GL_BLEND);

	glBegin(GL_QUADS);
	    glVertex3fv(summaryBox[0]);
	    glVertex3fv(summaryBox[1]);
	    glVertex3fv(summaryBox[2]);
	    glVertex3fv(summaryBox[3]);
	glEnd();		
	
    
	glDisable(GL_BLEND);
	}
    

    glColor3fv(colorwhite); 

    if ((killtanks > 0) || (killlaunchers > 0) || (killmtanks > 0) || (killhelos > 0) ||
	(killmechags > 0) || (killfighters > 0) || (killCHHs > 0) || (killheros > 0) || (killplanes > 0))
	    strcpy(resultString, ":");
    else
	    strcpy(resultString, T(nothing));

    if (warGame)
	snprintf(monsterString, sizeof(monsterString), T(warover), battlesWon(), battlesInAll(), warRecord() ? T(newrecord) : "");
    else if (specialGame == GAMETOURNEY)
	snprintf(monsterString, sizeof(monsterString), "%s", tourneyResult());
    else if (arenaGame && (winner != 0))
	snprintf(monsterString, sizeof(monsterString), T(arenawon), winner, arenaWins(winner - 1), arenaWins(2 - winner));
    else if ((duoGame == DUEL) && (winner != 0) && (modeResult() == NULL))
	{
	 snprintf(monsterString, sizeof(monsterString), T(duelwon), winner, score, secondScore());
	}
    else if (specialGame == GAMEHIDE)
	snprintf(monsterString, sizeof(monsterString), "%s", hideResult());
    else if (defendGame && (defendResult() > 0))
	snprintf(monsterString, sizeof(monsterString), T(citysaved), savedBuildings());
    else if (defendGame)
	snprintf(monsterString, sizeof(monsterString), "%s", T(citylost));
    else if (challengeGame)
	snprintf(monsterString, sizeof(monsterString), "%s: %s", challengeName(challenge),
		 challengeWon() ? T(challengewon) : T(challengelost));
    else if (modeResult() != NULL)
	snprintf(monsterString, sizeof(monsterString), "%s", modeResult());
    else if (victory)
	{
	 snprintf(monsterString, sizeof(monsterString), "%s %d", T(victory), score);
	}
    else if (moreThanOne)    
	{
	 sprintf(monsterString, "%s %s", T(monstersdestroyed), resultString);
	}
    else
	{
	switch(monster){
	    case GOOGELON:  sprintf(monsterString, "%s %s", T(googelondest), resultString);
			    break;
	    case VAPOUR:    sprintf(monsterString, "%s %s", T(vapourdest), resultString);
			    break;
	    case TECHS:     sprintf(monsterString, "%s %s",T(techsdest), resultString);
			    break;
	    case FLUTTER:   sprintf(monsterString, "%s %s", T(flutterdest), resultString);
			    break;
	    case MEKAGON:   sprintf(monsterString, "%s %s", T(mekagondest), resultString);
			    break;
	    case ARACHNA:   sprintf(monsterString, "%s %s", T(arachnadest), resultString);
			    break;
	    case FLORAX:    sprintf(monsterString, "%s %s", T(floraxdest), resultString);
			    break;
	    case HYDRAX:    sprintf(monsterString, "%s %s", T(hydraxdest), resultString);
			    break;
	    case KONGAR:    sprintf(monsterString, "%s %s", T(kongardest), resultString);
			    break;
	    case MORPHAX:   sprintf(monsterString, "%s %s", T(morphaxdest), resultString);
			    break;
	    case MEDUSAR:   sprintf(monsterString, "%s %s", T(medusardest), resultString);
			    break;
	    case GRANITOR:  sprintf(monsterString, "%s %s", T(granitordest), resultString);
			    break;
	    case KRAKEN:    sprintf(monsterString, "%s %s", T(krakendest), resultString);
			    break;
	    case VERMIS:    sprintf(monsterString, "%s %s", T(vermisdest), resultString);
			    break;
	    default:	    showError("Bogus Monster! (doSummary)");
			    break;
	    }
	}

    glPushMatrix();
	glTranslatef(-4.25, .5,  0);
	DrawStr(strokeBase, monsterString);
    glPopMatrix();

    /* the best moments, from time to time */
    if (showMemory(score))
	{
	glPopAttrib();
	return;
	}

    if (killfighters > 0)
	{
    glPushMatrix();
	glTranslatef(-2.9-1.3,  -2.3,  0);
	if (killfighters > 1)
		sprintf(textline,  "%1u %ss", killfighters,T(fighter));
	else
		sprintf(textline,  "%1u %s", killfighters,T(fighter));
	DrawStr(strokeBase, textline);
    glPopMatrix();
	}

    if (killtanks > 0)
	{
    glPushMatrix();
	glTranslatef(-3-1.1,  -1,  0);
	if (killtanks > 1)
		sprintf(textline,  "%1u %ss", killtanks,T(tank));
	else
		sprintf(textline,  "%1u %s", killtanks,T(tank));
	DrawStr(strokeBase, textline);
    glPopMatrix();
	}

    if (killlaunchers > 0)
	{
    glPushMatrix();
	glTranslatef(2.6-1.6,  -2.3,  0);
	if (killlaunchers > 1)
		sprintf(textline,  "%1u %ss", killlaunchers,T(launcher));
	else
		sprintf(textline,  "%1u %s", killlaunchers,T(launcher));
	DrawStr(strokeBase, textline);
    glPopMatrix();
	}
	
    if (killhelos > 0)
	{
    glPushMatrix();
	glTranslatef(3.1-1.0,  -1,  0);
	if (killhelos > 1)
		sprintf(textline,  "%1u %ss", killhelos,T(helo));
	else
		sprintf(textline,  "%1u %s", killhelos,T(helo));
	DrawStr(strokeBase, textline);
    glPopMatrix();
	}

    if (killmtanks > 0)
	{
    glPushMatrix();
    	glTranslatef(-0.2-1.2, -2.8,  0);
	if (killmtanks > 1)
		sprintf(textline,  "%1u %ss", killmtanks,T(maser));
	else
		sprintf(textline,  "%1u %s", killmtanks,T(maser));
	DrawStr(strokeBase, textline);
    glPopMatrix();
	}


    if (killplanes > 0)
	{
    glPushMatrix();
	glTranslatef(0-1.4,  -1,  0);
	if (killplanes > 1)
		sprintf(textline,  "%1u %s", killplanes,T(bomber));
	else
		sprintf(textline,  "%1u %s", killplanes,T(bomber));
	DrawStr(strokeBase, textline);
    glPopMatrix();
	}
	
	
    if (killmechags > 0)
	{
    glPushMatrix();
	glTranslatef(2.8-1.4,  -4.7,  0);
	if (killmechags > 1)
		sprintf(textline,  "%1u %ss", killmechags,T(mechag));
	else
		sprintf(textline,  "%1u %s", killmechags,T(mechag));
	DrawStr(strokeBase, textline);
    glPopMatrix();
	}
	
    if (killCHHs > 0)
	{
    glPushMatrix();
	glTranslatef(0-1.3,  -4.7,  0);
	if (killCHHs > 1)
		sprintf(textline,  "%1u %ss", killCHHs,T(hunter));
	else
		sprintf(textline,  "%1u %s", killCHHs,T(hunter));
	DrawStr(strokeBase, textline);
    glPopMatrix();
	}

    if (killheros > 0)
	{
    glPushMatrix();
	glTranslatef(-3-1.0,  -4.7,  0);
	if (killheros > 1)
		sprintf(textline,  "%1u %ss", killheros,T(hero));
	else
		sprintf(textline,  "%1u %s", killheros,T(hero));
		DrawStr(strokeBase, textline);
    glPopMatrix();
	}

    if (detail != -1)
	glEnable(GL_DEPTH_TEST);

    glGetFloatv(GL_LINE_WIDTH, &lineWidthNow);
    glLineWidth(2.01);

    if (killfighters > 0)
	{
	glPushMatrix();
	    glTranslatef(-0.65,  -.3,  7.1);
	    glRotatef(.1*angle + 180, 0, 1, 0);
	    glScalef(.6,  .6,  .6);
	    drawFighter();
	glPopMatrix();
	}

    if (killtanks > 0)
	{
	glPushMatrix();
	    glTranslatef(-.65,  -.1,  7.1);
	    glRotatef(.1*angle + 270, 0, 1, 0);
	    glScalef(0.33,  0.33,  0.33);
	    glCallList(plaintank);
	glPopMatrix();
	}

    if (killlaunchers > 0)
	{
	glPushMatrix();
	    glTranslatef(.5,  -.35,  7.1);
	    glRotatef(.1*angle + 270, 0, 1, 0);
	    glScalef(0.33,  0.33,  0.33);
	    glCallList(launchertank);
	glPopMatrix();
	}
 	
    if (killmtanks > 0)
	{
	glPushMatrix();
	    glTranslatef(-0.1,  -.42,  7.1);
	    glRotatef(.1*angle + 45, 0, 1, 0);
	    glScalef(0.05,  0.05,  0.05);
	    glCallList(masertank);
	glPopMatrix();
	}
 
    if (killhelos > 0)
	{
	glPushMatrix();
	    glTranslatef(.65,  0,  7.1);
	    glRotatef(.1*angle + 180, 0, 1, 0);
	    glScalef(.3,  .3,  .3);
	    drawHelo((counter*9) % 360,  0);
	glPopMatrix();
	}

    if (killplanes > 0)
	{
	glPushMatrix();
	    glTranslatef(0,  0,  7.1);
	    glRotatef(.1*angle, 0, 1, 0);
	    glScalef(.75,  .75,  .75);
	    drawAirplane((counter*2) % 360);
	glPopMatrix();
	}

    if (killmechags > 0)
	{
	glPushMatrix();
	    glTranslatef(0.6,  -.6,  7.1);
	    glRotatef(.1*angle + 90, 0, 1, 0);
	    glScalef(.25,  .25,  .25);
	    drawMechaMonster(50, counter, detail);
	glPopMatrix();
	}

    if (killCHHs > 0)
	{
	glPushMatrix();
	    glTranslatef(-0.1,  -.8,  7.1);
	    glRotatef(.1*angle + 180, 0, 1, 0);
	    glScalef(.3,  .3,  .3);
	    makeCHH(20);
	glPopMatrix();
	}

    if (killheros > 0)
	{
	glPushMatrix();
	    glTranslatef(-.6,  -.61,  7.1);
	    glRotatef(.1*angle + 180, 0, 1, 0);
	    glScalef(.25,  .25,  .25);
	    drawHeroDude2(100, counter, 0, 0, detail);
	glPopMatrix();
	}

    glPopAttrib();

    glLineWidth(lineWidthNow);
    }
