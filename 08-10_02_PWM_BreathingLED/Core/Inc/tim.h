/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    tim.h
  * @brief   TIM6（1 ms 应用节拍）与 TIM10_CH1（10 kHz PWM）的初始化接口
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __TIM_H
#define __TIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern TIM_HandleTypeDef htim6;
extern TIM_HandleTypeDef htim10;

void MX_TIM6_Init(void);
void MX_TIM10_Init(void);

/* 由 stm32f4xx_hal_msp.c 实现：配置 PWM 所在引脚的复用功能 */
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

#ifdef __cplusplus
}
#endif

#endif /* __TIM_H */
