#ifndef APP_H
#define APP_H

typedef enum {
  APP_TEST_MODE_NONE = 0,
  APP_TEST_MODE_KEYS,
  APP_TEST_MODE_ENCODER
} AppTestMode;

void App_Init(void);
void App_Task(void);
void App_EnterTestMode(AppTestMode mode);

#endif
