/*
 * view.c
 * camera and drawing of the image, blended between two steps of the simulation
 */

#include "game.h"
#include "language.h"

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* The simulation runs at a fixed rate, the drawing as fast as it can. */
/* Each image shows the world between the last two steps: rememberStep */
/* keeps the state before a step, blendStep moves everything part of   */
/* the way, and restoreStep puts it back once the image is drawn.      */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

float blend = 1;		    /* 0 = previous step, 1 = last step */
float scrollX, scrollZ;	    /* offset of what does not move by itself */

static float oldxshift, oldzshift;
static float oldxrot, oldyrot, curxrot, curyrot;
static float oldoffsetX, curoffsetX;
static int   oldStepView, rotationBlended;
static struct monsterInfo oldGoogelon, curGoogelon;
static struct fireType curFires[MAXFIRESONPLANE];

void setMotion(struct motion * m, float x, float y, float z)
{
    m->oldx = x;
    m->oldy = y;
    m->oldz = z;
}
static void blendMotion(struct motion * m, float * x, float * y, float * z)
{
    m->curx = *x;
    m->cury = *y;
    m->curz = *z;

    *x = m->oldx + (*x - m->oldx) * blend;
    *y = m->oldy + (*y - m->oldy) * blend;
    *z = m->oldz + (*z - m->oldz) * blend;
}
static void restoreMotion(struct motion * m, float * x, float * y, float * z)
{
    *x = m->curx;
    *y = m->cury;
    *z = m->curz;
}
/* angles take the shortest way around the circle */

static float blendAngle(float old, float cur, float circle)
{
    float change = fmod(cur - old, circle);

    if (change > circle / 2)
	change -= circle;
    else if (change < -circle / 2)
	change += circle;

    return(old + change * blend);
}
void rememberStep(void)
{
    struct projectile * proj;
    struct boom * bboom;
    struct tank * ttank;
    struct targetInfo * target;
    int i;

    for (proj = projectFlight->next; proj != NULL; proj = proj->next)
	setMotion(&proj->motion, proj->x, proj->y, proj->z);

    for (bboom = projectboom->next; bboom != NULL; bboom = bboom->next)
	setMotion(&bboom->motion, bboom->x, bboom->y, bboom->z);

    for (i = 0; i < 2; i++)
	for (ttank = (i ? slaglist : tanklist)->next; ttank != NULL; ttank = ttank->next)
	    {
	    setMotion(&ttank->motion, ttank->x, ttank->y, ttank->z);
	    ttank->oldtheta = ttank->theta;
	    ttank->oldrad = ttank->rad;
	    }

    for (target = targets->next; target != NULL; target = target->next)
	{
	setMotion(&target->motion, target->x, 0, target->z);
	target->oldHorz = target->monster.headHorzRotate;
	target->oldVert = target->monster.headVertRotate;
	}

    oldGoogelon	= Googelon;
    oldxshift	= globalxshift;
    oldzshift	= globalzshift;
    oldxrot	= xrot;
    oldyrot	= yrot;
    oldoffsetX	= offsetX;
    oldStepView	= view;
}
/* the newest vehicle visible on the plane is the one of the army view */

static void findNewestTank(void)
{
    struct tank * ttank;

    lastTankY = NOTANKONPLANE;
    lastTankTheta = lastTankRad = 0;

    for (ttank = tanklist->next; (ttank != NULL) && (lastTankY <= NOTANKONPLANE); ttank = ttank->next)
	if ((fabs(ttank->x) <= PLANESIZE) && (fabs(ttank->z) <= PLANESIZE) && (ttank->damage > 0)
	    && (ttank->rad < 10))
	    {
	    lastTankY	    = ttank->y + 0.4;
	    lastTankTheta   = ttank->theta + PI;
	    lastTankRad	    = ttank->rad + 1.5;
	    }
}
static void blendStep(void)
{
    struct projectile * proj;
    struct boom * bboom;
    struct tank * ttank;
    struct targetInfo * target;
    float unused;
    int i;

    for (proj = projectFlight->next; proj != NULL; proj = proj->next)
	blendMotion(&proj->motion, &proj->x, &proj->y, &proj->z);

    for (bboom = projectboom->next; bboom != NULL; bboom = bboom->next)
	blendMotion(&bboom->motion, &bboom->x, &bboom->y, &bboom->z);

    for (i = 0; i < 2; i++)
	for (ttank = (i ? slaglist : tanklist)->next; ttank != NULL; ttank = ttank->next)
	    {
	    blendMotion(&ttank->motion, &ttank->x, &ttank->y, &ttank->z);
	    ttank->curtheta = ttank->theta;
	    ttank->currad = ttank->rad;
	    ttank->theta = blendAngle(ttank->oldtheta, ttank->theta, TWOPI);
	    ttank->rad = ttank->oldrad + (ttank->rad - ttank->oldrad) * blend;
	    }

    for (target = targets->next; target != NULL; target = target->next)
	{
	unused = 0;
	blendMotion(&target->motion, &target->x, &unused, &target->z);
	target->curHorz = target->monster.headHorzRotate;
	target->curVert = target->monster.headVertRotate;
	target->monster.headHorzRotate = blendAngle(target->oldHorz, target->curHorz, 3600);
	target->monster.headVertRotate = blendAngle(target->oldVert, target->curVert, 3600);
	}

    curGoogelon = Googelon;
    Googelon.headHorzRotate = blendAngle(oldGoogelon.headHorzRotate, Googelon.headHorzRotate, 3600);
    Googelon.headVertRotate = blendAngle(oldGoogelon.headVertRotate, Googelon.headVertRotate, 3600);
    Googelon.rot1 = oldGoogelon.rot1 + (Googelon.rot1 - oldGoogelon.rot1) * blend;
    Googelon.rot2 = oldGoogelon.rot2 + (Googelon.rot2 - oldGoogelon.rot2) * blend;

    curoffsetX = offsetX;
    offsetX = oldoffsetX + (offsetX - oldoffsetX) * blend;

    /* the other views compute their own rotation */
    rotationBlended = (view == OMNISCIENTVIEW) && (oldStepView == OMNISCIENTVIEW);
    if (rotationBlended)
	{
	curxrot = xrot;
	curyrot = yrot;
	xrot = blendAngle(oldxrot, xrot, 3600);
	yrot = blendAngle(oldyrot, yrot, 3600);
	}

    /* the flames are created again at each step, but follow the ground */
    scrollX = (oldxshift - globalxshift) * (1 - blend);
    scrollZ = (oldzshift - globalzshift) * (1 - blend);

    memcpy(curFires, fires, flameCount * sizeof(struct fireType));
    for (i = 0; i < flameCount; i++)
	{
	fires[i].x += scrollX;
	fires[i].z += scrollZ;
	}

    findNewestTank();
}
static void restoreStep(void)
{
    struct projectile * proj;
    struct boom * bboom;
    struct tank * ttank;
    struct targetInfo * target;
    float unused;
    int i;

    for (proj = projectFlight->next; proj != NULL; proj = proj->next)
	restoreMotion(&proj->motion, &proj->x, &proj->y, &proj->z);

    for (bboom = projectboom->next; bboom != NULL; bboom = bboom->next)
	restoreMotion(&bboom->motion, &bboom->x, &bboom->y, &bboom->z);

    for (i = 0; i < 2; i++)
	for (ttank = (i ? slaglist : tanklist)->next; ttank != NULL; ttank = ttank->next)
	    {
	    restoreMotion(&ttank->motion, &ttank->x, &ttank->y, &ttank->z);
	    ttank->theta = ttank->curtheta;
	    ttank->rad = ttank->currad;
	    }

    for (target = targets->next; target != NULL; target = target->next)
	{
	restoreMotion(&target->motion, &target->x, &unused, &target->z);
	target->monster.headHorzRotate = target->curHorz;
	target->monster.headVertRotate = target->curVert;
	}

    Googelon = curGoogelon;
    offsetX = curoffsetX;

    if (rotationBlended)
	{
	xrot = curxrot;
	yrot = curyrot;
	}

    memcpy(fires, curFires, flameCount * sizeof(struct fireType));
}
/* perspective with the proportions of the window. The angle given is the    */
/* one of the smallest side, so what fits in a square window always fits.   */

static void setPerspective(float angle)
{
    float aspect = (float) viewW / viewH;

    if (aspect < 1)
	angle = 2 * atan(tan(angle * 0.5 * DEG_TO_RAD) / aspect) / DEG_TO_RAD;

    gluPerspective(angle,  aspect,   0.1,   PLANESIZE);
}
void goToHighDetail()
{
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glEnable(GL_DEPTH_TEST);
}
    
void goToLowDetail()
{
    glPolygonMode(GL_FRONT_AND_BACK,GL_LINE); 
    glDisable(GL_DEPTH_TEST);
}
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* view the scene from the monster's point of view               */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void goToMonsterView(int eyeball)
    {
#ifdef SOUND
    /* computing the listener position */
    float xproj, zproj;
#endif

    float x1,y1,z1,x2,y2,z2;
    
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    setPerspective(70);
    glMatrixMode(GL_MODELVIEW);
    
    switch(eyeball){
	case 2: 
        glCallList(monsterLookat);
        
        x1 = 0;
        y1 = PLANEY+2.4;
        z1 = -0.1;
        
        x2 = 0;
        y2 = PLANEY;
        z2 = 1;
 		break;

	case 0: 
	    /* position */
        x1 = 0.015;
        y1 = PLANEY+2.4;
        z1 = -0.1;
        
        /* target */
        x2 = 0.015;
        y2 = PLANEY+2.0;
        z2 = 1;
        gluLookAt( x1, y1, z1,  x2, y2, z2, 0, 1, 0);
   		break;

	case 1: 
        /* position */
        x1 = -0.015;
        y1 = PLANEY+2.4;
        z1 = -0.1;
        
        /* target */
        x2 = -0.015;
        y2 = PLANEY+2.0;
        z2 = 1;	
        gluLookAt( x1, y1, z1, x2, y2, z2, 0, 1, 0);
   	break;

	}
#ifdef SOUND
 
        // xproj = x*cos (angle) + z*sin(angle);
        // zproj = z*cos(angle) - x sin(angle);
        
        /* x=o for simplest computation  */
 
        xproj =  z1*sin(-yrot*0.1*DEG_TO_RAD);   //(x=0)
        zproj =  z1*cos(-yrot*0.1*DEG_TO_RAD);
        
        alListener3f(AL_POSITION, xproj, 0, zproj);
        
        // vector (x,y,z)
        // x = x_target - x_position, and so on
        
        xproj =  (z2-z1)*sin(-yrot*0.1*DEG_TO_RAD);   //(x=0)
        zproj =  (z2-z1)*cos(-yrot*0.1*DEG_TO_RAD);
        
        
        listenerOri[0] = xproj;
        listenerOri[1] = 0;
        listenerOri[2] = zproj;

        listenerOri[3] = 0;
        listenerOri[4] = 1;
        listenerOri[5] = 0;
        
        alListenerfv(AL_ORIENTATION, listenerOri);
#endif 

    if (lod >= 2)
	{
	glFogi(GL_FOG_START,  MONSTERFOGSTART);
	glFogi(GL_FOG_END,  MONSTERFOGEND);

	glEnable(GL_FOG);		    
	}

    yrot = - (GLfloat) Googelon.headHorzRotate;
    xrot = 360;
    }
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* view teh scene from the most recently added military vehicle  */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void goToArmyView(int eyeball)
    {

#ifdef SOUND
    float xproj, zproj, sinANG, cosANG;
#endif

    float x1 = 0, y1 = 0, z1 = 0, x2 = 0, y2 = 0, z2 = 0;
    
    /*look throgh 0,0 to opposite side and assign the opposite to the
    OTHER one making 2 parallel lines! */

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    setPerspective(splitScreen() ? 44 : 65);
    glMatrixMode(GL_MODELVIEW);
	    
    switch(eyeball){
	case 2: 
	    /* position */
        x1 = lastTankRad * sin(lastTankTheta);
        y1 = lastTankY;
        z1 = lastTankRad*cos(lastTankTheta);
        
        /* point to look*/
        x2 = 0;
        y2 = lastTankY;
        z2 = 0;
          
        gluLookAt( x1, y1, z1, x2, y2, z2, 0,1,0);


 		break;

	case 0: 
        /* position */
        x1 = lastTankRad * sin(lastTankTheta + 0.002);
        y1 = lastTankY;
        z1 = lastTankRad * cos(lastTankTheta + 0.002);
        
        /* point to look*/
        x2 = -lastTankRad * sin(lastTankTheta-0.002);
        y2 = lastTankY;
        z2 = -lastTankRad * cos(lastTankTheta-0.002);
        
        gluLookAt(x1,y1, z1, x2, y2, z2, 0,1,0);
 		break;

	case 1: 
        /* position */
        x1 = lastTankRad * sin(lastTankTheta - 0.002);
        y1 = lastTankY;
        z1 = lastTankRad * cos(lastTankTheta - 0.002);
        
        /* point to look*/
        x2 = -lastTankRad * sin(lastTankTheta+0.002);
        y2 = lastTankY;
        z2 = -lastTankRad * cos(lastTankTheta+0.002);
  
        gluLookAt(x1, y1, z1, x2, y2, z2, 0,1,0);
 		break;
	}
#ifdef SOUND
         // xproj = x*cos (angle) + z*sin(angle);
         // zproj = z*cos(angle) - x*sin(angle); 
         
         sinANG = sin(-yrot*0.1*DEG_TO_RAD);
         cosANG = cos(-yrot*0.1*DEG_TO_RAD);
         
         xproj = x1*cosANG + z1*sinANG;
         zproj = z1*cosANG - z1*sinANG;
         
         alListener3f(AL_POSITION, xproj, y1, zproj);
         
         // vector (x,y,z) rotation:
         // x = x_target - x_position, and so on
        
         xproj =  (x2-x1)*cosANG + (z2-z1)*sinANG;   //(x=0)
         zproj =  (z2-z1)*cosANG - (x2-x1)*sinANG;
        
        
         listenerOri[0] = xproj;
         listenerOri[1] = 0;
         listenerOri[2] = zproj;

         listenerOri[3] = 0;
         listenerOri[4] = 1;
         listenerOri[5] = 0;
        
        alListenerfv(AL_ORIENTATION, listenerOri);
         
         

#endif 

    if (lod >= 2)
	{
	glFogi(GL_FOG_START,  ARMYFOGSTART);
	glFogi(GL_FOG_END,  ARMYFOGEND);
	glEnable(GL_FOG);		    
	}
    
    xrot = yrot = 0;
    }
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* view the scene from above                                     */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void goToMapView()
    {
				 /* used to get overhead map of the town */
				/* also set plane size to 40 */
			       /* and eliminate prepositioned vehicles */
			      /* and hide motion dots */
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(mapHeight*viewW/viewH, -mapHeight*viewW/viewH, mapHeight,
	   -mapHeight, 0.1, 50);
    glMatrixMode(GL_MODELVIEW);
	
    gluLookAt(0, mapHeight, 0, 0, PLANEY, 0,  0, 0, 1);
 #ifdef SOUND
        listenerOri[0] = 0;
        listenerOri[1] = PLANEY-mapHeight;
        listenerOri[2] = 0;
        
        listenerOri[3] = 0;
        listenerOri[4] = 0;
        listenerOri[5] = 1;
        
        alListener3f(AL_POSITION, 0.0, mapHeight, 0.0);
        alListenerfv(AL_ORIENTATION, listenerOri);
#endif 
    xrot = yrot = 0;
 }
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* view the scene from omniscient 3rd person                     */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void goToOverView(int eyeball)
{
    /* rotations do not affect sound*/
    float xproj, yproj, zproj;
    
    view = OMNISCIENTVIEW;
    

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    setPerspective(65);
    glMatrixMode(GL_MODELVIEW);
	    
    switch(eyeball){
	case 2: glCallList(overviewLookat);
		break;

	case 0: 
        gluLookAt( 0.05,  0, 9,   0.05,  0, 0, 0,1,0);
  		break;

	case 1: 
        gluLookAt(-0.05,  0, 9,  -0.05,  0, 0, 0,1,0);
   		break;
	}
	
#ifdef SOUND
        // vector (x,y,z)
        // x = x_target - x_position, and so on
        
        // xproj = x*cos (angle) + z*sin(angle);
        // zproj = z*cos(angle) - x sin(angle);
        
        /* yrot->degrees, sin->rad */
        
        xproj =  9*sin(-yrot*0.1*DEG_TO_RAD);   //(x=0)
        zproj =  9*cos(-yrot*0.1*DEG_TO_RAD);
        
        listenerOri[0] = -xproj;
        listenerOri[1] = 0;
        listenerOri[2] = -zproj;

        listenerOri[3] = 0;
        listenerOri[4] = 1;
        listenerOri[5] = 0;
        
        alListener3f(AL_POSITION, xproj, 0, zproj);
        alListenerfv(AL_ORIENTATION, listenerOri);
#endif 

    if (lod >= 2)
	{
	glFogi(GL_FOG_START,  OVERVIEWFOGSTART);
	glFogi(GL_FOG_END,  OVERVIEWFOGEND);
	glEnable(GL_FOG);		    
	}
    }
    /*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* draw a given monster at a given location                      */
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

void drawAMonster(float x, struct monsterInfo monster, float z,
			int isTarget, int view)
    {
    static const GLdouble ground[4] = {0, 1, 0, -PLANEY};
    float deep = swimDepth(&monster, isTarget, x, z, blend) + digDepth(&monster, blend) + (isTarget ? 0 : pitDepth(blend));
    int grown;

    if ((fabs(x) <= PLANESIZE) && (fabs(z) <= PLANESIZE))
	{
	glPushMatrix();
	    /* what is under the ground cannot be seen */
	    if (deep > 0)
		{
		drawMound(x, z, &monster, blend);
		glClipPlane(GL_CLIP_PLANE0, ground);
		glEnable(GL_CLIP_PLANE0);
		}
	    glTranslatef(x, (isTarget ? flyHeight(&monster, blend) + hillHeight(&monster, blend) + gripHeight(&monster, blend) + ((isTarget == 1) ? rideHeight(&monster, blend) : 0) : climbHeight(blend)) - deep + ((!isTarget || monster.human) && (isTarget != 2) ? dodgeHeight(isTarget, blend) : 0), z);
	    /* lying over the head of the player */
	    if ((isTarget == 1) && (gripHeight(&monster, blend) > 0))
		{
		glTranslatef(0, PLANEY + 0.5, 0);
		glRotatef(0.1 * Googelon.headHorzRotate, 0, 1, 0);
		glRotatef(80 * ((gripHeight(&monster, blend) < 0.6) ? gripHeight(&monster, blend) / 0.6 : 1), 0, 0, 1);
		glRotatef(-0.1 * Googelon.headHorzRotate, 0, 1, 0);
		glTranslatef(0, -PLANEY - 0.5, 0);
		}
	    if (!isTarget && (monsterSize(&Googelon) != 1))
		{
		glTranslatef(0, PLANEY, 0);
		glScalef(monsterSize(&Googelon), monsterSize(&Googelon), monsterSize(&Googelon));
		glTranslatef(0, -PLANEY, 0);
		}
	    grown = hasUpgrades(&monster, isTarget) && (isTarget || (view != MONSTERVIEW));
	    if (grown)
		growMonster();
	    if ((isTarget != 2) && (limpAngle(&monster, isTarget, mainCounter + blend) != 0))
		{
		glTranslatef(0, PLANEY, 0);
		glRotatef(limpAngle(&monster, isTarget, mainCounter + blend), sin(monster.headHorzRotate * BIG_DEG_TO_RAD), 0,
			  cos(monster.headHorzRotate * BIG_DEG_TO_RAD));
		glTranslatef(0, -PLANEY, 0);
		}
	    drawIdle(&monster, isTarget, blend);
	    idlePose(&monster, isTarget, blend);
	    if (isTarget != 2)	/* the ghost has its own color */
		{
		if (isTarget)
		    beginColor(0);
		else
		    beginPlayerColor(monster.monster);
		}
	    switch(monster.monster){
		case GOOGELON:  if (monster.energyRemaining <= 0)
				    {
				    glTranslatef(0, -monster.deadCount * 0.015, 0);
				    glRotatef(-monster.deadCount * 2, 1,0,0);
				    glRotatef(-monster.deadCount * 2, 0,1,0);	    
				    }
				if ((!isTarget) && (view == MONSTERVIEW))
				    drawSimpleMonster(monster, mainCounter, itsChristmas, lod);
				else
				    drawMonster(monster, mainCounter, itsChristmas, lod);
				break;

		case VAPOUR:    drawVapour(monster, itsChristmas, lod);
				break;
				
		case TECHS:	if (monster.energyRemaining <= 0)
				    {
				    glTranslatef(0, -monster.deadCount * 0.015, 0);
				    glRotatef(-monster.deadCount * 2, 1,0,0);
				    }
				if ((!isTarget) && (view == MONSTERVIEW))
				    drawSimpleTechs(monster,lod);
				else
				    drawTechs(monster,lod);
				break;
				
		case MEKAGON:	if (monster.energyRemaining <= 0)
				    {
				    glTranslatef(0, -monster.deadCount * 0.015, 0);
				    glRotatef(-monster.deadCount * 2, 1,0,0);
				    }
				else if (monster.dig > 0)
				    {
				    /* lying on its belly, as an aeroplane */
				    glTranslatef(0, PLANEY + 0.7 + 0.3 * lyingPart(&monster), 0);
				    glRotatef(0.1 * monster.headHorzRotate, 0, 1, 0);
				    glRotatef(lyingPart(&monster) * (monster.monsterBack ? 62 : 80), 1, 0, 0);
				    glRotatef(-0.1 * monster.headHorzRotate, 0, 1, 0);
				    glTranslatef(0, -PLANEY - 0.7, 0);
				    }
				drawMekagon(monster, mainCounter, lod);
				drawJets(&monster, mainCounter);
				break;

		case VERMIS:	if (monster.energyRemaining <= 0)
				    glTranslatef(0, -monster.deadCount * 0.03, 0);
				if (isTarget || (view != MONSTERVIEW))
				    drawVermis(monster, mainCounter, lod);
				break;

		case FLORAX:	if (monster.energyRemaining <= 0)
				    {
				    /* it fades and falls */
				    glTranslatef(0, -monster.deadCount * 0.012, 0);
				    glRotatef(monster.deadCount * 1.6, 0,0,1);
				    }
				drawFlorax(monster, mainCounter, lod, isTarget || (view != MONSTERVIEW));
				break;

		case HYDRAX:	if (monster.energyRemaining <= 0)
				    {
				    /* it falls forward */
				    glTranslatef(0, PLANEY - monster.deadCount * 0.004, 0);
				    glRotatef(0.1 * monster.headHorzRotate, 0, 1, 0);
				    glRotatef((monster.deadCount > 42) ? 84 : monster.deadCount * 2, 1, 0, 0);
				    glRotatef(-0.1 * monster.headHorzRotate, 0, 1, 0);
				    glTranslatef(0, -PLANEY, 0);
				    }
				if (isTarget || (view != MONSTERVIEW))
				    drawHydrax(monster, mainCounter, lod);
				break;

		case KONGAR:	if (monster.energyRemaining <= 0)
				    {
				    /* it falls on its back */
				    glTranslatef(0, PLANEY, 0);
				    glRotatef(0.1 * monster.headHorzRotate, 0, 1, 0);
				    glRotatef((monster.deadCount > 42) ? -84 : -monster.deadCount * 2, 1, 0, 0);
				    glRotatef(-0.1 * monster.headHorzRotate, 0, 1, 0);
				    glTranslatef(0, -PLANEY, 0);
				    }
				if (isTarget || (view != MONSTERVIEW))
				    drawKongar(monster, mainCounter, lod);
				break;

		case MORPHAX:	if (monster.energyRemaining <= 0)
				    {
				    glTranslatef(0, PLANEY + 0.2 - monster.deadCount * 0.006, 0);
				    glRotatef(monster.deadCount * 3.4, 0, 0, 1);
				    glTranslatef(0, -PLANEY - 0.2, 0);
				    }
				if (isTarget || (view != MONSTERVIEW))
				    drawMorphax(monster, mainCounter, lod);
				break;

		case MEDUSAR:	if (monster.energyRemaining <= 0)
				    {
				    glTranslatef(0, PLANEY + 0.2 - monster.deadCount * 0.006, 0);
				    glRotatef(monster.deadCount * 3.4, 0, 0, 1);
				    glTranslatef(0, -PLANEY - 0.2, 0);
				    }
				if (isTarget || (view != MONSTERVIEW))
				    drawMedusar(monster, mainCounter, lod);
				break;

		case GRANITOR:	if (monster.energyRemaining <= 0)
				    {
				    glTranslatef(0, PLANEY + 0.2 - monster.deadCount * 0.006, 0);
				    glRotatef(monster.deadCount * 3.4, 0, 0, 1);
				    glTranslatef(0, -PLANEY - 0.2, 0);
				    }
				if (isTarget || (view != MONSTERVIEW))
				    drawGranitor(monster, mainCounter, lod);
				break;

		case KRAKEN:	if (monster.energyRemaining <= 0)
				    {
				    /* it goes flat */
				    glTranslatef(0, PLANEY, 0);
				    glScalef(1 + monster.deadCount * 0.01, 1 / (1 + monster.deadCount * 0.06), 1 + monster.deadCount * 0.01);
				    glTranslatef(0, -PLANEY, 0);
				    }
				if (isTarget || (view != MONSTERVIEW))
				    drawKraken(monster, mainCounter, lod);
				break;

		case ARACHNA:	if (monster.energyRemaining <= 0)
				    {
				    /* it falls on its back */
				    glTranslatef(0, monster.deadCount * 0.006, 0);
				    glRotatef(monster.deadCount * 3.4, 0,0,1);
				    }
				drawArachna(monster, lod);
				break;

		case FLUTTER:   if (monster.energyRemaining <= 0)
				    {
				    glTranslatef(0, -monster.deadCount * 0.025, 0);
				    glRotatef(-monster.deadCount * 2.5, 0,1,0);
				    }
				if (isTarget)
				    drawFlutter(monster, mainCounter, itsChristmas,
					    offsetX, OMNISCIENTVIEW, lod);
				else
				    drawFlutter(monster, mainCounter, itsChristmas,
					    offsetX, view, lod);
				
				break;
	    }
	    if (isTarget != 2)
		endColor();
	    if (grown)
		drawGrowth(monster, mainCounter);
	    if ((isTarget != 2) && (deep <= 0) && (isTarget || (view != MONSTERVIEW)))
		drawHurt(&monster, isTarget, mainCounter + blend);
	    glDisable(GL_CLIP_PLANE0);
	glPopMatrix();
	}
    }
float x=0.0f, y=20.0f, z=30.0f;






/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/
/* draw everything                                               */
char * cityName(void)
{
    return(training() ? T(trainingmode) : touring() ? tourneyMatch() : arenaGame ? roundName() : dailyGame ? dailyName() : ownGame ? ownCityName() : levelNames[currentLevel]);
}

/*-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-*/

/* the world alone, in the whole window or in one of its halves */

static void drawWorld(int eyeball, float still)
{
    float waveX, waveZ, waveRadius, waveDirection, waveAngle;
    struct targetInfo * temptarget;

    glPushMatrix();

    /**********************************/
    /* setting viewing location       */
    /**********************************/

    if (view == MONSTERVIEW)
	    {
	    goToMonsterView(eyeball);
	    glTranslatef(0, -climbHeight(blend) + 1.3 * (1 - monsterSize(&Googelon)), 0);
	    }
    else if ((view == ARMYVIEW) && (lastTankY > NOTANKONPLANE))
	    goToArmyView(eyeball);
    else if (view == MAPVIEW)
	    goToMapView();
    else /*view == OMNISCIENTVIEW */
	    goToOverView(eyeball);	    

    /***********************************/
    /* rotate and draw the battlefield */
    /***********************************/

    if (!paused)
	shakeCamera(blend);

    if (view == OMNISCIENTVIEW)
	glTranslatef(hiding() ? 1.3 : 0, 0, -duoDistance() - defendDistance() - editorDistance() + slowZoom(still) + replayZoom() + freeZoom());

    if (xrot != 0)
	    glRotatef(0.1 * xrot, 1,0,0);

    if (yrot != 0)
    	glRotatef(0.1 * yrot, 0,1,0);

    if (view == OMNISCIENTVIEW)
	{
	centerDuo();
	centerDefend();
	centerEditor();
	centerSlow(still);
	centerReplay();
	}

    aimMiniMap();

    glDisable(GL_DEPTH_TEST);

    /* the ground is always around the middle of the image */
    glTranslatef(eyeX, 0, eyeZ);
    drawBattlefield(roadSystem, globalxshift + scrollX - eyeX, globalzshift + scrollZ - eyeZ, lod,
		itsChristmas || groundIsWhite(), view);
    glTranslatef(-eyeX, 0, -eyeZ);
    drawMud();
    drawRunway();
    drawDomeFloors();
    drawTraces();
    drawCraters();
    drawTraps();
    drawMetroGround(still);
    drawShade(still);

    if (lod != -1)   
	glEnable(GL_DEPTH_TEST);

    /**********************************/
    /* draw the slagging vehicles     */
    /**********************************/
    
    if (slaglist->next != NULL)
	drawSlagTanks(slaglist, mainCounter, lod);


    /******************************************************/
    /* draw the vehicles                                  */
    /* must come before draw structures for hero entrance */
    /******************************************************/
    
    if (tanklist->next != NULL)
	drawTanks(tanklist, mainCounter, Googelon, targets, lod,
		view, viewW);



    /**********************************/
    /* draw all projectiles in flight */
    /**********************************/

    if (projectFlight->next != NULL)
	drawProjectiles(projectFlight, mainCounter, fires,
	flameCount, itsChristmas,lod);



    /********************/
    /* draw structures  */
    /********************/

    glPushMatrix();
    glTranslatef(scrollX, 0, scrollZ);

    if (treelist->next != NULL)
	if (view == MAPVIEW)
	    drawtrees(allTreesEverywhere, numTreesEverywhere, mainCounter,
				lod, itsChristmas, view);
	else
	    drawtrees(seenTrees, seenCount, mainCounter,
				lod, itsChristmas, (splitScreen() || hiding()) ? MAPVIEW : view);

    glPopMatrix();



    drawLinks();
    drawPuppets(still);
    drawRubble();
    if (!editing)
	{
	drawTraffic(still);
	drawEvacuation(still);
	drawHerds(still);
	drawAirport(still);
	drawFreighter(still);
	}
    drawWeb(still);
    drawMission(still);
    drawEgg(still);
    drawArena();
    drawTraining(still);
    drawLand();
    drawGolf();
    drawRace();
    drawSummit();
    drawSoot();
    drawBlazes(still);
    drawGhost(still);
    drawVolcanoFire(still);
    drawTitanMarks();
    drawTopples(still);

    /**********************************/   
    /* draw monsterBeam               */
    /**********************************/
 
    if ((Googelon.beamOn) && hasBeam(Googelon.monster))
	{
	glPushMatrix();
	glTranslatef(0, climbHeight(blend) - 1.2 * (1 - monsterSize(&Googelon)), 0);
	drawBeam(0, 0, Googelon.headHorzRotate, Googelon.headVertRotate,
			Googelon.monster, lod, beamOf(&Googelon));
	glPopMatrix();
	}

    for (temptarget = targets->next;temptarget != NULL;temptarget = temptarget->next)
	if ((temptarget->monster.beamOn) && hasBeam(temptarget->monster.monster))
	    {
	    glPushMatrix();
	    glTranslatef(0, flyHeight(&temptarget->monster, blend) + hillHeight(&temptarget->monster, blend) + rideHeight(&temptarget->monster, blend), 0);
	    drawBeam(temptarget->x, temptarget->z,
			temptarget->monster.headHorzRotate,
			temptarget->monster.headVertRotate,
			temptarget->monster.monster, lod,
			beamOf(&temptarget->monster));
	    glPopMatrix();
	    }
    drawClash();



    /**********************************/
    /* draw the items and the shield  */
    /**********************************/

    drawItems(scrollX, scrollZ, mainCounter, lod);

    if ((itemEffect(ITEMSHIELD) > 0) && (view != MONSTERVIEW))
	drawShield(Googelon.height, footOf(&Googelon), itemEffect(ITEMSHIELD), lod);

    drawShields(still);
    drawDomes(still);
    drawWeak();
    drawCursor();
    drawEditor();
    if (view != MONSTERVIEW)
	drawRage(still);
    drawRoar(still);
    drawWaste();
    drawMutation(still);
    drawSignature(still);

    /**********************************/
    /* draw the special attack        */
    /**********************************/

    drawSecond(blend);
    drawPlants(still);
    drawKrakenArms(still);
    drawKongarThings(still);
    drawBolts(still);
    drawJoint(still);
    drawFusion(still);
    drawConvoy(still);
    drawSquads();
    drawFunfair(still);
    drawSlides(still);
    drawFlood(still);
    drawMetro(still);
    drawNote(still);
    if (getWave(still, &waveX, &waveZ, &waveRadius, &waveDirection, &waveAngle))
	drawWave(waveX + scrollX, waveZ + scrollZ, waveRadius, waveDirection, waveAngle, lod);

    /*************************************************/
    /* draw explosions to be seen through the VAPOUR */
    /*************************************************/
/*I suppose technically if ANY monster on the field is the vapour this
 * should be done but that may be too costly 
 */
 
    if ((Googelon.monster == VAPOUR) && (projectboom->next != NULL))
	{
	if (lod == -1)
	    {
	    glPushAttrib(GL_POLYGON_BIT);
	    glPolygonMode(GL_FRONT_AND_BACK,GL_POINT); 
	    drawBooms(projectboom, lod);
	    glPopAttrib();
	    }
	else
	    drawBooms(projectboom, lod);
	}



    /**********************************/ 
    /* draw the targets               */
    /**********************************/
    
    for(temptarget = targets->next;temptarget != NULL;temptarget = temptarget->next)
	if (temptarget->monster.human)
	    {
	    glPushMatrix();
	    glTranslatef(temptarget->x, 0, temptarget->z);
	    glRotatef(strikeAngle(1, still), 0, 1, 0);
	    glTranslatef(-temptarget->x, 0, -temptarget->z);
	    drawAMonster(temptarget->x, temptarget->monster, temptarget->z, 1,view);
	    glPopMatrix();
	    }
	else
	    drawAMonster(temptarget->x, temptarget->monster, temptarget->z, 1,view);


    /**********************************/ 
    /* draw the player's monster      */
    /**********************************/

    glPushMatrix();
    glRotatef(strikeAngle(0, still), 0, 1, 0);
    if (!isDisguised())
	drawAMonster(0, Googelon, 0, 0,view);
    glPopMatrix();
    temptarget = secondPlayer();
    drawStrike(0, 0, 0, Googelon.headHorzRotate, still);
    if (temptarget != NULL)
	drawStrike(1, temptarget->x, temptarget->z, temptarget->monster.headHorzRotate, still);
    drawSwim(blend);
    drawMarks();
    drawThrow(still);

    /**********************************/
    /* draw explosions                */
    /*                                */
    /* explosions must be last so     */
    /* other things can be seen       */
    /* throught them                  */
    /**********************************/

    if (projectboom->next != NULL)
	{
	if (lod == -1)
	    {
	    glPushAttrib(GL_POLYGON_BIT);
	    glPolygonMode(GL_FRONT_AND_BACK,GL_POINT); 
	    drawBooms(projectboom, lod);
	    glPopAttrib();
	    }
	else
	    drawBooms(projectboom, lod);
	}

    drawDisaster(still);
    drawMissile(still);

    /* smoke is transparent: it comes after everything else */
    if (lod >= 1)
	drawSmoke(scrollX, scrollZ, still);

    if (isNight())
	{
	darkenWorld();
	drawLights(scrollX, scrollZ);
	}

    glDisable(GL_FOG);

    glPopMatrix();
}

static void drawHalves(int eyeball, float still)
{
    int half, wide = viewW;

    viewW = wide / 2;
    for (half = 0; half < 2; half++)
	{
	lookAt(half);
	glViewport(half * (wide - viewW), 0, viewW, viewH);
	drawWorld(eyeball, still);
	}
    viewW = wide;
    glViewport(0, 0, viewW, viewH);
    lookAt(-1);
}

void doDrawing (int eyeball)
    {
    GLenum glErrorVal;
    GLint tmp[4];
    float still = paused ? 1 : blend;	/* for what does not move during a pause */
    struct targetInfo * temptarget;

    /***********************/
    /* check for GL errors */
    /***********************/


/* mac 68K version giving a spurious error mesage here */

    glErrorVal = glGetError();
#ifndef MACVERSION
    if (glErrorVal != GL_NO_ERROR)
    {
	   showError((char *) gluErrorString(glErrorVal));
       printf("main.c 1159\n");
    }
#endif

    /* if line widths are integral Mesa chokes in a large window */

	if (lod > -1)
    	glLineWidth(2.01);
    else
    	glLineWidth(1.01);

    if (lod >= 2)
	glShadeModel(GL_SMOOTH);
    else
	glShadeModel(GL_FLAT);
	

    /****************************************************************/
    /* MUST enable dithering or the 8-bit machines look REALLY ugly */
    /****************************************************************/
    
    glEnable(GL_DITHER);


    if (splitScreen())
	drawHalves(eyeball, still);
    else
	{
	lookAt(-1);
	drawWorld(eyeball, still);
	}
    
    if (!backdrop)
	{
	glGetIntegerv(GL_VIEWPORT, tmp);
	viewL = tmp[0];
	viewR = viewL+tmp[2] - 1;

	glPushMatrix();
    
	/**********************************/
	/* print the overlays             */
	/**********************************/
    
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	setPerspective(60);
	glMatrixMode(GL_MODELVIEW);

	switch(eyeball){
	    case 2: glCallList(overviewLookat);

		    break;
	    case 0: gluLookAt( 0.065, 0, 9,  0.065, 0, 0, 0,1,0);

		    break;
	    case 1: gluLookAt(-0.065, 0, 9, -0.065, 0, 0, 0,1,0);

		    break;
	    }

	drawWeather(still);
	if (splitScreen())
	    drawBorder();

	applyStyle();
	applyFilter();
	keepMoment();

	textLineWidth = (viewR-viewL) / 300.0;
	if (textLineWidth < 1)
	    textLineWidth = 1.01;

if (lod == -1)
textLineWidth = 1.01;

	/* if line widths are integral Mesa chokes in a large window */
	glLineWidth(textLineWidth);

	/* showText(Googelon.energyRemaining,  Googelon.monsterScore,
	(long) (viewR-viewL), paused);   */   

	if (editing)
	    showEditor();
	else if (photoMode)
	    showPhoto();
	else
	    showText(targets, Googelon.energyRemaining,  Googelon.monsterScore,
	    showframes, paused, pointerGrab,
	    ((mode == PLAYMODE) && !arenaGame && !training()) ? buildingsToDestroy : -1);

	if (quitAsked)
	    showQuit();
	else if (recalling())
	    showRecall();
	else if (editing || photoMode)
	    ;
	else if (pauseMenu())
	    showPause();
	else if (showAlbum)
	    showAlbumScreen();
	else if (showSaves)
	    showSaveScreen();
	else if (showFilms)
	    showFilmScreen();
	else if (showSheets)
	    showSheetScreen();
	else if (showTrophies)
	    showTrophiesScreen();
	else if (showSettings)
	    showSettingsScreen(settingsLine, lod);
	else if (showControls)
	    showControlsScreen(controlsLine, controlsWaiting, lod);
	else if (pageWaits())
	    showPage();
	else if ((mode == PLAYMODE) && newsOnAir)
	    showNews();
	else if ((mode == PLAYMODE) && offering)
	    showHand();
	else if ((mode == PLAYMODE) && choosingRoad)
	    showMap(lod);
	else if ((mode == PLAYMODE) && (choicesLeft > 0))
	    showUpgrades(lod);
	else if (mode == DEMOMODE)
    {
	    if (!(Googelon.timeDead > 100) && !victory && !showOptions)
		if (Googelon.moveCount < 150)
		    {
		    showScores(itsChristmas, G, V, T, F, M, Googelon, mainCounter, offsetX, lod);
		    if (gameMode && (gameMode != GAMECHALLENGE) && (gameMode != GAMEDEFEND) && (gameMode != GAMEOWN) && (gameMode != GAMEARENA) && ((gameMode < FIRSTSPECIAL) || (gameMode == GAMEWEEK)))
			showModeTitle();
		    }
		else

#ifdef SOUND
		    showText2((long) (viewR-viewL), getSoundOn(), noSound, getMusicOn(),
			    mode3D, no3D, lod, paused, itsChristmas, pointerGrab);
#else    
		    showText2((long) (viewR-viewL), 0, noSound, 0,
			    mode3D, no3D, lod, paused, itsChristmas, pointerGrab);
#endif	    
	    showText3(lod);

	    if (showOptions)
	        doOptions(Googelon, (long) (viewR-viewL),  mainCounter, itsChristmas, offsetX, lod);
	    else
            showText4();	    
    
        if (((Googelon.timeDead > 100) || victory) && !showOptions)
		    doSummary(Googelon.monster,  victory ? victory : Googelon.timeDead,
		        (long) (viewR-viewL), killtanks, killmtanks, 
		        killhelos, killCHHs, killmechags, killheros,
		        killplanes, killlaunchers, killfighters,
		        mainCounter, lod, moreThanOne, victory != 0,
		        Googelon.monsterScore);	
        }
        else

            if((levelEndCount > 0) && (slowLeft() > 0))
                ;	/* let the player see the fall of the boss */
            else if(levelEndCount > 0)
                showCityDestroyed(cityName(),
                    bossBonus + roadBonus() + (survivalGame ? CITYBONUS(0) : CITYBONUS(currentLevel)), lod);
            else if(levelStartCount > 0)
            {
                if (challengeGame)
                    showMessage(challengeName(challenge), challengeRule(challenge), lod);
                else if (!showStory())
                    showMessage(cityName(), hiding() ? T(hiderule) : defendGame ? T(defendrule) : modeRule(), lod);
            }
            else if (bossCount > 0)
                showBossMessage(bossOfCity(currentLevel), lod);
            else if (waveCount > 0)
                showWave(wave, 1, lod);

	if ((mode == PLAYMODE) && !editing && !photoMode && !showSettings && !showControls)
	    {
	    if (duoHelp())
		showDuoHelp(lod);
	    if (currentHint() >= 0)
		showHint(currentHint(), lod);
	    showEffects();
	    showReplay();
	    if (currentHint() < 0)
		showRadio();
	    showGhostLead();
	    if (miniMap && !hiding() && (view != MAPVIEW) && !newsOnAir)
		showMiniMap();
	    }

	/* it stays under the summary of the game */
	if (survivalGame && !showOptions && !showControls && !showSettings && !showTrophies && !showSheets && !showFilms && !showSaves && !showAlbum)
	    showWave(wave, 0, lod);
	
	    glPopMatrix();
	}

/* part of test to see if single buffering can be used in vector mode
if (lod > -1 )
*/



    capture();
    glutSwapBuffers();
   
}
void doDisplay(void)
{
    blendStep();
    swapCamera(1);
    swapFree(1);
    paintSky();

    if (!mode3D)
	{	
	/**********************************/
	/* draw in mono                   */
	/**********************************/

	if (lod == -1)
	    glClear(GL_COLOR_BUFFER_BIT);
	else		
	    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
 
 	doDrawing(2);
 	}
    else
	{	
	short Height3d,  Width3d;

	/**********************************/
	/* draw in stereo                 */
	/**********************************/

	if (doBigClear)
	    {
	    glViewport(0,  0, XMAXSCREEN+1, YMAXSCREEN+1);
	    glScissor(0,  0, XMAXSCREEN+1, YMAXSCREEN+1);

	    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
	    doBigClear -= 1;
	    }

	Height3d = (short) windowTall/4;
	Width3d = (short) windowWide/2;

	glViewport((short) (XMAXSCREEN/2 - Width3d),
	    (short) (YMAXSTEREO/2 - Height3d),
	    ( (short) (XMAXSCREEN/2 + Width3d))-((short) (XMAXSCREEN/2 - Width3d))+1, 
	    ( (short) (YMAXSTEREO/2 + Height3d))-( (short) (YMAXSTEREO/2 - Height3d))+1);
	    
	glScissor((short) (XMAXSCREEN/2 - Width3d),  (short) (YMAXSTEREO/2 - Height3d),
	    ( (short) (XMAXSCREEN/2 + Width3d))-((short) (XMAXSCREEN/2 - Width3d))+1,
	    ( (short) (YMAXSTEREO/2 + Height3d))-( (short) (YMAXSTEREO/2 - Height3d))+1);

	glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);

	doDrawing(0);

	glViewport((short) (XMAXSCREEN/2 - Width3d),
	    (short) (YOFFSET+YMAXSTEREO/2 - Height3d),
	    ( (short) (XMAXSCREEN/2 + Width3d))-((short) (XMAXSCREEN/2 - Width3d))+1, 
	    ((short) (YOFFSET+YMAXSTEREO/2 + Height3d))-( (short) (YOFFSET+YMAXSTEREO/2 - Height3d))+1);
	
	glScissor((short) (XMAXSCREEN/2 - Width3d),  (short) (YOFFSET+YMAXSTEREO/2 - Height3d),
	    ( (short) (XMAXSCREEN/2 + Width3d))-((short) (XMAXSCREEN/2 - Width3d))+1,
	    ((short) (YOFFSET+YMAXSTEREO/2 + Height3d))-( (short) (YOFFSET+YMAXSTEREO/2 - Height3d))+1);

	glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);

	doDrawing(1);
	}

    swapFree(0);
    swapCamera(0);
    restoreStep();
 }
//cambia el tamaño de la ventana...hay que hacer algunos ajustes
void reshape( int width, int height )
{
    if (height < 1)
	height = 1;
    if (width < 1)
	width = 1;

    viewW = width;
    viewH = height;
    glViewport(0, 0, width, height);
}
