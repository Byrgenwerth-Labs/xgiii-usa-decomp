// UASSERT.c -- messages about what should have been true, and warnings

#include "common.h"

sUAssertClass gUAssertVar;

/*
================
UAssert

Prints an expression that should have been true, with its place in the source, and stops the program
================
*/
void UAssert(char *pExpression, char *pFilename, unsigned int lineNum)
{
    printf("\n\nASSERT failed\n\nExpression: %s\n\nFile: %s, Line: %u\n\n", pExpression, pFilename, lineNum);

    __asm__("break 1");    // stops the program
}

/*
================
UAssertText

Prints a text and an expression that should have been true, with its place in the source, and stops the program
================
*/
void UAssertText(char *pExpression, char *pText, char *pFilename, unsigned int lineNum)
{
    printf("\n\n%s\n\nExpression: %s\n\nFile: %s, Line: %u\n\n", pText, pExpression, pFilename, lineNum);

    __asm__("break 1");    // stops the program
}

/*
================
UWarningMsg

Prints a warning with its place in the source
================
*/
void UWarningMsg(char *pMessage, char *pFilename, unsigned int lineNum)
{
    printf("WARNING - %s, File: %s, Line: %u\n", pMessage, pFilename, lineNum);
}
