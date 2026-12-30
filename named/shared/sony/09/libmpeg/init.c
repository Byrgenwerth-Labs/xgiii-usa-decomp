#include "libmpeg.h"

#define MAX_CHUNK 0xfff40
#define MAX_VERTICAL 2800
#define PROFILE_MAIN_MAIN 0x48
#define PROFILE_SIMPLE_MAIN 0x58
#define CHROMA_420 1
#define MATRIX_BT470BG 5

/* Initial pointers from the data segment. The decoder uses two scratchpad
 * workspaces of 18 RAW8 blocks followed by the prediction buffer. */
RefImage *_forwFrame = &_refFrame0, *_backFrame = &_refFrame1, *_zFrame = &_refFrame2;
RefImage *_forwTop = &_refTop0, *_backTop = &_refTop1, *_zTop = &_refTop2;
RefImage *_forwBot = &_refBot0, *_backBot = &_refBot1, *_zBot = &_refBot2;
int _isTop32dirty = 1;
static u_char *_buffbase = (u_char *)SPR_BASE;
static MpegDmaTag _sprtagdata[32] __attribute__((aligned(64)));
MpegDmaTag *_sprtag = _sprtagdata;
void *_refBlockp = (void *)(SPR_BASE + 36 * MB_BYTES);
static MpegDmaTag _bstag[129] __attribute__((aligned(64)));

static void _initRefImages(RefImage *, RefImage *, RefImage *, RefImage *, RefImage *,
                           RefImage *, RefImage *, RefImage *, RefImage *,
                           sceIpuRAW8 *, sceIpuRAW8 *, sceIpuRAW8 *);
static void _setDefaultQM(u_int, u_char *);

/* Start in MPEG-1 mode until a sequence extension is encountered. */
void _initSeqAgain(void)
{
    _isMpeg2 = 0;
    _ipuSetMPEG1(1);
}

/* Flush the last delayed reference picture or report an unmatched field. */
void _lastFrame(int frame)
{
    if (_isSecondField)
        _Error("the second field is missing");
    else if (_picture_structure == FRAME_PICTURE)
        _dispRefImage(_backFrame, frame - 1);
    else
        _dispRefImageField(_backTop, _backBot, frame - 1);
    _isSecondField = 0;
}

/* Partition scratchpad RAM into two reference and residual buffers. */
void _clearOnce(void)
{
    _ipuSetMPEG1(1);
    _mbcont.work[0].scratch = _buffbase;
    _mbcont.work[0].decoded = (sceIpuRAW16 *)(_buffbase + 16 * MB_BYTES);
    _mbcont.work[1].scratch = _buffbase + 18 * MB_BYTES;
    _mbcont.work[1].decoded = (sceIpuRAW16 *)(_buffbase + 34 * MB_BYTES);
    _mbcont.index = 0;
}

/* Reset decoding state. COP0 DI/EI protect the DMA channel shutdown. */
void _clearEach(void)
{
    _sp_dcr = 0;
    _isTop32dirty = 1;
    DI();
    D_ENABLEW = D_ENABLER | DMA_SUSPEND;
    D3_CHCR = 0;
    D4_CHCR = 0;
    D9_CHCR = 0;
    D_ENABLEW = D_ENABLER & ~DMA_SUSPEND;
    EI();
    D3_QWC = 0;
    D4_QWC = 0;
    D9_QWC = 0;
    IPU_CTRL = IPU_RESET;
    sceIpuSync(0, 0);
}

/* Format a diagnostic with one numeric argument. */
void _Error1(char *format, int value)
{
    char message[256];
    sprintf(message, format, value);
    _Error(message);
}

/* Dispatch an error to the client, falling back to the local reporter. */
void _Error(char *message)
{
    sceMpegCbDataError error;
    if (_theSceMpeg && _theSceMpeg->sys && MPEG_SYS(_theSceMpeg)->callbacks[sceMpegCbError].func) {
        error.errMessage = message;
        error.type = sceMpegCbError;
        _dispatchMpegCallback(_theSceMpeg, (sceMpegCbData *)&error);
    } else {
        _ErrMessage(message);
    }
}

/* Build an uncached DMA chain and feed the compressed data to the IPU. */
void _sendDataToIPU(u_char *data, int bytes)
{
    MpegDmaTag *tag = (MpegDmaTag *)(PHYS(_bstag) | UNCACHED);
    while (bytes > 0) {
        int chunk = bytes > MAX_CHUNK ? MAX_CHUNK : bytes;
        int id, qwc;
        bytes -= chunk;
        id = bytes ? DMA_REF : DMA_REFE;
        qwc = (chunk + 15) / 16;
        tag++->descriptor = DMA_TAG(data, id, qwc);
        data += chunk;
    }
    D4_TADR = PHYS(_bstag);
    D4_QWC = 0;
    startDMA(&D4_CHCR, DMA_CHAIN | DMA_TO_DEVICE);
}

/* Decode the base sequence dimensions, rate, and quantization matrices. */
void _sequenceHeader(void)
{
    u_int bits;
    MPEG_SYS(_theSceMpeg)->firstStructure = 0;
    bits = _nextBit(32);
    _frame_rate_code = bits & 15;
    _aspect_ratio_information = (bits >> 4) & 15;
    _vertical_size = (bits >> 8) & 4095;
    _horizontal_size = bits >> 20;
    if (_vertical_size > MAX_VERTICAL)
        _Error("vertical size > 2800");
    bits = _nextBit(30);
    _constrained_parameters_flag = bits & 1;
    _vbv_buffer_size_value = (bits >> 1) & 1023;
    _bit_rate_value = bits >> 12;
    _load_intra_quantizer_matrix = _nextBit(1);
    if (_load_intra_quantizer_matrix) {
        _waitIpuIdle();
        _sendIpuCommand(IPU_SETIQ);
        _waitIpuIdle();
    } else {
        _setDefaultQM(IPU_SETIQ, defIQM);
    }
    _load_non_intra_quantizer_matrix = _nextBit(1);
    if (_load_non_intra_quantizer_matrix) {
        _waitIpuIdle();
        _sendIpuCommand(IPU_SETNIQ);
        _waitIpuIdle();
    } else {
        _setDefaultQM(IPU_SETNIQ, defNIQM);
    }
    _extensionAndUserData();
    _initSeq(_theSceMpeg);
}

/* Round the sequence dimensions to macroblocks and allocate the three pictures. */
void _initSeq(sceMpeg *mp)
{
    MpegSystem *sys = MPEG_SYS(mp);
    if (!_isMpeg2) {
        _progressive_sequence = 1;
        _chroma_format = CHROMA_420;
        _progressive_frame = 1;
        _picture_structure = FRAME_PICTURE;
        _frame_pred_frame_dct = 1;
        _matrix_coefficients = MATRIX_BT470BG;
    }
    _widthMB = (_horizontal_size + 15) >> 4;
    _heightMB = _isMpeg2 && !_progressive_sequence ?
                ((_vertical_size + 31) >> 5) * 2 : (_vertical_size + 15) >> 4;
    _picWidth = _widthMB << 4;
    _picHeight = _heightMB << 4;
    if (_picWidth != mp->width || _picHeight != mp->height) {
        u_int bytes;
        mp->width = _picWidth;
        mp->height = _picHeight;
        _cWidth = _picWidth >> 1;
        _cHeight = _picHeight >> 1;
        bytes = sizeof(sceIpuRAW8) * _picWidth * _picHeight / 256;
        _alalcFree(&sys->alloc);
        sys->frames[0] = _alalcAlloc(&sys->alloc, bytes, 64);
        sys->frames[1] = _alalcAlloc(&sys->alloc, bytes, 64);
        sys->frames[2] = _alalcAlloc(&sys->alloc, bytes, 64);
        _initRefImages(&_refFrame0, &_refFrame1, &_refFrame2,
                       &_refTop0, &_refTop1, &_refTop2,
                       &_refBot0, &_refBot1, &_refBot2,
                       sys->frames[0], sys->frames[1], sys->frames[2]);
        _RefImageInit(&_refFrame0, _picWidth, _picHeight);
        _RefImageInit(&_refFrame1, _picWidth, _picHeight);
        _RefImageInit(&_refFrame2, _picWidth, _picHeight);
        _RefImageInit(&_refTop0, _picWidth, _picHeight / 2);
        _RefImageInit(&_refTop1, _picWidth, _picHeight / 2);
        _RefImageInit(&_refTop2, _picWidth, _picHeight / 2);
        _RefImageInit(&_refBot0, _picWidth, _picHeight / 2);
        _RefImageInit(&_refBot1, _picWidth, _picHeight / 2);
        _RefImageInit(&_refBot2, _picWidth, _picHeight / 2);
    }
}

#define RAW_UNCACHED(p) ((sceIpuRAW8 *)(PHYS(p) | UNCACHED))

/* Share the frame storage between the two field views. */
static void _initRefImages(RefImage *f0, RefImage *f1, RefImage *f2,
                           RefImage *t0, RefImage *t1, RefImage *t2,
                           RefImage *b0, RefImage *b1, RefImage *b2,
                           sceIpuRAW8 *p0, sceIpuRAW8 *p1, sceIpuRAW8 *p2)
{
    int field = _picWidth * _picHeight / 512;
    f0->data = RAW_UNCACHED(p0);
    f1->data = RAW_UNCACHED(p1);
    f2->data = RAW_UNCACHED(p2);
    t0->data = RAW_UNCACHED(p0);
    t1->data = RAW_UNCACHED(p1);
    t2->data = RAW_UNCACHED(p2);
    b0->data = RAW_UNCACHED(p0 + field);
    b1->data = RAW_UNCACHED(p1 + field);
    b2->data = RAW_UNCACHED(p2 + field);
}

/* Pause bitstream input while sending one default 8 by 8 matrix. */
static void _setDefaultQM(u_int cmd, u_char *matrix)
{
    sceMpegCbData cb;
    cb.type = sceMpegCbStopDMA;
    _dispatchMpegCallback(_theSceMpeg, &cb);
    _waitIpuIdle();
    IPU_CMD = IPU_BCLR;
    _waitIpuIdle();
    D4_MADR = PHYS(matrix);
    D4_QWC = 4;
    startDMA(&D4_CHCR, DMA_TO_DEVICE);
    _sendIpuCommand(cmd);
    _waitIpuIdle();
    cb.type = sceMpegCbRestartDMA;
    _dispatchMpegCallback(_theSceMpeg, &cb);
}

/* Extend dimensions and rate fields and check the MPEG-2 profile. */
void _sequenceExtension(void)
{
    u_int bits;
    int rate, horiz, vert, vbv;
    _isMpeg2 = 1;
    _ipuSetMPEG1(0);
    bits = _nextBit(28);
    rate = (bits >> 1) & 4095;
    vert = (bits >> 13) & 3;
    horiz = (bits >> 15) & 3;
    _chroma_format = (bits >> 17) & 3;
    if (_chroma_format != CHROMA_420)
        _Error("_chroma_format needs to be 1: 420");
    _progressive_sequence = (bits >> 19) & 1;
    _profile_and_level_indication = bits >> 20;
    bits = _nextBit(16);
    _frame_rate_extension_d = bits & 31;
    _frame_rate_extension_n = (bits >> 5) & 3;
    _low_delay = (bits >> 7) & 1;
    vbv = bits >> 8;
    if (_profile_and_level_indication != PROFILE_MAIN_MAIN &&
        _profile_and_level_indication != PROFILE_SIMPLE_MAIN)
        _Error("Unsupported profile/level");
    _horizontal_size = (horiz << 12) | (_horizontal_size & 4095);
    _vertical_size = (vert << 12) | (_vertical_size & 4095);
    _bit_rate_value += rate << 18;
    _vbv_buffer_size_value += vbv << 10;
}

/* Read optional colorimetry and the intended display dimensions. */
void _sequenceDisplayExtension(void)
{
    _video_format = _nextBit(3);
    _color_description = _nextBit(1);
    if (_color_description) {
        _color_primaries = _nextBit(8);
        _transfer_characteristics = _nextBit(8);
        _matrix_coefficients = _nextBit(8);
    }
    _display_horizontal_size = _nextBit(14);
    _nextBit(1);
    _display_vertical_size = _nextBit(14);
}

/* Report the unsupported scalable sequence syntax. */
void _sequenceScalableExtension(void)
{
    _Error("_sequenceScalableExtension() is not implemented");
}

/* Report an unrecognized extension identifier. */
void _unknown_extension(void)
{
    _Error("Unknown Extension");
}

/* Reject spatial scalability. */
void _pictureSpatialScalableExtension(void)
{
    _Error("_pictureSpatialScalableExtension is not supported");
}

/* Reject temporal scalability. */
void _pictureTemporalScalableExtension(void)
{
    _Error("_pictureTemporalScalableExtension is not supported");
}
