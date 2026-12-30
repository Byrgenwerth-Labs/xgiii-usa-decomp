#include "libpkt.h"

#define GIF_FLG (3UL << 58)
#define GIF_NREG_SHIFT 60
#define GIF_MAX_REGS 16
#define GIF_TAG_DOUBLEWORDS 2
#define GIF_WORD_ALIGNMENT_MASK 12

/* Fill in NLOOP for the open GIF tag and pad to a quadword. */
void sceGifPkCloseGifTag(sceGifPacket *packet)
{
    u_long *tag = packet->pGifTag;
    u_int *next;
    u_long header = *tag;
    u_int nreg = header >> GIF_NREG_SHIFT;
    u_int loops, count = (u_long *)packet->pCurrent - tag - GIF_TAG_DOUBLEWORDS;

    nreg = nreg ? nreg : GIF_MAX_REGS;
    loops = header & GIF_FLG ? count : count >> 1;
    *tag = header + (loops + nreg - 1) / nreg;
    packet->pGifTag = 0;
    next = packet->pCurrent;
    while ((u_int)next & GIF_WORD_ALIGNMENT_MASK)
        *next++ = 0;
    packet->pCurrent = next;
}
