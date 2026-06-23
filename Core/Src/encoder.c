#include "encoder.h"

#include "main.h"

#define ENCODER_COUNTS_PER_STEP 4

static int16_t g_encoder_accum;

void Encoder_Init(void)
{
  __HAL_TIM_SET_COUNTER(&htim1, 0);
  HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
  g_encoder_accum = 0;
}

int8_t Encoder_GetDelta(void)
{
  int16_t delta = (int16_t)__HAL_TIM_GET_COUNTER(&htim1);
  int8_t steps = 0;

  if (delta == 0) {
    return 0;
  }

  __HAL_TIM_SET_COUNTER(&htim1, 0);
  g_encoder_accum += delta;

  while (g_encoder_accum >= ENCODER_COUNTS_PER_STEP) {
    steps++;
    g_encoder_accum -= ENCODER_COUNTS_PER_STEP;
  }
  while (g_encoder_accum <= -ENCODER_COUNTS_PER_STEP) {
    steps--;
    g_encoder_accum += ENCODER_COUNTS_PER_STEP;
  }

  return steps;
}
