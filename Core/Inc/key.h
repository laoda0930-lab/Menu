#ifndef KEY_H
#define KEY_H

#include <stdint.h>

typedef enum {
  KEY_ID_BACK = 0,
  KEY_ID_FUNC,
  KEY_ID_ENCODER,
  KEY_ID_COUNT
} KeyId;

typedef enum {
  KEY_EVENT_NONE = 0,
  KEY_EVENT_SHORT,
  KEY_EVENT_LONG
} KeyEvent;

void Key_Init(void);
void Key_ScanTask(void);
KeyEvent Key_GetEvent(KeyId id);
uint8_t Key_IsPressed(KeyId id);

#endif
