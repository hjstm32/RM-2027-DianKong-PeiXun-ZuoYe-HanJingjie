/*
 * startup.c - STM32F103C8T6 启动文件（C 语言版，不依赖汇编）
 *
 * 职责：
 *   1. 在 0x08000000 放置向量表（第一个字是初始栈顶 = RAM 顶端）
 *   2. Reset_Handler 把 .data 从 Flash 搬到 RAM、把 .bss 清零，然后跳 main
 *   3. 未实现的中断统一落到 Default_Handler（死循环），方便接调试器看现场
 */
#include <stdint.h>

extern uint32_t _sidata;   /* .data 在 Flash 中的镜像起始 */
extern uint32_t _sdata;    /* .data 在 RAM 中的起始       */
extern uint32_t _edata;    /* .data 在 RAM 中的结束       */
extern uint32_t _sbss;     /* .bss 起始                    */
extern uint32_t _ebss;     /* .bss 结束                    */
extern uint32_t _estack;   /* 栈顶 = RAM 末尾              */

extern int main(void);
extern void SysTick_Handler(void);

void Reset_Handler(void);
void Default_Handler(void);

/* 默认中断处理：如果是意外进来的中断，停在这里等调试器观察 */
void Default_Handler(void)
{
    while (1) {
    }
}

/* 各中断的弱定义，用户工程里重新定义同名函数即可覆盖 */
__attribute__((weak, alias("Default_Handler"))) void NMI_Handler(void);
__attribute__((weak, alias("Default_Handler"))) void HardFault_Handler(void);
__attribute__((weak, alias("Default_Handler"))) void MemManage_Handler(void);
__attribute__((weak, alias("Default_Handler"))) void BusFault_Handler(void);
__attribute__((weak, alias("Default_Handler"))) void UsageFault_Handler(void);
__attribute__((weak, alias("Default_Handler"))) void SVC_Handler(void);
__attribute__((weak, alias("Default_Handler"))) void DebugMon_Handler(void);
__attribute__((weak, alias("Default_Handler"))) void PendSV_Handler(void);
/* SysTick_Handler 在 main.c 中实现，这里不再弱定义，避免重定义 */

__attribute__((weak, alias("Default_Handler"))) void WWDG_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void PVD_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TAMPER_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void RTC_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void FLASH_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void RCC_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void EXTI0_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void EXTI1_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void EXTI2_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void EXTI3_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void EXTI4_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA1_Channel1_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA1_Channel2_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA1_Channel3_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA1_Channel4_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA1_Channel5_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA1_Channel6_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA1_Channel7_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void ADC1_2_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void USB_HP_CAN1_TX_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void USB_LP_CAN1_RX0_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void CAN1_RX1_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void CAN1_SCE_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void EXTI9_5_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM1_BRK_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM1_UP_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM1_TRG_COM_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM1_CC_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM2_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM3_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM4_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void I2C1_EV_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void I2C1_ER_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void I2C2_EV_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void I2C2_ER_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void SPI1_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void SPI2_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void USART1_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void USART2_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void USART3_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void EXTI15_10_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void RTCAlarm_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void USBWakeUp_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM8_BRK_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM8_UP_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM8_TRG_COM_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM8_CC_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void ADC3_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void FSMC_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void SDIO_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM5_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void SPI3_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void UART4_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void UART5_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM6_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void TIM7_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA2_Channel1_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA2_Channel2_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA2_Channel3_IRQHandler(void);
__attribute__((weak, alias("Default_Handler"))) void DMA2_Channel4_5_IRQHandler(void);

typedef void (*vector_fn)(void);

/* 向量表：必须放在 Flash 最前面（0x08000000） */
__attribute__((section(".isr_vector"), used))
const vector_fn g_pfn_vectors[] = {
    (vector_fn)(uintptr_t)&_estack,     /* 0x00 初始主栈指针 MSP */
    Reset_Handler,                      /* 0x04 复位             */
    NMI_Handler,                        /* 0x08                  */
    HardFault_Handler,                  /* 0x0C                  */
    MemManage_Handler,                  /* 0x10                  */
    BusFault_Handler,                   /* 0x14                  */
    UsageFault_Handler,                 /* 0x18                  */
    0, 0, 0, 0,                         /* 0x1C..0x28 保留       */
    SVC_Handler,                        /* 0x2C                  */
    DebugMon_Handler,                   /* 0x30                  */
    0,                                  /* 0x34 保留             */
    PendSV_Handler,                     /* 0x38                  */
    SysTick_Handler,                    /* 0x3C                  */

    /* ---- 外部中断 0..59（对应数据手册中断向量表） ---- */
    WWDG_IRQHandler,            /* 0  WWDG                */
    PVD_IRQHandler,             /* 1  PVD                 */
    TAMPER_IRQHandler,          /* 2  TAMPER              */
    RTC_IRQHandler,             /* 3  RTC                 */
    FLASH_IRQHandler,           /* 4  FLASH               */
    RCC_IRQHandler,             /* 5  RCC                 */
    EXTI0_IRQHandler,           /* 6                      */
    EXTI1_IRQHandler,           /* 7                      */
    EXTI2_IRQHandler,           /* 8                      */
    EXTI3_IRQHandler,           /* 9                      */
    EXTI4_IRQHandler,           /* 10                     */
    DMA1_Channel1_IRQHandler,   /* 11                     */
    DMA1_Channel2_IRQHandler,   /* 12                     */
    DMA1_Channel3_IRQHandler,   /* 13                     */
    DMA1_Channel4_IRQHandler,   /* 14                     */
    DMA1_Channel5_IRQHandler,   /* 15                     */
    DMA1_Channel6_IRQHandler,   /* 16                     */
    DMA1_Channel7_IRQHandler,   /* 17                     */
    ADC1_2_IRQHandler,          /* 18                     */
    USB_HP_CAN1_TX_IRQHandler,  /* 19                     */
    USB_LP_CAN1_RX0_IRQHandler, /* 20                     */
    CAN1_RX1_IRQHandler,        /* 21                     */
    CAN1_SCE_IRQHandler,        /* 22                     */
    EXTI9_5_IRQHandler,         /* 23                     */
    TIM1_BRK_IRQHandler,        /* 24                     */
    TIM1_UP_IRQHandler,         /* 25                     */
    TIM1_TRG_COM_IRQHandler,    /* 26                     */
    TIM1_CC_IRQHandler,         /* 27                     */
    TIM2_IRQHandler,            /* 28                     */
    TIM3_IRQHandler,            /* 29                     */
    TIM4_IRQHandler,            /* 30                     */
    I2C1_EV_IRQHandler,         /* 31                     */
    I2C1_ER_IRQHandler,         /* 32                     */
    I2C2_EV_IRQHandler,         /* 33                     */
    I2C2_ER_IRQHandler,         /* 34                     */
    SPI1_IRQHandler,            /* 35                     */
    SPI2_IRQHandler,            /* 36                     */
    USART1_IRQHandler,          /* 37                     */
    USART2_IRQHandler,          /* 38                     */
    USART3_IRQHandler,          /* 39                     */
    EXTI15_10_IRQHandler,       /* 40                     */
    RTCAlarm_IRQHandler,        /* 41                     */
    USBWakeUp_IRQHandler,       /* 42                     */
    TIM8_BRK_IRQHandler,        /* 43                     */
    TIM8_UP_IRQHandler,         /* 44                     */
    TIM8_TRG_COM_IRQHandler,    /* 45                     */
    TIM8_CC_IRQHandler,         /* 46                     */
    ADC3_IRQHandler,            /* 47                     */
    FSMC_IRQHandler,            /* 48                     */
    SDIO_IRQHandler,            /* 49                     */
    TIM5_IRQHandler,            /* 50                     */
    SPI3_IRQHandler,            /* 51                     */
    UART4_IRQHandler,           /* 52                     */
    UART5_IRQHandler,           /* 53                     */
    TIM6_IRQHandler,            /* 54                     */
    TIM7_IRQHandler,            /* 55                     */
    DMA2_Channel1_IRQHandler,   /* 56                     */
    DMA2_Channel2_IRQHandler,   /* 57                     */
    DMA2_Channel3_IRQHandler,   /* 58                     */
    DMA2_Channel4_5_IRQHandler, /* 59                     */
};

void Reset_Handler(void)
{
    /* 1. 把 .data 段初值从 Flash 复制到 RAM */
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    /* 2. .bss 段清零（C 标准要求未初始化全局变量为 0） */
    for (uint32_t *b = &_sbss; b < &_ebss; b++) {
        *b = 0;
    }

    /* 3. 进 C 世界 */
    (void)main();

    /* 4. main 不允许返回，真返回了就停这里 */
    while (1) {
    }
}
