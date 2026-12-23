/*
 * floors.c
 * the buildings with offices or flats do not all have the same height: some
 * floors more, or less, chosen by their place, so that a city never changes
 */

#include "game.h"

static const struct
    {
    int shape, rows;	    /* as it was drawn in 1994 */
    float step;		    /* between two floors */
    int choice[8];
    } kinds[] = {
	{1,  4, 0.3, {-2, -1, 0, 0, 1, 2, 3, 5}},
	{22, 3, 0.4, {-1, 0, 0, 1, 1, 2, 3, 4}},
	{23, 3, 0.4, {-1, 0, 0, 1, 1, 2, 3, 4}},
	{24, 3, 0.4, {-1, 0, 0, 1, 1, 2, 3, 4}},
	{34, 1, 0.4, {0, 0, 0, 0, 0, 1, 1, 1}},
	{36, 2, 0.4, {-1, 0, 0, 0, 0, 1, 1, 2}},
	{37, 3, 0.4, {-1, 0, 0, 0, 1, 1, 2, 3}},
	{NEONSHAPE, 3, 0.4, {-1, 0, 0, 0, 1, 1, 2, 3}},
	{-1}};

/* the floors which a new building has more than the usual ones */

int chooseFloors(int shape, float x, float z)
{
    unsigned int n = (unsigned int) (int) floor(10 * x + 0.5) * 7919u + (unsigned int) (int) floor(10 * z + 0.5) * 104729u + 31;
    int i;

    for (i = 0; kinds[i].shape != -1; i++)
	if (kinds[i].shape == shape)
	    {
	    n = (n ^ (n >> 7)) * 2654435761u;
	    return(kinds[i].choice[(n >> 16) % 8]);
	    }
    return(0);
}

/* what they add to its height */

float floorsHeight(struct tree * t)
{
    int i;

    if ((t->type != 1) || (t->floors == 0))
	return(0);
    for (i = 0; kinds[i].shape != -1; i++)
	if (kinds[i].shape == t->treeshape)
	    return(t->floors * kinds[i].step);
    return(0);
}

/* the highest ones resist better */

int floorsStrength(struct tree * t)
{
    return((t->floors >= 2) + (t->floors >= 4));
}
