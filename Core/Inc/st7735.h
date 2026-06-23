#ifndef ST7735_H
#define ST7735_H

#include <stdint.h>

#define ST7735_WIDTH 160
#define ST7735_HEIGHT 128

/*
 * Many ST7735 modules expose a 160x128 visible area inside a slightly larger
 * controller RAM window. Tune these two values if the image is shifted or a
 * border is clipped.
 */
#define ST7735_X_OFFSET 1
#define ST7735_Y_OFFSET 2

#define ST7735_BLACK 0x0000
#define ST7735_WHITE 0xFFFF
#define ST7735_RED 0xF800
#define ST7735_GREEN 0x07E0
#define ST7735_BLUE 0x001F
#define ST7735_NAVY 0x000F
#define ST7735_CYAN 0x07FF
#define ST7735_YELLOW 0xFFE0
#define ST7735_ORANGE 0xFD20
#define ST7735_GRAY 0x8410
#define ST7735_DARK 0x1082

void ST7735_Init(void);
void ST7735_FillScreen(uint16_t color);
void ST7735_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7735_WriteString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg, uint8_t scale);

#endif
