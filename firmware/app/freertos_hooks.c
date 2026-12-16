/* FreeRTOS hooks. Fatal paths turn the heater off first, then report and halt. */
#include "FreeRTOS.h"
#include "task.h"

#include "app.h"
#include "mini_printf.h"
#include "uart.h"

static void halt(const char *msg)
{
    taskDISABLE_INTERRUPTS();
    heater_emergency_off();
    uart_write_polled("\r\n*** FATAL: ");
    uart_write_polled(msg);
    uart_write_polled(" ***\r\n");
    for (;;) { }
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    char msg[48];
    mini_snprintf(msg, sizeof msg, "stack overflow in task '%s'", name);
    halt(msg);
}

void vApplicationMallocFailedHook(void)
{
    halt("FreeRTOS heap exhausted (raise configTOTAL_HEAP_SIZE)");
}

/* Sleep until the next interrupt (at most one 1 ms tick) when nothing is ready. */
void vApplicationIdleHook(void)
{
    __asm volatile ("wfi");
}

void vAssertCalled(const char *file, int line)
{
    char msg[96];
    mini_snprintf(msg, sizeof msg, "assert failed %s:%d", file, line);
    halt(msg);
}
