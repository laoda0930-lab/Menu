#include "app.h"

#include <stdio.h>

#include "board.h"
#include "encoder.h"
#include "key.h"
#include "main.h"
#include "menu.h"
#include "st7735.h"
#include "ui.h"

static AppTestMode g_test_mode = APP_TEST_MODE_NONE;
static uint8_t g_test_screen_dirty;
static uint32_t g_last_ui_tick;
static int32_t g_encoder_test_total;

static MenuEvent App_ReadMenuEvent(void)
{
  int8_t encoder_delta = Encoder_GetDelta();
  KeyEvent encoder_key = Key_GetEvent(KEY_ID_ENCODER);
  KeyEvent back_key = Key_GetEvent(KEY_ID_BACK);
  KeyEvent func_key = Key_GetEvent(KEY_ID_FUNC);

  if (encoder_delta > 0) {
    return MENU_EVT_DOWN;
  }
  if (encoder_delta < 0) {
    return MENU_EVT_UP;
  }
  if (encoder_key == KEY_EVENT_SHORT) {
    return MENU_EVT_ENTER;
  }
  if (back_key == KEY_EVENT_SHORT) {
    return MENU_EVT_ENTER;
  }
  if (func_key == KEY_EVENT_SHORT) {
    return MENU_EVT_BACK;
  }
  if (func_key == KEY_EVENT_LONG) {
    return MENU_EVT_HOME;
  }

  return MENU_EVT_NONE;
}

static const char *App_OnOffText(uint8_t value)
{
  return value ? "ON" : "OFF";
}

static void App_DrawTestHeader(const char *title)
{
  ST7735_FillRect(0, 0, ST7735_WIDTH, 22, ST7735_NAVY);
  ST7735_WriteString(8, 3, title, ST7735_WHITE, ST7735_NAVY, 1);
  ST7735_FillRect(0, 22, ST7735_WIDTH, ST7735_HEIGHT - 22, ST7735_BLACK);
}

static void App_DrawKeyTestScreen(void)
{
  App_DrawTestHeader("按键测试");
  ST7735_WriteString(8, 30, "KEY1", ST7735_WHITE, ST7735_BLACK, 1);
  ST7735_WriteString(8, 52, "KEY2", ST7735_WHITE, ST7735_BLACK, 1);
  ST7735_WriteString(8, 74, "ENC", ST7735_WHITE, ST7735_BLACK, 1);
  ST7735_WriteString(8, 104, "KEY2返回", ST7735_GRAY, ST7735_BLACK, 1);
}

static void App_UpdateKeyTestScreen(void)
{
  ST7735_FillRect(72, 28, 64, 18, ST7735_BLACK);
  ST7735_FillRect(72, 50, 64, 18, ST7735_BLACK);
  ST7735_FillRect(72, 72, 64, 18, ST7735_BLACK);
  ST7735_WriteString(72, 30, App_OnOffText(Key_IsPressed(KEY_ID_BACK)), ST7735_CYAN, ST7735_BLACK, 1);
  ST7735_WriteString(72, 52, App_OnOffText(Key_IsPressed(KEY_ID_FUNC)), ST7735_CYAN, ST7735_BLACK, 1);
  ST7735_WriteString(72, 74, App_OnOffText(Key_IsPressed(KEY_ID_ENCODER)), ST7735_CYAN, ST7735_BLACK, 1);
}

static void App_DrawEncoderTestScreen(void)
{
  App_DrawTestHeader("编码器测试");
  ST7735_WriteString(8, 34, "增量", ST7735_WHITE, ST7735_BLACK, 1);
  ST7735_WriteString(8, 62, "ENC", ST7735_WHITE, ST7735_BLACK, 1);
  ST7735_WriteString(8, 104, "KEY2返回", ST7735_GRAY, ST7735_BLACK, 1);
}

static void App_UpdateEncoderTestScreen(void)
{
  char buffer[16];

  g_encoder_test_total += Encoder_GetDelta();
  snprintf(buffer, sizeof(buffer), "%ld", (long)g_encoder_test_total);

  ST7735_FillRect(72, 32, 72, 18, ST7735_BLACK);
  ST7735_FillRect(72, 60, 64, 18, ST7735_BLACK);
  ST7735_WriteString(72, 34, buffer, ST7735_CYAN, ST7735_BLACK, 1);
  ST7735_WriteString(72, 62, App_OnOffText(Key_IsPressed(KEY_ID_ENCODER)), ST7735_CYAN, ST7735_BLACK, 1);
}

static void App_ExitTestMode(void)
{
  g_test_mode = APP_TEST_MODE_NONE;
  Menu_RequestRedraw(MENU_DIRTY_FULL);
}

static void App_TestTask(void)
{
  KeyEvent back_key = Key_GetEvent(KEY_ID_FUNC);

  (void)Key_GetEvent(KEY_ID_BACK);
  (void)Key_GetEvent(KEY_ID_ENCODER);

  if (back_key == KEY_EVENT_SHORT || back_key == KEY_EVENT_LONG) {
    App_ExitTestMode();
    return;
  }

  if (g_test_screen_dirty != 0U) {
    if (g_test_mode == APP_TEST_MODE_KEYS) {
      App_DrawKeyTestScreen();
    } else if (g_test_mode == APP_TEST_MODE_ENCODER) {
      App_DrawEncoderTestScreen();
    }
    g_test_screen_dirty = 0;
  }

  if (g_test_mode == APP_TEST_MODE_KEYS) {
    App_UpdateKeyTestScreen();
  } else if (g_test_mode == APP_TEST_MODE_ENCODER) {
    App_UpdateEncoderTestScreen();
  }
}

void App_Init(void)
{
  ST7735_Init();
  Board_PeripheralInit();
  Encoder_Init();
  Key_Init();
  Menu_Init();
  Board_SetBacklightPercent(0);
  UI_Init();
  Board_SetBacklightPercent(100);
  g_last_ui_tick = HAL_GetTick();
}

void App_Task(void)
{
  Key_ScanTask();
  Board_PeripheralTask();

  if (g_test_mode != APP_TEST_MODE_NONE) {
    App_TestTask();
    return;
  }

  MenuEvent event = App_ReadMenuEvent();
  if (event != MENU_EVT_NONE) {
    Menu_HandleEvent(event);
  }

  if (g_test_mode != APP_TEST_MODE_NONE) {
    App_TestTask();
    return;
  }

  uint32_t now = HAL_GetTick();
  if ((now - g_last_ui_tick) >= (uint32_t)MenuData_GetRefreshMs()) {
    UI_Task();
    g_last_ui_tick = now;
  }
}

void App_EnterTestMode(AppTestMode mode)
{
  if (mode == APP_TEST_MODE_ENCODER) {
    g_encoder_test_total = 0;
    (void)Encoder_GetDelta();
  }

  g_test_mode = mode;
  g_test_screen_dirty = 1;
}
