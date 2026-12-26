// ScriptCopybackParameters (Script/src/SCRIPT.c, 0x0017BD58, 852 bytes): 31 of 213 instructions differ
//
// OPEN: two registers and what follows from them: the original has varType in $a2 and varIndex in $a3, this the other way round, and so two ends of the level's and the game's variables are joined in another place.
// The registers are given out by uses and length: varIndex has 34 (17, doubled by the loop) over 71 instructions (2.394), varType 12 over 17 (2.118). The original has varType first: varIndex would have to live 10 instructions longer, or
// varType 2 shorter. ScriptSet.c and the two evaluators have the same riddle, so it is probably one cause for all four.
// No better: 260 mixtures of [varIndex] and *(p + varIndex) for the four kinds of variables, pVar in a block, casts of the value to u8 and u16, the casts of the switches, varType and varIndex read with pScript++ or set in one line.

#include "common.h"

/*
================
ScriptCopybackParameters

Copies the parameters that a script has changed back to the variables of the caller
================
*/
static void ScriptCopybackParameters(sScript *pOldScript, u8 *pInput)
{
    sScriptClass *pScriptVars = &gScriptVar;
    sScriptInstance *pScriptInst;
    sScriptExecution *pScriptExec;
    s32 iValue;
    f32 fValue;
    u8 paramType;
    u8 numParameters;
    sScript *pScript;

    pScriptInst = pScriptVars->pInstance;

    pScriptExec = pScriptVars->pExecution;

    iValue = 0;

    fValue = 0.0f;

    pScript = *(sScript **) pOldScript;
    pOldScript += 4;

    numParameters = *pOldScript;

    pScript++;
    pOldScript++;

    pScriptExec->pScript = pOldScript;

    while (numParameters) {
        paramType = *pScript;

        pScript++;

        switch ((eScriptSize) (paramType & 0x30)) {
        case SCRIPT_SIZE_8BIT:
            iValue = *pInput;
            pInput++;
            break;
        case SCRIPT_SIZE_16BIT:
            pInput = (u8 *) ((int) (pInput + 1) & 0xFFFFFFFE);
            iValue = *(u16 *) pInput;
            pInput += 2;
            break;
        case SCRIPT_SIZE_32BIT:
            pInput = (u8 *) ((int) (pInput + 3) & 0xFFFFFFFC);
            iValue = *(s32 *) pInput;
            pInput += 4;
            break;
        case SCRIPT_SIZE_FLOAT:
            pInput = (u8 *) ((int) (pInput + 3) & 0xFFFFFFFC);
            fValue = *(f32 *) pInput;
            pInput += 4;
            break;
        }

        if ((paramType & 0xC0) != SCRIPT_TYPE_COPYBACK) {
            ScriptEvalIntegerExpression();
        } else {
            u8 varType = *pScriptExec->pScript;
            u8 varIndex = pScriptExec->pScript[1];

            pScriptExec->pScript += 2;

            switch (varType & 0xCU) {
            case SCRIPT_VARSCOPE_LEVEL:
                switch (varType & 0x30U) {
                case SCRIPT_SIZE_8BIT:
                    pScriptVars->pLevelVars8[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_16BIT:
                    pScriptVars->pLevelVars16[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_32BIT:
                    pScriptVars->pLevelVars32[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_FLOAT:
                    pScriptVars->pLevelVarsFloat[varIndex] = fValue;
                    break;
                }
                break;
            case SCRIPT_VARSCOPE_GAME:
                switch (varType & 0x30U) {
                case SCRIPT_SIZE_8BIT:
                    pScriptVars->pGameVars8[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_16BIT:
                    pScriptVars->pGameVars16[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_32BIT:
                    pScriptVars->pGameVars32[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_FLOAT:
                    pScriptVars->pGameVarsFloat[varIndex] = fValue;
                    break;
                }
                break;
            case SCRIPT_VARSCOPE_OBJECT:
                switch (varType & 0x30U) {
                case SCRIPT_SIZE_8BIT:
                    pScriptInst->pObjectVars[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_16BIT:
                    *(u16 *) &pScriptInst->pObjectVars[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_32BIT:
                    *(s32 *) &pScriptInst->pObjectVars[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_FLOAT:
                    *(f32 *) &pScriptInst->pObjectVars[varIndex] = fValue;
                    break;
                }
                break;
            case SCRIPT_VARSCOPE_SCRIPT:
                switch (varType & 0x30U) {
                case SCRIPT_SIZE_8BIT:
                    pScriptExec->pStack[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_16BIT:
                    *(u16 *) &pScriptExec->pStack[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_32BIT:
                    *(s32 *) &pScriptExec->pStack[varIndex] = iValue;
                    break;
                case SCRIPT_SIZE_FLOAT:
                    *(f32 *) &pScriptExec->pStack[varIndex] = fValue;
                    break;
                }
                break;
            }
        }

        numParameters--;
    }
}
