/*
 * oled.c - SSD1306 128x64 OLED 驱动
 *
 * 软件模拟 I2C：
 *   PB8 = SCL，PB9 = SDA，均配置为「开漏输出 50MHz」。
 *   开漏模式下引脚只能拉低、不能推高，高电平靠模块自带的上拉电阻，
 *   同时 IDR 依然能读到引脚的真实电平，所以不需要来回切输入输出方向。
 *
 * 显存组织：8 页 x 128 列，共 1024 字节，与 SSD1306 的 GDDRAM 一一对应。
 *   第 page 页的第 col 字节 -> 屏幕 (x=col, y=page*8..page*8+7)，bit0 在上。
 */
#include "board.h"
#include "oled.h"
#include "font8x16.h"
#include <string.h>

#define OLED_I2C_ADDR   0x78u       /* 0x3C << 1，SA0 接地的模块都是这个地址 */
#define OLED_CTRL_CMD   0x00u
#define OLED_CTRL_DATA  0x40u

#define SCL_PIN         (1UL << 8)
#define SDA_PIN         (1UL << 9)

static uint8_t s_fb[8][OLED_WIDTH];

/* ---------------- 软件 I2C 底层 ---------------- */
static void i2c_delay(void)
{
    /* 72MHz 下大约 0.5us，SSD1306 支持 400kHz，这里故意放慢留余量 */
    for (volatile int i = 0; i < 12; i++) {
        __asm volatile ("nop");
    }
}

static void scl_high(void) { GPIOB->BSRR = SCL_PIN; }
static void scl_low(void)  { GPIOB->BRR  = SCL_PIN; }
static void sda_high(void) { GPIOB->BSRR = SDA_PIN; }
static void sda_low(void)  { GPIOB->BRR  = SDA_PIN; }

static void i2c_start(void)
{
    sda_high(); i2c_delay();
    scl_high(); i2c_delay();
    sda_low();  i2c_delay();
    scl_low();  i2c_delay();
}

static void i2c_stop(void)
{
    scl_low();  i2c_delay();
    sda_low();  i2c_delay();
    scl_high(); i2c_delay();
    sda_high(); i2c_delay();
}

static void i2c_write_byte(uint8_t b)
{
    for (int i = 0; i < 8; i++) {
        if (b & 0x80u) {
            sda_high();
        } else {
            sda_low();
        }
        b <<= 1;
        i2c_delay();
        scl_high(); i2c_delay();
        scl_low();  i2c_delay();
    }
    /* 第 9 个时钟：释放 SDA，让从机拉低表示 ACK（本驱动不检查，接线正确即可） */
    sda_high(); i2c_delay();
    scl_high(); i2c_delay();
    scl_low();  i2c_delay();
}

static void oled_write_cmd(uint8_t cmd)
{
    i2c_start();
    i2c_write_byte(OLED_I2C_ADDR);
    i2c_write_byte(OLED_CTRL_CMD);
    i2c_write_byte(cmd);
    i2c_stop();
}

static void oled_write_data(const uint8_t *buf, uint16_t len)
{
    i2c_start();
    i2c_write_byte(OLED_I2C_ADDR);
    i2c_write_byte(OLED_CTRL_DATA);
    for (uint16_t i = 0; i < len; i++) {
        i2c_write_byte(buf[i]);
    }
    i2c_stop();
}

/* ---------------- 对外接口 ---------------- */
void oled_init(void)
{
    /* 上电后 SSD1306 需要一点时间稳定 */
    for (volatile uint32_t i = 0; i < 200000UL; i++) {
        __asm volatile ("nop");
    }

    static const uint8_t seq[] = {
        0xAE,             /* 关显示                     */
        0xD5, 0x80,       /* 时钟分频                   */
        0xA8, 0x3F,       /* 复用率 1/64                */
        0xD3, 0x00,       /* 显示偏移 0                 */
        0x40,             /* 起始行 0                   */
        0x8D, 0x14,       /* 电荷泵使能（必须，否则不亮）*/
        0x20, 0x00,       /* 水平寻址模式               */
        0xA1,             /* 段重映射（左右不镜像）     */
        0xC8,             /* COM 扫描方向（上下不镜像） */
        0xDA, 0x12,       /* COM 引脚配置               */
        0x81, 0xCF,       /* 对比度                     */
        0xD9, 0xF1,       /* 预充电周期                 */
        0xDB, 0x40,       /* VCOMH                      */
        0xA4,             /* 显示跟随显存               */
        0xA6,             /* 正常显示（非反白）         */
        0xAF              /* 开显示                     */
    };

    for (uint16_t i = 0; i < sizeof(seq); i++) {
        oled_write_cmd(seq[i]);
    }

    oled_clear();
    oled_refresh();
}

void oled_clear(void)
{
    memset(s_fb, 0x00, sizeof(s_fb));
}

void oled_text8x16(uint8_t x, uint8_t page, const char *s)
{
    if (page > 6) {
        return;
    }

    while (*s != '\0') {
        uint8_t c = (uint8_t)(*s++);
        if (c < FONT8X16_FIRST || c > FONT8X16_LAST) {
            c = (uint8_t)'?';
        }
        const unsigned char *glyph = font8x16[c - FONT8X16_FIRST];

        for (uint8_t col = 0; col < 8; col++) {
            if ((uint16_t)x + col >= OLED_WIDTH) {
                return;
            }
            s_fb[page][x + col]     = glyph[col];
            s_fb[page + 1][x + col] = glyph[col + 8];
        }
        x = (uint8_t)(x + 8);
    }
}

void oled_refresh(void)
{
    for (uint8_t page = 0; page < 8; page++) {
        oled_write_cmd((uint8_t)(0xB0u | page));   /* 设置页地址 */
        oled_write_cmd(0x00);                      /* 列地址低 4 位 */
        oled_write_cmd(0x10);                      /* 列地址高 4 位 */
        oled_write_data(&s_fb[page][0], OLED_WIDTH);
    }
}
