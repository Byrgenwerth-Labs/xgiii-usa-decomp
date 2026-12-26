// ScriptSet (Script/src/SCRIPT.c, 0x0017AA48, 756 bytes): 14 of 189 instructions differ
//
// OPEN: only two registers: the original has pScriptInst in $s0 and pScriptExec in $s2, this has them the other way round. In the object's variables of 16 and 32 bits and float the original's $s0 goes on as pVar.
// The registers are given out by uses and length: pScriptExec has 7 uses over 36 instructions (0.389), pScriptInst 5 over 30 (0.333), and argument (0.687) comes first in both. pScriptInst comes in front with one use more,
// or with one use of pScriptExec less. So something in the original used pScriptInst once more and left no code; the two evaluators (ScriptEvalIntegerExpression.c) point to the same place, the object's variables.
// It matches but for two nops with "do { pVar = ...; } while (0);" in the three cases, as uses in a loop count double. But that aligns the next label to 8, and the original's label at 0x17AC6C isn't aligned: so it wasn't this.
// No better: three rounds of variants of pVar; an empty if, a dead assignment or an empty do { } while (0) behind pVar's; the casts of the switches (0x30U or (eScriptSize) (argType & 0x30)); pVar in two steps.
// The records of the lines show that pVar is set in its declaration and that each `break;` stands behind the block's `}`; written like that the same 14 instructions differ.

#include "common.h"

/*
================
ScriptSet

Sets a variable to the value of an expression
================
*/
static s32 ScriptSet(void)
{
    sScriptClass *pScriptVars;
    sScriptInstance *pScriptInst;
    sScriptExecution *pScriptExec;
    u8 argType;
    u8 argument;

    pScriptVars = &gScriptVar;

    pScriptInst = pScriptVars->pInstance;

    pScriptExec = pScriptVars->pExecution;

    argType = pScriptExec->pScript[1];
    argument = pScriptExec->pScript[2];

    pScriptExec->pScript += 3;

    if (argType & SCRIPT_TYPE_VARIABLE) {
        switch (argType & 0xCU) {
        case SCRIPT_VARSCOPE_LEVEL:
            switch (argType & 0x30U) {
            case SCRIPT_SIZE_8BIT:
                pScriptVars->pLevelVars8[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_16BIT:
                pScriptVars->pLevelVars16[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_32BIT:
                pScriptVars->pLevelVars32[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_FLOAT:
                pScriptVars->pLevelVarsFloat[argument] = ScriptEvalFloatExpression();
                break;
            }
            break;
        case SCRIPT_VARSCOPE_GAME:
            switch (argType & 0x30U) {
            case SCRIPT_SIZE_8BIT:
                pScriptVars->pGameVars8[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_16BIT:
                pScriptVars->pGameVars16[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_32BIT:
                pScriptVars->pGameVars32[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_FLOAT:
                pScriptVars->pGameVarsFloat[argument] = ScriptEvalFloatExpression();
                break;
            }
            break;
        case SCRIPT_VARSCOPE_OBJECT:
            switch (argType & 0x30U) {
            case SCRIPT_SIZE_8BIT:
                pScriptInst->pObjectVars[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_16BIT: {
                u16 *pVar = (u16 *) &pScriptInst->pObjectVars[argument];

                *pVar = ScriptEvalIntegerExpression();
            }
            break;
            case SCRIPT_SIZE_32BIT: {
                s32 *pVar = (s32 *) &pScriptInst->pObjectVars[argument];

                *pVar = ScriptEvalIntegerExpression();
            }
            break;
            case SCRIPT_SIZE_FLOAT: {
                f32 *pVar = (f32 *) &pScriptInst->pObjectVars[argument];

                *pVar = ScriptEvalFloatExpression();
            }
            break;
            }
            break;
        case SCRIPT_VARSCOPE_SCRIPT:
            switch (argType & 0x30U) {
            case SCRIPT_SIZE_8BIT:
                pScriptExec->pStack[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_16BIT:
                *(u16 *) &pScriptExec->pStack[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_32BIT:
                *(s32 *) &pScriptExec->pStack[argument] = ScriptEvalIntegerExpression();
                break;
            case SCRIPT_SIZE_FLOAT:
                *(f32 *) &pScriptExec->pStack[argument] = ScriptEvalFloatExpression();
                break;
            }
            break;
        }
    }

    return 0;
}
