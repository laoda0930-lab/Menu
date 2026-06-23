#ifndef FONT_H
#define FONT_H

#include <stdint.h>

#define FONT_HAN16_WIDTH 16U
#define FONT_HAN16_HEIGHT 16U

const uint8_t *Font_Get5x7(char c);
const uint8_t *Font_GetHan16(uint32_t codepoint);

#endif
