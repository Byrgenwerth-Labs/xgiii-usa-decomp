// XGSPEECH.c -- the announcer's speech: only the calls are left, none of them does anything

#include "common.h"

s32 gSpeechList[38] = {
    5, 5, 5, 14, 27, 13, 16, 33, 25, 9, 24, 17, 20, 14, 11, 4, 18, 16, 17, 17, 30, 43, 16, 22, 10, 27, 14, 23, 5,
    21, 25, 9, 15, 8, 13, 21, 20, 7
};
sXGSpeechClass gXGSpeechVar;

/*
================
XGSpeechInit

Does nothing in this version
================
*/
void XGSpeechInit(void)
{
}

/*
================
XGSpeechPlay

Does nothing in this version
================
*/
void XGSpeechPlay(s32 speechNum)
{
}

/*
================
XGSpeechStop

Does nothing in this version
================
*/
void XGSpeechStop(void)
{
}

/*
================
XGSpeechControl

Does nothing in this version
================
*/
void XGSpeechControl(void)
{
}

/*
================
XGSpeechSfxCallBack

Does nothing in this version
================
*/
void XGSpeechSfxCallBack(s16 wPlayId)
{
}

/*
================
XGSpeechPlayStartup

Does nothing. A race calls it at its start with the number of the level
================
*/
void XGSpeechPlayStartup(s32 level)
{
}

/*
================
XGSpeechMasterVol

Does nothing in this version
================
*/
void XGSpeechMasterVol(s32 vol)
{
}
