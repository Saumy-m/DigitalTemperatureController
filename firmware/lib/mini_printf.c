#include "mini_printf.h"
#include <stdbool.h>

typedef struct {
    char  *buf;
    size_t size;
    size_t pos;     /* characters that would have been written */
} out_t;

static void put(out_t *o, char c)
{
    if (o->pos + 1 < o->size) {
        o->buf[o->pos] = c;
    }
    o->pos++;
}

static void put_padded(out_t *o, const char *s, size_t len, int width, bool left, char pad)
{
    int fill = width - (int)len;
    if (!left) {
        while (fill-- > 0) put(o, pad);
    }
    while (len--) put(o, *s++);
    if (left) {
        while (fill-- > 0) put(o, ' ');
    }
}

static void put_number(out_t *o, unsigned long v, bool neg, unsigned base, bool upper,
                       int width, bool left, char pad)
{
    char tmp[24];
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    size_t n = 0;
    do {
        tmp[n++] = digits[v % base];
        v /= base;
    } while (v);

    if (neg) {
        if (pad == '0') {
            put(o, '-');
            width--;
        } else {
            tmp[n++] = '-';
        }
    }
    char out[24];
    for (size_t i = 0; i < n; i++) {
        out[i] = tmp[n - 1 - i];
    }
    put_padded(o, out, n, width, left, pad);
}

int mini_vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
    out_t o = { buf, size, 0 };

    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            put(&o, *fmt);
            continue;
        }
        fmt++;

        bool left = false;
        char pad  = ' ';
        for (;; fmt++) {
            if (*fmt == '-')      left = true;
            else if (*fmt == '0') pad  = '0';
            else break;
        }
        int width = 0;
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt++ - '0');
        }
        bool is_long = false;
        if (*fmt == 'l') {
            is_long = true;
            fmt++;
        }

        switch (*fmt) {
        case 'd':
        case 'i': {
            long v = is_long ? va_arg(ap, long) : va_arg(ap, int);
            unsigned long mag = v < 0 ? 0UL - (unsigned long)v : (unsigned long)v;
            put_number(&o, mag, v < 0, 10, false, width, left, pad);
            break;
        }
        case 'u':
            put_number(&o, is_long ? va_arg(ap, unsigned long) : va_arg(ap, unsigned),
                       false, 10, false, width, left, pad);
            break;
        case 'x':
        case 'X':
            put_number(&o, is_long ? va_arg(ap, unsigned long) : va_arg(ap, unsigned),
                       false, 16, *fmt == 'X', width, left, pad);
            break;
        case 's': {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            size_t len = 0;
            while (s[len]) len++;
            put_padded(&o, s, len, width, left, ' ');
            break;
        }
        case 'c': {
            char c = (char)va_arg(ap, int);
            put_padded(&o, &c, 1, width, left, ' ');
            break;
        }
        case '%':
            put(&o, '%');
            break;
        case '\0':
            fmt--;
            break;
        default:
            put(&o, '%');
            put(&o, *fmt);
            break;
        }
    }

    if (size > 0) {
        buf[o.pos < size ? o.pos : size - 1] = '\0';
    }
    return (int)o.pos;
}

int mini_snprintf(char *buf, size_t size, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = mini_vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return n;
}

const char *fmt_fixed(char *buf, size_t size, int32_t value, unsigned decimals)
{
    uint32_t scale = 1;
    for (unsigned i = 0; i < decimals; i++) scale *= 10U;

    uint32_t mag = value < 0 ? 0U - (uint32_t)value : (uint32_t)value;
    if (decimals == 0) {
        mini_snprintf(buf, size, "%s%lu", value < 0 ? "-" : "", (unsigned long)mag);
    } else {
        char frac_fmt[8] = { '%', '0', (char)('0' + decimals), 'l', 'u', '\0' };
        char frac[12];
        mini_snprintf(frac, sizeof frac, frac_fmt, (unsigned long)(mag % scale));
        mini_snprintf(buf, size, "%s%lu.%s", value < 0 ? "-" : "",
                      (unsigned long)(mag / scale), frac);
    }
    return buf;
}
