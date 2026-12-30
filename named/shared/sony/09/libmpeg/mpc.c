#include "libmpeg.h"

/* Filter order in the executable is blend, half-pel X, half-pel Y. */
static RefFunc _rix[8] = {
    _rix_000, _rix_001, _rix_010, _rix_011,
    _rix_100, _rix_101, _rix_110, _rix_111
};
static RefFunc _ri0[8] = {
    _ri0_000, _ri0_001, _ri0_010, _ri0_011,
    _ri0_100, _ri0_101, _ri0_110, _ri0_111
};

/* Number of displayed fields indexed by the four display flags. */
u_int _showCount[16] = {
    2, 0, 2, 0, 2, 3, 2, 3, 0, 0, 0, 0, 2, 4, 0, 6
};

static void _doMC(int);
static int _slice0(int, int);
static int _skipMB0(Predictors, int *, FieldSelect, int *);
static int _decMB0(int *, int *, int *, Predictors, FieldSelect, int *);
static void _updateTempTackData(void);
static int _isOutSizeOK(RefImage *);
static void _markOutput(void);
static void _getPtsDtsFlags(RefImage *, long *, long *, u_long *);

#define WAIT_SPR() WAIT_WHILE((D9_CHCR >> 8) & 1)

/* Queue reference pairs in scratchpad and record the destination macroblock.
 * The EE sync instruction orders the tag writes before the DMA launch. */
static int _motionComp0(int address, int increment, int type, int motion,
                        Predictors pmv, FieldSelect field, int *dm)
{
    int y = address / _widthMB, x = address % _widthMB;
    int px = x << 4, py = y << 4;
    int intra = type & MB_INTRA;
    if (intra) {
        WAIT_SPR();
        MB.predict = 0;
    } else {
        int i, count;
        MpegDmaTag *tag;
        if (motion < MOTION_FIELD || motion > MOTION_DMV) {
            _Error1("Invalid modion type -- ignored(%d)", motion);
            _isError = 1;
            return 0;
        }
        _getAllRefs(px, py, type, motion, pmv, field, dm);
        WAIT_SPR();
        tag = (MpegDmaTag *)(PHYS(_sprtag) | UNCACHED);
        count = MB.count;
        for (i = 0; i < count; i++) {
            int id = i == count - 1 ? DMA_REFE : DMA_REF;
            tag[0].descriptor = DMA_TAG(MB.left[i], DMA_REF, 2 * MB_QWC);
            tag[1].descriptor = DMA_TAG(MB.right[i], id, 2 * MB_QWC);
            tag += 2;
        }
        __asm__("sync" : : : "memory");
        D9_SADR = (u_int)MB.scratch;
        D9_TADR = (u_int)_sprtag;
        D9_QWC = 0;
        startDMA(&D9_CHCR, DMA_CHAIN | DMA_TO_DEVICE);
        MB.predict = 1;
    }
    if (increment == 1 && (type & MB_PATTERN))
        MB.fieldDct = 1;
    else
        MB.fieldDct = 0;
    MB.intra = intra;
    if (_picture_structure == FRAME_PICTURE)
        MB.dest = _curFrame->data + x * _curFrame->heightMB + y;
    else {
        RefImage *ref = _picture_structure == BOTTOM_FIELD ? _curBot : _curTop;
        MB.dest = ref->data + x * ref->heightMB + y;
    }
    return 1;
}

/* Select forward and backward predictions, including split and dual-prime fields. */
void _getAllRefs(int x, int y, int type, int motion, Predictors pmv, FieldSelect field, int *dm)
{
    int average = 0;
    int derived[2][2];
    RefImage *refs[2][2];
    MB.count = 0;
    if ((type & MB_FORWARD) || _picture_coding_type == P_TYPE) {
        if (_picture_structure == FRAME_PICTURE) {
            if (motion == MOTION_FRAME || !(type & MB_FORWARD)) {
                _getRef0(_forwFrame, 0, 0, 0, 16, x, y, pmv[0][0][0], pmv[0][0][1], 0, 0);
            } else if (motion == MOTION_FIELD) {
                _getRef0(_forwFrame, field[0][0], 0, 0, 8, x, y, pmv[0][0][0], pmv[0][0][1] >> 1, 1, 0);
                _getRef0(_forwFrame, field[1][0], 1, 0, 8, x, y, pmv[1][0][0], pmv[1][0][1] >> 1, 1, 0);
            } else if (motion == MOTION_DMV) {
                _dualPrimeVector(derived, dm, pmv[0][0][0], pmv[0][0][1] >> 1);
                _getRef0(_forwFrame, 0, 0, 0, 8, x, y, pmv[0][0][0], pmv[0][0][1] >> 1, 1, 0);
                _getRef0(_forwFrame, 1, 0, 0, 8, x, y, derived[0][0], derived[0][1], 1, 1);
                _getRef0(_forwFrame, 1, 1, 0, 8, x, y, pmv[0][0][0], pmv[0][0][1] >> 1, 1, 0);
                _getRef0(_forwFrame, 0, 1, 0, 8, x, y, derived[1][0], derived[1][1], 1, 1);
            } else {
                _Error1("(a) invalid motion_type(%d)-0", motion);
            }
        } else {
            int bottom = _picture_structure == BOTTOM_FIELD;
            int useBack;
            refs[0][0] = _forwTop;
            refs[0][1] = _forwBot;
            refs[1][0] = _backTop;
            refs[1][1] = _backBot;
            useBack = _picture_coding_type == P_TYPE && _isSecondField && bottom != field[0][0];
            if (motion == MOTION_FIELD || !(type & MB_FORWARD)) {
                _getRef0(refs[useBack][field[0][0]], 0, 0, 0, 16, x, y, pmv[0][0][0], pmv[0][0][1], 0, 0);
            } else if (motion == MOTION_FRAME) {
                _getRef0(refs[useBack][field[0][0]], 0, 0, 0, 8, x, y, pmv[0][0][0], pmv[0][0][1], 0, 0);
                useBack = _picture_coding_type == P_TYPE && _isSecondField && bottom != field[1][0];
                _getRef0(refs[useBack][field[1][0]], 0, 0, 8, 8, x, y, pmv[1][0][0], pmv[1][0][1], 0, 0);
            } else if (motion == MOTION_DMV) {
                if (_isSecondField)
                    useBack = 1;
                else
                    useBack = 0;
                _dualPrimeVector(derived, dm, pmv[0][0][0], pmv[0][0][1]);
                _getRef0(refs[0][bottom], 0, 0, 0, 16, x, y, pmv[0][0][0], pmv[0][0][1], 0, 0);
                _getRef0(refs[useBack][!bottom], 0, 0, 0, 16, x, y, derived[0][0], derived[0][1], 0, 1);
            } else {
                _Error1("(b) invalid motion_type(%d)-1", motion);
            }
        }
        average = 1;
    }
    if (type & MB_BACKWARD) {
        if (_picture_structure == FRAME_PICTURE) {
            if (motion == MOTION_FRAME) {
                _getRef0(_backFrame, 0, 0, 0, 16, x, y, pmv[0][1][0], pmv[0][1][1], 0, average);
            } else {
                _getRef0(_backFrame, field[0][1], 0, 0, 8, x, y, pmv[0][1][0], pmv[0][1][1] >> 1, 1, average);
                _getRef0(_backFrame, field[1][1], 1, 0, 8, x, y, pmv[1][1][0], pmv[1][1][1] >> 1, 1, average);
            }
        } else if (motion == MOTION_FIELD) {
            _getRef0(field[0][1] ? _backBot : _backTop, 0, 0, 0, 16, x, y, pmv[0][1][0], pmv[0][1][1], 0, average);
        } else if (motion == MOTION_FRAME) {
            _getRef0(field[0][1] ? _backBot : _backTop, 0, 0, 0, 8, x, y, pmv[0][1][0], pmv[0][1][1], 0, average);
            _getRef0(field[1][1] ? _backBot : _backTop, 0, 0, 8, 8, x, y, pmv[1][1][0], pmv[1][1][1], 0, average);
        } else {
            _Error1("(c) invalid motion_type(%d)-2", motion);
        }
    }
}

/* Split a prediction across the two vertically adjacent source macroblocks. */
static __inline__ void splitRows(RefArgs *arg, int row, int height, int size, int stride, int half)
{
    if (half) {
        /* Vertical half-pel prediction needs the next row as well. */
        if (row + (height << stride) >= size) {
            arg->cu = (size >> stride) - (row >> stride) - 1;
            arg->cd = height - arg->cu;
        } else {
            arg->cu = height;
            arg->cd = 0;
        }
    } else if (row + (height << stride) > size) {
        arg->cu = (size >> stride) - (row >> stride);
        arg->cd = height - arg->cu;
    } else {
        arg->cu = height;
        arg->cd = 0;
    }
}

/* Compute luma and chroma addresses and select the two interpolation kernels. */
void _getRef0(RefImage *ref, int srcField, int dstField, int offset, int height,
              int x, int y, int dx, int dy, int stride, int average)
{
    int n = MB.count;
    RefArgs *luma = &MB.y[n], *chroma = &MB.uv[n];
    u_char *out = _refBlockp;
    int fx = (dx >> 1) + x;
    int fy = stride ? (dy >> 1) * 2 + y + (offset + srcField) :
                      (dy >> 1) + y + (offset + srcField);
    int bx = fx >> 4, by = fy >> 4;
    int block = bx * ref->heightMB + by;
    int row = fy - by * 16;
    int method, halfX, halfY;
    int cx, cy;
    u_char *base;

    luma->fx_int = fx - bx * 16;
    luma->c = out + (dstField + offset) * 32;
    halfX = dx & 1;
    halfY = dy & 1;
    splitRows(luma, row, height, 16, stride, halfY);
    base = MB.scratch + n * (4 * MB_BYTES);
    luma->sadd = 16 << stride;
    luma->left = base + row * 16;
    luma->right = base + (row * 16 + 2 * MB_BYTES);
    method = (average << 2) | (halfX << 1) | halfY;

    dx /= 2;
    dy /= 2;
    offset >>= 1;
    height >>= 1;
    fx = (dx >> 1) + (x >> 1);
    fy = stride ? (dy >> 1) * 2 + (y >> 1) + (offset + srcField) :
                  (dy >> 1) + (y >> 1) + (offset + srcField);
    cx = fx >> 3;
    cy = fy >> 3;
    row = fy - cy * 8;
    chroma->fx_int = fx - cx * 8;
    chroma->c = out + 512 + (dstField + offset) * 16;
    halfX = dx & 1;
    halfY = dy & 1;
    splitRows(chroma, row, height, 8, stride, halfY);
    chroma->sadd = 8 << stride;
    base += ((cx - bx) * 2 + (cy - by)) * MB_BYTES;
    chroma->left = base + 256 + row * 8;
    chroma->right = base + (256 + row * 8 + 2 * MB_BYTES);
    MB.left[n] = ref->data + block;
    MB.luma[n] = _rix[method];
    MB.right[n] = ref->data + (block + ref->heightMB);
    MB.chroma[n] = _ri0[(average << 2) | (halfX << 1) | halfY];
    MB.count++;
}

/* Interpolate references, then copy or add the decoded residual. */
static void _doMC(int index)
{
    int i;
    if (_mbcont.work[index].predict) {
        for (i = 0; i < _mbcont.work[index].count; i++) {
            _mbcont.work[index].luma[i](&_mbcont.work[index].y[i]);
            _mbcont.work[index].chroma[i](&_mbcont.work[index].uv[i]);
        }
    }
    if (_mbcont.work[index].intra && _mbcont.work[index].skip)
        _Error("intra && skip MB");
    if (_mbcont.work[index].intra)
        _copyRefImage(_mbcont.work[index].dest, _mbcont.work[index].decoded);
    else if (_mbcont.work[index].skip)
        _copyRefImage(_mbcont.work[index].dest, _refBlockp);
    else
        _copyAddRefImage(_mbcont.work[index].dest, _refBlockp, _mbcont.work[index].decoded);
}

/* Handwritten R5900 MMI routines in mpc.c. $4 points to RefArgs.
 * $5/$6 address the adjacent tiles, $7 counts rows, $14 is the
 * prediction buffer. Align the concatenated input using SA and expand
 * unsigned bytes to halfwords. The second pass skips the chroma data. */
#define REF_OFFSETS \
    ".equ o_c,0\n.equ o_fx_int,4\n.equ o_cu,8\n.equ o_cd,12\n" \
    ".equ o_sadd,16\n.equ o_left,20\n.equ o_right,24\n"
#define REF_INPUT \
    "lw $5,o_left($4)\n" \
    "lw $6,o_right($4)\n" \
    "lw $7,o_cu($4)\n" \
    "lw $14,o_c($4)\n" \
    "lw $13,o_fx_int($4)\n"
/* Average positive sums with upward rounding. */
#define REF_AVERAGE \
    "pcgth $10,$2,$0\n" \
    "psrlh $10,$10,15\n" \
    "paddh $10,$2,$10\n" \
    "psrlh $2,$10,1\n" \
    "pcgth $10,$3,$0\n" \
    "psrlh $10,$10,15\n" \
    "paddh $10,$3,$10\n" \
    "psrlh $3,$10,1\n"
#define REF_BLEND \
    "lq $10,0($14)\n" \
    "lq $15,16($14)\n" \
    "paddh $2,$2,$10\n" \
    "paddh $3,$3,$15\n" \
    REF_AVERAGE
#define REF_NEXT \
    "addiu $5,$5,128\n" \
    "addiu $6,$6,128\n" \
    "lw $7,o_cd($4)\n"
#define REF_ROUND \
    "pnor $25,$0,$0\n" \
    "psrlh $25,$25,15\n"
#define REF_X_PAIR \
    "lq $10,0($5)\n" \
    "lq $15,0($6)\n" \
    "mtsab $13,0\n" \
    "qfsrv $2,$15,$10\n" \
    "qfsrv $3,$10,$15\n" \
    "pextlb $10,$0,$2\n" \
    "addi $7,$7,-1\n" \
    "pextub $15,$0,$2\n"
#define REF_X_SUM \
    "qfsrv $3,$3,$2\n" \
    "pextlb $2,$0,$3\n" \
    "pextub $3,$0,$3\n" \
    "paddh $10,$10,$2\n" \
    "paddh $15,$15,$3\n"
#define REF_Y_SUM \
    "paddh $2,$8,$10\n" \
    "paddh $3,$9,$15\n" \
    "por $8,$10,$0\n" \
    "por $9,$15,$0\n" \
    "paddh $2,$2,$25\n" \
    "paddh $3,$3,$25\n"

/* Assembly. Blend an integer-position luma block with the first prediction. */
__asm__(
    ".text\n.set noreorder\n"
    REF_OFFSETS
    ".globl _rix_100\n.ent _rix_100\n_rix_100:\n"
    REF_INPUT
    "lw $9,o_sadd($4)\n"
    "sll $8,$9,1\n"
    "addiu $11,$0,-1\n"
    "mtsab $13,0\n"
    "1: lq $10,0($5)\n"
    "lq $15,0($6)\n"
    "qfsrv $2,$15,$10\n"
    "pextlb $10,$0,$2\n"
    "pextub $15,$0,$2\n"
    "lq $2,0($14)\n"
    "lq $3,16($14)\n"
    "paddh $2,$2,$10\n"
    "paddh $3,$3,$15\n"
    REF_AVERAGE
    "sq $2,0($14)\n"
    "sq $3,16($14)\n"
    "addi $7,$7,-1\n"
    "addu $5,$5,$9\n"
    "addu $14,$14,$8\n"
    "bgtz $7,1b\n"
    "addu $6,$6,$9\n"
    REF_NEXT
    "and $12,$11,$7\n"
    "bnez $12,1b\n"
    "move $11,$0\n"
    "jr $31\nnop\n.end _rix_100\n.set reorder\n"
);

/* Assembly. Interpolate vertically, carrying one row across the tile edge. */
__asm__(
    ".text\n.set noreorder\n.globl _rix_101\n.ent _rix_101\n_rix_101:\n"
    REF_ROUND
    REF_INPUT
    "lw $12,o_sadd($4)\n"
    "lq $8,0($5)\n"
    "lq $9,0($6)\n"
    "mtsab $13,0\n"
    "qfsrv $10,$9,$8\n"
    "sll $24,$12,1\n"
    "pextlb $8,$0,$10\n"
    "addiu $11,$0,-1\n"
    "beqz $7,2f\n"
    "pextub $9,$0,$10\n"
    "1: addu $5,$5,$12\n"
    "addu $6,$6,$12\n"
    "lq $10,0($5)\n"
    "lq $15,0($6)\n"
    "qfsrv $2,$15,$10\n"
    "pextlb $10,$0,$2\n"
    "addi $7,$7,-1\n"
    "pextub $15,$0,$2\n"
    REF_Y_SUM
    "psrlh $2,$2,1\n"
    "psrlh $3,$3,1\n"
    REF_BLEND
    "sq $2,0($14)\n"
    "sq $3,16($14)\n"
    "bgtz $7,1b\n"
    "addu $14,$14,$24\n"
    "2:\n"
    REF_NEXT
    "and $10,$11,$7\n"
    "bnez $10,1b\n"
    "move $11,$0\n"
    "jr $31\nnop\n.end _rix_101\n.set reorder\n"
);

/* Assembly. Blend horizontally interpolated half pixels. */
__asm__(
    ".text\n.set noreorder\n.globl _rix_110\n.ent _rix_110\n_rix_110:\n"
    REF_ROUND
    REF_INPUT
    "addiu $24,$0,1\n"
    "lw $9,o_sadd($4)\n"
    "sll $8,$9,1\n"
    "addiu $11,$0,-1\n"
    "1:\n"
    REF_X_PAIR
    "mtsab $24,0\n"
    REF_X_SUM
    "paddh $2,$10,$25\n"
    "paddh $3,$15,$25\n"
    "psrlh $2,$2,1\n"
    "psrlh $3,$3,1\n"
    REF_BLEND
    "sq $2,0($14)\n"
    "sq $3,16($14)\n"
    "addu $5,$5,$9\n"
    "addu $6,$6,$9\n"
    "bgtz $7,1b\n"
    "addu $14,$14,$8\n"
    REF_NEXT
    "and $12,$11,$7\n"
    "bnez $12,1b\n"
    "move $11,$0\n"
    "jr $31\nnop\n.end _rix_110\n.set reorder\n"
);

/* Assembly. Average each two-by-two neighborhood before blending. */
__asm__(
    ".text\n.set noreorder\n.globl _rix_111\n.ent _rix_111\n_rix_111:\n"
    REF_ROUND
    "psllh $25,$25,1\n"
    REF_INPUT
    "lw $24,o_sadd($4)\n"
    "addiu $12,$0,1\n"
    "lq $8,0($5)\n"
    "lq $9,0($6)\n"
    "mtsab $13,0\n"
    "qfsrv $10,$9,$8\n"
    "qfsrv $15,$8,$9\n"
    "pextlb $8,$0,$10\n"
    "pextub $9,$0,$10\n"
    "addiu $11,$0,-1\n"
    "mtsab $12,0\n"
    "qfsrv $15,$15,$10\n"
    "pextlb $10,$0,$15\n"
    "pextub $15,$0,$15\n"
    "paddh $8,$8,$10\n"
    "beqz $7,2f\n"
    "paddh $9,$9,$15\n"
    "1: addu $5,$5,$24\n"
    "addu $6,$6,$24\n"
    REF_X_PAIR
    "mtsab $12,0\n"
    REF_X_SUM
    REF_Y_SUM
    "psrlh $2,$2,2\n"
    "psrlh $3,$3,2\n"
    REF_BLEND
    "sq $2,0($14)\n"
    "sll $10,$24,1\n"
    "sq $3,16($14)\n"
    "bgtz $7,1b\n"
    "addu $14,$14,$10\n"
    "2:\n"
    REF_NEXT
    "and $10,$11,$7\n"
    "bnez $10,1b\n"
    "move $11,$0\n"
    "jr $31\nnop\n.end _rix_111\n.set reorder\n"
);

/* Wait for residual DMA, requesting more input as needed. COP0 DI/EI
 * protect the abort path if the IPU reports a decoding error. */
int _waitBdecOut(void)
{
    sceMpegCbData request;
    int ok = 1, bit;
    long top;
    _waitIpuIdle();
    while (D3_QWC && !(IPU_CTRL & IPU_ECD)) {
        if (!D4_QWC && !(D4_CHCR & DMA_START)) {
            request.type = sceMpegCbNodata;
            _dispatchMpegCallback(_theSceMpeg, &request);
        }
    }
    top = IPU_TOP;
    bit = IPU_BP & 31;
    _top32 = top;
    _top32len = top < 0 ? (bit ? 32 - bit : 0) : 32;
    if (IPU_CTRL & IPU_ECD) {
        sceMpegCbData cb;
        _Error("Error code detected(BDEC)");
        cb.type = sceMpegCbStopDMA;
        _dispatchMpegCallback(_theSceMpeg, &cb);
        IPU_CTRL = IPU_RESET;
        cb.type = sceMpegCbRestartDMA;
        _dispatchMpegCallback(_theSceMpeg, &cb);
        setChannelControl(&D3_CHCR, 0);
        D3_QWC = 0;
        ok = 0;
    }
    return ok;
}

/* Read one differential motion vector component. */
int _dmVector(void)
{
    return _ipuVdec(DMV_TABLE);
}

#define HALF_MV(v) ((v) > 0 ? ((v) + 1) >> 1 : (v) >> 1)
#define THREE_HALVES(v) ((3 * (v) + ((v) > 0)) >> 1)

/* Derive the opposite-parity motion vectors for dual-prime prediction. */
void _dualPrimeVector(int derived[2][2], int *dm, int x, int y)
{
    if (_picture_structure == FRAME_PICTURE) {
        if (_top_field_first) {
            derived[0][0] = HALF_MV(x) + dm[0];
            derived[0][1] = HALF_MV(y) + dm[1] - 1;
            derived[1][0] = THREE_HALVES(x) + dm[0];
            derived[1][1] = THREE_HALVES(y) + dm[1] + 1;
        } else {
            derived[0][0] = THREE_HALVES(x) + dm[0];
            derived[0][1] = THREE_HALVES(y) + dm[1] - 1;
            derived[1][0] = HALF_MV(x) + dm[0];
            derived[1][1] = HALF_MV(y) + dm[1] + 1;
        }
    } else {
        derived[0][0] = HALF_MV(x) + dm[0];
        derived[0][1] = HALF_MV(y) + dm[1];
        if (_picture_structure == TOP_FIELD)
            derived[0][1]--;
        else
            derived[0][1]++;
    }
}

/* Accumulate address escapes and discard macroblock stuffing. */
int _mbAddressIncrement(void)
{
    int increment = 0, again;
    do {
        u_int code = _ipuVdec(MBAI_TABLE);
        switch (code) {
        case MB_ESCAPE:
            again = 1;
            increment += 33;
            break;
        case 0: {
            u_int next = _peepBit(11);
            if (_isMpeg2 && next == 15) {
                _flushBuf(11);
                again = 1;
                break;
            }
            _Error1("Invalid macroblock_address_increment code(0x%08x)", code);
            _isError = 1;
            return 1;
        }
        case MB_STUFFING:
            again = 1;
            break;
        default:
            increment += code;
            again = 0;
            break;
        }
    } while (again);
    return increment;
}

/* Decode slices until the picture ends and finish the delayed macroblock. */
int _pictureData0(int frame)
{
    int blocks = _widthMB * _heightMB;
    int result;
    if (_picture_structure != FRAME_PICTURE)
        blocks >>= 1;
    _mbcont.pending = _mbcont.index = 0;
    do {
        result = _slice0(frame, blocks);
    } while (result == SLICE_RETRY || result == SLICE_NEXT);
    _waitIpuIdle();
    if (!_waitBdecOut())
        result = SLICE_ERROR;
    WAIT_SPR();
    if (!result)
        _doMC(!_mbcont.index);
    if (result == SLICE_RETRY || result == SLICE_ERROR)
        _Error("= Skip to the next picture =");
    return result == SLICE_DONE;
}

/* Read a slice start code and reset the motion predictors. */
static int _sliceA0(int blocks, int *address, int *increment, Predictors pmv)
{
    int extension;
    u_int code;
    _isError = 0;
    _nextStartCode();
    code = _peepBit(32);
    if (code < SLICE_FIRST || code > SLICE_LAST) {
        _Error1("slice_start_code(0x%08x) out of range", code);
        return SLICE_ERROR;
    }
    _flushBuf(32);
    extension = _sliceB();
    *increment = _mbAddressIncrement();
    if (_isError) {
        _Error("_sliceA0(): error happens");
        return SLICE_RETRY;
    }
    *address = ((extension << 7) + (code & 255) - 1) * _widthMB + *increment - 1;
    *increment = 1;
    _sp_dcr = 1;
    pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
    pmv[0][1][0] = pmv[0][1][1] = pmv[1][1][0] = pmv[1][1][1] = 0;
    return SLICE_DONE;
}

/* Alternate the two work slots to overlap motion compensation with decoding. */
static int _slice0(int frame, int blocks)
{
    Predictors pmv;
    FieldSelect field;
    int dm[2];
    int address = 0, increment = 0, type, motion, dct;
    int result = _sliceA0(blocks, &address, &increment, pmv);
    if (result)
        return result;
    _isError = 0;
    for (;;) {
        if (address >= blocks)
            return SLICE_DONE;
        MB.skip = 0;
        if (!_waitBdecOut())
            return SLICE_ERROR;
        if (!increment) {
            if (!_peepBit(23) || _isError) {
                _isError = 0;
                return SLICE_NEXT;
            }
            increment = _mbAddressIncrement();
            if (_isError) {
                _isError = 0;
                return SLICE_RETRY;
            }
        }
        if (address >= blocks) {
            _Error("Too many macroblocks in picture");
            return SLICE_ERROR;
        }
        if (increment == 1) {
            if (!_decMB0(&type, &motion, &dct, pmv, field, dm)) {
                _isError = 0;
                return SLICE_RETRY;
            }
        } else if (!_skipMB0(pmv, &motion, field, &type)) {
            _isError = 0;
            return SLICE_ERROR;
        }
        if (!_motionComp0(address, increment, type, motion, pmv, field, dm)) {
            _isError = 0;
            return SLICE_ERROR;
        }
        if (address)
            _doMC(_mbcont.index ^ 1);
        _mbcont.index ^= 1;
        address++;
        increment--;
    }
}

/* Set up motion prediction for a skipped macroblock. */
static int _skipMB0(Predictors pmv, int *motion, FieldSelect field, int *type)
{
    int ok = 1;
    _sp_dcr = 1;
    MB.skip = 1;
    if (_picture_coding_type == P_TYPE) {
        pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
    }
    if (_picture_structure == FRAME_PICTURE)
        *motion = MOTION_FRAME;
    else {
        *motion = MOTION_FIELD;
        field[0][0] = field[0][1] = _picture_structure == BOTTOM_FIELD;
    }
    if (_picture_coding_type == I_TYPE) {
        _Error("skiped macroblock in I picure is not allowed");
        ok = 0;
    }
    *type &= ~MB_INTRA;
    return ok;
}

/* Decode one macroblock header and motion data, then launch IPU block decoding. */
static int _decMB0(int *type, int *motion, int *dct, Predictors pmv, FieldSelect field, int *dm)
{
    int count, format, dual, scale;
    IPU_CTRL = (IPU_CTRL & ~(7 << IPU_CTRL_PCT)) | (_picture_coding_type << IPU_CTRL_PCT);
    *type = _ipuVdec(MBTYPE_TABLE);
    if (!*type) {
        _Error("Invalid macroblock_type code: 0");
        _isError = 1;
        return 0;
    }
    if (*type & (MB_FORWARD | MB_BACKWARD)) {
        if (_picture_structure == FRAME_PICTURE && _frame_pred_frame_dct)
            *motion = MOTION_FRAME;
        else
            *motion = _nextBit(2);
    } else if ((*type & MB_INTRA) && _concealment_motion_vectors) {
        *motion = _picture_structure == FRAME_PICTURE ? MOTION_FRAME : MOTION_FIELD;
    }
    if (_picture_structure == FRAME_PICTURE) {
        count = *motion == MOTION_FIELD ? 2 : 1;
        format = *motion == MOTION_FRAME;
    } else {
        count = *motion == MOTION_FRAME ? 2 : 1;
        format = 0;
    }
    dual = *motion == MOTION_DMV;
    scale = !format && _picture_structure == FRAME_PICTURE;
    *dct = _picture_structure == FRAME_PICTURE && !_frame_pred_frame_dct &&
           (*type & (MB_INTRA | MB_PATTERN)) ? _nextBit(1) : 0;
    if (*type & MB_QUANT)
        _qscqsc = _nextBit(5);
    if ((*type & MB_FORWARD) || ((*type & MB_INTRA) && _concealment_motion_vectors)) {
        if (_isMpeg2)
            _motionVectors(pmv, dm, field, 0, count, format, _f_code[0][0] - 1,
                           _f_code[0][1] - 1, dual, scale);
        else
            _motionVector(pmv[0][0], dm, _forward_f_code - 1, _forward_f_code - 1,
                          0, 0, _full_pel_forward_vector);
    }
    if (_isError)
        return 0;
    if (*type & MB_BACKWARD) {
        if (_isMpeg2)
            _motionVectors(pmv, dm, field, 1, count, format, _f_code[1][0] - 1,
                           _f_code[1][1] - 1, 0, scale);
        else
            _motionVector(pmv[0][1], dm, _backward_f_code - 1, _backward_f_code - 1,
                          0, 0, _full_pel_backward_vector);
    }
    if (_isError)
        return 0;
    if ((*type & MB_INTRA) && _concealment_motion_vectors)
        _flushBuf(1);
    if (*type & (MB_INTRA | MB_PATTERN)) {
        D3_MADR = PHYS(MB.decoded) | DMA_SCRATCHPAD;
        D3_QWC = sizeof(sceIpuRAW16) / 16;
        startDMA(&D3_CHCR, DMA_FROM_DEVICE);
        _waitIpuIdle();
        _sendIpuCommand(IPU_BDEC | ((*type & MB_INTRA) << IPU_BDEC_MBI) |
                        (_sp_dcr << IPU_BDEC_DCR) | (*dct << IPU_BDEC_DT) |
                        (_qscqsc << IPU_BDEC_QSC));
    } else {
        MB.skip = 1;
    }
    _sp_dcr = 0;
    if (_isError)
        return 0;
    if (!(*type & MB_INTRA))
        _sp_dcr = 1;
    if ((*type & MB_INTRA) && !_concealment_motion_vectors) {
        pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
        pmv[0][1][0] = pmv[0][1][1] = pmv[1][1][0] = pmv[1][1][1] = 0;
    }
    if (_picture_coding_type == P_TYPE && !(*type & (MB_INTRA | MB_FORWARD))) {
        pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
        if (_picture_structure == FRAME_PICTURE)
            *motion = MOTION_FRAME;
        else {
            *motion = MOTION_FIELD;
            field[0][0] = _picture_structure == BOTTOM_FIELD;
        }
    }
    return 1;
}

/* Apply the signed motion-vector difference with modular wraparound. */
void decode_motion_vector(int *predictor, int bits, int code, int residual, int fullPel)
{
    int limit = 16 << bits;
    int value = fullPel ? *predictor >> 1 : *predictor;
    if (code > 0) {
        value += ((code - 1) << bits) + residual + 1;
        if (value >= limit)
            value -= 2 * limit;
    } else if (code < 0) {
        value -= ((-code - 1) << bits) + residual + 1;
        if (value < -limit)
            value += 2 * limit;
    }
    *predictor = fullPel ? value << 1 : value;
}

/* Read one or two MPEG-2 vectors and the corresponding field selectors. */
void _motionVectors(Predictors pmv, int *dm, FieldSelect field, int direction, int count,
                    int format, int hbits, int vbits, int dual, int scale)
{
    if (count == 1) {
        if (!format && !dual)
            field[1][direction] = field[0][direction] = _nextBit(1);
        _motionVector(pmv[0][direction], dm, hbits, vbits, dual, scale, 0);
        pmv[1][direction][0] = pmv[0][direction][0];
        pmv[1][direction][1] = pmv[0][direction][1];
    } else {
        field[0][direction] = _nextBit(1);
        _motionVector(pmv[0][direction], dm, hbits, vbits, dual, scale, 0);
        field[1][direction] = _nextBit(1);
        _motionVector(pmv[1][direction], dm, hbits, vbits, dual, scale, 0);
    }
}

/* Decode the horizontal and vertical components and optional dual-prime deltas. */
void _motionVector(int *pmv, int *dm, int hbits, int vbits, int dual, int scale, int fullPel)
{
    int code, residual;
    code = _ipuVdec(MOTION_TABLE);
    residual = hbits && code ? _nextBit(hbits) : 0;
    decode_motion_vector(&pmv[0], hbits, code, residual, fullPel);
    if (dual)
        dm[0] = _dmVector();
    code = _ipuVdec(MOTION_TABLE);
    residual = vbits && code ? _nextBit(vbits) : 0;
    if (scale)
        pmv[1] >>= 1;
    decode_motion_vector(&pmv[1], vbits, code, residual, fullPel);
    if (scale)
        pmv[1] <<= 1;
    if (dual)
        dm[1] = _dmVector();
}

/* The IPU commands that invalidate the bit cache, indexed by command nibble. */
static int _isDirty[10] = { 1, 1, 0, 0, 0, 1, 1, 1, 1, 1 };

/* Submit a command through the IPU port and invalidate lookahead as needed. */
static __inline__ void submitCommand(u_int command)
{
    IPU_CMD = command;
    _isTop32dirty = _isDirty[command >> IPU_CMD_SHIFT];
}

/* Poll the control register until completion or a decode error. */
static __inline__ void waitCommand(void)
{
    int count = 0;
    while ((IPU_CTRL & (IPU_BUSY | IPU_ECD)) == IPU_BUSY) {
        if (count++ > MPEG_TIMEOUT) {
            _dispatchMpegCbNodata(_theSceMpeg);
            count = 0;
        }
    }
}

/* External entry points for the same operations in the header readers. */
void _sendIpuCommand(u_int command)
{
    submitCommand(command);
}

/* Wait for the IPU to finish its current command. */
void _waitIpuIdle(void)
{
    waitCommand();
}

/* Wait on the 64-bit command register and return its result. */
long _waitIpuIdle64(void)
{
    int count = 0;
    long result;
    while ((result = IPU_CMD64) < 0 && !(IPU_CTRL & IPU_ECD)) {
        if (count++ > MPEG_TIMEOUT) {
            _dispatchMpegCbNodata(_theSceMpeg);
            count = 0;
        }
    }
    return result;
}

/* Decode a variable-length symbol and refresh the available lookahead. */
int _ipuVdec(int table)
{
    int count = 0, bit;
    long result, top;
    int command = IPU_VDEC | (table << IPU_VDEC_TABLE_SHIFT);
    waitCommand();
    IPU_CMD = command;
    _isTop32dirty = _isDirty[command >> IPU_CMD_SHIFT];
    while ((result = IPU_CMD64) < 0) {
        if (count++ > MPEG_TIMEOUT) {
            count = 0;
            _dispatchMpegCbNodata(_theSceMpeg);
        }
    }
    top = IPU_TOP;
    bit = IPU_BP & 31;
    _top32 = top;
    _top32len = top < 0 ? (-bit & 31) : 32;
    _isError = (int)result == 0;
    return (short)result;
}

/* Peek at the next bits without advancing the hardware bit pointer. */
u_int _peepBit(int bits)
{
    if (_isTop32dirty || _top32len < bits) {
        waitCommand();
        submitCommand(IPU_FDEC);
        _top32 = _waitIpuIdle64();
        _top32len = 32;
    }
    return _top32 >> (32 - bits);
}

/* Discard bits and refill the lookahead word. */
void _flushBuf(int bits)
{
    waitCommand();
    submitCommand(IPU_FDEC | bits);
    _top32 = _waitIpuIdle64();
    _top32len = 32;
}

/* Extract high bits, advance the stream, and save the new lookahead. */
u_int _nextBit(int bits)
{
    u_int result;
    waitCommand();
    if (_isTop32dirty || _top32len < bits) {
        submitCommand(IPU_FDEC);
        _top32 = _waitIpuIdle64();
    }
    result = _top32 >> (32 - bits);
    _top32len = 32;
    submitCommand(IPU_FDEC | bits);
    _top32 = _waitIpuIdle64();
    return result;
}

/* Byte-align and search for the 24-bit start code prefix. */
void _nextStartCode(void)
{
    int skip;
    _waitIpuIdle();
    skip = -(IPU_BP & 7) & 7;
    if (skip)
        _flushBuf(skip);
    while (_peepBit(24) != 1)
        _flushBuf(8);
}

/* Decode the quantizer and the optional intra-slice information. */
int _sliceB(void)
{
    _qscqsc = _nextBit(5);
    if (_nextBit(1)) {
        _intra_slice = _nextBit(1);
        _flushBuf(7);
        _extrainfo();
    } else {
        _intra_slice = 0;
    }
    return 0;
}

/* Process headers up to the next picture and fetch its timestamps. */
int _nextHeader(void)
{
    sceMpegCbData cb;
    for (;;) {
        _nextStartCode();
        switch (_nextBit(32)) {
        case SEQUENCE_HEADER:
            _sequenceHeader();
            break;
        case GOP_START:
            _groupOfPicturesHeader();
            break;
        case PICTURE_START:
            _pictureHeader();
            cb.type = sceMpegCbTimeStamp;
            cb.ts.dts = cb.ts.pts = -1;
            _dispatchMpegCallback(_theSceMpeg, &cb);
            _headerPts = cb.ts.pts;
            _headerDts = cb.ts.dts;
            return _picture_coding_type;
        case SEQUENCE_END:
            return 0;
        }
    }
}

/* Read picture timing and the MPEG-1 forward and backward vector parameters. */
void _pictureHeader(void)
{
    _temporal_reference = _nextBit(10);
    _picture_coding_type = _nextBit(3);
    _vbv_delay = _nextBit(16);
    if (_picture_coding_type == P_TYPE || _picture_coding_type == B_TYPE) {
        _full_pel_forward_vector = _nextBit(1);
        _forward_f_code = _nextBit(3);
    }
    if (_picture_coding_type == B_TYPE) {
        _full_pel_backward_vector = _nextBit(1);
        _backward_f_code = _nextBit(3);
    }
    _extrainfo();
    _extensionAndUserData();
    _updateTempTackData();
}

/* Dispatch extension IDs and skip user data to the following start code. */
void _extensionAndUserData(void)
{
    static void (*ext_func[])(void) = {
        _unknown_extension, _sequenceExtension, _sequenceDisplayExtension,
        _quantMatrixExtension, _copyrightExtension, _sequenceScalableExtension,
        _unknown_extension, _pictureDisplayExtension, _pictureCodingExtension,
        _pictureSpatialScalableExtension, _pictureTemporalScalableExtension
    };
    u_int code, id;
    _nextStartCode();
    while ((code = _peepBit(32)) == EXTENSION_START || code == USER_DATA) {
        if (code == EXTENSION_START) {
            _flushBuf(32);
            id = _nextBit(4);
            id = id <= 10 ? id : 0;
            ext_func[id]();
            _nextStartCode();
        } else {
            _flushBuf(32);
            _nextStartCode();
        }
    }
}

#define SET_CTRL(field,mask,shift) (IPU_CTRL = (IPU_CTRL & ~((mask) << (shift))) | ((field) << (shift)))

/* Apply the picture coding extension to the decoder and IPU control register. */
void _pictureCodingExtension(void)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    _f_code[0][0] = _nextBit(4);
    _f_code[0][1] = _nextBit(4);
    _f_code[1][0] = _nextBit(4);
    _f_code[1][1] = _nextBit(4);
    _intra_dc_precision = _nextBit(2);
    SET_CTRL(_intra_dc_precision, 3, IPU_CTRL_IDP);
    _picture_structure = _nextBit(2);
    if (!sys->firstStructure)
        sys->firstStructure = _picture_structure;
    _top_field_first = _nextBit(1);
    _frame_pred_frame_dct = _nextBit(1);
    _concealment_motion_vectors = _nextBit(1);
    _q_scale_type = _nextBit(1);
    SET_CTRL(_q_scale_type, 1, IPU_CTRL_QST);
    _intra_vlc_format = _nextBit(1);
    SET_CTRL(_intra_vlc_format, 1, IPU_CTRL_IVF);
    _alternate_scan = _nextBit(1);
    SET_CTRL(_alternate_scan, 1, IPU_CTRL_AS);
    _repeat_first_field = _nextBit(1);
    _chroma_420_type = _nextBit(1);
    _progressive_frame = _nextBit(1);
    _composite_display_flag = _nextBit(1);
    if (_composite_display_flag) {
        _v_axis = _nextBit(1);
        _field_sequence = _nextBit(3);
        _sub_carrier = _nextBit(1);
        _burst_amplitude = _nextBit(7);
        _sub_carrier_phase = _nextBit(8);
    }
}

/* Discard successive extra-information bytes. */
void _extrainfo(void)
{
    while (_nextBit(1))
        _flushBuf(8);
}

#define TR_MODULUS 1024

/* Extend the ten-bit temporal reference across wraps and reordered B pictures. */
static void _updateTempTackData(void)
{
    static int tempRefWrap = 0, tempRefOld = 0;
    if (_picture_coding_type != B_TYPE && _temporal_reference != tempRefOld) {
        if (tempRefWrap) {
            tempRefWrap = 0;
            _tmpRefBase += TR_MODULUS;
        }
        if (_temporal_reference < tempRefOld && !_tmpRefGOPreset)
            tempRefWrap = 1;
        _tmpRefGOPreset = 0;
        tempRefOld = _temporal_reference;
    }
    _trFrameNumber = _tmpRefBase + _temporal_reference;
    if (tempRefWrap && _temporal_reference <= tempRefOld)
        _trFrameNumber += TR_MODULUS;
    _trFrameNumberA = _trFrameNumberA < _trFrameNumber ? _trFrameNumber : _trFrameNumberA;
}

/* Start a new group of pictures and decode its time code. */
void _groupOfPicturesHeader(void)
{
    MPEG_SYS(_theSceMpeg)->discontinuity = 0;
    _tmpRefBase = _trFrameNumberA + 1;
    _tmpRefGOPreset = 1;
    _drop_frame_flag = _nextBit(1);
    _time_code_hours = _nextBit(5);
    _time_code_minutes = _nextBit(6);
    _nextBit(1);
    _time_code_seconds = _nextBit(6);
    _time_code_pictures = _nextBit(6);
    _closed_gop = _nextBit(1);
    _broken_link = _nextBit(1);
    _extensionAndUserData();
}

/* Update the IPU quantizers and reject separate chroma matrices. */
void _quantMatrixExtension(void)
{
    _load_intra_quantizer_matrix = _nextBit(1);
    if (_load_intra_quantizer_matrix) {
        _waitIpuIdle();
        _sendIpuCommand(IPU_SETIQ);
        _waitIpuIdle();
    }
    _load_non_intra_quantizer_matrix = _nextBit(1);
    if (_load_non_intra_quantizer_matrix) {
        _waitIpuIdle();
        _sendIpuCommand(IPU_SETNIQ);
        _waitIpuIdle();
    }
    if (_nextBit(1))
        _Error("load_chroma_intra_quantizer_matrix == 1");
    if (_nextBit(1))
        _Error("load_chroma_non_intra_quantizer_matrix == 1");
}

/* Read the pan-and-scan offsets for each displayed field or frame. */
void _pictureDisplayExtension(void)
{
    int count, i;
    if (_progressive_sequence) {
        if (_repeat_first_field)
            count = _top_field_first ? 3 : 2;
        else
            count = 1;
    } else if (_picture_structure != FRAME_PICTURE) {
        count = 1;
    } else {
        count = _repeat_first_field ? 3 : 2;
    }
    for (i = 0; i < count; i++) {
        _frame_center_horizontal_offset[i] = _nextBit(16);
        _nextBit(1);
        _frame_center_vertical_offset[i] = _nextBit(16);
        _nextBit(1);
    }
}

/* Read the copyright identifier and the three segments of its number. */
void _copyrightExtension(void)
{
    _copyright_flag = _nextBit(1);
    _copyright_identifier = _nextBit(8);
    _original_or_copy = _nextBit(1);
    _nextBit(7);
    _nextBit(1);
    _copyright_number_1 = _nextBit(20);
    _nextBit(1);
    _copyright_number_2 = _nextBit(22);
    _nextBit(1);
    _copyright_number_3 = _nextBit(22);
}

/* Select the active picture or field and mark a successful decode. */
int _decPicture(int frame)
{
    int ok;
    RefImage *ref;
    if (_picture_structure == FRAME_PICTURE && _isSecondField) {
        _Error("odd number of field pictures");
        _isSecondField = 0;
    }
    switch (_picture_structure) {
    case FRAME_PICTURE: ref = _curFrame; break;
    case TOP_FIELD: ref = _curTop; break;
    case BOTTOM_FIELD: ref = _curBot; break;
    default:
        ref = _curFrame;
        _Error("unknown picture sutructure");
    }
    ok = _pictureData0(frame);
    if (ok)
        ref->valid = 1;
    return ok;
}

/* Present the B picture immediately, or the delayed forward reference. */
void _outputFrame(int frame, int display)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    if (display) {
        if (_picture_structure == FRAME_PICTURE) {
            _dispRefImage(_picture_coding_type == B_TYPE ? _zFrame : _forwFrame, frame - 1);
        } else {
            RefImage *top, *bottom;
            if (_picture_coding_type == B_TYPE) {
                top = _zTop;
                bottom = _zBot;
            } else {
                top = _forwTop;
                bottom = _forwBot;
            }
            _dispRefImageField(top, bottom, frame - 1);
        }
    }
    if (sys->pending == 1)
        sys->pending = 2;
}

/* Rotate reference pictures, check prediction availability and save display metadata. */
int _updateRefImage(int second)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    RefImage *ref = 0;
    int ok = 0;
    int needed = _picture_structure == FRAME_PICTURE ? 2 : 4;
    if (_picture_coding_type == B_TYPE) {
        _curFrame = _zFrame;
        _curTop = _zTop;
        _curBot = _zBot;
        if (sys->decodedI + sys->decodedP >= needed) {
            sys->discontinuity = 0;
            _broken_link = 0;
            _closed_gop = 0;
        }
        if ((sys->discontinuity || _broken_link) && !_closed_gop) {
            _forwFrame->valid = 0;
            _forwTop->valid = 0;
            _forwBot->valid = 0;
        }
        sys->discontinuity = 0;
        _broken_link = 0;
        if (_picture_structure == FRAME_PICTURE) {
            if ((_forwFrame->valid == 1 || _closed_gop) && _backFrame->valid == 1)
                ok = 1;
        } else {
            if (((_forwTop->valid == 1 && _forwBot->valid == 1) || _closed_gop) &&
                _backTop->valid == 1 && _backBot->valid == 1)
                ok = 1;
        }
    } else {
        if (!second) {
            RefImage *temp;
            temp = _forwFrame;
            _forwFrame = _backFrame;
            _backFrame = temp;
            temp = _forwTop;
            _forwTop = _backTop;
            _backTop = temp;
            temp = _forwBot;
            _forwBot = _backBot;
            _backBot = temp;
        }
        _curFrame = _backFrame;
        _curTop = _backTop;
        _curBot = _backBot;
        if (_picture_structure == FRAME_PICTURE) {
            if (_picture_coding_type != P_TYPE || _forwFrame->valid == 1)
                ok = 1;
        } else {
            RefImage *other = _picture_structure == TOP_FIELD ? _curBot : _curTop;
            if (_picture_coding_type != P_TYPE || (second && other->valid == 1) ||
                (_forwTop->valid == 1 && _forwBot->valid == 1))
                ok = 1;
        }
    }
    switch (_picture_structure) {
    case FRAME_PICTURE: ref = _curFrame; break;
    case TOP_FIELD: ref = _curTop; break;
    case BOTTOM_FIELD: ref = _curBot; break;
    }
    ref->valid = 0;
    ref->pts = _headerPts;
    ref->dts = _headerDts;
    ref->type = _picture_coding_type;
    ref->structure = _picture_structure;
    ref->progressiveSeq = _progressive_sequence;
    ref->progressiveFrame = _progressive_frame;
    ref->topFirst = _top_field_first;
    ref->repeat = _repeat_first_field;
    ref->centerX[0] = _frame_center_horizontal_offset[0];
    ref->centerX[1] = _frame_center_horizontal_offset[1];
    ref->centerX[2] = _frame_center_horizontal_offset[2];
    ref->centerY[0] = _frame_center_vertical_offset[0];
    ref->centerY[1] = _frame_center_vertical_offset[1];
    ref->centerY[2] = _frame_center_vertical_offset[2];
    ref->displayWidth = _display_horizontal_size;
    ref->displayHeight = _display_vertical_size;
    return ok;
}

/* Check output capacity expressed as dimensions or macroblocks. */
static int _isOutSizeOK(RefImage *ref)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    int ok;
    if (sys->outHeight)
        ok = sys->outWidth >= ref->width && sys->outHeight >= ref->height;
    else
        ok = sys->outBlocks >= ref->widthMB * ref->heightMB;
    if (!ok) {
        char message[256];
        sprintf(message, "Too small buffer size for %dx%d picture\n", ref->width, ref->height);
        _Error(message);
    }
    return ok;
}

/* Copy raw YCbCr macroblock columns through scratchpad DMA. */
void _cpr8(RefImage *ref)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    u_int src = PHYS(ref->data), base = PHYS(sys->output);
    int passes, bytes, stride, qwc, pass, col;
    if (_picture_structure == FRAME_PICTURE || !sys->outHeight) {
        bytes = ref->heightMB * MB_BYTES;
        qwc = bytes >> 4;
        stride = sys->outHeight ? (sys->outHeight >> 4) * MB_BYTES : bytes;
        passes = 1;
    } else {
        bytes = (ref->heightMB >> 1) * MB_BYTES;
        qwc = bytes >> 4;
        stride = (sys->outHeight >> 4) * (MB_BYTES / 2);
        passes = 2;
    }
    for (pass = 0; pass < passes; pass++) {
        u_int dst = base;
        for (col = 0; col < ref->widthMB; col++) {
            D9_SADR = 0;
            D9_MADR = src;
            D9_QWC = qwc;
            startDMA(&D9_CHCR, DMA_TO_DEVICE);
            WAIT_WHILE(D9_CHCR & DMA_START);
            D8_SADR = 0;
            D8_MADR = dst;
            D8_QWC = qwc;
            startDMA(&D8_CHCR, DMA_FROM_DEVICE);
            WAIT_WHILE(D8_CHCR & DMA_START);
            WAIT_WHILE(D8_QWC);
            src += bytes;
            dst += stride;
        }
        base += sys->outBlocks * (MB_BYTES / 2);
    }
}

/* Latch the first output frame number and signal a completed picture. */
static void _markOutput(void)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    if (sys->outputState != 2) {
        sys->firstOutput = _totalFrames;
        sys->outputState = 2;
    }
    _isOutputPicture = 1;
}

/* Interpolate missing timestamps in half-frame units and pack picture flags. */
static void _getPtsDtsFlags(RefImage *ref, long *pts, long *dts, u_long *flags)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    if (sys->interpolate && ref->pts < 0 && sys->prevPts >= 0) {
        int fields = sys->fields;
        int carry = (fields & 1) * (sys->framePeriod & 1) * (sys->halfTicks & 1);
        int delta = (sys->framePeriod * fields) >> 1;
        *pts = sys->prevPts + (delta + carry);
        if ((fields & 1) * (sys->framePeriod & 1))
            sys->halfTicks++;
    } else {
        *pts = ref->pts;
    }
    if (sys->pending == 2 && sys->pendingPts >= 0) {
        *pts = sys->pendingPts;
        sys->pending = 0;
        sys->pendingPts = -1;
    }
    *dts = ref->dts;
    *flags = ((u_long)ref->progressiveSeq << 8) | ((u_long)ref->progressiveFrame << 7) |
             ((u_long)ref->topFirst << 6) | ((u_long)ref->repeat << 5) |
             ((u_long)ref->structure << 3) | ref->type;
}

/* Transfer frame timing and display coordinates, then deliver the picture. */
void _dispRefImage(RefImage *ref, int frame)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    u_int displayMode;
    _getPtsDtsFlags(ref, &_theSceMpeg->pts, &_theSceMpeg->dts, &_theSceMpeg->flags);
    sys->prevPts = _theSceMpeg->pts;
    displayMode = _theSceMpeg->flags >> 5;
    sys->fields = _showCount[displayMode & 15];
    sys->displayWidth = ref->displayWidth;
    sys->displayHeight = ref->displayHeight;
    sys->centerX[0] = ref->centerX[0];
    sys->centerX[1] = ref->centerX[1];
    sys->centerX[2] = ref->centerX[2];
    sys->centerY[0] = ref->centerY[0];
    sys->centerY[1] = ref->centerY[1];
    sys->centerY[2] = ref->centerY[2];
    if (_isOutSizeOK(ref) && ref->valid == 1) {
        if (sys->convertRGB)
            _csc_storeRefImage(ref);
        else
            _cpr8(ref);
        _markOutput();
    }
}

/* Present a pair of fields in display order using the shared frame storage. */
void _dispRefImageField(RefImage *top, RefImage *bottom, int frame)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    RefImage *first, *second;
    int topFirst = 0;
    if (_picture_structure == BOTTOM_FIELD) {
        first = top;
        second = bottom;
        topFirst = 1 << 6;
    } else {
        first = bottom;
        second = top;
    }
    _getPtsDtsFlags(first, &_theSceMpeg->pts, &_theSceMpeg->dts, &_theSceMpeg->flags);
    sys->prevPts = _theSceMpeg->pts;
    sys->fields = 1;
    _getPtsDtsFlags(second, &_theSceMpeg->pts2nd, &_theSceMpeg->dts2nd, &_theSceMpeg->flags2nd);
    sys->prevPts = _theSceMpeg->pts2nd;
    sys->fields = 1;
    _theSceMpeg->flags |= topFirst;
    _theSceMpeg->flags2nd |= topFirst;
    sys->displayWidth = first->displayWidth;
    sys->displayHeight = first->displayHeight;
    sys->centerX[0] = first->centerX[0];
    sys->centerX[1] = second->centerX[1];
    sys->centerY[0] = first->centerY[0];
    sys->centerY[1] = second->centerY[1];
    if (_isOutSizeOK(top) && top->valid == 1 && bottom->valid == 1) {
        top->heightMB <<= 1;
        if (sys->convertRGB)
            _csc_storeRefImage(top);
        else
            _cpr8(top);
        top->heightMB >>= 1;
        _markOutput();
    }
}
