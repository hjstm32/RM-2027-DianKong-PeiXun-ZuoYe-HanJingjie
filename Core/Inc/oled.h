/*
 * oled.h - SSD1306 128x64 OLED 驱动（软件 I2C：PB8=SCL, PB9=SDA）
 *
 * 只用 8x16 点阵显示 ASCII，够本作业的三行状态。
 */
#ifndef OLED_H
#define OLED_H

#include <stdint.h>

#define OLED_WIDTH   128
#define OLED_HEIGHT  64

/* 初始化（含上电延时、电荷泵使能）。调用前 GPIOB/PB8/PB9 已配成开漏。 */
void oled_init(void);

/* 清空本地显存（不会立即刷新到屏） */
void oled_clear(void);

/*
 * 在显存上写一串 8x16 字符。
 * x     : 横向像素坐标 0..127
 * page  : 起始页 0..6，字符占 page 和 page+1 两页（16 像素高）
 */
void oled_text8x16(uint8_t x, uint8_t page, const char *s);

/* 把本地 1024 字节显存整体推到屏上 */
void oled_refresh(void);

#endif /* OLED_H */
