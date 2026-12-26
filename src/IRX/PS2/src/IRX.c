// IRX.c -- loads the modules of the I/O processor

#include "common.h"

sIRXClass gIRXVar;

/*
================
IRXInit

Sets the two folders that a module's name can refer to
================
*/
void IRXInit(char *pGlobalPath, char *pLocalPath)
{
    sIRXClass *pIRXVar = &gIRXVar;    // our name

    pIRXVar->pGlobalPath = pGlobalPath;
    pIRXVar->pLocalPath = pLocalPath;
}

/*
================
IRXLoadList

Loads modules by their names, without the ending. A name starts with a + for the global folder or a - for the local one. bCD adds the
version that a file on the disc has. Returns false at the first one that fails
================
*/
bool IRXLoadList(char **ppIRXList, u32 numIRX, bool bCD)
{
    sIRXClass *pIRXVar = &gIRXVar;
    char irxName[256];
    char *pIRXName;
    u32 i;

    sceSifInitRpc(0);

    for (i = 0; i < numIRX; i++, ppIRXList++) {
        pIRXName = *ppIRXList;

        if (*pIRXName == '+') {
            strcpy(irxName, pIRXVar->pGlobalPath);
            pIRXName++;
        } else if (*pIRXName == '-') {
            strcpy(irxName, pIRXVar->pLocalPath);
            pIRXName++;
        }

        strcat(irxName, strupr(pIRXName));
        strcat(irxName, ".IRX");

        if (bCD) {
            strcat(irxName, ";1");
        }

        if (sceSifLoadModule(irxName, 0, NULL) < 0) {
            return false;
        }
    }

    return true;
}
