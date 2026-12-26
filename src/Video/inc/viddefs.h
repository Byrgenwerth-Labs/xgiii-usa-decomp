// viddefs.h
#ifndef VIDDEFS_H
#define VIDDEFS_H

/*
================
DmaAddr

The address as the DMA controller takes it
================
*/
extern inline void *DmaAddr(void *val)
{
    return (void *) ((u_int) val & 0x0FFFFFFF);
}

/*
================
UncAddr

The same memory, past the data cache
================
*/
extern inline void *UncAddr(void *val)
{
    return (void *) (((u_int) val & 0x0FFFFFFF) | 0x20000000);
}

#endif
