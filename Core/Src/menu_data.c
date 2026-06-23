#include "menu.h"

#include "app.h"
#include "board.h"

static int32_t g_backlight = 100;
static int32_t g_refresh_ms = 30;
static int32_t g_buzzer_enable = 0;
static int32_t g_cursor_style = 0;
static int32_t g_theme = 0;

static void Menu_ActionPlaceholder(void)
{
}

static void Menu_ActionBacklight(void)
{
  Board_SetBacklightPercent((uint8_t)g_backlight);
}

static void Menu_ActionBuzzerToggle(void)
{
  Board_SetBuzzerEnabled((uint8_t)g_buzzer_enable);
}

static void Menu_ActionRgbCycle(void)
{
  (void)Board_CycleRgb();
}

static void Menu_ActionBuzzerBeep(void)
{
  Board_Beep(150);
}

static void Menu_ActionKeyTest(void)
{
  App_EnterTestMode(APP_TEST_MODE_KEYS);
}

static void Menu_ActionEncoderTest(void)
{
  App_EnterTestMode(APP_TEST_MODE_ENCODER);
}

static void Menu_ActionDisplayChanged(void)
{
  Menu_RequestRedraw(MENU_DIRTY_FULL);
}

static const MenuItem g_info_items[] = {
  {"MCU: STM32F103C8T6", MENU_ITEM_ACTION, 0, Menu_ActionPlaceholder, 0, 0, 0, 0, 0},
  {"屏幕: ST7735 SPI", MENU_ITEM_ACTION, 0, Menu_ActionPlaceholder, 0, 0, 0, 0, 0},
  {"编码器: TIM1", MENU_ITEM_ACTION, 0, Menu_ActionPlaceholder, 0, 0, 0, 0, 0},
  {"返回", MENU_ITEM_BACK, 0, 0, 0, 0, 0, 0, 0},
};

static const MenuItem g_settings_items[] = {
  {"背光", MENU_ITEM_VALUE, 0, Menu_ActionBacklight, &g_backlight, 10, 100, 5, "%"},
  {"刷新", MENU_ITEM_VALUE, 0, Menu_ActionPlaceholder, &g_refresh_ms, 10, 200, 5, "ms"},
  {"蜂鸣器", MENU_ITEM_TOGGLE, 0, Menu_ActionBuzzerToggle, &g_buzzer_enable, 0, 1, 1, 0},
  {"返回", MENU_ITEM_BACK, 0, 0, 0, 0, 0, 0, 0},
};

static const MenuItem g_test_items[] = {
  {"按键测试", MENU_ITEM_ACTION, 0, Menu_ActionKeyTest, 0, 0, 0, 0, 0},
  {"编码器测试", MENU_ITEM_ACTION, 0, Menu_ActionEncoderTest, 0, 0, 0, 0, 0},
  {"RGB灯", MENU_ITEM_ACTION, 0, Menu_ActionRgbCycle, 0, 0, 0, 0, 0},
  {"蜂鸣器", MENU_ITEM_ACTION, 0, Menu_ActionBuzzerBeep, 0, 0, 0, 0, 0},
  {"返回", MENU_ITEM_BACK, 0, 0, 0, 0, 0, 0, 0},
};

static const MenuItem g_display_items[] = {
  {"光标样式", MENU_ITEM_VALUE, 0, Menu_ActionDisplayChanged, &g_cursor_style, 0, 2, 1, 0},
  {"主题", MENU_ITEM_VALUE, 0, Menu_ActionDisplayChanged, &g_theme, 0, 2, 1, 0},
  {"返回", MENU_ITEM_BACK, 0, 0, 0, 0, 0, 0, 0},
};

static const MenuPage g_info_page = {"信息", g_info_items, sizeof(g_info_items) / sizeof(g_info_items[0])};
static const MenuPage g_settings_page = {"设置", g_settings_items, sizeof(g_settings_items) / sizeof(g_settings_items[0])};
static const MenuPage g_test_page = {"外设测试", g_test_items, sizeof(g_test_items) / sizeof(g_test_items[0])};
static const MenuPage g_display_page = {"显示", g_display_items, sizeof(g_display_items) / sizeof(g_display_items[0])};

static const MenuItem g_main_items[] = {
  {"信息", MENU_ITEM_SUBPAGE, &g_info_page, 0, 0, 0, 0, 0, 0},
  {"设置", MENU_ITEM_SUBPAGE, &g_settings_page, 0, 0, 0, 0, 0, 0},
  {"外设测试", MENU_ITEM_SUBPAGE, &g_test_page, 0, 0, 0, 0, 0, 0},
  {"显示", MENU_ITEM_SUBPAGE, &g_display_page, 0, 0, 0, 0, 0, 0},
};

static const MenuPage g_main_page = {"主菜单", g_main_items, sizeof(g_main_items) / sizeof(g_main_items[0])};

const MenuPage *MenuData_GetRootPage(void)
{
  return &g_main_page;
}

int32_t MenuData_GetRefreshMs(void)
{
  return g_refresh_ms;
}

int32_t MenuData_GetCursorStyle(void)
{
  return g_cursor_style;
}

int32_t MenuData_GetTheme(void)
{
  return g_theme;
}
