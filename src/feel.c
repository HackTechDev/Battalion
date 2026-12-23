/*
 * feel.c
 * the blows are felt in the hands: the gamepad vibrates, and the phone too
 * in the version for the browser
 */

#include "game.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#elif defined(__linux__)
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <linux/input.h>
#endif

#define BLOW	    1	    /* energy lost in a step from which it is felt */
#define RESTTIME    5	    /* steps between two small shocks */

int vibration = 1;	    /* a setting */
static float energyBefore;
static int rest;
static int shocks;	    /* for the scenarios */

int shocksFelt(void)
{
    return(shocks);
}

#if defined(__linux__) && !defined(__EMSCRIPTEN__)

/* only a gamepad lets the player write in its file, and has a motor */

#define LOOKTIME    250	    /* steps between two searches: it may be plugged later */

static int motor = -1, effectId = -1;

static int hasMotor(int file)
{
    unsigned char bits[FF_MAX / 8 + 1];

    memset(bits, 0, sizeof(bits));
    return((ioctl(file, EVIOCGBIT(EV_FF, sizeof(bits)), bits) >= 0) && ((bits[FF_RUMBLE / 8] >> (FF_RUMBLE % 8)) & 1));
}

static void findMotor(void)
{
    static int lookedAt = -LOOKTIME;
    struct dirent * entry;
    char path[300];
    DIR * dir;

    if ((motor >= 0) || (abs(mainCounter - lookedAt) < LOOKTIME))
	return;
    lookedAt = mainCounter;
    dir = opendir("/dev/input");
    if (dir == NULL)
	return;
    while ((motor < 0) && ((entry = readdir(dir)) != NULL))
	{
	if (strncmp(entry->d_name, "event", 5) != 0)
	    continue;
	snprintf(path, sizeof(path), "/dev/input/%s", entry->d_name);
	motor = open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
	if ((motor >= 0) && !hasMotor(motor))
	    {
	    close(motor);
	    motor = -1;
	    }
	}
    closedir(dir);
    effectId = -1;
}

static void vibrate(float strength, int time)
{
    struct ff_effect effect;
    struct input_event play;

    findMotor();
    if (motor < 0)
	return;
    memset(&effect, 0, sizeof(effect));
    effect.type = FF_RUMBLE;
    effect.id = effectId;
    effect.u.rumble.strong_magnitude = 0xffff * strength;
    effect.u.rumble.weak_magnitude = 0xffff * strength * 0.6;
    effect.replay.length = time;
    memset(&play, 0, sizeof(play));
    play.type = EV_FF;
    play.value = 1;
    if (ioctl(motor, EVIOCSFF, &effect) >= 0)
	{
	effectId = play.code = effect.id;
	if (write(motor, &play, sizeof(play)) == sizeof(play))
	    return;
	}
    /* it has been unplugged */
    if (errno == ENODEV)
	{
	close(motor);
	motor = -1;
	}
}

#elif defined(__EMSCRIPTEN__)

static void vibrate(float strength, int time)
{
    EM_ASM({ vibratePage($0, $1); }, strength, time);
}

#else

static void vibrate(float strength, int time)
{
}

#endif

/* strength: from 0 to 1; time: milliseconds */

void feelShock(float strength, int time)
{
    if (!vibration || (mode != PLAYMODE) || replaying() || defendGame || editing)
	return;
    shocks += 1;
    vibrate((strength > 1) ? 1 : strength, time);
}

/* one step */

void updateFeel(void)
{
    float lost = energyBefore - Googelon.energyRemaining;

    energyBefore = Googelon.energyRemaining;
    if (rest > 0)
	{
	rest -= 1;
	return;
	}
    if ((lost < BLOW) || (lost >= MAXLIFE))
	return;
    feelShock(0.25 + 0.06 * lost, 80 + ((lost > 10) ? 200 : 20 * lost));
    rest = RESTTIME;
}
