#include <stdarg.h>
#include "log.h"
#include "mini_printf.h"
#include "uart.h"

#define LOG_LINE_MAX 160

void log_printf(const char *fmt, ...)
{
    char line[LOG_LINE_MAX];
    va_list ap;
    va_start(ap, fmt);
    int n = mini_vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);

    if (n < 0) {
        return;
    }
    size_t len = (size_t)n < sizeof line ? (size_t)n : sizeof line - 1;
    uart_write(line, len);
}
