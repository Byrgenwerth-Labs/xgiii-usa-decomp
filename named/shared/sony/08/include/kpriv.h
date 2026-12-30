#ifndef KPRIV_H
#define KPRIV_H
#include "kernel.h"

/* Internal type names are ours (guess). */
typedef struct { int operation, value; } ThreadRequest;
int _iWakeupThread(int);
int _iSuspendThread(int);
int kprintf(const char *, ...);
void LoadExecPS2(const char *, int, char **);
int _DisableIntc(int cause);
int _EnableIntc(int cause);
int _DisableDmac(int channel);
int _EnableDmac(int channel);
int _SetAlarm(u_short ticks, AlarmHandler handler, void *arg);
int _ReleaseAlarm(int id);
int _iSetAlarm(u_short ticks, AlarmHandler handler, void *arg);
int _iReleaseAlarm(int id);
#endif
