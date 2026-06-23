#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

typedef enum {
  BOARD_RGB_OFF = 0,
  BOARD_RGB_RED,
  BOARD_RGB_GREEN,
  BOARD_RGB_BLUE,
  BOARD_RGB_WHITE,
  BOARD_RGB_COUNT
} BoardRgbState;

void Board_PeripheralInit(void);
void Board_PeripheralTask(void);
void Board_SetBacklightPercent(uint8_t percent);
void Board_SetBuzzerEnabled(uint8_t enabled);
void Board_Beep(uint16_t duration_ms);
BoardRgbState Board_CycleRgb(void);
BoardRgbState Board_GetRgbState(void);

#endif
