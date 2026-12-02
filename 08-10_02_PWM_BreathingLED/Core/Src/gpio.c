/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   K1（PE0）配置为下降沿外部中断
  *
  *  PE0 内部上拉，按键另一端经 P8 的 2-3 脚接地：
  *    松开 -> 高电平；按下 -> 低电平 -> 下降沿 -> EXTI0 中断
  ******************************************************************************
  */
/* USER CODE END Header */

#include "gpio.h"

void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();

    /* PE0：输入、上拉、下降沿中断 */
    GPIO_InitStruct.Pin = KEY_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY_GPIO_Port, &GPIO_InitStruct);

    /* 中断优先级：低于 SysTick，高于主循环（不抢占任何关键时序） */
    HAL_NVIC_SetPriority(EXTI0_IRQn, 3U, 0U);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}
