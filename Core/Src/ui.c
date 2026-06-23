#include "ui.h"

#include <stdio.h>

#include "menu.h"
#include "st7735.h"

#define UI_TITLE_HEIGHT 22
#define UI_ROW_HEIGHT 20
#define UI_ROW_Y0 26
#define UI_TEXT_X 8
#define UI_VALUE_X 106
#define UI_TITLE_TEXT_Y 3
#define UI_ROW_TEXT_Y_OFFSET 2
#define UI_ROW_VALUE_Y_OFFSET 6

typedef struct {
  uint16_t title_bg;
  uint16_t normal_bg;
  uint16_t normal_fg;
  uint16_t selected_bg;
  uint16_t selected_fg;
  uint16_t accent;
} UITheme;

static const UITheme UI_THEMES[] = {
  {ST7735_NAVY, ST7735_BLACK, ST7735_WHITE, ST7735_CYAN, ST7735_BLACK, ST7735_ORANGE},
  {ST7735_DARK, ST7735_BLACK, ST7735_GREEN, ST7735_GREEN, ST7735_BLACK, ST7735_YELLOW},
  {ST7735_BLUE, ST7735_BLACK, ST7735_YELLOW, ST7735_ORANGE, ST7735_BLACK, ST7735_CYAN},
};

static const UITheme *UI_GetTheme(void)
{
  int32_t theme = MenuData_GetTheme();

  if (theme < 0 || theme >= (int32_t)(sizeof(UI_THEMES) / sizeof(UI_THEMES[0]))) {
    theme = 0;
  }

  return &UI_THEMES[theme];
}

static void UI_DrawValue(const MenuItem *item, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg)
{
  char buffer[16];

  if (item->type == MENU_ITEM_TOGGLE && item->value != 0) {
    snprintf(buffer, sizeof(buffer), "%s", (*item->value != 0) ? "ON" : "OFF");
    ST7735_WriteString(x, y, buffer, fg, bg, 1);
  } else if (item->type == MENU_ITEM_VALUE && item->value != 0) {
    if (item->unit != 0) {
      snprintf(buffer, sizeof(buffer), "%ld%s", (long)*item->value, item->unit);
    } else {
      snprintf(buffer, sizeof(buffer), "%ld", (long)*item->value);
    }
    ST7735_WriteString(x, y, buffer, fg, bg, 1);
  } else if (item->type == MENU_ITEM_SUBPAGE) {
    ST7735_WriteString(x, y, ">", fg, bg, 1);
  }
}

static void UI_DrawRow(uint8_t item_index)
{
  const MenuState *state = Menu_GetState();
  const MenuStackNode *node = &state->stack[state->depth - 1];
  const UITheme *theme = UI_GetTheme();
  uint8_t row = item_index - node->top;
  uint16_t y = UI_ROW_Y0 + row * UI_ROW_HEIGHT;
  uint8_t selected = (item_index == node->selected);
  int32_t cursor_style = MenuData_GetCursorStyle();
  uint16_t bg = (selected && cursor_style == 0) ? theme->selected_bg : theme->normal_bg;
  uint16_t fg = selected ? ((cursor_style == 0) ? theme->selected_fg : theme->accent) : theme->normal_fg;
  const MenuItem *item = &node->page->items[item_index];

  if (row >= MENU_VISIBLE_ROWS) {
    return;
  }

  ST7735_FillRect(0, y, ST7735_WIDTH, UI_ROW_HEIGHT, bg);
  ST7735_WriteString(UI_TEXT_X, y + UI_ROW_TEXT_Y_OFFSET, item->text, fg, bg, 1);
  UI_DrawValue(item, UI_VALUE_X, y + UI_ROW_VALUE_Y_OFFSET, fg, bg);

  if (selected && cursor_style == 1) {
    ST7735_FillRect(2, y + 3, 3, UI_ROW_HEIGHT - 6, theme->accent);
  } else if (selected && cursor_style == 2) {
    ST7735_FillRect(0, y, ST7735_WIDTH, 2, theme->accent);
    ST7735_FillRect(0, y + UI_ROW_HEIGHT - 2, ST7735_WIDTH, 2, theme->accent);
    ST7735_FillRect(0, y, 2, UI_ROW_HEIGHT, theme->accent);
    ST7735_FillRect(ST7735_WIDTH - 2, y, 2, UI_ROW_HEIGHT, theme->accent);
  }

  if (selected && state->edit_mode) {
    ST7735_FillRect(ST7735_WIDTH - 6, y + 3, 3, UI_ROW_HEIGHT - 6, theme->accent);
  }
}

static void UI_DrawPage(void)
{
  const MenuState *state = Menu_GetState();
  const MenuStackNode *node = &state->stack[state->depth - 1];
  const UITheme *theme = UI_GetTheme();
  uint8_t row;
  uint16_t clear_y;

  ST7735_FillRect(0, 0, ST7735_WIDTH, UI_TITLE_HEIGHT, theme->title_bg);
  ST7735_WriteString(8, UI_TITLE_TEXT_Y, node->page->title, ST7735_WHITE, theme->title_bg, 1);
  ST7735_FillRect(0, UI_TITLE_HEIGHT, ST7735_WIDTH, UI_ROW_Y0 - UI_TITLE_HEIGHT, theme->normal_bg);

  for (row = 0; row < MENU_VISIBLE_ROWS; row++) {
    uint8_t item_index = node->top + row;
    if (item_index >= node->page->count) {
      break;
    }
    UI_DrawRow(item_index);
  }

  clear_y = UI_ROW_Y0 + (uint16_t)row * UI_ROW_HEIGHT;
  if (clear_y < ST7735_HEIGHT) {
    ST7735_FillRect(0, clear_y, ST7735_WIDTH, ST7735_HEIGHT - clear_y, theme->normal_bg);
  }
}

void UI_Init(void)
{
  UI_DrawPage();
}

void UI_Task(void)
{
  uint8_t dirty = Menu_ConsumeDirty();
  const MenuState *state = Menu_GetState();
  const MenuStackNode *node = &state->stack[state->depth - 1];

  if (dirty == MENU_DIRTY_NONE) {
    return;
  }

  if ((dirty & MENU_DIRTY_FULL) != 0U) {
    UI_DrawPage();
    return;
  }

  if ((dirty & MENU_DIRTY_CURSOR) != 0U) {
    if (state->previous_top == node->top && state->previous_selected < node->page->count) {
      UI_DrawRow(state->previous_selected);
    }
    UI_DrawRow(node->selected);
  }

  if ((dirty & MENU_DIRTY_VALUE) != 0U) {
    UI_DrawRow(node->selected);
  }
}
