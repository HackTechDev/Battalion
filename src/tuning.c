/*
 * tuning.c
 * the speed, the resistance and the reach of the monsters and of the
 * vehicles: the values of the game, and those of the files
 * battalion.monsters and battalion.vehicles, which replace them
 */

#include <ctype.h>
#include "game.h"

#define MONSTERFILE "data/battalion.monsters"
#define VEHICLEFILE "data/battalion.vehicles"
#define NUMVEHICLES (FIGHTER + 1)

static struct monsterTuning monsters[NUMMONSTERS] = {
    /* speed, turn, cost, energy, wound, beam */
    {0.08,  30, 0.1,  0.1,  0.4,  4},	/* Googelon */
    {0.12,  40, 0.05, 0.14, 0.08, 4},	/* Vapour */
    {0.06,  35, 0.1,  0.1,  0.3,  4},	/* Techs */
    {0.12,  40, 0.06, 0.1,  1.6,  4},	/* Flutter */
    {0.075, 33, 0.1,  0.1,  0.4,  4},	/* Mekagon */
    {0.1,   45, 0.07, 0.1,  1.1,  4},	/* Arachna */
    {0.09,  40, 0.14, 0.1,  0.25, 4},	/* Vermis */
    {0.065, 36, 0.1,  0.1,  0.4,  4},	/* Florax */
    {0.05,  38, 0.09, 0.1,  0.35, 4},	/* Kraken */
    {0.055, 34, 0.1,  0.1,  0.45, 4},	/* Hydrax */
    {0.085, 36, 0.09, 0.1,  0.24, 4},	/* Kongar */
    {0.062, 38, 0.08, 0.1,  0.32, 4},	/* Morphax */
    {0.062, 42, 0.08, 0.1,  0.55, 4},	/* Medusar */
    {0.05,  30, 0.1,  0.1,  0.3,  4}};	/* Granitor */

static const char * monsterNames[NUMMONSTERS] = {
    "googelon", "vapour", "techs", "flutter", "mekagon", "arachna", "vermis", "florax", "kraken", "hydrax", "kongar", "morphax", "medusar", "granitor"};

static struct vehicleTuning vehicles[NUMVEHICLES] = {
    /* speed, range, nearest, strength */
    {1,   6,   0.5, 1},	    /* tank */
    {1.2, 3,   0.5, 1},	    /* maser */
    {1.5, 4,   0.5, 1},	    /* helicopter */
    {1,   4.5, 0.5, 50},    /* MechaG */
    {1.2, 4.5, 0.5, 20},    /* big helicopter */
    {1,   4,   0.5, 100},   /* hero */
    {4,   1.5, 0,   1},	    /* airplane */
    {0.8, 4,   0.5, 1},	    /* launcher */
    {6,   5,   4.5, 1}};    /* fighter */

static const char * vehicleNames[NUMVEHICLES] = {
    "tank", "maser", "helicopter", "mechag", "bighelicopter", "hero", "airplane", "launcher", "fighter"};

const struct monsterTuning * monsterTuning(int monster)
{
    return(&monsters[monster]);
}

const struct vehicleTuning * vehicleTuning(int type)
{
    return(&vehicles[type]);
}

/* each line is a name, then its values; a wrong line changes nothing */

static void readTuning(const char * name, const char ** names, int count, float * table, int columns, const float (* limits)[2])
{
    char path[MAXPATH + 32], line[200], word[32];
    float values[8];
    char * at, * end;
    FILE * f;
    int number = 0, i, row;

    snprintf(path, sizeof(path), "%s%s", dataPath, name);
    f = fopen(path, "r");
    if (f == NULL)
	return;
    while (fgets(line, sizeof(line), f) != NULL)
	{
	number += 1;
	if ((sscanf(line, "%31s", word) != 1) || (word[0] == '#'))
	    continue;
	for (row = 0; (row < count) && (strcmp(word, names[row]) != 0); row++)
	    ;
	at = strstr(line, word) + strlen(word);
	for (i = 0; i < columns; i++, at = end)
	    {
	    values[i] = strtod(at, &end);
	    if ((end == at) || !(values[i] >= limits[i][0]) || !(values[i] <= limits[i][1]))
		break;
	    }
	if ((row == count) || (i < columns))
	    printf("%s, line %d: wrong name or value, ignored\n", path, number);
	else
	    memcpy(table + row * columns, values, columns * sizeof(float));
	}
    fclose(f);
}

void loadTuning(void)
{
    static const float monsterLimits[][2] = {{0.01, 0.4}, {1, 200}, {0, 5}, {0, 5}, {0, 20}, {0.5, 12}};
    static const float vehicleLimits[][2] = {{0, 20}, {0.5, 20}, {0, 20}, {1, 1000}};

    readTuning(MONSTERFILE, monsterNames, NUMMONSTERS, &monsters[0].speed,
	       sizeof(monsters[0]) / sizeof(float), monsterLimits);
    readTuning(VEHICLEFILE, vehicleNames, NUMVEHICLES, &vehicles[0].speed,
	       sizeof(vehicles[0]) / sizeof(float), vehicleLimits);
}

/* the cities which have an airport, see airport.c */

int airportCities(void)
{
    /* Andyville, Monstropolis, Base-Polaire, Sablonia and Megalopolis */
    return((1 << 1) | (1 << 4) | (1 << 6) | (1 << 9) | (1 << MEGACITY));
}
