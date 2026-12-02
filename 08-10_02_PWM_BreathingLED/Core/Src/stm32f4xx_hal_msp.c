/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_hal_msp.c
  * @brief   HAL 底层初始化：中断服务函数定时器、时钟、NVIC，以及 PWM 引脚复用
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include "tim.h"

void HAL_MspInit(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();
}

/**
  * @brief  定时器基础功能底层初始化（TIM6 时钟与更新中断）
  */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef* htim_base)
{
    if (htim_base->Instance == TIM6)
    {
        __HAL_RCC_TIM6_CLK_ENABLE();

        /* 1 ms 应用节拍中断，优先级低于 SysTick(0)，不影响 HAL 时基 */
        HAL_NVIC_SetPriority(TIM6_DAC_IRQn, 2U, 0U);
        HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);
    }
}

/**
  * @brief  定时器 PWM 底层初始化（TIM10 时钟）
  */
void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef* htim_pwm)
{
    if (htim_pwm->Instance == TIM10)
    {
        __HAL_RCC_TIM10_CLK_ENABLE();
    }
}

/**
  * @brief  PWM 输出引脚配置：PF6 -> AF3_TIM10
  */
void HAL_TIM_MspPostInit(TIM_HandleTypeDef* htim)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    if (htim->Instance == TIM10)
    {
        __HAL_RCC_GPIOF_CLK_ENABLE();

        GPIO_InitStruct.Pin = LED_Pin;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        GPIO_InitStruct.Alternate = GPIO_AF3_TIM10;
        HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);
    }
}
