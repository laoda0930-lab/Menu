#include "board.h"

#include "main.h"

#define BOARD_RGB_RED_PIN GPIO_PIN_0
#define BOARD_RGB_RED_PORT GPIOB
#define BOARD_RGB_GREEN_PIN GPIO_PIN_7
#define BOARD_RGB_GREEN_PORT GPIOA
#define BOARD_RGB_BLUE_PIN GPIO_PIN_6
#define BOARD_RGB_BLUE_PORT GPIOA

#define BOARD_TIM_PWM_FREQ_HZ 1000U
#define BOARD_TIM_TICK_HZ 1000000U
#define BOARD_TIM_PERIOD ((BOARD_TIM_TICK_HZ / BOARD_TIM_PWM_FREQ_HZ) - 1U)
#define BOARD_BUZZER_DUTY_PERCENT 20U

static TIM_HandleTypeDef g_htim4;
static uint8_t g_buzzer_enabled;
static uint32_t g_beep_until_tick;
static BoardRgbState g_rgb_state;

static void Board_SetBuzzerOutput(uint8_t enabled)
{
  uint32_t compare = enabled ? (((BOARD_TIM_PERIOD + 1U) * BOARD_BUZZER_DUTY_PERCENT) / 100U) : 0U;
  __HAL_TIM_SET_COMPARE(&g_htim4, TIM_CHANNEL_4, compare);
}

static void Board_SetRgb(BoardRgbState state)
{
  HAL_GPIO_WritePin(BOARD_RGB_RED_PORT, BOARD_RGB_RED_PIN,
                    (state == BOARD_RGB_RED || state == BOARD_RGB_WHITE) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(BOARD_RGB_GREEN_PORT, BOARD_RGB_GREEN_PIN,
                    (state == BOARD_RGB_GREEN || state == BOARD_RGB_WHITE) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(BOARD_RGB_BLUE_PORT, BOARD_RGB_BLUE_PIN,
                    (state == BOARD_RGB_BLUE || state == BOARD_RGB_WHITE) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void Board_GpioInit(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(BOARD_RGB_RED_PORT, BOARD_RGB_RED_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(BOARD_RGB_GREEN_PORT, BOARD_RGB_GREEN_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(BOARD_RGB_BLUE_PORT, BOARD_RGB_BLUE_PIN, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = BOARD_RGB_GREEN_PIN | BOARD_RGB_BLUE_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = BOARD_RGB_RED_PIN;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = TFT_BL_Pin | GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

static void Board_Tim4Init(void)
{
  TIM_OC_InitTypeDef sConfigOC = {0};
  uint32_t prescaler = (SystemCoreClock / BOARD_TIM_TICK_HZ) - 1U;

  __HAL_RCC_TIM4_CLK_ENABLE();

  g_htim4.Instance = TIM4;
  g_htim4.Init.Prescaler = prescaler;
  g_htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  g_htim4.Init.Period = BOARD_TIM_PERIOD;
  g_htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  g_htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&g_htim4) != HAL_OK) {
    Error_Handler();
  }

  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&g_htim4, &sConfigOC, TIM_CHANNEL_3) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&g_htim4, &sConfigOC, TIM_CHANNEL_4) != HAL_OK) {
    Error_Handler();
  }

  if (HAL_TIM_PWM_Start(&g_htim4, TIM_CHANNEL_3) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Start(&g_htim4, TIM_CHANNEL_4) != HAL_OK) {
    Error_Handler();
  }
}

void Board_PeripheralInit(void)
{
  Board_GpioInit();
  Board_Tim4Init();
  Board_SetBacklightPercent(0);
  Board_SetBuzzerOutput(0);
  Board_SetRgb(BOARD_RGB_OFF);
  g_buzzer_enabled = 0;
  g_beep_until_tick = 0;
  g_rgb_state = BOARD_RGB_OFF;
}

void Board_PeripheralTask(void)
{
  if (g_beep_until_tick != 0U && (int32_t)(HAL_GetTick() - g_beep_until_tick) >= 0) {
    g_beep_until_tick = 0;
    Board_SetBuzzerOutput(g_buzzer_enabled);
  }
}

void Board_SetBacklightPercent(uint8_t percent)
{
  uint32_t compare;

  if (percent > 100U) {
    percent = 100U;
  }

  compare = ((BOARD_TIM_PERIOD + 1U) * percent) / 100U;
  __HAL_TIM_SET_COMPARE(&g_htim4, TIM_CHANNEL_3, compare);
}

void Board_SetBuzzerEnabled(uint8_t enabled)
{
  g_buzzer_enabled = (enabled != 0U);
  if (g_beep_until_tick == 0U) {
    Board_SetBuzzerOutput(g_buzzer_enabled);
  }
}

void Board_Beep(uint16_t duration_ms)
{
  if (duration_ms == 0U) {
    return;
  }

  g_beep_until_tick = HAL_GetTick() + duration_ms;
  Board_SetBuzzerOutput(1);
}

BoardRgbState Board_CycleRgb(void)
{
  g_rgb_state = (BoardRgbState)((g_rgb_state + 1U) % BOARD_RGB_COUNT);
  Board_SetRgb(g_rgb_state);
  return g_rgb_state;
}

BoardRgbState Board_GetRgbState(void)
{
  return g_rgb_state;
}
