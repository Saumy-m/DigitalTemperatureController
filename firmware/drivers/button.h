/* User button on PA0 (EXTI0). A press sends a task notification. */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

void button_init(TaskHandle_t task_to_notify, uint32_t notify_bits);

#endif /* BUTTON_H */
