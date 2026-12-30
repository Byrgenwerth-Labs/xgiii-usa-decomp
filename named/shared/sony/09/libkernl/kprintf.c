#include "ee.h"

#define FRACTION_BITS 52
#define EXP_BIAS 1023
#define OVERFLOW_RESULT 9999
#define PRINT_BUFSIZE 32

/* Poll the serial transmitter and send one byte. */
static int kputchar(int ch)
{
    int busy;
    do {
        busy = SIO_ISR & SIO_TX_FULL;
    } while (busy);
    SIO_TXFIFO = ch;
    return ch;
}

/* Extract the magnitude from the bits of a double, retaining two rounding bits. */
int ftoi(u_long mantissa)
{
    long exponent = (mantissa << 1) >> 53;
    exponent -= EXP_BIAS + FRACTION_BITS;

    if (exponent < -53)
        return 0;
    if (exponent > 12)
        return OVERFLOW_RESULT;
    mantissa = (mantissa << 12) >> 12;
    mantissa |= 1UL << FRACTION_BITS;
    if (exponent < 0) {
        exponent = -exponent;
        mantissa >>= exponent - 2;
        if ((mantissa & 3) == 3)
            mantissa = (mantissa >> 2) + 1;
        else
            mantissa >>= 2;
    } else {
        mantissa <<= exponent;
    }
    return mantissa;
}

/* Normalize an integer and return the numeric conversion of the packed value. */
double itof(long value)
{
    long exponent = 0;
    u_long sign = 0;
    long magnitude;
    if (!value)
        return 0;
    magnitude = value;
    if (value < 0) {
        magnitude = -value;
        sign = 1UL << 63;
    }
    while (magnitude != 1) {
        exponent++;
        magnitude >>= 1;
    }
    magnitude = exponent + EXP_BIAS;
    if (exponent < 53) {
        value <<= 64 - exponent;
        value >>= 12;
    }
    return sign | (magnitude << FRACTION_BITS) | value;
}

extern void (*_putchar)(int);
extern void printfloat(double);

/* Arguments in the kernel format area occupy eight-byte slots. */
#define GET_ARG(type) (*(type *)((args += sizeof(long)) - sizeof(long)))
#define GET_NUMBER(type, short_type, long_type) \
    (length == 'l' ? GET_ARG(long_type) : \
     length == 'h' ? GET_ARG(short_type) : GET_ARG(type))

/* Process the kernel's small format language. */
void _printf(const char *format, char *args)
{
    char number[PRINT_BUFSIZE];
    char *p;
    u_long magnitude;
    long signedValue;
    while (*format) {
        char *pad = 0;
        int length = 0;
        if (*format == '%') {
            for (;;) {
                switch (*++format) {
                case '0': {
                    int width = format[1] - '0';
                    if ((u_char)width < 10) {
                        if ((u_int)(format[2] - '0') < 10) {
                            width = width * 10 + (format[2] - '0');
                            format += 2;
                            if (width >= PRINT_BUFSIZE) width = PRINT_BUFSIZE - 1;
                        } else {
                            ++format;
                        }
                        pad = &number[PRINT_BUFSIZE - 1 - width];
                        while (width > 0) {
                            number[PRINT_BUFSIZE - 1 - width--] = '0';
                        }
                    }
                    continue;
                }
                case 'l':
                    length = 'l';
                    continue;
                case 'h':
                    length = 'h';
                    continue;
                case 'o': {
                    magnitude = GET_NUMBER(u_int, u_short, u_long);
                    p = &number[PRINT_BUFSIZE - 1];
                    *p = 0;
                    if (!magnitude) {
                        *--p = '0';
                    } else {
                        while (magnitude) {
                            *--p = '0' + (magnitude & 7);
                            magnitude >>= 3;
                        }
                    }
                    if (pad && pad < p) p = pad;
                    while (*p) _putchar(*p++);
                    break;
                }
                case 'x': {
                    magnitude = GET_NUMBER(u_int, u_short, u_long);
                    p = &number[PRINT_BUFSIZE - 1];
                    *p = 0;
                    if (!magnitude) {
                        *--p = '0';
                    } else {
                        while (magnitude) {
                            u_long digit = magnitude & 15;
                            if (digit < 10)
                                digit += '0';
                            else
                                digit += 'a' - 10;
                            *--p = digit;
                            magnitude >>= 4;
                        }
                    }
                    if (pad && pad < p) p = pad;
                    while (*p) _putchar(*p++);
                    break;
                }
                case 'd': {
                    signedValue = GET_NUMBER(int, short, long);
                    p = &number[PRINT_BUFSIZE - 1];
                    *p = 0;
                    if (!signedValue) {
                        *--p = '0';
                    } else {
                        if (signedValue < 0) {
                            signedValue = -signedValue;
                            _putchar('-');
                        }
                        while (signedValue) {
                            *--p = '0' + signedValue % 10;
                            signedValue /= 10;
                        }
                    }
                    if (pad && pad < p) p = pad;
                    while (*p) _putchar(*p++);
                    break;
                }
                case 'u': {
                    magnitude = GET_NUMBER(u_int, u_short, u_long);
                    p = &number[PRINT_BUFSIZE - 1];
                    *p = 0;
                    if (!magnitude) {
                        *--p = '0';
                    } else {
                        while (magnitude) {
                            *--p = '0' + magnitude % 10;
                            magnitude /= 10;
                        }
                    }
                    if (pad && pad < p) p = pad;
                    while (*p) _putchar(*p++);
                    break;
                }
                case 'e':
                case 'f': {
                    float value = GET_ARG(float);
                    if (value == 0.0f) {
                        _putchar('0');
                    } else {
                        printfloat(value);
                    }
                    break;
                }
                case 's': {
                    char *str = GET_ARG(char *);
                    if (!*str) {
                        _putchar('(');
                        _putchar('n');
                        _putchar('u');
                        _putchar('l');
                        _putchar('l');
                        _putchar(')');
                    } else {
                        p = str;
                        while (*p) _putchar(*p++);
                    }
                    break;
                }
                case 'c': {
                    signedValue = GET_ARG(char);
                    _putchar(signedValue);
                    break;
                }
                default:
                    break;
                }
                break;
            }
        } else {
            _putchar(*format);
        }
        ++format;
    }
}
