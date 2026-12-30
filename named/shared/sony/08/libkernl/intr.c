#include "kpriv.h"

#define EIE 0x10000

/* Read the interrupt enable bit in COP0 Status before masking. */
static __inline__ int maskInterrupts(void)
{
    u_int status;
    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    status &= EIE;
    if (status)
        DI();
    return status;
}

/* Mask an INTC source. The kernel write needs an EE sync. */
int DisableIntc(int cause)
{
    int enabled = maskInterrupts();
    int result = _DisableIntc(cause);
    __asm__("sync.l");
    if (enabled)
        EI();
    return result;
}

/* Unmask an INTC source. The kernel write needs an EE sync. */
int EnableIntc(int cause)
{
    int enabled = maskInterrupts();
    int result = _EnableIntc(cause);
    __asm__("sync.l");
    if (enabled)
        EI();
    return result;
}

/* Mask a DMA channel interrupt. The kernel write needs an EE sync. */
int DisableDmac(int channel)
{
    int enabled = maskInterrupts();
    int result = _DisableDmac(channel);
    __asm__("sync.l");
    if (enabled)
        EI();
    return result;
}

/* Unmask a DMA channel interrupt. The kernel write needs an EE sync. */
int EnableDmac(int channel)
{
    int enabled = maskInterrupts();
    int result = _EnableDmac(channel);
    __asm__("sync.l");
    if (enabled)
        EI();
    return result;
}

/* Schedule an alarm. The kernel write needs an EE sync. */
int SetAlarm(u_short ticks, AlarmHandler handler, void *arg)
{
    int enabled = maskInterrupts();
    int result = _SetAlarm(ticks, handler, arg);
    __asm__("sync.l");
    if (enabled)
        EI();
    return result;
}

/* Cancel a pending alarm. The kernel write needs an EE sync. */
int ReleaseAlarm(int id)
{
    int enabled = maskInterrupts();
    int result = _ReleaseAlarm(id);
    __asm__("sync.l");
    if (enabled)
        EI();
    return result;
}

/* Schedule an alarm from an interrupt. The kernel write needs an EE sync. */
int iSetAlarm(u_short ticks, AlarmHandler handler, void *arg)
{
    int result = _iSetAlarm(ticks, handler, arg);
    __asm__("sync.l");
    return result;
}

/* Cancel an alarm from an interrupt. The kernel write needs an EE sync. */
int iReleaseAlarm(int id)
{
    int result = _iReleaseAlarm(id);
    __asm__("sync.l");
    return result;
}
