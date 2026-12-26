// CONSOLE.c -- a console of coloured text on the screen

#include "common.h"

sConsoleClass gConVar;

/*
================
ConInit
================
*/
void ConInit(void)
{
}

/*
================
ConTerm
================
*/
void ConTerm(void)
{
}

/*
================
ConStart

Empties the console at the start of a frame, before anything prints to it.
It also sets which parts of the world the cameras may leave out on the eighth track
================
*/
void ConStart(void)
{
    sConsoleClass *pG = &gConVar;
    s32 y;    // our name

    for (y = 0; y < 37; y++) {
        memset(pG->conArray[y], 0, 79);
        pG->conArray[y][80] = 255;
    }
    ConColour(7);

    if (gGameVar.gameMode != GAME_MODE_GAME_ACTIVE || gGameVar.gameSubMode == GAME_SUBMODE_STARTUP) {
        if (gGameVar.level == 8) {
            gCameraVar.camera[0].occlusionflags = 0x2400100;
            gCameraVar.camera[1].occlusionflags = 0x2400100;
        } else {
            gCameraVar.camera[0].occlusionflags = 0;
            gCameraVar.camera[1].occlusionflags = 0;
        }
    }
}

/*
================
ConEnd

Draws the console at the end of a frame. Each row has texts with zeros between them and ends with 255
================
*/
void ConEnd(void)
{
    sConsoleClass *pG = &gConVar;
    s32 x;
    s32 y;
    u32 c = 0;
    u8 *pCh;

    XChangeToPipeLine(&gSpritePipe);
    FontSetScissor(false);
    FontSetBox(0, 0, 640, 256);
    FontSetFont(gVfxVar.pVfxRes->pConFont);
    FontSetJustify(FONT_JUSTIFY_NON_PROP);
    FontSetKerning(true);
    FontSetNonPropWidth(8);

    for (y = 0; y < 37; y++) {
        pCh = pG->conArray[y];
        x = 0;
        while (*pCh != 255) {
            while (*pCh == 0) {
                x++;
                pCh++;
            }
            if (*pCh != 255) {
                switch (pG->conCol[y][x]) {
                case 0:
                    c = 0x80000000;
                    break;
                case 1:
                    c = 0x80000080;
                    break;
                case 2:
                    c = 0x80800000;
                    break;
                case 3:
                    c = 0x80800080;
                    break;
                case 4:
                    c = 0x80008000;
                    break;
                case 5:
                    c = 0x80008080;
                    break;
                case 6:
                    c = 0x80808000;
                    break;
                case 7:
                    c = 0x80808080;
                    break;
                }
                FontSetColour(c);
                FontPrint(x * 8 - 320, y * 7 - 128, pCh);
                x += strlen(pCh);
                pCh += strlen(pCh);
            }
        }
    }
}

/*
================
ConText

Puts a text into the console, in the colour of ConColour. It is cut off at the right edge
================
*/
void ConText(s32 x, s32 y, u8 *ch)
{
    sConsoleClass *pG = &gConVar;
    s32 l;

    l = strlen(ch);
    if (x + l > 79) {
        l -= x + l - 79;
    }
    if (l > 0) {
        memcpy(&pG->conArray[y][x], ch, strlen(ch));    // BUG: l isn't used, so a long text runs into the next row
        pG->conCol[y][x] = pG->colour;
    }
}

/*
================
ConColour

Sets the colour of the texts that follow, 0 to 7: a bit each for red, blue and green
================
*/
void ConColour(s32 c)
{
    sConsoleClass *pG = &gConVar;

    pG->colour = c;
}

/*
================
ConTextFrame
================
*/
void ConTextFrame(s32 x, s32 y, u8 *ch)
{
}

/*
================
ConFrame
================
*/
void ConFrame(s32 x, s32 y, s32 w, s32 h)
{
}
