/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : 实验4 PWM 调光与按键控制呼吸灯 —— 板级定义与灯效参数
  *
  *  硬件：STM32F407ZET6（HSE 8 MHz -> SYSCLK 168 MHz）
  *        K1  -> PE0，上拉，按下为低电平，下降沿触发 EXTI0
  *        L7  -> PF6，低电平点亮，由 TIM10_CH1（AF3）输出 PWM
  *        P8 跳线 2-3 短接，使 K1 所在行接地
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

/* Private defines -----------------------------------------------------------*/
/* 按键 */
#define KEY_Pin                 GPIO_PIN_0
#define KEY_GPIO_Port           GPIOE

/* LED（TIM10_CH1 复用输出） */
#define LED_Pin                 GPIO_PIN_6
#define LED_GPIO_Port           GPIOF
#define LED_TIM_CHANNEL         TIM_CHANNEL_1

/* ---------------- PWM / 灯效参数（改这里即可切换 2 s / 4 s） -------------- */
/* TIM10: 168 MHz / (PSC+1=21) / (ARR+1=800) = 10 kHz，CCR1 取值 0~800 */
#define PWM_ARR                 800U

/*
 * 呼吸效果的两个可调参数：
 *   BREATH_PERIOD_MS : 完整呼吸周期（变亮 + 变暗）
 *   BREATH_STEP_CCR  : 每次更新的 CCR1 变化量
 * 每步时间 = (周期/2) / (800/步长)
 *   2000 ms, 步长 4 -> 1000/200 = 5 ms 更新一次（基础版，约 2 s）
 *   4000 ms, 步长 4 -> 2000/200 = 10 ms 更新一次（改速版，约 4 s）
 * PWM 频率与 CCR 范围在这两种设置下完全不变。
 */
#define BREATH_PERIOD_MS        2000U
#define BREATH_STEP_CCR         4U

#define BREATH_STEPS            (PWM_ARR / BREATH_STEP_CCR)              /* 200 步 */
#define BREATH_STEP_MS          ((BREATH_PERIOD_MS / 2U) / BREATH_STEPS) /* 5 ms 或 10 ms */

/* ---------------- 消抖与闪烁时间 ---------------- */
#define KEY_DEBOUNCE_MS         20U     /* 连续 20 ms 同电平才确认 */
#define BLINK_HALF_MS           500U    /* 闪烁翻转间隔，完整周期约 1 s */

/* 灯效模式编号 */
#define MODE_STEADY             0U      /* 常亮 */
#define MODE_BLINK              1U      /* 闪烁 */
#define MODE_BREATH             2U      /* 呼吸 */
#define MODE_COUNT              3U

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
