#include "key.h"

#include "main.h"

#define KEY_DEBOUNCE_MS 20U
#define KEY_LONG_PRESS_MS 800U

typedef struct {
  GPIO_TypeDef *port;
  uint16_t pin;
  GPIO_PinState stable_level;
  GPIO_PinState last_raw_level;
  uint32_t last_change_tick;
  uint32_t pressed_tick;
  uint8_t is_pressed;
  uint8_t long_reported;
  KeyEvent event;
} KeyState;

static KeyState g_keys[KEY_ID_COUNT];

static void Key_InitOne(KeyId id, GPIO_TypeDef *port, uint16_t pin)
{
  GPIO_PinState level = HAL_GPIO_ReadPin(port, pin);

  g_keys[id].port = port;
  g_keys[id].pin = pin;
  g_keys[id].stable_level = level;
  g_keys[id].last_raw_level = level;
  g_keys[id].last_change_tick = HAL_GetTick();
  g_keys[id].pressed_tick = 0;
  g_keys[id].is_pressed = (level == GPIO_PIN_RESET);
  g_keys[id].long_reported = 0;
  g_keys[id].event = KEY_EVENT_NONE;
}

void Key_Init(void)
{
  Key_InitOne(KEY_ID_BACK, KEY_BACK_GPIO_Port, KEY_BACK_Pin);
  Key_InitOne(KEY_ID_FUNC, KEY_FUNC_GPIO_Port, KEY_FUNC_Pin);
  Key_InitOne(KEY_ID_ENCODER, ENC_SW_GPIO_Port, ENC_SW_Pin);
}

void Key_ScanTask(void)
{
  uint32_t now = HAL_GetTick();

  for (uint8_t i = 0; i < KEY_ID_COUNT; i++) {
    KeyState *key = &g_keys[i];
    GPIO_PinState raw = HAL_GPIO_ReadPin(key->port, key->pin);

    if (raw != key->last_raw_level) {
      key->last_raw_level = raw;
      key->last_change_tick = now;
    }

    if ((now - key->last_change_tick) < KEY_DEBOUNCE_MS) {
      continue;
    }

    if (raw == key->stable_level) {
      if (key->is_pressed && !key->long_reported &&
          (now - key->pressed_tick) >= KEY_LONG_PRESS_MS) {
        key->long_reported = 1;
        key->event = KEY_EVENT_LONG;
      }
      continue;
    }

    key->stable_level = raw;
    if (raw == GPIO_PIN_RESET) {
      key->is_pressed = 1;
      key->long_reported = 0;
      key->pressed_tick = now;
    } else {
      if (key->is_pressed && !key->long_reported) {
        key->event = KEY_EVENT_SHORT;
      }
      key->is_pressed = 0;
    }
  }
}

KeyEvent Key_GetEvent(KeyId id)
{
  if (id >= KEY_ID_COUNT) {
    return KEY_EVENT_NONE;
  }

  KeyEvent event = g_keys[id].event;
  g_keys[id].event = KEY_EVENT_NONE;
  return event;
}

uint8_t Key_IsPressed(KeyId id)
{
  if (id >= KEY_ID_COUNT) {
    return 0;
  }

  return g_keys[id].is_pressed;
}
