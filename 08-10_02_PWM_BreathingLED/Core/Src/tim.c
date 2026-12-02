/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    tim.c
  * @brief   TIM6：1 ms 应用节拍；TIM10_CH1：10 kHz PWM 调光
  *
  *  时钟核对（本工程 SystemClock_Config）：
  *    HSE 8 MHz -> PLL -> SYSCLK 168 MHz
  *    AHB  = 168 MHz
  *    APB1 = 42 MHz  -> TIM6  输入时钟 = 84 MHz（APB1 分频不为 1 时定时器时钟 x2）
  *    APB2 = 84 MHz  -> TIM10 输入时钟 = 168 MHz（同上）
  *
  *  TIM6 : 84 MHz / (PSC+1=84) / (ARR+1=1000) = 1 kHz -> 1 ms 更新中断
  *  TIM10: 168 MHz / (PSC+1=21) / (ARR+1=800) = 10 kHz
  *         PWM1 + 低极性：CNT < CCR1 时输出低电平（LED 低电平点亮）
  *         有效低电平占空比 = CCR1 / 800
  ******************************************************************************
  */
/* USER CODE END Header */

#include "tim.h"

TIM_HandleTypeDef htim6;
TIM_HandleTypeDef htim10;

/**
  * @brief TIM6 初始化：内部时钟、向上计数、1 ms、使能更新中断
  *        84 MHz / (83+1) / (999+1) = 1 kHz
  */
void MX_TIM6_Init(void)
{
    TIM_MasterConfigTypeDef sMasterConfig = {0};

    htim6.Instance = TIM6;
    htim6.Init.Prescaler = 83U;                     /* PSC = 83 -> 1 MHz 计数时钟 */
    htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim6.Init.Period = 999U;                       /* ARR = 999 -> 1 kHz -> 1 ms */
    htim6.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
    {
        Error_Handler();
    }

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
  * @brief TIM10_CH1 初始化：10 kHz PWM，PWM Mode 1，低极性，CCR1 预装载
  *        168 MHz / (20+1) / (799+1) = 10 kHz
  */
void MX_TIM10_Init(void)
{
    TIM_OC_InitTypeDef sConfigOC = {0};

    htim10.Instance = TIM10;
    htim10.Init.Prescaler = 20U;                    /* 168 MHz / 21 = 8 MHz */
    htim10.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim10.Init.Period = 799U;                      /* 8 MHz / 800 = 10 kHz */
    htim10.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim10.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_PWM_Init(&htim10) != HAL_OK)
    {
        Error_Handler();
    }

    sConfigOC.OCMode = TIM_OCMODE_PWM1;             /* CNT < CCR1 时为有效电平 */
    sConfigOC.Pulse = 0U;                           /* 上电先给 0，由主循环接管 */
    sConfigOC.OCPolarity = TIM_OCPOLARITY_LOW;      /* 有效电平为低：LED 点亮 */
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    /* HAL_TIM_PWM_ConfigChannel() 内部会置 CCMR1.OC1PE，即 CCR1 预装载使能 */
    if (HAL_TIM_PWM_ConfigChannel(&htim10, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
    {
        Error_Handler();
    }

    /* PF6 复用为 AF3_TIM10 */
    HAL_TIM_MspPostInit(&htim10);
}
