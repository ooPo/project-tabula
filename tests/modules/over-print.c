// For scripts/module-test --over: a test module's printf, when it runs over Tabula's
// pieces inside Sony's BIOS. The emulator reads Sony's console at fixed places in Sony's
// own modules, and those move when a piece of another size is in the list, so the lines
// go to the emulator's own console port instead (--iop-console-port). It knows the
// formats the tests use: d, u, x, X, c and s, with a width, a '-' and a '0'.

#include <stdarg.h>

static void put(char c) {
    *(volatile unsigned char*)0xBF802023 = (unsigned char)c;
}

int over_printf(const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    for (; *format; ++format) {
        if (*format != '%') {
            put(*format);
            continue;
        }
        int left = 0, zero = 0, width = 0;
        for (++format; *format == '-' || *format == '0'; ++format) {
            left |= *format == '-';
            zero |= *format == '0';
        }
        for (; *format >= '0' && *format <= '9'; ++format) {
            width = width * 10 + (*format - '0');
        }
        char text[12];
        const char* shown = text + sizeof text - 1;
        int length = 0;
        if (*format == 's') {
            shown = va_arg(arguments, const char*);
            while (shown[length]) {
                ++length;
            }
        } else if (*format == 'c') {
            text[0] = (char)va_arg(arguments, int);
            shown = text;
            length = 1;
        } else if (*format == '%') {
            put('%');
            continue;
        } else {
            unsigned number = va_arg(arguments, unsigned);
            const unsigned base = *format == 'x' || *format == 'X' ? 16 : 10;
            const char* digits = *format == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            const int negative = *format == 'd' && (int)number < 0;
            if (negative) {
                number = -number;
            }
            char* at = text + sizeof text;
            do {
                *--at = digits[number % base];
                number /= base;
            } while (number);
            length = (int)(text + sizeof text - at);
            if (negative && zero) { // The sign before the zeroes
                put('-');
                --width;
            } else if (negative) {
                *--at = '-';
                ++length;
            }
            shown = at;
        }
        for (int i = length; !left && i < width; ++i) {
            put(zero ? '0' : ' ');
        }
        for (int i = 0; i < length; ++i) {
            put(shown[i]);
        }
        for (int i = length; left && i < width; ++i) {
            put(' ');
        }
    }
    va_end(arguments);
    return 0;
}
