// PLAYER.c -- the players: which button does what, their input of each frame, and what it does to weapons and camera

#include "common.h"

int gLeanRate = 8;
sPlayerControls gPlayer1Controls[16] = {
    { INPUT_KEY_UP, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_UP },
    { INPUT_KEY_DOWN, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_DOWN },
    { INPUT_KEY_LEFT, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_LEFT },
    { INPUT_KEY_RIGHT, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_RIGHT },
    { INPUT_KEY_TRIANGLE, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_LOOKBACK | PLAYER_INPUT_BACK },
    { INPUT_KEY_CROSS, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_THRUST | PLAYER_INPUT_SELECT },
    { INPUT_KEY_SQUARE, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_FIRE | PLAYER_INPUT_DEFAULT },
    { INPUT_KEY_CIRCLE, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_TURBO },
    { INPUT_KEY_L1, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_WEAPON_DOWN },
    { INPUT_KEY_L2, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_AIRBRAKE_LEFT },
    { INPUT_KEY_L3, PLAYER_INPUT_ANYKEY },
    { INPUT_KEY_R1, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_WEAPON_UP },
    { INPUT_KEY_R2, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_AIRBRAKE_RIGHT },
    { INPUT_KEY_R3, PLAYER_INPUT_ANYKEY },
    { INPUT_KEY_SELECT, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_CAMERA_MODE },
    { INPUT_KEY_START, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_PAUSE }
};
sPlayerControls gPlayer2Controls[16] = {
    { INPUT_KEY_UP, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_UP },
    { INPUT_KEY_DOWN, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_DOWN },
    { INPUT_KEY_LEFT, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_LEFT },
    { INPUT_KEY_RIGHT, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_RIGHT },
    { INPUT_KEY_TRIANGLE, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_LOOKBACK | PLAYER_INPUT_BACK },
    { INPUT_KEY_CROSS, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_THRUST | PLAYER_INPUT_SELECT },
    { INPUT_KEY_SQUARE, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_FIRE | PLAYER_INPUT_DEFAULT },
    { INPUT_KEY_CIRCLE, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_TURBO },
    { INPUT_KEY_L1, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_WEAPON_DOWN },
    { INPUT_KEY_L2, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_AIRBRAKE_LEFT },
    { INPUT_KEY_L3, PLAYER_INPUT_ANYKEY },
    { INPUT_KEY_R1, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_WEAPON_UP },
    { INPUT_KEY_R2, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_AIRBRAKE_RIGHT },
    { INPUT_KEY_R3, PLAYER_INPUT_ANYKEY },
    { INPUT_KEY_SELECT, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_CAMERA_MODE },
    { INPUT_KEY_START, PLAYER_INPUT_ANYKEY | PLAYER_INPUT_PAUSE }
};
sPlayerClass gPlayerVar;

/*
================
PlayerInit

Sets the number of players and gives the two of them their buttons
================
*/
void PlayerInit(u32 numPlayers)
{
    sPlayerClass *pPlayerVar = &gPlayerVar;

    pPlayerVar->player[0].pControls = gPlayer1Controls;
    pPlayerVar->player[1].pControls = gPlayer2Controls;

    pPlayerVar->numPlayers = numPlayers;
}

/*
================
PlayerTerm

Does nothing
================
*/
void PlayerTerm(void)
{
}

/*
================
PlayerLevelInit

Prepares the players for a race.
BUG: the loop goes one player too far, and writes behind the players when both take part
================
*/
void PlayerLevelInit(u32 numPlayers)
{
    sPlayerClass *pPlayerVar = &gPlayerVar;
    u8 playerNum;

    for (playerNum = 0; playerNum <= numPlayers; playerNum++) {
        pPlayerVar->player[playerNum].bRaceFinished = false;
    }
}

/*
================
PlayerLevelTerm

Does nothing
================
*/
void PlayerLevelTerm(void)
{
}

/*
================
PlayerControl

A player's bike in each frame, as a task: reads the input, and changes the camera, looks back, fires and selects the weapons by it
================
*/
void PlayerControl(void *pData, tTime time)
{
    sCycle *pCycle = (sCycle *) pData;    // our name
    sPlayerInput *pInput;
    sPlayerInput *pPrevInput;
    u32 player;

    switch (pCycle->type) {
    case CYCLE_TYPE_PLAYER1:
        player = 0;
        break;

    case CYCLE_TYPE_PLAYER2:
        player = 1;
        break;

    case CYCLE_TYPE_PLAYER3:
    case CYCLE_TYPE_PLAYER4:
    default:
        return;
    }

    pInput = PlayerGetInput(player, time);
    pPrevInput = &gPlayerVar.player[player].prevInput;

    // the camera's mode changes once each time the button is pressed
    if (pInput->response & PLAYER_INPUT_CAMERA_MODE) {
        if (player == 0) {
            if (!gCameraVar.camera[0].bModeChange) {
                CameraNextMode(&gCameraVar.camera[0]);
            }
            gCameraVar.camera[0].bModeChange = true;
        } else if (player == 1) {
            if (!gCameraVar.camera[1].bModeChange) {
                CameraNextMode(&gCameraVar.camera[1]);
            }
            gCameraVar.camera[1].bModeChange = true;
        }
    } else {
        if (player == 0) {
            gCameraVar.camera[0].bModeChange = false;
        } else if (player == 1) {
            gCameraVar.camera[1].bModeChange = false;
        }
    }

    if ((pInput->response & PLAYER_INPUT_LOOKBACK) && gGameVar.gameMode == GAME_MODE_GAME_ACTIVE
            && gGameVar.gameSubMode == GAME_SUBMODE_RACE) {
        if (player == 0) {
            if (!((sCycle *) gCameraVar.camera[0].target.pData)->gameFlow.bIsDead) {
                gCameraVar.camera[0].bLookBack = true;
            }
        } else if (player == 1) {
            if (!((sCycle *) gCameraVar.camera[1].target.pData)->gameFlow.bIsDead) {
                gCameraVar.camera[1].bLookBack = true;
            }
        }
    } else {
        if (player == 0) {
            gCameraVar.camera[0].bLookBack = false;
        } else if (player == 1) {
            gCameraVar.camera[1].bLookBack = false;
        }
    }

    if (gCameraVar.pCamera->mode != CAMERA_MODE_FREE && gGameVar.gameSubMode == GAME_SUBMODE_RACE) {
        PlayerWepControl(pCycle->pCurWeapon, time);

        if (pInput->response & PLAYER_INPUT_FIRE) {
            if (pCycle->pCurWeapon) {
                PlayerWepState(pCycle->pCurWeapon, 1, time);

                // two kinds of weapon fire once each time the button is pressed
                if (pCycle->pCurWeapon->mode == PLAYERWEP_MODE_ONE_OFF || pCycle->pCurWeapon->mode == PLAYERWEP_MODE_CHARGE) {
                    if (!(pPrevInput->response & PLAYER_INPUT_FIRE)) {
                        PlayerWepFire(pCycle->pCurWeapon, pCycle->cycleNum, 1, time);
                    }
                } else {
                    PlayerWepFire(pCycle->pCurWeapon, pCycle->cycleNum, 1, time);
                }
            }
        } else {
            if (pCycle->pCurWeapon) {
                PlayerWepState(pCycle->pCurWeapon, 0, time);

                if (pCycle->pCurWeapon->timeStarted) {
                    PlayerWepStop(pCycle->pCurWeapon, 0, time);
                }
            }
        }

        if (pCycle->weaponFreezeCount == 0) {
            if ((pInput->response & PLAYER_INPUT_WEAPON_DOWN) && !(pPrevInput->response & PLAYER_INPUT_WEAPON_DOWN)) {
                if (pCycle->pCurWeapon) {
                    PlayerWepStop(pCycle->pCurWeapon, 1, time);

                    if (pCycle->pCurWeapon->pNext) {
                        pCycle->pCurWeapon = pCycle->pCurWeapon->pNext;
                    } else {
                        pCycle->pCurWeapon = pCycle->pWeaponList;
                    }

                    pCycle->weaponCycle = PLAYERWEP_CYCLE_DOWN;
                    pCycle->bWeaponChanging = true;
                    pCycle->weaponFreezeCount = 10;

                    CycleWeaponsPodSelect(pCycle, time);
                }
            }

            if ((pInput->response & PLAYER_INPUT_WEAPON_UP) && !(pPrevInput->response & PLAYER_INPUT_WEAPON_UP)) {
                if (pCycle->pCurWeapon) {
                    PlayerWepStop(pCycle->pCurWeapon, 1, time);

                    if (pCycle->pCurWeapon->pPrev) {
                        pCycle->pCurWeapon = pCycle->pCurWeapon->pPrev;
                    } else {
                        pCycle->pCurWeapon = pCycle->pWeaponListEnd;
                    }

                    pCycle->weaponCycle = PLAYERWEP_CYCLE_UP;
                    pCycle->bWeaponChanging = true;
                    pCycle->weaponFreezeCount = 10;

                    CycleWeaponsPodSelect(pCycle, time);
                }
            }
        } else {
            pCycle->weaponFreezeCount--;
        }
    }

    pCycle->lastUpdated = time;
    pCycle->task.time = time + 10;

    TaskCachedInsert(&pCycle->task);
}

/*
================
PlayerUpdateInputs

Reads every player's input
================
*/
void PlayerUpdateInputs(tTime time)
{
    sPlayerClass *pPlayerVar = &gPlayerVar;
    u32 players = pPlayerVar->numPlayers;
    u32 player;

    for (player = 0; player < players; player++) {
        PlayerGetInput(player, time);
    }
}

/*
================
PlayerGetInput

Reads a player's buttons and sticks, or takes them from the replay that is played. A replay that is recorded gets them
================
*/
sPlayerInput *PlayerGetInput(u32 player, tTime time)
{
    sPlayerClass *pPlayerVar = &gPlayerVar;
    sReplayClass *pReplayVar = &gReplayVar;
    sInputClass *pInputVar = &gInputVar;
    sPlayer *pPlayer;    // our name
    sPlayerInput *pInput;
    ePlayerInput response;
    sPlayerControls *pControls;

    pPlayer = &pPlayerVar->player[player];
    pInput = &pPlayer->input;
    pControls = pPlayer->pControls;

    pPlayer->prevInput = *pInput;

    if (pReplayVar->mode == REPLAY_PLAYING) {
        sReplayData *pData;

        pData = ReplayDataGet();

        if (pData) {
            *pInput = pData->input;
        } else {
            pReplayVar->mode = REPLAY_NONE;
        }
    } else {
        u32 i;

        response = PLAYER_INPUT_NONE;

        if (player == 0) {
            for (i = 0; i < 16; i++) {
                if (InputHeld(INPUT_PAD_1, pControls[i].key)) {
                    response |= pControls[i].response;
                }
            }

            pInput->steerX = pInputVar->padInput[0].analog[0].x;
            pInput->steerY = pInputVar->padInput[0].analog[0].y;
            pInput->thrust = pInputVar->padInput[0].analog[1].y;
        } else if (player == 1) {
            for (i = 0; i < 16; i++) {
                if (InputHeld(INPUT_PAD_2, pControls[i].key)) {
                    response |= pControls[i].response;
                }
            }

            pInput->steerX = pInputVar->padInput[1].analog[0].x;
            pInput->steerY = pInputVar->padInput[1].analog[0].y;
            pInput->thrust = pInputVar->padInput[1].analog[1].y;
        }

        pInput->response = response;

        if (pReplayVar->mode == REPLAY_RECORDING) {
            sReplayData data;

            data.input = *pInput;

            ReplayDataPut(&data);
        }
    }

    return pInput;
}

/*
================
PlayerFlushInput

Forgets a player's buttons of this frame. Those of the frame before stay readable as prevInput
================
*/
sPlayerInput *PlayerFlushInput(u32 player, tTime time)
{
    sPlayerClass *pPlayerVar = &gPlayerVar;
    sPlayer *pPlayer;

    pPlayer = &pPlayerVar->player[player];

    pPlayer->prevInput = pPlayer->input;

    pPlayer->input.response = PLAYER_INPUT_NONE;

    return &pPlayer->input;
}

/*
================
PlayerSetVibrate

Lets a player's pad vibrate at least this strongly in this frame. Outside of a race it is switched off instead
================
*/
void PlayerSetVibrate(u8 vibLeft, u8 vibRight, u8 playerNum)
{
    sInputClass *pInputVars = &gInputVar;
    sGameClass *pGameVar = &gGameVar;

    if (pGameVar->gameMode == GAME_MODE_GAME_ACTIVE) {
        if (pInputVars->padInput[playerNum].shockValues.motor[0] < vibRight) {
            pInputVars->padInput[playerNum].shockValues.motor[0] = vibRight;
        }

        if (pInputVars->padInput[playerNum].shockValues.motor[1] < vibLeft) {
            pInputVars->padInput[playerNum].shockValues.motor[1] = vibLeft;
        }
    } else {
        pInputVars->padInput[playerNum].shockValues.motor[0] = 0;
        pInputVars->padInput[playerNum].shockValues.motor[1] = 0;
    }
}

/*
================
PlayerPadSetVibrate

The same without a look at what the game does, for the menus
================
*/
void PlayerPadSetVibrate(u8 vibLeft, u8 vibRight, u8 playerNum)
{
    sInputClass *pInputVars = &gInputVar;

    if (pInputVars->padInput[playerNum].shockValues.motor[0] < vibRight) {
        pInputVars->padInput[playerNum].shockValues.motor[0] = vibRight;
    }

    if (pInputVars->padInput[playerNum].shockValues.motor[1] < vibLeft) {
        pInputVars->padInput[playerNum].shockValues.motor[1] = vibLeft;
    }
}
