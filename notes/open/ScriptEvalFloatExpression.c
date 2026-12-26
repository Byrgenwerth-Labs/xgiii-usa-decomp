// ScriptEvalFloatExpression (Script/src/SCRIPT.c, 0x0017B620, 1536 bytes): 78 of 384 instructions differ
//
// OPEN: the same three registers as in ScriptEvalIntegerExpression.c, and the object's variables of 32 bits and float: the original has pVar in $v1 and the step of pScript in $v0, this the other way round, and so joins their ends with those of the
// script's variables, which the original doesn't. The step of pScript must have one use more there than this gives it.
// Tried without effect: about 260 mixtures of spellings (<< 8 for * 256, with and without the enum casts, += 1, pVar in two steps, pointer sums, the operator's switch on argType, on (eScriptExpression) argType or & 0x3F, variables set where
// they are declared, return 0 for break), the temporary first, last or left out, an empty if or a dead assignment behind pVar's.
// Uses in "do { ... } while (0)" count double, and that moves the registers: around the last two statements of the object's cases 36 of the float one and 50 of the integer one are left, now with pScript and argType exchanged.
// The original has none of the padding that such loops leave, so it isn't the solution, but it shows where a use without code is missing. ScriptSet.c has the same.
// BUG in the original, kept here: the lower part of the number of a level's or the game's variable (argument0) is missing in the index.

#include "common.h"

/*
================
ScriptEvalFloatExpression

Works out the expression that comes next in the script, as a float, and goes on behind it
================
*/
static f32 ScriptEvalFloatExpression(void)
{
    u8 argType;
    u8 argument0;
    sScriptClass *pScriptVars;
    sScriptInstance *pScriptInst;
    sScriptExecution *pScriptExec;

    pScriptVars = &gScriptVar;

    pScriptInst = pScriptVars->pInstance;

    pScriptExec = pScriptVars->pExecution;

    argType = pScriptExec->pScript[0];
    argument0 = pScriptExec->pScript[1];

    pScriptExec->pScript++;

    switch ((eScriptType) (argType & 0xC0)) {
    case SCRIPT_TYPE_VALUE:
        switch ((eScriptSize) (argType & 0x30)) {
        case SCRIPT_SIZE_8BIT:
            pScriptExec->pScript++;
            return argument0;
        case SCRIPT_SIZE_16BIT: {
            u16 argument;

            pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 1) & 0xFFFFFFFE);
            argument = *(u16 *) pScriptExec->pScript;
            pScriptExec->pScript += 2;
            return argument;
        }
        case SCRIPT_SIZE_32BIT: {
            s32 argument;

            pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);
            argument = *(s32 *) pScriptExec->pScript;
            pScriptExec->pScript += 4;
            return argument;
        }
        case SCRIPT_SIZE_FLOAT: {
            f32 argument;

            pScriptExec->pScript = (sScript *) ((int) (pScriptExec->pScript + 3) & 0xFFFFFFFC);
            argument = *(f32 *) pScriptExec->pScript;
            pScriptExec->pScript += 4;
            return argument;
        }
        }
        break;
    case SCRIPT_TYPE_VARIABLE:
    case SCRIPT_TYPE_COPYBACK:
        switch ((eScriptVarScope) (argType & 0xC)) {
        case SCRIPT_VARSCOPE_LEVEL:
            // BUG: argument0, the lower part of a variable's number, is missing here and for those of the game
            switch ((eScriptSize) (argType & 0x30)) {
            case SCRIPT_SIZE_8BIT: {
                s8 temp;

                pScriptExec->pScript++;
                temp = pScriptVars->pLevelVars8[(argType & 3) * 256];

                return temp;
            }
            case SCRIPT_SIZE_16BIT: {
                s16 temp;

                pScriptExec->pScript++;
                temp = pScriptVars->pLevelVars16[(argType & 3) * 256];

                return temp;
            }
            case SCRIPT_SIZE_32BIT: {
                s32 temp;

                pScriptExec->pScript++;
                temp = pScriptVars->pLevelVars32[(argType & 3) * 256];

                return temp;
            }
            case SCRIPT_SIZE_FLOAT: {
                f32 temp;

                pScriptExec->pScript++;
                temp = pScriptVars->pLevelVarsFloat[(argType & 3) * 256];

                return temp;
            }
            }
            break;
        case SCRIPT_VARSCOPE_GAME:
            switch ((eScriptSize) (argType & 0x30)) {
            case SCRIPT_SIZE_8BIT: {
                s8 temp;

                pScriptExec->pScript++;
                temp = pScriptVars->pGameVars8[(argType & 3) * 256];

                return temp;
            }
            case SCRIPT_SIZE_16BIT: {
                s16 temp;

                pScriptExec->pScript++;
                temp = pScriptVars->pGameVars16[(argType & 3) * 256];

                return temp;
            }
            case SCRIPT_SIZE_32BIT: {
                s32 temp;

                pScriptExec->pScript++;
                temp = pScriptVars->pGameVars32[(argType & 3) * 256];

                return temp;
            }
            case SCRIPT_SIZE_FLOAT: {
                f32 temp;

                pScriptExec->pScript++;
                temp = pScriptVars->pGameVarsFloat[(argType & 3) * 256];

                return temp;
            }
            }
            break;
        case SCRIPT_VARSCOPE_OBJECT:
            switch ((eScriptSize) (argType & 0x30)) {
            case SCRIPT_SIZE_8BIT: {
                s8 temp;

                pScriptExec->pScript++;
                temp = pScriptInst->pObjectVars[argument0];

                return temp;
            }
            case SCRIPT_SIZE_16BIT: {
                u16 *pVar;

                pVar = (u16 *) &pScriptInst->pObjectVars[argument0];

                pScriptExec->pScript++;

                return *pVar;
            }
            case SCRIPT_SIZE_32BIT: {
                s32 *pVar;

                pVar = (s32 *) &pScriptInst->pObjectVars[argument0];

                pScriptExec->pScript++;

                return *pVar;
            }
            case SCRIPT_SIZE_FLOAT: {
                f32 *pVar;

                pVar = (f32 *) &pScriptInst->pObjectVars[argument0];

                pScriptExec->pScript++;

                return *pVar;
            }
            }
            break;
        case SCRIPT_VARSCOPE_SCRIPT:
            switch ((eScriptSize) (argType & 0x30)) {
            case SCRIPT_SIZE_8BIT: {
                s8 temp;

                pScriptExec->pScript++;
                temp = pScriptExec->pStack[argument0];

                return temp;
            }
            case SCRIPT_SIZE_16BIT: {
                s16 temp;

                pScriptExec->pScript++;
                temp = *(s16 *) &pScriptExec->pStack[argument0];

                return temp;
            }
            case SCRIPT_SIZE_32BIT: {
                s32 temp;

                pScriptExec->pScript++;
                temp = *(s32 *) &pScriptExec->pStack[argument0];

                return temp;
            }
            case SCRIPT_SIZE_FLOAT: {
                f32 temp;

                pScriptExec->pScript++;
                temp = *(f32 *) &pScriptExec->pStack[argument0];

                return temp;
            }
            }
            break;
        }
        break;
    case SCRIPT_TYPE_OPERATOR: {
        f32 op0;
        f32 op1;

        // the operators that floats have: no modulus, no bits, no logic
        switch (argType) {
        case SCRIPT_ADD:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 + op1;
        case SCRIPT_SUB:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 - op1;
        case SCRIPT_MUL:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 * op1;
        case SCRIPT_DIV:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 / op1;
        case SCRIPT_INC:
            op0 = ScriptEvalFloatExpression();
            return op0 + 1.0f;
        case SCRIPT_DEC:
            op0 = ScriptEvalFloatExpression();
            return op0 - 1.0f;
        case SCRIPT_UNARYPLUS:
            op0 = ScriptEvalFloatExpression();
            return op0;
        case SCRIPT_UNARYMINUS:
            op0 = ScriptEvalFloatExpression();
            return -op0;
        case SCRIPT_GT:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 > op1 ? 1.0f : 0.0f;
        case SCRIPT_GTEQ:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 >= op1 ? 1.0f : 0.0f;
        case SCRIPT_EQ:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 == op1 ? 1.0f : 0.0f;
        case SCRIPT_NE:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 != op1 ? 1.0f : 0.0f;
        case SCRIPT_LT:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 < op1 ? 1.0f : 0.0f;
        case SCRIPT_LTEQ:
            op0 = ScriptEvalFloatExpression();
            op1 = ScriptEvalFloatExpression();
            return op0 <= op1 ? 1.0f : 0.0f;
        case SCRIPT_FUNC:
            pScriptExec->pScript--;
            return ScriptCallFloat();
        }
        break;
    }
    }

    return 0.0f;
}
