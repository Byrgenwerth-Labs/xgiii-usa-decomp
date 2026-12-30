#include "ee.h"

typedef struct {
    u_int *pCurrent;
    u_long128 *pBase, *pDmaTag;
    u_long *pGifTag;
} sceGifPacket;

void sceGifPkCloseGifTag(sceGifPacket *packet);

void sceGifPkInit(sceGifPacket *, u_long128 *);
void sceGifPkCnt(sceGifPacket *, u_int, u_int, u_int);
void sceGifPkAddGsData(sceGifPacket *, u_long);
void sceGifPkEnd(sceGifPacket *, u_int, u_int, u_int);
