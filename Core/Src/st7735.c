#include "st7735.h"

#include "font.h"
#include "main.h"

#define ST7735_SWRESET 0x01
#define ST7735_SLPOUT 0x11
#define ST7735_COLMOD 0x3A
#define ST7735_MADCTL 0x36
#define ST7735_CASET 0x2A
#define ST7735_RASET 0x2B
#define ST7735_RAMWR 0x2C
#define ST7735_DISPON 0x29
#define ST7735_INVON 0x21

static void ST7735_SetBacklight(uint8_t enabled);

static void ST7735_Select(void)
{
  HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_RESET);
}

static void ST7735_Unselect(void)
{
  HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_SET);
}

static void ST7735_CommandMode(void)
{
  HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_RESET);
}

static void ST7735_DataMode(void)
{
  HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_SET);
}

static void ST7735_ClockLow(void)
{
  HAL_GPIO_WritePin(TFT_SCK_GPIO_Port, TFT_SCK_Pin, GPIO_PIN_RESET);
}

static void ST7735_ClockHigh(void)
{
  HAL_GPIO_WritePin(TFT_SCK_GPIO_Port, TFT_SCK_Pin, GPIO_PIN_SET);
}

static void ST7735_WriteByte(uint8_t value)
{
  for (uint8_t mask = 0x80; mask != 0; mask >>= 1) {
    HAL_GPIO_WritePin(TFT_MOSI_GPIO_Port, TFT_MOSI_Pin,
                      (value & mask) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    ST7735_ClockHigh();
    ST7735_ClockLow();
  }
}

static void ST7735_WriteBytes(const uint8_t *data, uint16_t size)
{
  for (uint16_t i = 0; i < size; i++) {
    ST7735_WriteByte(data[i]);
  }
}

static void ST7735_WriteCommand(uint8_t cmd)
{
  ST7735_CommandMode();
  ST7735_Select();
  ST7735_WriteByte(cmd);
  ST7735_Unselect();
}

static void ST7735_WriteData(const uint8_t *data, uint16_t size)
{
  ST7735_DataMode();
  ST7735_Select();
  ST7735_WriteBytes(data, size);
  ST7735_Unselect();
}

static void ST7735_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
  uint8_t data[4];
  uint16_t x_start = x0 + ST7735_X_OFFSET;
  uint16_t x_end = x1 + ST7735_X_OFFSET;
  uint16_t y_start = y0 + ST7735_Y_OFFSET;
  uint16_t y_end = y1 + ST7735_Y_OFFSET;

  ST7735_WriteCommand(ST7735_CASET);
  data[0] = (uint8_t)(x_start >> 8);
  data[1] = (uint8_t)x_start;
  data[2] = (uint8_t)(x_end >> 8);
  data[3] = (uint8_t)x_end;
  ST7735_WriteData(data, sizeof(data));

  ST7735_WriteCommand(ST7735_RASET);
  data[0] = (uint8_t)(y_start >> 8);
  data[1] = (uint8_t)y_start;
  data[2] = (uint8_t)(y_end >> 8);
  data[3] = (uint8_t)y_end;
  ST7735_WriteData(data, sizeof(data));

  ST7735_WriteCommand(ST7735_RAMWR);
}

void ST7735_Init(void)
{
  uint8_t data;

  ST7735_ClockLow();
  ST7735_SetBacklight(0);
  HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_RESET);
  HAL_Delay(20);
  HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_SET);
  HAL_Delay(120);

  ST7735_WriteCommand(ST7735_SWRESET);
  HAL_Delay(150);
  ST7735_WriteCommand(ST7735_SLPOUT);
  HAL_Delay(120);

  data = 0x05;
  ST7735_WriteCommand(ST7735_COLMOD);
  ST7735_WriteData(&data, 1);

  data = 0x60;
  ST7735_WriteCommand(ST7735_MADCTL);
  ST7735_WriteData(&data, 1);

  ST7735_WriteCommand(ST7735_INVON);
  ST7735_FillScreen(ST7735_BLACK);  /* 显存先刷黑 */
  ST7735_WriteCommand(ST7735_DISPON);
  HAL_Delay(20);
}

static void ST7735_SetBacklight(uint8_t enabled)
{
  HAL_GPIO_WritePin(TFT_BL_GPIO_Port, TFT_BL_Pin,
                    enabled ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void ST7735_FillScreen(uint16_t color)
{
  ST7735_FillRect(0, 0, ST7735_WIDTH, ST7735_HEIGHT, color);
}

void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
  uint8_t data[2] = {(uint8_t)(color >> 8), (uint8_t)color};

  if (x >= ST7735_WIDTH || y >= ST7735_HEIGHT) {
    return;
  }

  ST7735_SetAddressWindow(x, y, x, y);
  ST7735_WriteData(data, sizeof(data));
}

void ST7735_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
  uint8_t data[64];
  uint32_t pixels;
  uint32_t chunk_pixels;

  if (x >= ST7735_WIDTH || y >= ST7735_HEIGHT) {
    return;
  }
  if ((x + w) > ST7735_WIDTH) {
    w = ST7735_WIDTH - x;
  }
  if ((y + h) > ST7735_HEIGHT) {
    h = ST7735_HEIGHT - y;
  }

  for (uint8_t i = 0; i < sizeof(data); i += 2) {
    data[i] = (uint8_t)(color >> 8);
    data[i + 1] = (uint8_t)color;
  }

  ST7735_SetAddressWindow(x, y, x + w - 1, y + h - 1);
  ST7735_DataMode();
  ST7735_Select();

  pixels = (uint32_t)w * h;
  while (pixels > 0) {
    chunk_pixels = (pixels > (sizeof(data) / 2U)) ? (sizeof(data) / 2U) : pixels;
    ST7735_WriteBytes(data, (uint16_t)(chunk_pixels * 2U));
    pixels -= chunk_pixels;
  }

  ST7735_Unselect();
}

static uint8_t ST7735_DecodeUtf8(const char **text, uint32_t *codepoint)
{
  const uint8_t *s = (const uint8_t *)*text;

  if (s[0] < 0x80U) {
    *codepoint = s[0];
    *text += 1;
    return 1;
  }

  if ((s[0] & 0xE0U) == 0xC0U && (s[1] & 0xC0U) == 0x80U) {
    *codepoint = ((uint32_t)(s[0] & 0x1FU) << 6) |
                 (uint32_t)(s[1] & 0x3FU);
    *text += 2;
    return 1;
  }

  if ((s[0] & 0xF0U) == 0xE0U &&
      (s[1] & 0xC0U) == 0x80U &&
      (s[2] & 0xC0U) == 0x80U) {
    *codepoint = ((uint32_t)(s[0] & 0x0FU) << 12) |
                 ((uint32_t)(s[1] & 0x3FU) << 6) |
                 (uint32_t)(s[2] & 0x3FU);
    *text += 3;
    return 1;
  }

  *codepoint = '?';
  *text += 1;
  return 0;
}

static void ST7735_GetGlyphMetrics(uint32_t codepoint, uint8_t scale,
                                   uint16_t *width, uint16_t *height)
{
  if (codepoint < 0x80U) {
    *width = (uint16_t)(6U * scale);
    *height = (uint16_t)(8U * scale);
  } else {
    *width = (uint16_t)(FONT_HAN16_WIDTH * scale);
    *height = (uint16_t)(FONT_HAN16_HEIGHT * scale);
  }
}

static uint8_t ST7735_GetGlyphPixel(uint32_t codepoint, uint16_t x, uint16_t y, uint8_t scale)
{
  if (codepoint < 0x80U) {
    const uint8_t *glyph = Font_Get5x7((char)codepoint);
    uint8_t glyph_col = (uint8_t)(x / scale);
    uint8_t glyph_row = (uint8_t)(y / scale);
    uint8_t bits = (glyph_col < 5U) ? glyph[glyph_col] : 0U;

    return (uint8_t)((bits & (1U << glyph_row)) != 0U);
  }

  const uint8_t *glyph = Font_GetHan16(codepoint);
  uint8_t glyph_col = (uint8_t)(x / scale);
  uint8_t glyph_row = (uint8_t)(y / scale);
  uint16_t row_bits = ((uint16_t)glyph[glyph_row * 2U] << 8) |
                      (uint16_t)glyph[glyph_row * 2U + 1U];

  return (uint8_t)((row_bits & (uint16_t)(0x8000U >> glyph_col)) != 0U);
}

void ST7735_WriteString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg, uint8_t scale)
{
  const char *cursor;
  uint16_t text_width = 0;
  uint16_t text_height = 0;
  uint16_t visible_height;

  if (scale == 0) {
    scale = 1;
  }
  if (str == 0 || x >= ST7735_WIDTH || y >= ST7735_HEIGHT) {
    return;
  }

  cursor = str;
  while (*cursor != '\0') {
    const char *next = cursor;
    uint32_t codepoint;
    uint16_t glyph_width;
    uint16_t glyph_height;

    (void)ST7735_DecodeUtf8(&next, &codepoint);
    ST7735_GetGlyphMetrics(codepoint, scale, &glyph_width, &glyph_height);
    if ((uint16_t)(x + text_width + glyph_width) > ST7735_WIDTH) {
      break;
    }

    text_width = (uint16_t)(text_width + glyph_width);
    if (glyph_height > text_height) {
      text_height = glyph_height;
    }
    cursor = next;
  }

  visible_height = text_height;
  if ((y + visible_height) > ST7735_HEIGHT) {
    visible_height = ST7735_HEIGHT - y;
  }

  if (text_width == 0U || visible_height == 0U) {
    return;
  }

  ST7735_SetAddressWindow(x, y, x + text_width - 1U, y + visible_height - 1U);
  ST7735_DataMode();
  ST7735_Select();

  for (uint16_t py = 0; py < visible_height; py++) {
    cursor = str;
    uint16_t drawn_width = 0;

    while (*cursor != '\0' && drawn_width < text_width) {
      uint32_t codepoint;
      uint16_t glyph_width;
      uint16_t glyph_height;
      uint16_t y_offset;

      (void)ST7735_DecodeUtf8(&cursor, &codepoint);
      ST7735_GetGlyphMetrics(codepoint, scale, &glyph_width, &glyph_height);
      if ((uint16_t)(drawn_width + glyph_width) > text_width) {
        break;
      }

      y_offset = (uint16_t)((text_height - glyph_height) / 2U);
      for (uint16_t px = 0; px < glyph_width; px++) {
        uint8_t pixel_on = 0;
        if (py >= y_offset && py < (uint16_t)(y_offset + glyph_height)) {
          pixel_on = ST7735_GetGlyphPixel(codepoint, px, (uint16_t)(py - y_offset), scale);
        }
        uint16_t draw_color = pixel_on ? color : bg;

        ST7735_WriteByte((uint8_t)(draw_color >> 8));
        ST7735_WriteByte((uint8_t)draw_color);
      }

      drawn_width = (uint16_t)(drawn_width + glyph_width);
    }
  }

  ST7735_Unselect();
}
