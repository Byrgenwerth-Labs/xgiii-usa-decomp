// texture.h -- textures

#ifndef TEXTURE_H
#define TEXTURE_H

/*
================
TexLog2

The power of two that a size of a texture is, as the GS wants it. 0 for any other size
================
*/
static inline u32 TexLog2(u32 number) // our name
{
    switch (number) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 4:
        return 2;
    case 8:
        return 3;
    case 16:
        return 4;
    case 32:
        return 5;
    case 64:
        return 6;
    case 128:
        return 7;
    case 256:
        return 8;
    case 512:
        return 9;
    case 1024:
        return 10;
    }

    return 0;
}

#endif
