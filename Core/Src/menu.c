#include "menu.h"

static MenuState g_menu;

static MenuStackNode *Menu_CurrentNode(void)
{
  return &g_menu.stack[g_menu.depth - 1];
}

static void Menu_MarkDirty(uint8_t flags)
{
  g_menu.dirty |= flags;
}

static void Menu_UpdateWindow(MenuStackNode *node)
{
  if (node->selected < node->top) {
    node->top = node->selected;
  }
  if (node->selected >= (uint8_t)(node->top + MENU_VISIBLE_ROWS)) {
    node->top = node->selected - MENU_VISIBLE_ROWS + 1;
  }
}

static void Menu_MoveSelection(int8_t direction)
{
  MenuStackNode *node = Menu_CurrentNode();
  uint8_t old_selected = node->selected;
  uint8_t old_top = node->top;

  if (direction < 0 && node->selected > 0) {
    node->selected--;
  } else if (direction > 0 && node->selected + 1 < node->page->count) {
    node->selected++;
  }

  Menu_UpdateWindow(node);

  if (old_selected != node->selected || old_top != node->top) {
    g_menu.previous_selected = old_selected;
    g_menu.previous_top = old_top;
    Menu_MarkDirty((old_top == node->top) ? MENU_DIRTY_CURSOR : MENU_DIRTY_FULL);
  }
}

static void Menu_Back(void)
{
  if (g_menu.edit_mode) {
    g_menu.edit_mode = 0;
    Menu_MarkDirty(MENU_DIRTY_CURSOR);
    return;
  }

  if (g_menu.depth > 1) {
    g_menu.depth--;
    Menu_MarkDirty(MENU_DIRTY_FULL);
  }
}

static void Menu_GotoRoot(void)
{
  g_menu.depth = 1;
  g_menu.edit_mode = 0;
  g_menu.stack[0].selected = 0;
  g_menu.stack[0].top = 0;
  Menu_MarkDirty(MENU_DIRTY_FULL);
}

static void Menu_EnterCurrentItem(void)
{
  MenuStackNode *node = Menu_CurrentNode();
  const MenuItem *item = &node->page->items[node->selected];

  switch (item->type) {
  case MENU_ITEM_SUBPAGE:
    if (item->child != 0 && g_menu.depth < MENU_MAX_DEPTH) {
      g_menu.stack[g_menu.depth].page = item->child;
      g_menu.stack[g_menu.depth].selected = 0;
      g_menu.stack[g_menu.depth].top = 0;
      g_menu.depth++;
      Menu_MarkDirty(MENU_DIRTY_FULL);
    }
    break;

  case MENU_ITEM_ACTION:
    if (item->action != 0) {
      item->action();
      Menu_MarkDirty(MENU_DIRTY_FULL);
    }
    break;

  case MENU_ITEM_VALUE:
    g_menu.edit_mode = !g_menu.edit_mode;
    Menu_MarkDirty(MENU_DIRTY_CURSOR);
    break;

  case MENU_ITEM_TOGGLE:
    if (item->value != 0) {
      *item->value = (*item->value == 0) ? 1 : 0;
      if (item->action != 0) {
        item->action();
      }
      Menu_MarkDirty(MENU_DIRTY_VALUE);
    }
    break;

  case MENU_ITEM_BACK:
    Menu_Back();
    break;
  }
}

static void Menu_EditValue(int8_t direction)
{
  const MenuItem *item = Menu_GetCurrentItem();

  if (item == 0 || item->type != MENU_ITEM_VALUE || item->value == 0) {
    return;
  }

  int32_t next = *item->value + (int32_t)direction * item->step;
  if (next < item->min) {
    next = item->min;
  }
  if (next > item->max) {
    next = item->max;
  }

  if (next != *item->value) {
    *item->value = next;
    if (item->action != 0) {
      item->action();
    }
    Menu_MarkDirty(MENU_DIRTY_VALUE);
  }
}

void Menu_Init(void)
{
  g_menu.depth = 1;
  g_menu.edit_mode = 0;
  g_menu.dirty = MENU_DIRTY_FULL;
  g_menu.previous_selected = 0;
  g_menu.previous_top = 0;
  g_menu.stack[0].page = MenuData_GetRootPage();
  g_menu.stack[0].selected = 0;
  g_menu.stack[0].top = 0;
}

void Menu_HandleEvent(MenuEvent event)
{
  if (event == MENU_EVT_NONE) {
    return;
  }

  if (g_menu.edit_mode) {
    if (event == MENU_EVT_UP) {
      Menu_EditValue(-1);
    } else if (event == MENU_EVT_DOWN) {
      Menu_EditValue(1);
    } else if (event == MENU_EVT_ENTER || event == MENU_EVT_BACK) {
      g_menu.edit_mode = 0;
      Menu_MarkDirty(MENU_DIRTY_CURSOR);
    } else if (event == MENU_EVT_HOME) {
      Menu_GotoRoot();
    }
    return;
  }

  switch (event) {
  case MENU_EVT_UP:
    Menu_MoveSelection(-1);
    break;
  case MENU_EVT_DOWN:
    Menu_MoveSelection(1);
    break;
  case MENU_EVT_ENTER:
    Menu_EnterCurrentItem();
    break;
  case MENU_EVT_BACK:
    Menu_Back();
    break;
  case MENU_EVT_FUNC:
    Menu_MoveSelection(1);
    break;
  case MENU_EVT_HOME:
    Menu_GotoRoot();
    break;
  default:
    break;
  }
}

const MenuState *Menu_GetState(void)
{
  return &g_menu;
}

const MenuItem *Menu_GetCurrentItem(void)
{
  const MenuStackNode *node = &g_menu.stack[g_menu.depth - 1];

  if (node->page == 0 || node->selected >= node->page->count) {
    return 0;
  }

  return &node->page->items[node->selected];
}

uint8_t Menu_ConsumeDirty(void)
{
  uint8_t dirty = g_menu.dirty;
  g_menu.dirty = MENU_DIRTY_NONE;
  return dirty;
}

void Menu_RequestRedraw(uint8_t flags)
{
  Menu_MarkDirty(flags);
}
