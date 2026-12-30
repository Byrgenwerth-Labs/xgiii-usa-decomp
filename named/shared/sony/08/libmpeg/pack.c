#include "pack.h"

#define STREAM_ID(code) ((u_long)(code) << 32)
#define PRIVATE1 STREAM_ID(0xbd)
#define PRIVATE2 STREAM_ID(0xbf)
#define STREAM_MAP STREAM_ID(0xbc)
#define PADDING STREAM_ID(0xbe)
#define ECM STREAM_ID(0xf0)
#define EMM STREAM_ID(0xf1)
#define DSMCC STREAM_ID(0xf2)
#define H222E STREAM_ID(0xf8)
#define DIRECTORY STREAM_ID(0xff)
#define DEFAULT_STREAM (PRIVATE1 | (0xffUL << 24))
enum { PACK_START = 0x1ba, PROGRAM_END = 0x1b9, START_PREFIX = 1 };

/* Fill the stream-specific event for either the registered or default handler. */
#define DESCRIBE_PACKET(event, bits, packet) { \
    (event).type = sceMpegCbStr; \
    (event).header = _sysbitPtr((bits), (packet).header); \
    (event).data = _sysbitPtr((bits), (packet).data); \
    (event).len = (packet).size; \
    (event).pts = (packet).pts; \
    (event).dts = (packet).dts; \
}

/* Demultiplex complete PES packets, stopping at the last accepted byte. */
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *pss, int size, u_char *top, int ring_size)
{
    SysBit input, *bits;
    MpegPack header, *pack = &header;
    sceMpegCbDataStr event;
    MpegSystem *sys = mp->sys;
    sceMpegCallback fallback = NULL;
    void *arg = NULL;
    MpegStream *streams = sys->streams;
    int accept = 1, consumed = 0, i;
    _sysbitInit(&input, pss, top, ring_size);
    bits = &input;
    for (i = 0; !fallback && i < sys->nstreams; i++) {
        if (streams[i].id == DEFAULT_STREAM) {
            fallback = streams[i].func;
            arg = streams[i].arg;
        }
    }
    for (;;) {
        if (_sysbitNext(bits, 32) == PACK_START)
            _pack_header(bits, pack);
        while (_sysbitNext(bits, 24) == START_PREFIX &&
               _sysbitNext(bits, 32) != PACK_START &&
               _sysbitNext(bits, 32) != PROGRAM_END &&
               bits->position < size * 8 && accept) {
            _PES_packet(bits, &pack->pes);
            if (bits->position <= size * 8) {
                for (i = 0; i < sys->nstreams; i++) {
                    if (streams[i].id == (pack->pes.id & streams[i].mask)) {
                        DESCRIBE_PACKET(event, bits, pack->pes);
                        accept = streams[i].func(mp, &event, streams[i].arg);
                        break;
                    }
                }
                if (i == sys->nstreams && fallback) {
                    DESCRIBE_PACKET(event, bits, pack->pes);
                    accept = fallback(mp, &event, arg);
                }
                if (accept)
                    consumed = bits->position >> 3;
            }
        }
        if (bits->position > size * 8 || _sysbitNext(bits, 32) != PACK_START)
            break;
    }
    return consumed;
}

/* Install a stream callback, returning any previous handler for this ID. */
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int ch,
                                      sceMpegCallback callback, void *arg)
{
    MpegSystem *sys = mp->sys;
    MpegStream *streams = sys->streams;
    sceMpegCallback old = NULL;
    u_long id = _type2id(type, ch);
    int i;
    for (i = 0; i < sys->nstreams; i++) {
        if (id == streams[i].id) {
            old = streams[i].func;
            break;
        }
    }
    if (i < MAX_STREAMS) {
        streams[i].id = id;
        streams[i].mask = _strmap[type].mask;
        streams[i].func = callback;
        streams[i].arg = arg;
        sys->nstreams++;
    }
    return old;
}

/* Read the three sections of a 33-bit PTS or DTS. */
static __inline__ long timestamp(SysBit *bits)
{
    u_int high, middle, low;
    _sysbitGet(bits, 4);
    high = _sysbitGet(bits, 3);
    _sysbitMarker(bits);
    middle = _sysbitGet(bits, 15);
    _sysbitMarker(bits);
    low = _sysbitGet(bits, 15);
    _sysbitMarker(bits);
    return ((u_long)((high >> 2) & 1) << 32) | ((high << 30) | (middle << 15) | low);
}

/* Parse the optional PES fields and skip to the following packet. */
int _PES_packet(SysBit *bits, PesPacket *pes)
{
    static const u_char ES_DSM_trick_mode_add_copy_CRC[16] = {
        0, 16, 8, 24, 8, 24, 16, 32, 24, 40, 32, 48, 32, 48, 40, 56
    };
    int headerStart;
    u_int ptsDts, escr, flags, extension, headerSize;
    pes->header = bits->position;
    _sysbitGet(bits, 24);
    pes->id = STREAM_ID(_sysbitGet(bits, 8));
    pes->length = _sysbitGet(bits, 16);
    pes->pts = pes->dts = -1;
    if (pes->id != STREAM_MAP && pes->id != PADDING && pes->id != PRIVATE2 &&
        pes->id != ECM && pes->id != EMM && pes->id != DIRECTORY &&
        pes->id != DSMCC && pes->id != H222E) {
        int stuffing, payload;
        _sysbitGet(bits, 2);
        pes->scramble = _sysbitGet(bits, 2);
        _sysbitGet(bits, 4);
        ptsDts = _sysbitGet(bits, 2);
        escr = _sysbitGet(bits, 1);
        flags = _sysbitGet(bits, 4);
        extension = _sysbitGet(bits, 1);
        headerSize = _sysbitGet(bits, 8);
        headerStart = bits->position;
        if (ptsDts & 2)
            pes->pts = timestamp(bits);
        if (ptsDts == 3)
            pes->dts = timestamp(bits);
        if (escr == 1)
            _sysbitGet(bits, 48);
        if (flags)
            _sysbitGet(bits, ES_DSM_trick_mode_add_copy_CRC[flags]);
        if (extension == 1) {
            u_int privateData, packHeader, sequence, pstd, extension2, i, len;
            privateData = _sysbitGet(bits, 1);
            packHeader = _sysbitGet(bits, 1);
            sequence = _sysbitGet(bits, 1);
            pstd = _sysbitGet(bits, 1);
            _sysbitGet(bits, 3);
            extension2 = _sysbitGet(bits, 1);
            if (privateData == 1) {
                _sysbitGet(bits, 48);
                _sysbitGet(bits, 48);
                _sysbitGet(bits, 32);
            }
            if (packHeader == 1) {
                _Error("pack_header_field_flag needs to be '0' in PS\n");
                return 0;
            }
            if (sequence == 1)
                _sysbitGet(bits, 16);
            if (pstd == 1)
                _sysbitGet(bits, 16);
            if (extension2 == 1) {
                _sysbitMarker(bits);
                len = _sysbitGet(bits, 7);
                for (i = 0; i < len; i++)
                    _sysbitGet(bits, 8);
            }
        }
        stuffing = headerSize - (int)((bits->position - headerStart) >> 3);
        if (stuffing)
            _sysbitJump(bits, stuffing);
        payload = pes->length - headerSize - 3;
        pes->size = payload;
        pes->data = bits->position;
        if (pes->id == PRIVATE1) {
            pes->id |= _sysbitGet(bits, 32);
            payload -= 4;
        }
        if (payload)
            _sysbitJump(bits, payload);
    } else if (pes->id == STREAM_MAP || pes->id == PRIVATE2 || pes->id == ECM ||
               pes->id == EMM || pes->id == DIRECTORY || pes->id == DSMCC ||
               pes->id == H222E) {
        u_int bytes = pes->length;
        if (pes->id == PRIVATE2) {
            pes->id |= _sysbitGet(bits, 32);
            bytes -= 4;
        }
        if (bytes)
            _sysbitJump(bits, bytes);
    } else if (pes->id == PADDING && pes->length) {
        _sysbitJump(bits, pes->length);
    }
    return 1;
}
