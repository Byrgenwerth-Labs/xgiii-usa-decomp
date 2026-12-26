// CHEAT.c -- cheat codes that a player enters with the pad

#include "common.h"

int cheatInfiniteAmmo[] = { 2, 0, 8, 0, 1, 0, 4, 0, 10, 0, 5, -1 };
int cheatInfiniteShield[] = { 5, 0, 10, 0, 3, 0, 12, -1 };
int cheatDoubleWinnings[] = { 1, 0, 2, 0, 8, 0, 4, 0, 4, 0, 8, 0, 2, 0, 1, -1 };
int cheatWinRace[] = { 15, 0, 10, 0, 12, 0, 15, -1 };
int cheatUnlockTracks[] = { 1, 0, 1, 0, 2, 0, 2, 0, 8, 0, 8, 0, 4, 0, 4, 0, 15, -1 };
int cheatSuperRace[] = { 1, 0, 2, 0, 1, 0, 4, 0, 1, 0, 8, 0, 5, 0, 10, -1 };
int cheatLoadsaMoney[] = {
    1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0, 4, 0, 4, 0, 4, 0, 4, 0, 4, 0, 8, 0, 8, 0, 8, 0, 8,
    0, 8, 0, 15, -1
};
sGameCheats gGameCheatsVar;

/*
================
CheatInit

Forgets the buttons pressed so far and the messages. The cheats that are on stay on
================
*/
void CheatInit(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        gGameCheatsVar.pos[i] = 0;
        gGameCheatsVar.message[i] = CHEAT_MSG_NONE;
    }
}

/*
================
CheatInitSystem

Switches all cheats off
================
*/
void CheatInitSystem(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        gGameCheatsVar.playerCheats[i] = 0;
    }

    CheatInit();
}

/*
================
CheatCheckForCode

Tells if a code, which ends with -1, is what a player pressed last, and takes it out of the buffer
================
*/
bool CheatCheckForCode(int player, int *pCheatCode)
{
    bool result = false;
    int cheatLength;
    int bufferLen;
    int i;
    int bufferPos;

    cheatLength = 0;
    while (pCheatCode[cheatLength] != -1) {
        cheatLength++;
    }

    bufferLen = gGameCheatsVar.pos[player];

    if (bufferLen >= cheatLength) {
        bufferPos = bufferLen - cheatLength;
        result = true;

        for (i = 0; i < cheatLength; i++) {
            if (gGameCheatsVar.cheatKeyBuffer[player][bufferPos + i] != pCheatCode[i]) {
                result = false;
                break;
            }
        }

        if (result == true) {
            gGameCheatsVar.pos[player] -= cheatLength;
        }
    }

    return result;
}

/*
================
CheatApplyCheats

Fills up ammunition and shield of the players who have the cheat for it
================
*/
void CheatApplyCheats(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        u16 playerCheats;

        playerCheats = gGameCheatsVar.playerCheats[i];

        if (playerCheats & CHEAT_INFINITE_AMMO) {
            gCycleVar.pCycles[i]->ammo = gCycleVar.pCycles[i]->ammoMax;
        }

        if (playerCheats & CHEAT_INFINITE_SHIELD) {
            gCycleVar.pCycles[i]->shield = gCycleVar.pCycles[i]->shieldMax;
        }
    }
}

/*
================
CheatMessage

Returns the number of the message to show to a player, one of eCheatMessages. Each is there for three seconds
================
*/
u32 CheatMessage(int player, tTime time)
{
    int messageNo = CHEAT_MSG_NONE;

    if (gGameCheatsVar.message[player]) {
        if (time < gGameCheatsVar.messageStartTime[player] + 3000) {
            messageNo = gGameCheatsVar.message[player];
        } else {
            gGameCheatsVar.message[player] = CHEAT_MSG_NONE;
        }
    }

    return messageNo;
}

/*
================
CheatReadKeys

Reads L1, L2, R1 and R2 of both pads (the bits 1, 2, 4 and 8 of a code) and switches cheats on or off.
Each change of what is held goes into the player's buffer, with 0 for no button at all
================
*/
u32 CheatReadKeys(tTime time)
{
    int i;
    int j;
    int code;

    for (i = 0; i < 2; i++) {
        int lastCode = -1;
        int bufferPos;

        bufferPos = gGameCheatsVar.pos[i];

        code = 0;
        if (InputHeld(i, INPUT_KEY_L1)) {
            code |= 1;
        }
        if (InputHeld(i, INPUT_KEY_L2)) {
            code |= 2;
        }
        if (InputHeld(i, INPUT_KEY_R1)) {
            code |= 4;
        }
        if (InputHeld(i, INPUT_KEY_R2)) {
            code |= 8;
        }

        if (bufferPos > 0) {
            lastCode = gGameCheatsVar.cheatKeyBuffer[i][bufferPos - 1];
        }

        if (lastCode != code) {
            if (code == 0) {
                gGameCheatsVar.cheatKeyBuffer[i][bufferPos] = 0;
                bufferPos++;
            } else if (lastCode == 0) {
                gGameCheatsVar.cheatKeyBuffer[i][bufferPos] = code;
                bufferPos++;
            } else if (bufferPos > 0) {
                // buttons of one step are hardly ever pressed in the same frame
                gGameCheatsVar.cheatKeyBuffer[i][bufferPos - 1] |= code;
            } else if (bufferPos == 0) {
                gGameCheatsVar.cheatKeyBuffer[i][0] = code;
                bufferPos = 1;
            }
        }

        gGameCheatsVar.pos[i] = bufferPos;

        if (gGameCheatsVar.pos[i] >= 79) {
            // BUG: the last step reads one entry behind the buffer
            for (j = 0; j < 80; j++) {
                gGameCheatsVar.cheatKeyBuffer[i][j] = gGameCheatsVar.cheatKeyBuffer[i][j + 1];
            }
            gGameCheatsVar.pos[i]--;
        }

        if (CheatCheckForCode(i, cheatInfiniteAmmo)) {
            if (gGameCheatsVar.playerCheats[i] & CHEAT_INFINITE_AMMO) {
                gGameCheatsVar.playerCheats[i] &= ~CHEAT_INFINITE_AMMO;
                gGameCheatsVar.message[i] = CHEAT_MSG_INFINITE_AMMO_OFF;
            } else {
                gGameCheatsVar.playerCheats[i] |= CHEAT_INFINITE_AMMO;
                gGameCheatsVar.message[i] = CHEAT_MSG_INFINITE_AMMO_ON;
            }
            gGameCheatsVar.messageStartTime[i] = time;
        }

        if (CheatCheckForCode(i, cheatInfiniteShield)) {
            if (gGameCheatsVar.playerCheats[i] & CHEAT_INFINITE_SHIELD) {
                gGameCheatsVar.playerCheats[i] &= ~CHEAT_INFINITE_SHIELD;
                gGameCheatsVar.message[i] = CHEAT_MSG_INFINITE_SHIELD_OFF;
            } else {
                gGameCheatsVar.playerCheats[i] |= CHEAT_INFINITE_SHIELD;
                gGameCheatsVar.message[i] = CHEAT_MSG_INFINITE_SHIELD_ON;
            }
            gGameCheatsVar.messageStartTime[i] = time;
        }

        if (CheatCheckForCode(i, cheatDoubleWinnings)) {
            gGameCheatsVar.playerCheats[i] |= CHEAT_DOUBLE_PRIZEMONEY;
            gGameCheatsVar.message[i] = CHEAT_MSG_DOUBLE_PRIZEMONEY;
            gGameCheatsVar.messageStartTime[i] = time;
        }

        if (CheatCheckForCode(i, cheatWinRace)) {
            gGameCheatsVar.playerCheats[i] |= CHEAT_WIN_THIS_RACE;
            gGameCheatsVar.message[i] = CHEAT_MSG_WIN_THIS_RACE;
            gGameCheatsVar.messageStartTime[i] = time;
        }

        // these two hold for the game, not for one player
        if (CheatCheckForCode(i, cheatUnlockTracks)) {
            gGameCheatsVar.playerCheats[0] |= CHEAT_UNLOCK_TRACKS;
            gGameCheatsVar.message[0] = CHEAT_MSG_UNLOCK_TRACKS;
            gGameCheatsVar.messageStartTime[i] = time;    // BUG: the message is always the first player's, its time isn't
        }

        if (CheatCheckForCode(i, cheatSuperRace)) {
            gGameCheatsVar.playerCheats[0] |= CHEAT_SUPER_RACE;
            gGameCheatsVar.message[0] = CHEAT_MSG_SUPER_RACE;
            gGameCheatsVar.messageStartTime[i] = time;    // BUG: as above
        }

        if (CheatCheckForCode(i, cheatLoadsaMoney)) {
            gGameCheatsVar.playerCheats[i] |= CHEAT_LOADSAMONEY;
            gGameCheatsVar.message[i] = CHEAT_MSG_LOADSAMONEY;
            gGameCheatsVar.messageStartTime[i] = time;
        }
    }

    return 0;
}

/*
================
CheatSetFlag

Switches cheats on for a player, or for both if player is -1
================
*/
void CheatSetFlag(int flag, int player)
{
    if (player == -1) {
        int i;

        for (i = 0; i < 2; i++) {
            gGameCheatsVar.playerCheats[i] |= flag;
        }
    } else {
        gGameCheatsVar.playerCheats[player] |= flag;
    }
}

/*
================
CheatClearFlag

Switches cheats off for a player, or for both if player is -1
================
*/
void CheatClearFlag(int flag, int player)
{
    if (player == -1) {
        int i;

        for (i = 0; i < 2; i++) {
            gGameCheatsVar.playerCheats[i] &= ~flag;
        }
    } else {
        gGameCheatsVar.playerCheats[player] &= ~flag;
    }
}
