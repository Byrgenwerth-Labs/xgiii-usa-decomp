// MUSIC.c -- streamed music and speech: commands for the driver on the I/O processor. Each has a number and one value

#include "common.h"

static u32 sbuf[16];
static sceSifClientData cd;

/*
================
MusicInit

Looks for the music driver on the I/O processor and starts it. Returns 0, or -1 when it can't be reached
================
*/
s32 MusicInit(void)
{
    sceSifInitRpc(0);

    if (MusicRPCinit() < 0) {
        return -1;
    }

    MusicRPC(0x8000, 0x4000);
    MusicRPC(0x8180, 0);

    return 0;
}

/*
================
MusicStart

Starts music playback on the given channel via the IOP driver
================
*/
void MusicStart(s32 channel)
{
    MusicRPC(0x50, channel);
}

/*
================
MusicStop

Stops music playback via the IOP driver, passing mixKill to control stopping the mix track
================
*/
void MusicStop(s32 mixKill)
{
    MusicRPC(0x8070, mixKill);
}

/*
================
MusicTerm

Terminates the IOP music driver
================
*/
void MusicTerm(void)
{
    MusicRPC(0x8040, 0);
}

/*
================
MusicPlay

Waits until the disc is ready and plays a track on a channel. file isn't a name here but the number of the track's first sector. loop isn't used
================
*/
void MusicPlay(char *file, s32 channel, s32 loop)
{
    sceCdDiskReady(0);
    MusicRPC(0x81E0, 0);
    MusicRPC(0x8100, (s32) file);
    MusicRPC(0x50, channel);
}

/*
================
MusicPlayLoading

The same for the track that plays while a level is loaded
================
*/
void MusicPlayLoading(char *file)
{
    sceCdDiskReady(0);
    MusicRPC(0x81E0, 1);
    MusicRPC(0x8100, (s32) file);
    MusicRPC(0x81F0, 0);
}

/*
================
MusicSwitch

Goes on at another place of the disc: the size in bytes, the sector behind the end, and the first sector, with ratio, if there is one, in the bits
from 20 on
================
*/
void MusicSwitch(s32 pos, s32 ratio, s32 size)
{
    if (ratio) {
        MusicRPC(0xC0, size);
        MusicRPC(0xD0, pos + (size / 2048));
        MusicRPC(0x90, (ratio << 20) + pos);
    } else {
        MusicRPC(0xC0, size);
        MusicRPC(0xD0, pos + (size / 2048));
        MusicRPC(0x90, pos);
    }
}

/*
================
MusicSwitchFront

The same as MusicSwitch with another command for the first sector. ratio isn't used
================
*/
void MusicSwitchFront(s32 pos, s32 ratio, s32 size)
{
    MusicRPC(0xC0, size);
    MusicRPC(0xD0, pos + (size / 2048));
    MusicRPC(0x7FF0, pos);
}

/*
================
MusicInitStream

Prepares the driver for a stream, in this mode
================
*/
void MusicInitStream(s32 mode)
{
    MusicRPC(0x80E0, mode);
}

/*
================
MusicSwitchSpecial

Sends channel with the command for which MusicSwitch gives a sector
================
*/
void MusicSwitchSpecial(s32 channel)
{
    MusicRPC(0x90, channel);
}

/*
================
MusicSwitchChannel

Switches the active music channel on the IOP driver
================
*/
void MusicSwitchChannel(s32 channel)
{
    MusicRPC(0x8060, channel);
}

/*
================
MusicPause

Pauses or resumes music playback on the IOP driver according to flags
================
*/
void MusicPause(s32 flags)
{
    MusicRPC(0xA0, flags);
}

/*
================
MusicMix

Sets the volumes of the track and of the one that is mixed with it, both in one value
================
*/
void MusicMix(s16 original, s16 mix)
{
    s32 val;

    val = original << 16;
    MusicRPC(0x8110, val + mix);
}

/*
================
MusicMixTrack

Selects the mix track on the IOP driver
================
*/
void MusicMixTrack(s32 track)
{
    MusicRPC(0x8140, track);
}

/*
================
MusicMixADSR

Sets the ramp-up and ramp-down rates for track mixing on the IOP driver
================
*/
void MusicMixADSR(s32 rampUp, s32 rampDown)
{
    MusicRPC(0x81C0, rampUp);
    MusicRPC(0x81D0, rampDown);
}

/*
================
MusicControlCd

Tells the driver that the game reads from the disc (val is 1), or that it has finished (0)
================
*/
void MusicControlCd(s32 val)
{
    if (val) {
        MusicRPC(0x8120, 0);
    } else {
        MusicRPC(0x8130, 0);
    }
}

/*
================
MusicSpeechLoad

Loads a speech clip on the IOP music driver by sending its size and starting sector
================
*/
void MusicSpeechLoad(s32 startSector, s32 size)
{
    MusicRPC(0x8160, size);
    MusicRPC(0x8170, startSector);
}

/*
================
MusicSpeechStart

Sends the size of a piece of speech in bytes and the sector behind its end
================
*/
void MusicSpeechStart(s32 pos, s32 size)
{
    MusicRPC(0xC0, size);
    MusicRPC(0xD0, pos + (size / 2048));
}

/*
================
MusicSpeechSwitch

Switches the IOP music driver to pos and selects the given speech track
================
*/
void MusicSpeechSwitch(s32 pos, s32 speech)
{
    MusicRPC(0x90, pos);
    MusicRPC(0x8150, speech);
}

/*
================
MusicSpeechSetMasterVol

Sets the master speech volume on the IOP music driver
================
*/
void MusicSpeechSetMasterVol(s32 vol)
{
    MusicRPC(0x81A0, vol);
}

/*
================
MusicSpeechStop

Stops speech playback on the IOP music driver
================
*/
void MusicSpeechStop(void)
{
    MusicRPC(0x81B0, 0);
}

/*
================
MusicPoll

Polls the IOP music driver for status updates
================
*/
void MusicPoll(void)
{
    MusicRPC(0x8190, 0);
}

/*
================
MusicRPCinit

Looks for the music driver on the I/O processor until it answers. Returns 0, or -1 when sceSifBindRpc fails
================
*/
s32 MusicRPCinit(void)
{
    sceSifInitRpc(0);

    while (1) {
        if (sceSifBindRpc(&cd, 0x12345, 0) < 0) {
            return -1;
        }
        if (cd.serve != NULL) {
            break;
        }
    }

    return 0;
}

/*
================
MusicRPC

Sends a command and its value to the driver, waits and returns the first word of the answer. For the commands 0x8020 to 0x802F data is the address
of 64 bytes that are sent; for all others it is the value itself
================
*/
s32 MusicRPC(s32 command, s32 data)
{
    if ((command & 0xFFF0) == 0x8020) {
        sceSifCallRpc(&cd, command, 0, (void *) data, 64, sbuf, 64, NULL, NULL);
    } else {
        sbuf[0] = data;
        sceSifCallRpc(&cd, command, 0, sbuf, 16, sbuf, 64, NULL, NULL);
    }

    return sbuf[0];
}
