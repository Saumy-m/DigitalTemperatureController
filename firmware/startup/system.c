/* Clock setup and HardFault handler. */
#include <stdint.h>
#include "stm32f407_regs.h"

/* Run from the 16 MHz HSI: SYSCLK = HCLK = PCLK1 = PCLK2 = 16 MHz,
 * zero flash wait states (RM0090 table 10). */
void system_init(void)
{
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0) { }
    RCC->CFGR &= ~RCC_CFGR_SW_MASK;

    FLASH_R->ACR = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;

    /* DBGMCU_CR.DBG_SLEEP: keep the debugger attached during WFI. */
    *(volatile uint32_t *)0xE0042004UL |= 1UL;

    SCB_VTOR = 0x08000000UL;
}

/* Registers stacked by the CPU on a fault, plus the fault status registers. */
typedef struct {
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
    uint32_t cfsr, hfsr;
} fault_info_t;

volatile fault_info_t g_fault;

void hard_fault_c(uint32_t *stack)
{
    g_fault.r0   = stack[0];
    g_fault.r1   = stack[1];
    g_fault.r2   = stack[2];
    g_fault.r3   = stack[3];
    g_fault.r12  = stack[4];
    g_fault.lr   = stack[5];
    g_fault.pc   = stack[6];
    g_fault.xpsr = stack[7];
    g_fault.cfsr = SCB_CFSR;
    g_fault.hfsr = SCB_HFSR;
    for (;;) { }
}

/* Bit 2 of EXC_RETURN (LR) selects the stack that was active: MSP or PSP. */
__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile (
        "tst   lr, #4        \n"
        "ite   eq            \n"
        "mrseq r0, msp       \n"
        "mrsne r0, psp       \n"
        "b     hard_fault_c  \n"
    );
}
