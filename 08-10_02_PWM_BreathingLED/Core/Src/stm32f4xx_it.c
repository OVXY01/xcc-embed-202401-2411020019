/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   中断服务函数
  *
  *  分工：
  *    SysTick  : HAL 时基（HAL_IncTick），保持默认
  *    TIM6     : 应用节拍，每 1 ms 让 g_app_ms 加一
  *    EXTI0    : K1 候选边沿 -> 调用 HAL_GPIO_EXTI_Callback()
  *  ISR 里不做延时、不做灯效，只做最小动作。
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include "stm32f4xx_it.h"
#include "tim.h"

/******************************************************************************/
/* Cortex-M4 异常处理                                                          */
/******************************************************************************/
void NMI_Handler(void)
{
    while (1)
    {
    }
}

void HardFault_Handler(void)
{
    while (1)
    {
    }
}

void MemManage_Handler(void)
{
    while (1)
    {
    }
}

void BusFault_Handler(void)
{
    while (1)
    {
    }
}

void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

/**
  * @brief SysTick 只负责 HAL 时基
  */
void SysTick_Handler(void)
{
    HAL_IncTick();
}

/******************************************************************************/
/* 外设中断服务函数                                                            */
/******************************************************************************/
/**
  * @brief K1 / PE0 外部中断：交给 HAL 清标志并回调
  */
void EXTI0_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(KEY_Pin);
}

/**
  * @brief TIM6 更新中断：1 ms 应用节拍
  */
void TIM6_DAC_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim6);
}
