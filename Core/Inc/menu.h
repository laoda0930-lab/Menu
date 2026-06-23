#ifndef MENU_H
#define MENU_H

#include <stdint.h>

#define MENU_MAX_DEPTH 6
#define MENU_VISIBLE_ROWS 5

typedef enum {
  MENU_EVT_NONE = 0,
  MENU_EVT_UP,
  MENU_EVT_DOWN,
  MENU_EVT_ENTER,
  MENU_EVT_BACK,
  MENU_EVT_FUNC,
  MENU_EVT_HOME
} MenuEvent;

typedef enum {
  MENU_ITEM_ACTION = 0,
  MENU_ITEM_SUBPAGE,
  MENU_ITEM_VALUE,
  MENU_ITEM_TOGGLE,
  MENU_ITEM_BACK
} MenuItemType;

typedef enum {
  MENU_DIRTY_NONE = 0,
  MENU_DIRTY_FULL = 1U << 0,
  MENU_DIRTY_CURSOR = 1U << 1,
  MENU_DIRTY_VALUE = 1U << 2
} MenuDirtyFlags;

struct MenuPage;
typedef void (*MenuAction)(void);

typedef struct {
  const char *text;
  MenuItemType type;
  const struct MenuPage *child;
  MenuAction action;
  int32_t *value;
  int32_t min;
  int32_t max;
  int32_t step;
  const char *unit;
} MenuItem;

typedef struct MenuPage {
  const char *title;
  const MenuItem *items;
  uint8_t count;
} MenuPage;

typedef struct {
  const MenuPage *page;
  uint8_t selected;
  uint8_t top;
} MenuStackNode;

typedef struct {
  MenuStackNode stack[MENU_MAX_DEPTH];
  uint8_t depth;
  uint8_t edit_mode;
  uint8_t dirty;
  uint8_t previous_selected;
  uint8_t previous_top;
} MenuState;

void Menu_Init(void);
void Menu_HandleEvent(MenuEvent event);
const MenuState *Menu_GetState(void);
const MenuItem *Menu_GetCurrentItem(void);
uint8_t Menu_ConsumeDirty(void);
void Menu_RequestRedraw(uint8_t flags);

const MenuPage *MenuData_GetRootPage(void);
int32_t MenuData_GetRefreshMs(void);
int32_t MenuData_GetCursorStyle(void);
int32_t MenuData_GetTheme(void);

#endif
