#ifndef LOG_H
#define LOG_H

/* printf-style UART output, safe from any task (not from ISRs). */
void log_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif /* LOG_H */
