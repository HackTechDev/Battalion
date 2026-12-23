/*
 * A player simulated for the measures of balance.sh: it goes to the nearest
 * enemy, or else to the nearest building, aims and fires. It plays the six
 * monsters by the same rules, with the turning speed of the keyboard.
 */

#define BOTRANGE   3.4	    /* it opens fire from there */
#define BOTNEAR    2.2	    /* and does not come nearer */
#define BOTTIRED   20	    /* energy under which it rests... */
#define BOTRESTED  45	    /* ... until it has as much */

static int bot;
static int botRests, botWalks, botStuck, botDetour, botSide = 1;
static float botX, botZ;    /* place of the ground at the last step */

static int turnBot(int wanted, int now, int most)
{
    int d = wanted - now;

    while (d > 1800)
	d -= 3600;
    while (d < -1800)
	d += 3600;
    return(d > most ? most : d < -most ? -most : d);
}

/* the game is stopped until the choice is made: called outside of its steps */

static void chooseForBot(void)
{
    if (!bot || (mode != PLAYMODE))
	return;
    if (choosingRoad)
	takeRoad(0);
    while (choicesLeft > 0)
	chooseUpgrade((upgrades[0] + upgrades[1] + upgrades[2] + upgrades[3]) % NUMUPGRADES);
}

/* defends the city: one unit after the other, around the monster */

static int commander;

static void playCommander(void)
{
    static int turn;
    float a;
    int i;

    if (!commander || (commander == 3) || !defendGame || (mode != PLAYMODE) || (step % 10))
	return;
    chooseUnit(turn % 6);
    for (i = 0; i < 8; i++)
	{
	int before = defendMoney();

	a = (turn * 5 + i) * TWOPI / 8;
	setCursor(4 * sin(a), 4 * cos(a));
	placeUnit();
	if (defendMoney() < before)
	    {
	    turn++;
	    return;
	    }
	}
}

static void playBot(void)
{
    struct tank * t;
    struct tree * b;
    float x = 0, z = 0, h = 0.5, r, slope, best = 1e6, nearest = BOTNEAR, range = BOTRANGE;
    int horz, vert, left, isVehicle = 0;

    if ((mode != PLAYMODE) || Googelon.monsterIsDead)
	return;

    for (t = tanklist->next; t != NULL; t = t->next)
	{
	r = hypot(t->x, t->z);
	if (t->strength > 0)
	    r *= 0.5;		/* the boss first */
	if ((r < best) && ((r < 4.5) || (t->strength > 0)))
	    {
	    best = r;
	    x = t->x;
	    z = t->z;
	    /* the beam must end on what is on the ground */
	    h = (t->type == TANK) || (t->type == LAUNCHER) || (t->type == MASERTANK) ? 0 :
		(t->type == HERO) || (t->type == MECHAG) ? 0.6 : t->y - PLANEY;
	    isVehicle = 1;
	    }
	}
    if (!isVehicle)
	for (b = treelist->next; b != NULL; b = b->next)
	    if ((b->type == 1) && b->intact && !isShielded(b) && ((r = hypot(b->x, b->z)) < best))
		{
		best = r;
		x = b->x;
		z = b->z;
		h = 0.45;
		}
    if (best > 1e5)
	return;
    r = hypot(x, z);

    /* the pitch of the weapons gives the sine of their slope */
    horz = atan2(x, z) * 1800 / PI;
    slope = (1.2 - h) / (r > 0.1 ? r : 0.1);
    vert = (slope > 0.64) ? 400 : asin(slope) * 1800 / PI;

    /* the vapour burns what it goes through, and does not stop on it */
    if (Googelon.monster == VAPOUR)
	{
	nearest = 0;
	range = 2;
	if (r < 0.6)
	    horz = Googelon.headHorzRotate;
	}

    /* the vines are short, but longer when it stands */
    else if (Googelon.monster == HYDRAX)
	{
	nearest = 2.6;
	range = 3.2;
	}

    else if (Googelon.monster == MORPHAX)
	{
	nearest = isButterfly(&Googelon) ? 2.4 : 1.3;
	range = isButterfly(&Googelon) ? 3.0 : 1.8;
	}

    else if ((Googelon.monster == MEDUSAR) || (Googelon.monster == GRANITOR))
	{
	nearest = 1.3;
	range = 1.8;
	}

    else if (Googelon.monster == KONGAR)
	{
	nearest = 1.5;
	range = 2;
	}

    else if (Googelon.monster == KRAKEN)
	{
	nearest = 2;
	range = 2.1;
	}

    else if (Googelon.monster == FLORAX)
	{
	nearest = 2;
	range = isRooted(&Googelon) ? 4.4 : 2.5;
	}

    /* the worm comes out right under its target, and nothing stops it */
    else if (Googelon.monster == VERMIS)
	nearest = 0.5;

    /* what blocks the way is shot, or else avoided */
    left = abs(turnBot(horz, Googelon.headHorzRotate, 1800));
    if (botWalks && (hypot(globalxshift - botX, globalzshift - botZ) < 0.01))
	botStuck++;
    else if (botStuck > 0)
	botStuck--;
    botX = globalxshift;
    botZ = globalzshift;
    if (botStuck > (isVehicle ? 12 : 40))
	{
	botDetour = 25;
	botStuck = 0;
	botSide = -botSide;
	}
    else if (botStuck > 3)
	vert = 400;
    if (botDetour > 0)
	{
	horz += botSide * 900;
	vert = 400;
	left = abs(turnBot(horz, Googelon.headHorzRotate, 1800));
	if (left < 200)
	    botDetour--;
	}

    Googelon.headHorzRotate = (Googelon.headHorzRotate + 3600 +
	turnBot(horz, Googelon.headHorzRotate, 0.5 * Googelon.xspeed)) % 3600;
    Googelon.headVertRotate += turnBot(vert, Googelon.headVertRotate, 15);

    if (Googelon.energyRemaining < BOTTIRED)
	botRests = 1;
    else if (Googelon.energyRemaining > BOTRESTED)
	botRests = 0;

    /* tired, it only defends itself; it goes back from what is under its beam */
    Googelon.monsterGo = (left < 200) && ((r > nearest) || (botDetour > 0)) && (!botRests || isVehicle);
    Googelon.monsterBack = !Googelon.monsterGo && isVehicle && (slope > 0.6) && !goesThrough(&Googelon) && (botDetour == 0);
    botWalks = Googelon.monsterGo || Googelon.monsterBack;
    Googelon.beamOn = ((r < range) || (botStuck > 3) || (botDetour > 0)) &&
	((left < 60) || (Googelon.monster == VAPOUR)) &&
	(!botRests || (isVehicle && (Googelon.energyRemaining > 5)));
    if ((Googelon.monster == VERMIS) && Googelon.monsterGo)
	Googelon.beamOn = 0;

    if ((Googelon.monster == MEKAGON) && Googelon.beamOn && (missileRest() == 0))
	missileKey(0);
    if ((r < 1.3) && (left < 450) && (Googelon.monster != VAPOUR))
	startStrike(0);
    if ((r < 3) && !botRests)
	startPower();		/* does nothing if the gauge is not full */
}

/* the game, as it is played by the bot */

void __real_doUpdate(void);

void __wrap_doUpdate(void)
{
    if (bot)
	playBot();
    playCommander();
    __real_doUpdate();
}

/* nothing has to be drawn to measure a game */

void __real_doDisplay(void);

void __wrap_doDisplay(void)
{
    if (!bot && (commander < 2))
	__real_doDisplay();
}

/* what the bot has done; returns 1 when its game is over */

static int botBuildings, botCities, botLastCount, botLastLevel = -1, botStarted;

static int botOver(void)
{
    if (!bot || (!botStarted && (mode != PLAYMODE)))
	return(0);
    botStarted = 1;

    if (currentLevel != botLastLevel)
	{
	if (botLastLevel >= 0)
	    botCities++;
	botLastLevel = currentLevel;
	botLastCount = buildingsToDestroy;
	}
    if (buildingsToDestroy < botLastCount)
	botBuildings += botLastCount - buildingsToDestroy;
    botLastCount = buildingsToDestroy;

    return(Googelon.monsterIsDead || (mode != PLAYMODE));
}

static void reportBot(int step)
{
    if (bot)
	printf("BOT %d %d %d %d %d %d\n", Googelon.monster, Googelon.monsterScore, botBuildings,
	       botCities, step / 25, Googelon.monsterIsDead || (mode != PLAYMODE));
}
