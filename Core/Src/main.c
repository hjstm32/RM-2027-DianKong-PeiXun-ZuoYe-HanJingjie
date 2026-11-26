/*
 * main.c - 南海鲨战队电控第四次作业
 *          STM32F103C8T6 + SG90 舵机 角度定序 + OLED 状态显示 + 串口回传
 *
 * 硬件：蓝丸 F103C8T6 最小系统板，8MHz 外部晶振
 *       PA0  -> TIM2_CH1 -> SG90 信号（橙线）
 *       PB8/PB9 -> OLED（软件 I2C）
 *       PA9/PA10 -> USART1 115200 8N1
 *
 * 时基推导：
 *   定时器时钟 72MHz，PSC = 71  -> 计数频率 72MHz/(71+1) = 1MHz，1 count = 1us
 *   ARR = 19999               -> 周期 20000us = 20ms，即 50Hz（舵机标准帧率）
 *   0.55ms~2.45ms 高电平      -> CCR = 550 ~ 2450
 *   角度换算：CCR = 550 + angle * (2450-550) / 180 = 550 + angle * 95 / 9
 */
#include "board.h"
#include "oled.h"
#include <string.h>

/* ------------------------------------------------------------------ */
/* 全局状态                                                            */
/* ------------------------------------------------------------------ */
static volatile uint32_t g_ms = 0;            /* SysTick 累加的毫秒计数 */

static const uint16_t kAngleSeq[] = { 0, 45, 90, 135, 180 };
#define ANGLE_SEQ_LEN  (sizeof(kAngleSeq) / sizeof(kAngleSeq[0]))

#define STEP_HOLD_MS   1000U                  /* 每个角度停留 1s */

/* ------------------------------------------------------------------ */
/* 系统时钟：HSE 8MHz -> PLL x9 -> 72MHz                               */
/* ------------------------------------------------------------------ */
static void clock_init_72mhz(void)
{
    /* 1. 打开外部高速晶振并等待稳定 */
    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0UL) {
        /* 等晶振起振；如果一直卡在这里，说明板上没有 8MHz 晶振或虚焊 */
    }

    /* 2. 72MHz 需要 2 个 Flash 等待周期，并打开预取缓冲 */
    FLASH->ACR = 0x12UL;                      /* PRFTBE=1, LATENCY=010 */

    /* 3. AHB=72MHz(HCLK/1), APB2=72MHz(/1), APB1=36MHz(/2), PLL 源=HSE, PLLx9 */
    RCC->CFGR = (0UL << 4)                    /* HPRE  = /1  */
              | (4UL << 8)                    /* PPRE1 = /2  -> APB1 36MHz */
              | (0UL << 11)                   /* PPRE2 = /1  -> APB2 72MHz */
              | (1UL << 16)                   /* PLLSRC = HSE             */
              | (7UL << 18);                  /* PLLMUL = x9              */

    /* 4. 开 PLL 并等待锁定 */
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0UL) {
    }

    /* 5. 切换系统时钟到 PLL，等待 SWS 确认 */
    RCC->CFGR = (RCC->CFGR & ~0x3UL) | 0x2UL;
    while (((RCC->CFGR >> 2) & 0x3UL) != 0x2UL) {
    }
}

/* ------------------------------------------------------------------ */
/* GPIO                                                                */
/* ------------------------------------------------------------------ */
static void gpio_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;

    /* PA0 -> 复用推挽输出 50MHz（CNF=10, MODE=11 -> 0xB） */
    GPIOA->CRL = (GPIOA->CRL & ~(0xFUL << 0)) | (0xBUL << 0);

    /* PA9(USART1_TX) -> 复用推挽 50MHz；PA10(USART1_RX) -> 上拉/浮空输入 0x4 */
    GPIOA->CRH = (GPIOA->CRH & ~(0xFUL << 4))  | (0xBUL << 4);
    GPIOA->CRH = (GPIOA->CRH & ~(0xFUL << 8))  | (0x4UL << 8);

    /* PB8(SCL) / PB9(SDA) -> 开漏输出 50MHz（CNF=01, MODE=11 -> 0x7） */
    GPIOB->CRH = (GPIOB->CRH & ~(0xFUL << 0)) | (0x7UL << 0);
    GPIOB->CRH = (GPIOB->CRH & ~(0xFUL << 4)) | (0x7UL << 4);

    /* 空闲时把两条 I2C 线放开（高） */
    GPIOB->BSRR = (1UL << 8) | (1UL << 9);
}

/* ------------------------------------------------------------------ */
/* TIM2_CH1：50Hz PWM                                                  */
/* ------------------------------------------------------------------ */
static void tim2_pwm_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    TIM2->PSC  = (72000000UL / 1000000UL) - 1UL;   /* 71 -> 1MHz */
    TIM2->ARR  = SERVO_PERIOD_TICKS - 1UL;         /* 19999 -> 20ms */
    TIM2->CCR1 = 1500UL;                           /* 上电先给中位 */

    /* CH1 配成 PWM 模式 1（CNT < CCR 时输出高电平） */
    TIM2->CCMR1 = (TIM2->CCMR1 & ~0xFFUL) | (0x6UL << 4);
    TIM2->CCER  = (TIM2->CCER & ~0x1FUL) | (0x1UL << 0);   /* CC1E=1，高电平有效 */

    TIM2->EGR  = 0x1UL;              /* 产生更新事件，把 PSC/ARR 立即装载 */
    TIM2->SR   = 0UL;                /* 清更新标志 */
    TIM2->CR1 |= (1UL << 7) | (1UL << 0);   /* ARPE=1, CEN=1 */
}

/* ------------------------------------------------------------------ */
/* USART1：115200 8N1                                                  */
/* ------------------------------------------------------------------ */
static void usart1_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

    /* 72MHz / (16 * 115200) = 39.0625 -> mantissa 39, fraction 1 -> 0x271 */
    USART1->BRR = 0x271UL;
    USART1->CR1 = (1UL << 13)      /* UE  */
                | (1UL << 3)       /* TE  */
                | (1UL << 2);      /* RE  */
}

static void uart_putc(char c)
{
    while ((USART1->SR & (1UL << 7)) == 0UL) {   /* 等 TXE */
    }
    USART1->DR = (uint8_t)c;
}

static void uart_puts(const char *s)
{
    while (*s != '\0') {
        uart_putc(*s++);
    }
}

static void uart_put_u32(uint32_t v, uint8_t width, char pad)
{
    char tmp[12];
    uint8_t n = 0;

    do {
        tmp[n++] = (char)('0' + (v % 10UL));
        v /= 10UL;
    } while (v != 0UL);

    while (n < width) {
        tmp[n++] = pad;
    }
    while (n > 0) {
        uart_putc(tmp[--n]);
    }
}

/* ------------------------------------------------------------------ */
/* 角度 -> CCR                                                         */
/* ------------------------------------------------------------------ */
static uint32_t deg_to_ccr(uint16_t deg)
{
    if (deg > 180U) {
        deg = 180U;
    }
    /* CCR = 550 + deg * (2450-550) / 180，整数运算下 0/45/90/135/180 都能整除 */
    return SERVO_MIN_US + ((uint32_t)deg * (SERVO_MAX_US - SERVO_MIN_US)) / 180UL;
}

static void servo_set_deg(uint16_t deg)
{
    TIM2->CCR1 = deg_to_ccr(deg);
}

/* ------------------------------------------------------------------ */
/* 上报：OLED 三行 + 串口                                              */
/* ------------------------------------------------------------------ */
static char *str_append(char *p, const char *s)
{
    while (*s != '\0') {
        *p++ = *s++;
    }
    return p;
}

static char *u32_append(char *p, uint32_t v, uint8_t width, char pad)
{
    char tmp[12];
    uint8_t n = 0;

    do {
        tmp[n++] = (char)('0' + (v % 10UL));
        v /= 10UL;
    } while (v != 0UL);

    while (n < width) {
        tmp[n++] = pad;
    }
    while (n > 0) {
        *p++ = tmp[--n];
    }
    return p;
}

/* 把一行 8x16 文本水平居中后画到指定页 */
static void oled_text_center(uint8_t page, const char *s)
{
    uint8_t len = 0;
    while (s[len] != '\0') {
        len++;
    }
    uint16_t width = (uint16_t)len * 8U;
    uint8_t  x = (width < OLED_WIDTH) ? (uint8_t)((OLED_WIDTH - width) / 2U) : 0U;
    oled_text8x16(x, page, s);
}

static void report(uint16_t deg, uint32_t ccr)
{
    char line[24];
    char *p;

    /* --- OLED 三行（居中，page 1/3/5 让上下留白均匀） --- */
    p = line;
    p = str_append(p, "Target:");
    p = u32_append(p, deg, 3, '0');
    p = str_append(p, "deg");
    *p = '\0';
    oled_text_center(1, line);

    p = line;
    p = str_append(p, "CCR:");
    p = u32_append(p, ccr, 4, '0');
    *p = '\0';
    oled_text_center(3, line);

    p = line;
    p = str_append(p, "Pulse:");
    p = u32_append(p, ccr / 1000UL, 1, '0');
    *p++ = '.';
    p = u32_append(p, ccr % 1000UL, 3, '0');
    p = str_append(p, "ms");
    *p = '\0';
    oled_text_center(5, line);

    oled_refresh();

    /* --- 串口同步打印（不补零，与调试助手里一致） --- */
    uart_puts("Target: ");
    uart_put_u32(deg, 3, '0');
    uart_puts("deg\r\n");

    uart_puts("CCR   : ");
    uart_put_u32(ccr, 4, '0');
    uart_puts("\r\n");

    uart_puts("Pulse : ");
    uart_put_u32(ccr / 1000UL, 1, '0');
    uart_putc('.');
    uart_put_u32(ccr % 1000UL, 3, '0');
    uart_puts("ms\r\n\r\n");
}

/* ------------------------------------------------------------------ */
/* SysTick：1ms 系统节拍                                               */
/* ------------------------------------------------------------------ */
static void systick_init_1ms(void)
{
    SYST_RVR = (SYSCLK_HZ / 1000UL) - 1UL;    /* 72000-1 */
    SYST_CVR = 0UL;
    SYST_CSR = SYST_CSR_CLKSOURCE | SYST_CSR_TICKINT | SYST_CSR_ENABLE;
}

void SysTick_Handler(void)
{
    g_ms++;
}

static void delay_ms(uint32_t ms)
{
    uint32_t start = g_ms;
    while ((g_ms - start) < ms) {
    }
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */
int main(void)
{
    clock_init_72mhz();
    systick_init_1ms();
    gpio_init();
    usart1_init();
    tim2_pwm_init();
    oled_init();

    uart_puts("\r\n=== NH-Shark EE Training HW4 : SG90 Servo Sequencer ===\r\n");
    uart_puts("SYSCLK 72MHz | TIM2_CH1(PA0) 50Hz | PSC=71 ARR=19999 | 1count=1us\r\n");
    uart_puts("Angle map: 0deg=550us(CCR 550) ... 180deg=2450us(CCR 2450)\r\n\r\n");

    /* 上电先回中位并显示，避免一开电就甩到极限 */
    servo_set_deg(90);
    report(90, deg_to_ccr(90));
    delay_ms(500);

    uint8_t idx = 0;
    servo_set_deg(kAngleSeq[idx]);
    report(kAngleSeq[idx], deg_to_ccr(kAngleSeq[idx]));

    uint32_t t_last = g_ms;

    while (1) {
        if ((g_ms - t_last) >= STEP_HOLD_MS) {
            t_last += STEP_HOLD_MS;
            idx = (uint8_t)((idx + 1U) % ANGLE_SEQ_LEN);

            uint16_t deg = kAngleSeq[idx];
            servo_set_deg(deg);
            report(deg, deg_to_ccr(deg));
        }
    }
}
