/*
 * board.h - STM32F103C8T6 最小系统板寄存器定义与引脚映射
 *
 * 本工程不使用 HAL / 标准外设库，直接操作寄存器，便于逐行对照手册。
 *
 * 引脚分配（与接线图一致）：
 *   PA0   TIM2_CH1  -> SG90 橙线（50Hz PWM，1 count = 1us）
 *   PA9   USART1_TX -> USB-TTL 模块 RX
 *   PA10  USART1_RX -> USB-TTL 模块 TX
 *   PB8   OLED SCL  (软件 I2C，开漏)
 *   PB9   OLED SDA  (软件 I2C，开漏)
 *   PA13  SWDIO / PA14 SWCLK（下载口，本工程不配置）
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

/* ------------------------------------------------------------------ */
/* 外设寄存器结构                                                       */
/* ------------------------------------------------------------------ */
typedef struct {
    volatile uint32_t CR;        /* 0x00 时钟控制寄存器    */
    volatile uint32_t CFGR;      /* 0x04 时钟配置寄存器    */
    volatile uint32_t CIR;       /* 0x08 时钟中断寄存器    */
    volatile uint32_t APB2RSTR;  /* 0x0C */
    volatile uint32_t APB1RSTR;  /* 0x10 */
    volatile uint32_t AHBENR;    /* 0x14 AHB 外设时钟使能  */
    volatile uint32_t APB2ENR;   /* 0x18 APB2 外设时钟使能 */
    volatile uint32_t APB1ENR;   /* 0x1C APB1 外设时钟使能 */
    volatile uint32_t BDCR;      /* 0x20 */
    volatile uint32_t CSR;       /* 0x24 */
} RCC_TypeDef;

typedef struct {
    volatile uint32_t ACR;       /* 0x00 访问控制寄存器 */
    volatile uint32_t KEYR;
    volatile uint32_t OPTKEYR;
    volatile uint32_t SR;
    volatile uint32_t CR;
    volatile uint32_t AR;
    volatile uint32_t RESERVED;
    volatile uint32_t OBR;
    volatile uint32_t WRPR;
} FLASH_TypeDef;

typedef struct {
    volatile uint32_t CRL;   /* 0x00 端口配置低寄存器  */
    volatile uint32_t CRH;   /* 0x04 端口配置高寄存器  */
    volatile uint32_t IDR;   /* 0x08 输入数据寄存器    */
    volatile uint32_t ODR;   /* 0x0C 输出数据寄存器    */
    volatile uint32_t BSRR;  /* 0x10 位设置/清除寄存器 */
    volatile uint32_t BRR;   /* 0x14 位清除寄存器      */
    volatile uint32_t LCKR;  /* 0x18 配置锁定寄存器    */
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMCR;
    volatile uint32_t DIER;
    volatile uint32_t SR;
    volatile uint32_t EGR;
    volatile uint32_t CCMR1;
    volatile uint32_t CCMR2;
    volatile uint32_t CCER;
    volatile uint32_t CNT;
    volatile uint32_t PSC;
    volatile uint32_t ARR;
    volatile uint32_t RCR;
    volatile uint32_t CCR1;
    volatile uint32_t CCR2;
    volatile uint32_t CCR3;
    volatile uint32_t CCR4;
    volatile uint32_t BDTR;
    volatile uint32_t DCR;
    volatile uint32_t DMAR;
} TIM_TypeDef;

typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} USART_TypeDef;

/* ------------------------------------------------------------------ */
/* 外设基地址（RM0008 表 3）                                           */
/* ------------------------------------------------------------------ */
#define PERIPH_BASE       0x40000000UL
#define APB1PERIPH_BASE   (PERIPH_BASE)
#define APB2PERIPH_BASE   (PERIPH_BASE + 0x00010000UL)
#define AHBPERIPH_BASE    (PERIPH_BASE + 0x00020000UL)

#define TIM2_BASE         (APB1PERIPH_BASE + 0x00000000UL)
#define USART1_BASE       (APB2PERIPH_BASE + 0x00003800UL)
#define AFIO_BASE         (APB2PERIPH_BASE + 0x00000000UL)
#define GPIOA_BASE        (APB2PERIPH_BASE + 0x00000800UL)
#define GPIOB_BASE        (APB2PERIPH_BASE + 0x00000C00UL)
#define GPIOC_BASE        (APB2PERIPH_BASE + 0x00001000UL)
#define RCC_BASE          (AHBPERIPH_BASE + 0x00001000UL)
#define FLASH_R_BASE      (AHBPERIPH_BASE + 0x00002000UL)

#define TIM2              ((TIM_TypeDef *)TIM2_BASE)
#define USART1            ((USART_TypeDef *)USART1_BASE)
#define GPIOA             ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB             ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC             ((GPIO_TypeDef *)GPIOC_BASE)
#define RCC               ((RCC_TypeDef *)RCC_BASE)
#define FLASH             ((FLASH_TypeDef *)FLASH_R_BASE)

/* ------------------------------------------------------------------ */
/* RCC 位定义                                                          */
/* ------------------------------------------------------------------ */
#define RCC_CR_HSEON        (1UL << 16)
#define RCC_CR_HSERDY       (1UL << 17)
#define RCC_CR_PLLON        (1UL << 24)
#define RCC_CR_PLLRDY       (1UL << 25)
#define RCC_APB2ENR_AFIOEN  (1UL << 0)
#define RCC_APB2ENR_IOPAEN  (1UL << 2)
#define RCC_APB2ENR_IOPBEN  (1UL << 3)
#define RCC_APB2ENR_USART1EN (1UL << 14)
#define RCC_APB1ENR_TIM2EN  (1UL << 0)

/* ------------------------------------------------------------------ */
/* 内核寄存器（Cortex-M3）                                             */
/* ------------------------------------------------------------------ */
#define SYST_CSR          (*(volatile uint32_t *)0xE000E010UL)
#define SYST_RVR          (*(volatile uint32_t *)0xE000E014UL)
#define SYST_CVR          (*(volatile uint32_t *)0xE000E018UL)

#define SYST_CSR_ENABLE      (1UL << 0)
#define SYST_CSR_TICKINT     (1UL << 1)
#define SYST_CSR_CLKSOURCE   (1UL << 2)

/* ------------------------------------------------------------------ */
/* 硬件参数                                                            */
/* ------------------------------------------------------------------ */
#define HSE_VALUE            8000000UL        /* 板载 8MHz 晶振        */
#define SYSCLK_HZ            72000000UL       /* PLL x9                */
#define SERVO_TIM_US_PER_TICK 1UL             /* PSC=71 -> 1us/count   */
#define SERVO_PERIOD_US      20000UL          /* ARR=19999 -> 50Hz     */
#define SERVO_PERIOD_TICKS   (SERVO_PERIOD_US / SERVO_TIM_US_PER_TICK)

/* 0~180 度 -> 550~2450us，与培训验收口径一致 */
#define SERVO_MIN_US         550UL
#define SERVO_MAX_US         2450UL

#endif /* BOARD_H */
