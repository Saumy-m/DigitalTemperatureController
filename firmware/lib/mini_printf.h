/*
 * Small re-entrant snprintf (no heap). Supports %d %i %u %x %X %s %c %%,
 * '-' and '0' flags, width and the 'l' modifier. No floating point.
 */
#ifndef MINI_PRINTF_H
#define MINI_PRINTF_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

int mini_vsnprintf(char *buf, size_t size, const char *fmt, va_list ap);
int mini_snprintf(char *buf, size_t size, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));

/* fmt_fixed(b, n, -1234, 2) -> "-12.34" */
const char *fmt_fixed(char *buf, size_t size, int32_t value, unsigned decimals);

#endif /* MINI_PRINTF_H */
