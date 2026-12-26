// LDIMAGE.c -- the movie player's DMA tags and GS packets that load a frame into video memory (from Sony's sample code)

#include "common.h"

static void setLoadImageTagsGeneral(u_int *tags, void *image, int skip, sIdec_Movie *movie);
static void setDMAscTag(u_int *p, u_int spr, void *addr, u_int irq, u_int id, u_int pce, u_int qwc);
static void setGIFtag(u_int *p, u_long regs, u_int nreg, u_int flg, u_int prim, u_int pre, u_int eop, u_int nloop);
static void setGIFad(u_int *p, u_int reg, u_long value);
static void setBITBLTBUF(u_int *p, u_int dbp, u_int dbw, u_int dpsm);
static void setTRXPOS(u_int *p, u_int dir, u_int dsax, u_int dsay);
static void setTRXREG(u_int *p, u_int rrw, u_int rrh);
static void setTRXDIR(u_int *p, u_int xdir);

/*
================
setLoadImageTags

Makes the packet that loads a movie's picture of 32 bits a pixel to the video memory
================
*/
void setLoadImageTags(u32 *tags, void *image, sIdec_Movie *movie)
{
    setLoadImageTagsGeneral(tags, image, 1024, movie);
}

/*
================
setLoadImageTagsTile

The same for one block of 16 by 16 pixels, which is loaded again and again
================
*/
void setLoadImageTagsTile(u32 *tags, void *image, sIdec_Movie *movie)
{
    setLoadImageTagsGeneral(tags, image, 0, movie);
}

/*
================
setLoadImageTagsGeneral

Loads each block of 16 by 16 pixels on its own, to the place that the movie has in the video memory. The blocks lie skip bytes apart
================
*/
static void setLoadImageTagsGeneral(u_int *tags, void *image, int skip, sIdec_Movie *movie)
{
    u_int *p;
    u_int dbp;
    u_int dbw;
    u_int dpsm;
    u_int dsax;
    u_int dsay;
    int i;
    int j;
    int pix;

    dbp = movie->texbp;
    dbw = movie->texbw;

    if (movie->format == 1) {
        dpsm = SCE_GS_PSMCT32;
        pix = 4;
    } else {
        pix = 2;
        dpsm = SCE_GS_PSMCT16;
    }
    skip = pix * 16 * 16;    // BUG: whatever the caller asks for, so setLoadImageTagsTile does the same as setLoadImageTags

    dsax = movie->origin_x;
    dsay = movie->origin_y;

    p = (u_int *) (((u_int) tags & 0x0FFFFFFF) | 0x20000000);
    setDMAscTag(p, 0, NULL, 0, 1, 0, 3);

    p += 4;
    setGIFtag(p, 0xE, 1, 0, 0, 0, 0, 2);
    p += 4;
    setBITBLTBUF(p, dbp, dbw, dpsm);
    p += 4;
    setTRXREG(p, 16, 16);
    p += 4;

    for (j = 0; j < movie->mby; j++) {
        for (i = 0; i < movie->mbx; i++) {
            int eop = j == movie->mby - 1 && i == movie->mbx - 1;

            setDMAscTag(p, 0, NULL, 0, 1, 0, 4);

            p += 4;
            setGIFtag(p, 0xE, 1, 0, 0, 0, 0, 2);
            p += 4;
            setTRXPOS(p, 0, dsax + i * 16, dsay + j * 16);
            p += 4;
            setTRXDIR(p, 0);
            p += 4;
            setGIFtag(p, 0, 0, 2, 0, 0, eop, pix * 16);
            p += 4;

            setDMAscTag(p, 0, (void *) ((u_int) image & 0x0FFFFFFF), 0, 3, 0, pix * 16);

            p += 4;
            image = (char *) image + skip;
        }
    }

    setDMAscTag(p, 0, NULL, 0, 7, 0, 0);

    p += 4;    // nothing reads it any more
}

/*
================
setDMAscTag

Writes a tag of a DMA chain
================
*/
static void setDMAscTag(u_int *p, u_int spr, void *addr, u_int irq, u_int id, u_int pce, u_int qwc)
{
    u_long *val = (u_long *) p;

    *val = ((long) spr << 63) | ((long) ((u_int) addr & ~15) << 32) | ((long) irq << 31)
            | ((long) id << 28) | ((long) pce << 26) | qwc;
}

/*
================
setGIFtag

Writes a tag for the graphics interface
================
*/
static void setGIFtag(u_int *p, u_long regs, u_int nreg, u_int flg, u_int prim, u_int pre, u_int eop, u_int nloop)
{
    p[0] = (eop << 15) | nloop;
    p[1] = (pre << 14) | (prim << 15) | (flg << 26) | (nreg << 28);
    p[2] = regs & 0xFFFFFFFF;
    p[3] = (int) (regs >> 32);
}

/*
================
setGIFad

Writes a register of the GS with its value
================
*/
static void setGIFad(u_int *p, u_int reg, u_long value)
{
    p[0] = value & 0xFFFFFFFF;
    p[1] = (int) (value >> 32);
    p[2] = reg;
    p[3] = 0;
}

/*
================
setBITBLTBUF

Writes the register for the place in the video memory
================
*/
static void setBITBLTBUF(u_int *p, u_int dbp, u_int dbw, u_int dpsm)
{
    u_long val = ((long) dpsm << 56) | ((long) dbw << 48) | ((long) dbp << 32);

    setGIFad(p, SCE_GS_BITBLTBUF, val);
}

/*
================
setTRXPOS

Writes the register for the position there
================
*/
static void setTRXPOS(u_int *p, u_int dir, u_int dsax, u_int dsay)
{
    u_long val = ((long) dir << 59) | ((long) dsay << 48) | ((long) dsax << 32);

    setGIFad(p, SCE_GS_TRXPOS, val);
}

/*
================
setTRXREG

Writes the register for the size
================
*/
static void setTRXREG(u_int *p, u_int rrw, u_int rrh)
{
    u_long val = ((long) rrh << 32) | rrw;

    setGIFad(p, SCE_GS_TRXREG, val);
}

/*
================
setTRXDIR

Writes the register that starts the transfer
================
*/
static void setTRXDIR(u_int *p, u_int xdir)
{
    setGIFad(p, SCE_GS_TRXDIR, xdir);
}

/*
================
loadImage

Sends the packet
================
*/
void loadImage(u_int *tags)
{
    *D2_TADR = (u_int) tags & 0x0FFFFFFF;
    *D2_QWC = 0;
    *D2_CHCR = 0x105;
}
