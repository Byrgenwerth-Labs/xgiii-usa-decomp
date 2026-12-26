// RANDOM.c -- two rows of random numbers: one that is the same for the same seed, and one (ND) that needn't be

#include "common.h"

sRandomClass gRandomVar;

/*
================
RandomSetSeed

Sets where the first row starts
================
*/
void RandomSetSeed(u32 seed)
{
    sRandomClass *pRandomVars = &gRandomVar;

    pRandomVars->seed = seed;
}

/*
================
RandomGet

The next number, from all 32 bits
================
*/
u32 RandomGet(void)
{
    sRandomClass *pRandomVars = &gRandomVar;

    pRandomVars->seed = pRandomVars->seed * 1664525 + 1013904223;

    return pRandomVars->seed ^ (pRandomVars->seed >> 10);
}

/*
================
RandomGetRange

The next number from lower to upper, both included
================
*/
u16 RandomGetRange(u16 lower, u16 upper)
{
    u32 randomNum = RandomGet();

    randomNum = (((randomNum >> 16) * (upper - lower + 1)) >> 16) + lower;

    return randomNum;
}

/*
================
RandomSetNDSeed

Sets where the second row starts
================
*/
void RandomSetNDSeed(u32 seedND)
{
    sRandomClass *pRandomVars = &gRandomVar;

    pRandomVars->seedND = seedND;
}

/*
================
RandomGetND

The next number of the second row
================
*/
u32 RandomGetND(void)
{
    sRandomClass *pRandomVars = &gRandomVar;

    pRandomVars->seedND = pRandomVars->seedND * 1664525 + 1013904223;

    return pRandomVars->seedND ^ (pRandomVars->seedND >> 10);
}

/*
================
RandomGetNDRange

The next number of the second row, from lower to upper, both included
================
*/
u16 RandomGetNDRange(u16 lower, u16 upper)
{
    u32 randomNum = RandomGetND();

    randomNum = (((randomNum >> 16) * (upper - lower + 1)) >> 16) + lower;

    return randomNum;
}
