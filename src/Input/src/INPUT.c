// INPUT.c -- the pads: their state, buttons, sticks, modes and vibration
//
// A button's state has the bits 1 (held), 2 (latched: held at the last InputGet, until InputLatched asks for it) and 0x20 (hit: pressed since
// InputHit asked for it). The buttons: 0 select, 1 and 2 the sticks, 3 start, 4 up, 5 right, 6 down, 7 left, 8 L2, 9 R2, 10 L1, 11 R1, 12 triangle,
// 13 circle, 14 cross, 15 square.

#include "common.h"

static void InputHandler(void);
static void InputSetVibrateMode(eInputPad pad);
static void InputSetPadMainMode(eInputPad pad);

sInputClass gInputVar;
u128 gPadDmaBuf1[16];
u128 gPadDmaBuf2[16];

/*
================
InputInit

Clears the state of both pads, starts Sony's library and opens the two ports. vState says for the last 14 steps of a jolt in which of them the small
motor turns
================
*/
void InputInit(void)
{
    sInputClass *pInputVars = &gInputVar;
    eInputPad pad;
    u32 motors;

    pInputVars->vState[0] = 0;
    pInputVars->vState[1] = 1;
    pInputVars->vState[2] = 0;
    pInputVars->vState[3] = 0;
    pInputVars->vState[4] = 1;
    pInputVars->vState[5] = 1;
    pInputVars->vState[6] = 1;
    pInputVars->vState[7] = 0;
    pInputVars->vState[8] = 0;
    pInputVars->vState[9] = 0;
    pInputVars->vState[10] = 1;
    pInputVars->vState[11] = 1;
    pInputVars->vState[12] = 1;
    pInputVars->vState[13] = 1;
    pInputVars->vState[14] = 1;

    for (pad = INPUT_PAD_1; pad < INPUT_PAD_MAX; pad++) {
        memset(pInputVars->padInput[pad].buttonState, 0, 16);
        memset(pInputVars->padInput[pad].prevButtonState, 0, 16);
        memset(pInputVars->padInput[pad].buttonPressure, 0, 16);

        pInputVars->padInput[pad].analog[0].x = 0;
        pInputVars->padInput[pad].analog[0].y = 0;
        pInputVars->padInput[pad].analog[1].x = 0;
        pInputVars->padInput[pad].analog[1].y = 0;

        for (motors = 0; motors < 6; motors++) {
            pInputVars->padInput[pad].motors.motor[motors] = 0;
            pInputVars->padInput[pad].shockValues.motor[motors] = 0;
        }

        pInputVars->padInput[pad].bPressureModeSet = false;
        pInputVars->padInput[pad].bVibration = false;
        pInputVars->padInput[pad].bSignalSent = false;

        pInputVars->padInput[pad].vibSendState = 0;
        pInputVars->padInput[pad].padMode = 0;

        pInputVars->xAnalogueDebounce[pad] = 0;
        pInputVars->yAnalogueDebounce[pad] = 0;
    }

    pInputVars->align[0] = 0;
    pInputVars->align[1] = 1;
    pInputVars->align[2] = 0xFF;
    pInputVars->align[3] = 0xFF;
    pInputVars->align[4] = 0xFF;
    pInputVars->align[5] = 0xFF;

    if (!scePadInit(0)) {
        printf("scePadInit() failed\n");
    }

    if (!scePadPortOpen(0, 0, gPadDmaBuf1)) {
        printf("scePadPortOpen(0, 0) failed\n");
    }

    if (!scePadPortOpen(1, 0, gPadDmaBuf2)) {
        printf("scePadPortOpen(1, 0) failed\n");
    }
}

/*
================
InputTerm

Closes both ports and ends the library
================
*/
void InputTerm(void)
{
    if (!scePadPortClose(0, 0)) {
        printf("scePadPortClose(0, 0) failed\n");
    }

    if (!scePadPortClose(1, 0)) {
        printf("scePadPortClose(1, 0) failed\n");
    }

    if (!scePadEnd()) {
        printf("scePadEnd() failed\n");
    }
}

/*
================
InputHandler

Reads both controllers: the state of the pad, its buttons with their held, latched and hit flags, its sticks and the pressure on
its buttons. Then it moves the vibration and the mode of each pad one step on, and runs down its shock values
================
*/
static void InputHandler(void)
{
    sInputClass *pInputVars = &gInputVar;
    eInputPad pad;
    s32 i;
    u16 p;
    u16 q;

    for (pad = INPUT_PAD_1; pad < INPUT_PAD_MAX; pad++) {
        pInputVars->padInput[pad].padState = scePadGetState(pad, 0);

        if (pInputVars->padInput[pad].padState == scePadStateStable || pInputVars->padInput[pad].padState == scePadStateFindCTP1) {
            if (!scePadRead(pad, 0, pInputVars->padInput[pad].buffer)) {
                pInputVars->padInput[pad].buffer[0] = 1;
            }
        } else {
            pInputVars->padInput[pad].buffer[0] = 1;
        }

        if (pInputVars->padInput[pad].buffer[0] == 1) {
            pInputVars->padInput[pad].analog[0].x = 0;
            pInputVars->padInput[pad].analog[0].y = 0;
            pInputVars->padInput[pad].analog[1].x = 0;
            pInputVars->padInput[pad].analog[1].y = 0;
        } else {
            switch (pInputVars->padInput[pad].buffer[1] >> 4) { // the kind of pad
            case 4:
                // one bit for each button, 0 while it is held
                p = *(u16 *) &pInputVars->padInput[pad].buffer[2];
                q = 1;

                for (i = 0; i < 16; i++) {
                    if (!(p & q)) {
                        if (!(pInputVars->padInput[pad].buttonState[i] & 1)) {
                            pInputVars->padInput[pad].buttonState[i] |= 0x20;
                        }

                        pInputVars->padInput[pad].buttonState[i] |= 3;
                    } else {
                        pInputVars->padInput[pad].buttonState[i] &= ~1;
                    }

                    q <<= 1;
                }

                pInputVars->padInput[pad].bSignalSent = true;
                break;

            case 5:
            case 7:
                pInputVars->padInput[pad].analog[0].x = pInputVars->padInput[pad].buffer[6] + 128;
                pInputVars->padInput[pad].analog[0].y = pInputVars->padInput[pad].buffer[7] + 128;
                pInputVars->padInput[pad].analog[1].x = pInputVars->padInput[pad].buffer[4] + 128;
                pInputVars->padInput[pad].analog[1].y = pInputVars->padInput[pad].buffer[5] + 128;

                p = *(u16 *) &pInputVars->padInput[pad].buffer[2];
                q = 1;

                for (i = 0; i < 16; i++) {
                    if (!(p & q)) {
                        if (!(pInputVars->padInput[pad].buttonState[i] & 1)) {
                            pInputVars->padInput[pad].buttonState[i] |= 0x20;
                        }

                        pInputVars->padInput[pad].buttonState[i] |= 3;
                    } else {
                        pInputVars->padInput[pad].buttonState[i] &= ~1;
                    }

                    q <<= 1;
                }

                if (pInputVars->padInput[pad].buffer[1] == 0x79) {
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_UP] = pInputVars->padInput[pad].buffer[10];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_DOWN] = pInputVars->padInput[pad].buffer[11];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_LEFT] = pInputVars->padInput[pad].buffer[9];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_RIGHT] = pInputVars->padInput[pad].buffer[8];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_TRIANGLE] = pInputVars->padInput[pad].buffer[12];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_CROSS] = pInputVars->padInput[pad].buffer[14];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_SQUARE] = pInputVars->padInput[pad].buffer[15];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_CIRCLE] = pInputVars->padInput[pad].buffer[13];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_L1] = pInputVars->padInput[pad].buffer[16];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_L2] = pInputVars->padInput[pad].buffer[18];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_L3] = 0;
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_R1] = pInputVars->padInput[pad].buffer[17];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_R2] = pInputVars->padInput[pad].buffer[19];
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_R3] = 0;
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_SELECT] = 0;
                    pInputVars->padInput[pad].buttonPressure[INPUT_KEY_START] = 0;
                }
                break;
            }
        }
    }

    for (pad = INPUT_PAD_1; pad < INPUT_PAD_MAX; pad++) {
        InputSetVibrateMode(pad);
        InputSetPadMainMode(pad);

        if (pInputVars->padInput[pad].bVibration) {
            if (pInputVars->padInput[pad].shockValues.motor[0]) {
                pInputVars->padInput[pad].motors.motor[0] = pInputVars->vState[pInputVars->padInput[pad].shockValues.motor[0]];
                pInputVars->padInput[pad].shockValues.motor[0]--;
            } else {
                pInputVars->padInput[pad].motors.motor[0] = 0;
            }

            if (pInputVars->padInput[pad].shockValues.motor[1]) {
                pInputVars->padInput[pad].motors.motor[1] = pInputVars->padInput[pad].shockValues.motor[1] * 3 + 80;
                pInputVars->padInput[pad].shockValues.motor[1]--;
            } else {
                pInputVars->padInput[pad].motors.motor[1] = 0;
            }
        } else {
            pInputVars->padInput[pad].shockValues.motor[0] = 0;
            pInputVars->padInput[pad].shockValues.motor[1] = 0;
            pInputVars->padInput[pad].motors.motor[0] = 0;
            pInputVars->padInput[pad].motors.motor[1] = 0;
            pInputVars->padInput[pad].bSignalSent = true;
        }
    }
}

/*
================
InputClearVibrationVals

Stops the motors of both pads
================
*/
void InputClearVibrationVals(void)
{
    sInputClass *pInputVars = &gInputVar;
    eInputPad pad;    // our name

    for (pad = INPUT_PAD_1; pad < INPUT_PAD_MAX; pad++) {
        pInputVars->padInput[pad].bSignalSent = false;

        pInputVars->padInput[pad].shockValues.motor[0] = 0;
        pInputVars->padInput[pad].shockValues.motor[1] = 0;
        pInputVars->padInput[pad].motors.motor[0] = 0;
        pInputVars->padInput[pad].motors.motor[1] = 0;
    }
}

/*
================
InputSetVibrateMode

Brings a pad's vibration one step on: 0 waits until the pad is ready, 1 says which byte is for which motor, 2 waits until that is done, 3 sends the
motors' values
================
*/
static void InputSetVibrateMode(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;

    switch (pInputVars->padInput[pad].vibSendState) {
    case 0:
        if (pInputVars->padInput[pad].padState == scePadStateStable || pInputVars->padInput[pad].padState == scePadStateFindCTP1) {
            pInputVars->padInput[pad].vibSendState = 1;
        }
        break;

    case 1:
        if (scePadSetActAlign(pad, 0, pInputVars->align)) {
            pInputVars->padInput[pad].vibSendState = 2;
        } else {
            pInputVars->padInput[pad].vibSendState = 0;
        }
        break;

    case 2:
        if (pInputVars->padInput[pad].padState != scePadStateExecCmd) {
            pInputVars->padInput[pad].vibSendState = 3;
        }
        break;

    case 3:
        if (pInputVars->padInput[pad].padState == scePadStateStable || pInputVars->padInput[pad].padState == scePadStateFindCTP1) {
            if (scePadSetActDirect(pad, 0, pInputVars->padInput[pad].motors.motor)) {
                pInputVars->padInput[pad].bSignalSent = true;
            } else {
                pInputVars->padInput[pad].vibSendState = 0;
            }
        } else {
            pInputVars->padInput[pad].vibSendState = 0;
        }
        break;
    }
}

/*
================
InputSetPadMainMode

Brings a pad's mode one step on. padMode has what is wanted: 8 the digital mode or 4 that with the sticks, and what is to be done: 2 set it, 0x20
set it until the pad has it, 0x10 turn on the pressure of the buttons. For a pad that isn't there 2 and 0x10 are set again
================
*/
static void InputSetPadMainMode(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;
    s32 curPadMode;

    if (pInputVars->padInput[pad].padState == scePadStateStable || pInputVars->padInput[pad].padState == scePadStateFindCTP1) {
        curPadMode = scePadInfoMode(pad, 0, InfoModeCurExID, 0);

        if (curPadMode) {
            if (pInputVars->padInput[pad].padMode & 0x20) {
                if (pInputVars->padInput[pad].padMode & 8) {
                    if (curPadMode == 4) {
                        pInputVars->padInput[pad].padMode &= ~0x20;
                    } else {
                        scePadSetMainMode(pad, 0, 0, 2);
                    }
                } else {
                    if (pInputVars->padInput[pad].padMode & 4) {
                        if (curPadMode == 7) {
                            pInputVars->padInput[pad].padMode &= ~0x20;
                        } else {
                            scePadSetMainMode(pad, 0, 1, 2);
                        }
                    }
                }
            } else {
                if (pInputVars->padInput[pad].padMode & 2) {
                    pInputVars->padInput[pad].padMode &= ~2;

                    if (pInputVars->padInput[pad].padMode & 8) {
                        curPadMode = 0;
                    } else {
                        curPadMode = 1;
                    }

                    scePadSetMainMode(pad, 0, curPadMode, 3);
                } else {
                    if (pInputVars->padInput[pad].padMode & 0x10) {
                        if (scePadInfoPressMode(pad, 0)) {
                            if (scePadEnterPressMode(pad, 0)) {
                                pInputVars->padInput[pad].padMode &= ~0x10;
                            }
                        }
                    }
                }
            }
        }
    } else if (pInputVars->padInput[pad].padState == scePadStateDiscon) {
        pInputVars->padInput[pad].padMode |= 0x12;
    }
}

/*
================
InputSetPadMode

Says which mode a pad is to have (see InputSetPadMainMode)
================
*/
void InputSetPadMode(eInputPad pad, u8 padMode)
{
    sInputClass *pInputVars = &gInputVar;

    pInputVars->padInput[pad].padMode = padMode;
}

/*
================
InputGet

Reads the pads and copies the states of the buttons to prevButtonState, which is what the functions below look at
================
*/
void InputGet(void)
{
    sInputClass *pInputVars = &gInputVar;
    eInputPad pad;
    u32 i;

    InputHandler();

    for (pad = INPUT_PAD_1; pad < INPUT_PAD_MAX; pad++) {
        memcpy(pInputVars->padInput[pad].prevButtonState, pInputVars->padInput[pad].buttonState, 16);

        for (i = 0; i < 16; i++) {
            pInputVars->padInput[pad].buttonState[i] &= ~2;
        }
    }
}

/*
================
InputGetAnalogue

Lets the left stick stand for the direction buttons: beyond 90 of 128 the button is held, and its hit flag changes at once and then every 30 calls
================
*/
void InputGetAnalogue(void)
{
    sInputClass *pInputVars = &gInputVar;
    eInputPad pad;    // our name

    for (pad = INPUT_PAD_1; pad < INPUT_PAD_MAX; pad++) {
        int xVal;
        int yVal;

        xVal = pInputVars->padInput[pad].analog[0].x;
        yVal = pInputVars->padInput[pad].analog[0].y;

        if (ABS(xVal) > 90) {
            if (xVal < 0) {
                pInputVars->padInput[pad].prevButtonState[7] |= 1;
            } else if (xVal > 0) {
                pInputVars->padInput[pad].prevButtonState[5] |= 1;
            }

            if (pInputVars->xAnalogueDebounce[pad]) {
                pInputVars->xAnalogueDebounce[pad]--;
            }

            if (pInputVars->xAnalogueDebounce[pad] == 0) {
                if (xVal < 0) {
                    if (pInputVars->padInput[pad].prevButtonState[7] & 0x20) {
                        pInputVars->padInput[pad].prevButtonState[7] &= ~0x20;
                    } else {
                        pInputVars->padInput[pad].prevButtonState[7] |= 0x20;
                    }
                } else if (xVal > 0) {
                    if (pInputVars->padInput[pad].prevButtonState[5] & 0x20) {
                        pInputVars->padInput[pad].prevButtonState[5] &= ~0x20;
                    } else {
                        pInputVars->padInput[pad].prevButtonState[5] |= 0x20;
                    }
                }

                pInputVars->xAnalogueDebounce[pad] = 30;
            }
        } else {
            pInputVars->xAnalogueDebounce[pad] = 0;
        }

        if (ABS(yVal) > 90) {
            if (yVal < 0) {
                pInputVars->padInput[pad].prevButtonState[4] |= 1;
            } else if (yVal > 0) {
                pInputVars->padInput[pad].prevButtonState[6] |= 1;
            }

            if (pInputVars->yAnalogueDebounce[pad]) {
                pInputVars->yAnalogueDebounce[pad]--;
            }

            if (pInputVars->yAnalogueDebounce[pad] == 0) {
                if (yVal < 0) {
                    if (pInputVars->padInput[pad].prevButtonState[4] & 0x20) {
                        pInputVars->padInput[pad].prevButtonState[4] &= ~0x20;
                    } else {
                        pInputVars->padInput[pad].prevButtonState[4] |= 0x20;
                    }
                } else if (yVal > 0) {
                    if (pInputVars->padInput[pad].prevButtonState[6] & 0x20) {
                        pInputVars->padInput[pad].prevButtonState[6] &= ~0x20;
                    } else {
                        pInputVars->padInput[pad].prevButtonState[6] |= 0x20;
                    }
                }

                pInputVars->yAnalogueDebounce[pad] = 30;
            }
        } else {
            pInputVars->yAnalogueDebounce[pad] = 0;
        }
    }
}

/*
================
InputHit

Whether a button was pressed since the last question
================
*/
bool InputHit(eInputPad pad, u8 key)
{
    sInputClass *pInputVars = &gInputVar;

    if (!(pInputVars->padInput[pad].prevButtonState[key] & 0x20)) {
        return false;
    }

    pInputVars->padInput[pad].buttonState[key] &= ~0x20;
    pInputVars->padInput[pad].prevButtonState[key] &= ~0x20;

    return true;
}

/*
================
InputHitCheckOnly

The same, but the next question gets the same answer
================
*/
bool InputHitCheckOnly(eInputPad pad, u8 key)
{
    sInputClass *pInputVars = &gInputVar;

    if (pInputVars->padInput[pad].prevButtonState[key] & 0x20) {
        return true;
    }

    return false;
}

/*
================
InputPressureHit

How hard a button is pressed
================
*/
u8 InputPressureHit(eInputPad pad, u8 key)
{
    sInputClass *pInputVars = &gInputVar;

    return pInputVars->padInput[pad].buttonPressure[key];
}

/*
================
InputHeld

Whether a button is held
================
*/
bool InputHeld(eInputPad pad, u8 key)
{
    sInputClass *pInputVars = &gInputVar;

    return pInputVars->padInput[pad].prevButtonState[key] & 1;
}

/*
================
InputLatched

Whether a button is latched and its bits in interest are vals. If so it is latched no more
================
*/
bool InputLatched(eInputPad pad, u8 key, u8 interest, u8 vals)
{
    sInputClass *pInputVars = &gInputVar;

    if (!(pInputVars->padInput[pad].prevButtonState[key] & 2)
            || (pInputVars->padInput[pad].prevButtonState[key] & interest) != vals) {
        return false;
    }

    pInputVars->padInput[pad].prevButtonState[key] &= ~2;

    return true;
}

/*
================
InputResetHit

Forgets that a button was pressed
================
*/
void InputResetHit(eInputPad pad, u8 key)
{
    sInputClass *pInputVars = &gInputVar;

    pInputVars->padInput[pad].buttonState[key] &= ~0x20;
    pInputVars->padInput[pad].prevButtonState[key] &= ~0x20;
}

/*
================
InputResetAllHit

The same for all buttons
================
*/
void InputResetAllHit(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;
    u8 key;

    for (key = 0; key < 16; key++) {
        pInputVars->padInput[pad].buttonState[key] &= ~0x20;
        pInputVars->padInput[pad].prevButtonState[key] &= ~0x20;
    }
}

/*
================
InputResetAllHeld

Forgets which buttons are held
================
*/
void InputResetAllHeld(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;
    u8 key;

    for (key = 0; key < 16; key++) {
        pInputVars->padInput[pad].buttonState[key] &= ~1;
        pInputVars->padInput[pad].prevButtonState[key] &= ~1;
    }
}

/*
================
InputTestAnyKeyHeld

Whether any button is held
================
*/
bool InputTestAnyKeyHeld(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;
    u8 key;

    for (key = 0; key < 16; key++) {
        if (pInputVars->padInput[pad].prevButtonState[key] & 1) {
            return true;
        }
    }

    return false;
}

/*
================
InputReset

Forgets the states of all buttons
================
*/
void InputReset(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;
    u8 i;

    for (i = 0; i < 16; i++) {
        pInputVars->padInput[pad].buttonState[i] = 0;
        pInputVars->padInput[pad].prevButtonState[i] = 0;
    }
}

/*
================
InputPadPresent

Whether there is a pad
================
*/
bool InputPadPresent(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;

    return pInputVars->padInput[pad].padState != scePadStateDiscon;
}

/*
================
InputGetPadID

The kind of pad (4 without sticks, 7 with them), or 0 when it could not be read
================
*/
u8 InputGetPadID(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;

    if (pInputVars->padInput[pad].buffer[0] == 0) {
        return pInputVars->padInput[pad].buffer[1] >> 4;
    }

    return 0;
}

/*
================
InputDualShockPresent

Whether the pad has other modes than its first, as those with sticks have
================
*/
bool InputDualShockPresent(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;

    if (pInputVars->padInput[pad].padState == scePadStateStable || pInputVars->padInput[pad].padState == scePadStateFindCTP1) {
        if (scePadInfoMode(pad, 0, InfoModeCurExID, 0)) {
            return true;
        }
    }

    return false;
}

/*
================
InputPressureModePadPresent

Whether the pad can tell how hard its buttons are pressed
================
*/
bool InputPressureModePadPresent(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;

    if (pInputVars->padInput[pad].padState == scePadStateStable || pInputVars->padInput[pad].padState == scePadStateFindCTP1) {
        if (scePadInfoPressMode(pad, 0)) {
            return true;
        }
    }

    return false;
}

/*
================
InputPadEnterPressureMode

Turns the pressure of the buttons on. Returns whether the pad takes the command
================
*/
bool InputPadEnterPressureMode(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;

    if (pInputVars->padInput[pad].padState == scePadStateStable || pInputVars->padInput[pad].padState == scePadStateFindCTP1) {
        if (scePadEnterPressMode(pad, 0)) {
            return true;
        }
    }

    return false;
}

/*
================
InputPadExitPressureMode

Turns the pressure of the buttons off. Returns whether the pad takes the command
================
*/
bool InputPadExitPressureMode(eInputPad pad)
{
    sInputClass *pInputVars = &gInputVar;

    if (pInputVars->padInput[pad].padState == scePadStateStable || pInputVars->padInput[pad].padState == scePadStateFindCTP1) {
        if (scePadExitPressMode(pad, 0)) {
            return true;
        }
    }

    return false;
}

/*
================
InputSetVibrationFlags

Lets a pad vibrate, or not
================
*/
void InputSetVibrationFlags(eInputPad pad, bool flags)
{
    sInputClass *pInputVars = &gInputVar;

    pInputVars->padInput[pad].bVibration = flags;
}

