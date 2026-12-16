/* Vector table and reset handler for the STM32F407 (RM0090 table 61). */
#include <stdint.h>
#include "stm32f407_regs.h"

extern uint32_t _estack;
extern uint32_t _sidata, _sdata, _edata;
extern uint32_t _sbss, _ebss;

extern int  main(void);
extern void system_init(void);

void Reset_Handler(void);
void Default_Handler(void);

void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void EXTI0_IRQHandler(void)   __attribute__((weak, alias("Default_Handler")));
void USART2_IRQHandler(void)  __attribute__((weak, alias("Default_Handler")));

#define NUM_IRQS 82

typedef void (*vector_t)(void);

/* Fill every IRQ slot with Default_Handler, then override the used ones. */
#pragma GCC diagnostic ignored "-Woverride-init"

__attribute__((section(".isr_vector"), used))
const vector_t vector_table[16 + NUM_IRQS] = {
    [0]  = (vector_t)&_estack,
    [1]  = Reset_Handler,
    [2]  = NMI_Handler,
    [3]  = HardFault_Handler,
    [4]  = MemManage_Handler,
    [5]  = BusFault_Handler,
    [6]  = UsageFault_Handler,
    [11] = SVC_Handler,
    [12] = DebugMon_Handler,
    [14] = PendSV_Handler,
    [15] = SysTick_Handler,

    [16 + 0 ... 16 + NUM_IRQS - 1] = Default_Handler,
    [16 + EXTI0_IRQn]  = EXTI0_IRQHandler,
    [16 + USART2_IRQn] = USART2_IRQHandler,
};

void Reset_Handler(void)
{
    /* Enable the FPU (CP10/CP11) before any floating-point code runs. */
    SCB_CPACR |= (0xFUL << 20);
    __asm volatile ("dsb\n isb");

    uint32_t *src = &_sidata;
    for (uint32_t *dst = &_sdata; dst < &_edata; ) {
        *dst++ = *src++;
    }
    for (uint32_t *dst = &_sbss; dst < &_ebss; ) {
        *dst++ = 0;
    }

    system_init();
    main();

    for (;;) { }
}

void Default_Handler(void)
{
    for (;;) { }
}
