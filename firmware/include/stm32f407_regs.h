/*
 * Register map for the STM32F407 peripherals used by this project.
 * Sources: RM0090 (reference manual), PM0214 (Cortex-M4 programming manual).
 */
#ifndef STM32F407_REGS_H
#define STM32F407_REGS_H

#include <stdint.h>

#define __IO volatile

/* Base addresses (RM0090 section 2.3) */
#define PERIPH_BASE   0x40000000UL
#define APB1_BASE     (PERIPH_BASE + 0x00000000UL)
#define APB2_BASE     (PERIPH_BASE + 0x00010000UL)
#define AHB1_BASE     (PERIPH_BASE + 0x00020000UL)

#define SPI2_BASE     (APB1_BASE + 0x3800UL)
#define USART2_BASE   (APB1_BASE + 0x4400UL)
#define I2C1_BASE     (APB1_BASE + 0x5400UL)
#define SYSCFG_BASE   (APB2_BASE + 0x3800UL)
#define EXTI_BASE     (APB2_BASE + 0x3C00UL)
#define GPIOA_BASE    (AHB1_BASE + 0x0000UL)
#define GPIOB_BASE    (AHB1_BASE + 0x0400UL)
#define GPIOD_BASE    (AHB1_BASE + 0x0C00UL)
#define RCC_BASE      (AHB1_BASE + 0x3800UL)
#define FLASH_R_BASE  (AHB1_BASE + 0x3C00UL)

/* RCC (RM0090 section 7.3) */
typedef struct {
    __IO uint32_t CR;
    __IO uint32_t PLLCFGR;
    __IO uint32_t CFGR;
    __IO uint32_t CIR;
    __IO uint32_t AHB1RSTR;
    __IO uint32_t AHB2RSTR;
    __IO uint32_t AHB3RSTR;
    uint32_t      RESERVED0;
    __IO uint32_t APB1RSTR;
    __IO uint32_t APB2RSTR;
    uint32_t      RESERVED1[2];
    __IO uint32_t AHB1ENR;
    __IO uint32_t AHB2ENR;
    __IO uint32_t AHB3ENR;
    uint32_t      RESERVED2;
    __IO uint32_t APB1ENR;
    __IO uint32_t APB2ENR;
} RCC_TypeDef;

#define RCC                   ((RCC_TypeDef *) RCC_BASE)
#define RCC_CR_HSION          (1UL << 0)
#define RCC_CR_HSIRDY         (1UL << 1)
#define RCC_CFGR_SW_MASK      (3UL << 0)
#define RCC_APB1ENR_SPI2EN    (1UL << 14)
#define RCC_APB1ENR_USART2EN  (1UL << 17)
#define RCC_APB1ENR_I2C1EN    (1UL << 21)
#define RCC_APB2ENR_SYSCFGEN  (1UL << 14)

/* Flash interface (RM0090 section 3.9) */
typedef struct {
    __IO uint32_t ACR;
} FLASH_TypeDef;

#define FLASH_R               ((FLASH_TypeDef *) FLASH_R_BASE)
#define FLASH_ACR_PRFTEN      (1UL << 8)
#define FLASH_ACR_ICEN        (1UL << 9)
#define FLASH_ACR_DCEN        (1UL << 10)

/* GPIO (RM0090 section 8.4) */
typedef struct {
    __IO uint32_t MODER;
    __IO uint32_t OTYPER;
    __IO uint32_t OSPEEDR;
    __IO uint32_t PUPDR;
    __IO uint32_t IDR;
    __IO uint32_t ODR;
    __IO uint32_t BSRR;
    __IO uint32_t LCKR;
    __IO uint32_t AFR[2];
} GPIO_TypeDef;

#define GPIOA                 ((GPIO_TypeDef *) GPIOA_BASE)
#define GPIOB                 ((GPIO_TypeDef *) GPIOB_BASE)
#define GPIOD                 ((GPIO_TypeDef *) GPIOD_BASE)

/* USART (RM0090 section 30.6) */
typedef struct {
    __IO uint32_t SR;
    __IO uint32_t DR;
    __IO uint32_t BRR;
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t CR3;
    __IO uint32_t GTPR;
} USART_TypeDef;

#define USART2                ((USART_TypeDef *) USART2_BASE)
#define USART_SR_ORE          (1UL << 3)
#define USART_SR_RXNE         (1UL << 5)
#define USART_SR_TC           (1UL << 6)
#define USART_SR_TXE          (1UL << 7)
#define USART_CR1_RE          (1UL << 2)
#define USART_CR1_TE          (1UL << 3)
#define USART_CR1_RXNEIE      (1UL << 5)
#define USART_CR1_TXEIE       (1UL << 7)
#define USART_CR1_UE          (1UL << 13)

/* I2C (RM0090 section 27.6) */
typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t OAR1;
    __IO uint32_t OAR2;
    __IO uint32_t DR;
    __IO uint32_t SR1;
    __IO uint32_t SR2;
    __IO uint32_t CCR;
    __IO uint32_t TRISE;
    __IO uint32_t FLTR;
} I2C_TypeDef;

#define I2C1                  ((I2C_TypeDef *) I2C1_BASE)
#define I2C_CR1_PE            (1UL << 0)
#define I2C_CR1_START         (1UL << 8)
#define I2C_CR1_STOP          (1UL << 9)
#define I2C_CR1_ACK           (1UL << 10)
#define I2C_CR1_POS           (1UL << 11)
#define I2C_CR1_SWRST         (1UL << 15)
#define I2C_SR1_SB            (1UL << 0)
#define I2C_SR1_ADDR          (1UL << 1)
#define I2C_SR1_BTF           (1UL << 2)
#define I2C_SR1_RXNE          (1UL << 6)
#define I2C_SR1_TXE           (1UL << 7)
#define I2C_SR1_BERR          (1UL << 8)
#define I2C_SR1_ARLO          (1UL << 9)
#define I2C_SR1_AF            (1UL << 10)

/* SPI (RM0090 section 28.5) */
typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t SR;
    __IO uint32_t DR;
} SPI_TypeDef;

#define SPI2                  ((SPI_TypeDef *) SPI2_BASE)
#define SPI_CR1_MSTR          (1UL << 2)
#define SPI_CR1_BR_POS        3U
#define SPI_CR1_SPE           (1UL << 6)
#define SPI_CR1_SSI           (1UL << 8)
#define SPI_CR1_SSM           (1UL << 9)
#define SPI_SR_RXNE           (1UL << 0)
#define SPI_SR_TXE            (1UL << 1)
#define SPI_SR_BSY            (1UL << 7)

/* SYSCFG and EXTI (RM0090 sections 9.2 and 12.3) */
typedef struct {
    __IO uint32_t MEMRMP;
    __IO uint32_t PMC;
    __IO uint32_t EXTICR[4];
} SYSCFG_TypeDef;

typedef struct {
    __IO uint32_t IMR;
    __IO uint32_t EMR;
    __IO uint32_t RTSR;
    __IO uint32_t FTSR;
    __IO uint32_t SWIER;
    __IO uint32_t PR;
} EXTI_TypeDef;

#define SYSCFG                ((SYSCFG_TypeDef *) SYSCFG_BASE)
#define EXTI                  ((EXTI_TypeDef *) EXTI_BASE)

/* Cortex-M4 core (PM0214 chapter 4) */
#define NVIC_ISER             ((__IO uint32_t *) 0xE000E100UL)
#define NVIC_IPR              ((__IO uint8_t  *) 0xE000E400UL)
#define SCB_VTOR              (*(__IO uint32_t *) 0xE000ED08UL)
#define SCB_CPACR             (*(__IO uint32_t *) 0xE000ED88UL)
#define SCB_CFSR              (*(__IO uint32_t *) 0xE000ED28UL)
#define SCB_HFSR              (*(__IO uint32_t *) 0xE000ED2CUL)

typedef enum {
    EXTI0_IRQn  = 6,
    USART2_IRQn = 38,
} IRQn_Type;

#define NVIC_PRIO_BITS        4U

static inline void nvic_set_priority(IRQn_Type irq, uint8_t prio)
{
    NVIC_IPR[irq] = (uint8_t)(prio << (8U - NVIC_PRIO_BITS));
}

static inline void nvic_enable_irq(IRQn_Type irq)
{
    NVIC_ISER[(uint32_t)irq >> 5] = 1UL << ((uint32_t)irq & 31U);
}

/* Clock configuration set by system_init() */
#define SYSTEM_CORE_CLOCK_HZ  16000000UL
#define APB1_CLOCK_HZ         16000000UL

#endif /* STM32F407_REGS_H */
