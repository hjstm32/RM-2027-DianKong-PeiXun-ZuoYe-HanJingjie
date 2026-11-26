/*
 * font8x16.h - 8x16 ASCII dot-matrix font for SSD1306 OLED
 */
#ifndef FONT8X16_H
#define FONT8X16_H

#define FONT8X16_FIRST  32
#define FONT8X16_LAST   126
#define FONT8X16_COUNT  (FONT8X16_LAST - FONT8X16_FIRST + 1)

extern const unsigned char font8x16[FONT8X16_COUNT][16];

#endif /* FONT8X16_H */
