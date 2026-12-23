/*****************************************************************/
/*                                                               */
/* This file has been included in the 2004 release of battalion  */
/* It contains the implementation of all sound related functions */
/*                                                               */
/*****************************************************************/
/*                                                               */
/*                                                               */
/*                                                               */
/*                                                               */
/*                                                               */
/*                                                               */
/* Author: J.Alemany Rubio                                       */
/*                                                               */
/*****************************************************************/

/*****************************************************************/
/* openAL headers*/
#ifdef SOUND


#include <stdio.h>
#include <AL/al.h>
#include <AL/alut.h>


#include "battalion.h"

extern int noSound;

int soundOn = 1;
int musicOn = 1;

extern int soundVolume, musicVolume;
extern struct monsterInfo Googelon;

int maxSources = 0;


struct audioSource
{
    ALuint nsource;
    ALint state;
};

/* same order as the sounds of battalion.h, then the music */
static const char * soundFiles[] = {
    "sounds/beam", "sounds/boom", "sounds/crash", "sounds/monsterbeam", "sounds/rocket",
    "sounds/slag", "sounds/tank", "sounds/tech", "sounds/electrical", "sounds/teleporter",
    "sounds/step", "sounds/metalstep", "sounds/flap", "sounds/power", "sounds/item", "sounds/boss",
    "sounds/swipe", "sounds/clawstep", "sounds/siren", "sounds/radio",
    "sounds/googelon", "sounds/vapour", "sounds/techs", "sounds/flutter", "sounds/mekagon", "sounds/arachna",
    "sounds/vermis", "sounds/florax", "sounds/kraken", "sounds/hydrax", "sounds/kongar", "sounds/morphax", "sounds/medusar", "sounds/granitor",
    "music/mbatt1", "music/mbatt2", "music/mbatt3", "music/mbatt4",
    "music/calm", "music/tense",	/* loops which replace the first one, see setMood() */
    /* the theme of each monster, played with the tense loop */
    "music/theme_googelon", "music/theme_vapour", "music/theme_techs", "music/theme_flutter", "music/theme_mekagon",
    "music/theme_arachna", "music/theme_vermis", "music/theme_florax", "music/theme_kraken", "music/theme_hydrax",
    "music/theme_kongar", "music/theme_morphax", "music/theme_medusar", "music/theme_granitor"};

#define NUM_BUFFERS  ((int) (sizeof(soundFiles) / sizeof(soundFiles[0])))
#define NUM_SOURCES  30


/**************************************************************** 
           OpenAL 
*****************************************************************/
ALfloat listenerPos[] = {0.0,0.0,1.0};
ALfloat listenerVel[] = {0.0,0.0,0.0};
ALfloat	listenerOri[] = {0.0,0.0,-1.0, 0.0,1.0,0.0};

ALuint	buffers[sizeof(soundFiles) / sizeof(soundFiles[0])];
ALuint  sources[NUM_SOURCES];

/****************************************************************/
/*              Functions used by the program                   */
/****************************************************************/


/****************************************************************/
/* Must be called first, at the beginning of the program        */
/****************************************************************/
int initSound()
{
    ALsizei    size,freq;
    ALenum     format;
    ALvoid     *data;
    ALboolean  al_bool;
    char       path[64];
    
    register int i;
    
    alGetError();
    
    /* Buffer generation */
    alGenBuffers(NUM_BUFFERS, buffers);
    
    
    if(alGetError() != AL_NO_ERROR)
	{
		printf("- Error creating buffers !!\n");
		return -1;
	}

    /* load of samples in wav format*/
    for (i = 0; i < NUM_BUFFERS; i++)
	{
	snprintf(path, sizeof(path), "battalion.data/%s.wav", soundFiles[i]);
	data = NULL;
	alutLoadWAVFile(path, &format, &data, &size, &freq, &al_bool);
	if (data == NULL)
	    {
	    printf("- Error loading %s\n", path);
	    continue;
	    }
	alBufferData(buffers[i], format, data, size, freq);
	alutUnloadWAV(format, data, size, freq);
	}

	alGetError();

	/* Source generation */
	alGenSources(NUM_SOURCES, sources);
	
    if(alGetError() != AL_NO_ERROR)
    {
    
		printf("- Error creating sources !!\n");
		alGenSources(8, sources);
    		if(alGetError() != AL_NO_ERROR)
			maxSources = 0;		
		else
			maxSources = 8;
		
	}
    else
	    maxSources = NUM_SOURCES;
	
	/*  source[0] is the monster source, source[1] is music source, then the two loops */
   for(i=FIRSTFREE; i<maxSources; i++)
   {
        alSourcef(sources[i],AL_PITCH,1.0f);
        alSource3f(sources[i],AL_POSITION,0,0,0);
        alSource3f(sources[i],AL_VELOCITY,0,0,0);
        alSourcei(sources[i],AL_LOOPING,AL_FALSE);
        
        /* distance model */
        alSourcef(sources[i],AL_ROLLOFF_FACTOR,0.8f);
        alSourcef(sources[i],AL_REFERENCE_DISTANCE,20.0f);
    }
	
    setVolumes();

    alListenerfv(AL_POSITION, listenerPos);
    alListenerfv(AL_VELOCITY, listenerVel);
    alListenerfv(AL_ORIENTATION,listenerOri);
	
    return 0;
}





/****************************************************************/
/*              Functions used by the program                   */
/****************************************************************/

/*--------------------------------------------------------------*/


/********************************************
     Possible states:
           
                AL_INITIAL
                AL_PLAYING
                AL_PAUSED
                AL_STOPPED 
*********************************************/

ALuint getFreeSource()
{
    ALuint nsource;
    ALint state;
    int i;
    
    nsource = 0;
    
    /* there are four sources reserved to monster and music */
    for(i=FIRSTFREE; i<maxSources  && nsource == 0; i++)
   	{
        alGetSourcei(sources[i], AL_SOURCE_STATE, &state);
   	
        if(state != AL_PLAYING)
        {
            nsource = sources[i];
            break;
        }
   	}
   	return nsource;
}


int isIdle(ALuint nsource)
{
    ALint state;
    alGetSourcei(nsource, AL_SOURCE_STATE, &state);
   	
    if(state != AL_PLAYING)
        return 1;
    
    /*else*/
    return 0; 
}

ALuint getPlayersSource()
{
    /* Our monster is always at 0,0,0*/
    alSource3f(sources[0],AL_POSITION, 0,0,0);
    return sources[0];
}

void exitSound()
{
    alDeleteSources( maxSources, sources );
    alDeleteBuffers( NUM_BUFFERS, buffers );
    
    return;
}

#define THEMEPART   0.65	    /* of the volume of the tense loop */
#define MOODSTEP    0.02	    /* two seconds from one music to another */

static float calmPart, tensePart;
static int currentMusic = -1;

/* apply the volumes; the ear is more sensitive to low ones */
void setVolumes()
{
    float sound = (float) soundVolume / MAXVOLUME;
    float music = (float) musicVolume / MAXVOLUME;
    int i;

    for (i = 0; i < maxSources; i++)
	if ((i < ID_MUSIC) || (i >= FIRSTFREE))
	    alSourcef(sources[i], AL_GAIN, sound * sound);
    if (maxSources == 0)
	return;
    alSourcef(sources[ID_MUSIC], AL_GAIN, music * music * (1 - calmPart - tensePart));
    alSourcef(sources[ID_CALM], AL_GAIN, music * music * calmPart);
    alSourcef(sources[ID_TENSE], AL_GAIN, music * music * tensePart);
    alSourcef(sources[ID_THEME], AL_GAIN, THEMEPART * music * music * tensePart);
}

/* the loop plays only while it can be heard */

static void playLoop(int source, int buffer, float part)
{
    int idle = isIdle(sources[source]);

    if ((part > 0) && idle)
	{
	alSourcei(sources[source], AL_BUFFER, buffers[buffer]);
	alSourcei(sources[source], AL_LOOPING, AL_TRUE);
	alSourcePlay(sources[source]);
	}
    else if ((part <= 0) && !idle)
	alSourceStop(sources[source]);
}

/* the theme of the monster begins with the tense loop: they last as long */

static void playTheme(void)
{
    static int played = -1;

    if ((played != Googelon.monster) && (played >= 0))
	{
	/* another monster: both begin again together */
	alSourceStop(sources[ID_THEME]);
	alSourceStop(sources[ID_TENSE]);
	playLoop(ID_TENSE, MUSIC_OFFSET + TENSE_MUSIC, tensePart);
	}
    played = Googelon.monster;
    playLoop(ID_THEME, MUSIC_OFFSET + THEME_MUSIC + played, tensePart);
}

/* called at each step: the parts of the music of the game which the calm */
/* and the tense loops take, from 0 to 1. They change slowly               */

void setMood(float calm, float tense)
{
    float before = calmPart + 2 * tensePart;

    if (maxSources == 0)
	return;
    if ((currentMusic != PLAY_MUSIC) || !musicOn)
	calm = tense = calmPart = tensePart = 0;
    calmPart += (calm > calmPart + MOODSTEP) ? MOODSTEP : (calm < calmPart - MOODSTEP) ? -MOODSTEP : calm - calmPart;
    tensePart += (tense > tensePart + MOODSTEP) ? MOODSTEP : (tense < tensePart - MOODSTEP) ? -MOODSTEP : tense - tensePart;
    if (calmPart + tensePart > 1)
	calmPart = 1 - tensePart;
    if (calmPart + 2 * tensePart != before)
	setVolumes();
    playLoop(ID_CALM, MUSIC_OFFSET + CALM_MUSIC, calmPart);
    playLoop(ID_TENSE, MUSIC_OFFSET + TENSE_MUSIC, tensePart);
    playTheme();
}

/* adds a sound */
int doSound(ALuint nsource, int nbuffer, ALboolean loop)
{
#ifdef __EMSCRIPTEN__
    if (!soundReady())
	return -1;
#endif
    if(soundOn != 0 && maxSources > 0)
    {
        alSourceStop(nsource);
	alSourcei(nsource,AL_BUFFER, buffers[nbuffer]);
	alSourcei(nsource, AL_LOOPING, loop);
	alSourcePlay(nsource);
	return 0;
    }
    return -1;
}

int doSoundAt(ALuint nsource, int nbuffer, ALboolean loop,
              float x, float y, float z)
{
    ALfloat position[3];

#ifdef __EMSCRIPTEN__
    if (!soundReady())
	return -1;
#endif
    if(soundOn != 0 && maxSources > 0)
    {
        position[0] = x;
        position[1] = y;
        position[2] = z;

        alGetError();  
        alSourceStop(nsource); 
        alSourcei(nsource,AL_BUFFER, buffers[nbuffer]);
        alSourcefv(nsource,AL_POSITION, position);
        alSourcei(nsource, AL_LOOPING, loop);
        alSourcePlay(nsource);
   	return 0;
    }
    return -1;
}

int playMusic(int nmusic, ALboolean loop)
{
    if(maxSources>0)
    {
	alSourceStop(sources[ID_MUSIC]);
    	alSourcei(sources[ID_MUSIC],AL_BUFFER, buffers[MUSIC_OFFSET+nmusic]);
    	alSourcei(sources[ID_MUSIC], AL_LOOPING, loop);
	alSourcePlay(sources[ID_MUSIC]);
	currentMusic = nmusic;
    
    	return 0;
    }
    return -1;
}

int stopMusic()
{
    currentMusic = -1;
    alSourceStop(sources[ID_MUSIC]);
    
    return 0;
}

/* the noise of the player's monster when it moves */
int doStepSound(int monster)
{
    static const int steps[NUMMONSTERS] = {HEAVYSTEP, -1, -1, FLAP, METALSTEP, CLAWSTEP, -1, CLAWSTEP, -1, HEAVYSTEP, HEAVYSTEP, CLAWSTEP, -1, HEAVYSTEP};

    if (steps[monster] == -1)
	return -1;
    return doSoundAt(getFreeSource(), steps[monster], AL_FALSE, 0, 0, 0);
}

/*--------------------------------------------------------------*/
/*this is for removing loop-sounds */
int stopSound(ALuint source)
{
    alSourceStop(source);
    return 0;
}

int stopAllSounds()
{
   register int i;
   /* there are four sources reserved to monster and music */
    for(i=FIRSTFREE; i<maxSources; i++)
    {
        alSourceStop(sources[i]);
    } 
    return 0;
}

/*--------------------------------------------------------------*/
void turnSoundOff()
{
    soundOn = 0;
}
    
void turnSoundOn()
{
    soundOn = 1;
}
    
void toggleSound()
{
    soundOn = !soundOn;
}
    
int getSoundOn()
{
    return(soundOn);
}
    
void turnMusicOff()
{
    musicOn = 0;
    alSourceStop(sources[ID_MUSIC]);
}
    
void turnMusicOn()
{
    musicOn = 1;
}
    
void toggleMusic()
{
    musicOn = !musicOn;
}
    
int getMusicOn()
{
    return(musicOn);
}
    
/*--------------------------------------------------------------*/    


#endif
