// LEVEL.c -- loads and frees the resource file of a track

#include "common.h"

sLevelList gLevelList[10] = {
    { "HILLS.LVL", 0 },
    { "CITY.LVL", 0 },
    { "CANYON.LVL", 0 },
    { "DAM.LVL", 0 },
    { "OVAL.LVL", 0 },
    { "SEA.LVL", 0 },
    { "SNOW.LVL", 0 },
    { "CLOUD.LVL", 0 },
    { "DESERT.LVL", 0 },
    { "FARM.LVL", 0 }
};
sLevelClass gLevelVar;

/*
================
LevelLoad

Loads the resource file of a level, 1 to 10. The file has all of a track's data
================
*/
void LevelLoad(u32 level)
{
    sLevelClass *pLevelVar = &gLevelVar;    // our name

    pLevelVar->pLevelRes = NULL;

    ResLoad(gLevelList[level - 1].pFilename, (void **) &pLevelVar->pLevelRes);
}

/*
================
LevelFree
================
*/
void LevelFree(void)
{
    sLevelClass *pLevelVar = &gLevelVar;    // our name

    ResFree((void **) &pLevelVar->pLevelRes);
}
