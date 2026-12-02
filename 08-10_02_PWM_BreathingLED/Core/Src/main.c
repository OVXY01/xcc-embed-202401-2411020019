/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    main.c
  * @brief   实验4：PWM 调光与按键控制呼吸灯
  *
  *  功能：
  *    上电默认常亮（CCR1 = 800）。每次有效按下 K1，模式循环切换：
  *      0 常亮  ->  CCR1 固定 800
  *      1 闪烁  ->  每 500 ms 在 0 / 800 之间翻转（完整周期约 1 s）
  *      2 呼吸  ->  每 BREATH_STEP_MS 更新一次 CCR1，步长 4，范围 0~800
  *
  *  结构（中断捕获、主循环处理）：
  *    EXTI0 回调        : 只置 g_key_evt（候选事件），不消抖、不切模式
  *    TIM6 回调         : g_app_ms++（1 ms 应用节拍）
  *    主循环            : 取走事件 -> 20 ms 消抖 -> 切模式；按时间条件更新 CCR1
  *    TIM10 硬件        : 按 CCR1 持续输出 10 kHz PWM，CPU 不参与
  *
  *  为什么不在回调里 HAL_Delay 消抖：会长时间占用中断，阻塞其他中断与主循环；
  *  为什么主循环不阻塞：闪烁/呼吸期间仍要能及时响应按键。
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include "gpio.h"
#include "tim.h"

/* ---------------- 中断与主循环共享的变量 ---------------- */
/* 1 ms 应用节拍：TIM6 更新中断里自增，主循环只读。
 * 32 位对齐变量的读写在 Cortex-M4 上是单条指令，天然原子。 */
volatile uint32_t g_app_ms = 0U;

/* K1 候选事件：EXTI0 回调里置 1，主循环在临界区里取走并清零。 */
volatile uint8_t g_key_evt = 0U;

/* ---------------- 主循环私有状态 ---------------- */
static uint8_t  s_mode = MODE_STEADY;       /* 当前灯效模式 */
static uint16_t s_ccr = PWM_ARR;            /* 当前 CCR1，同时记录呼吸亮度 */
static uint8_t  s_breath_dir = 1U;          /* 1 = 变亮，0 = 变暗 */
static uint8_t  s_blink_on = 1U;            /* 闪烁当前状态 */
static uint32_t s_effect_t0 = 0U;           /* 灯效计时基准 */

/* 按键消抖状态机 */
#define KEY_IDLE            0U
#define KEY_PRESS_DEBOUNCE  1U
#define KEY_RELEASE_WAIT    2U

static uint8_t  s_key_state = KEY_IDLE;
static uint32_t s_key_t0 = 0U;

/* ---------------- 内部函数 ---------------- */
static void SystemClock_Config(void);
static void Key_Poll(void);
static void Effect_Start(uint8_t mode);
static void Effect_Update(void);
static void LED_SetCcr(uint16_t ccr);

/**
  * @brief  取走候选事件的短临界区。
  *         读-改-写三步必须原子，否则中断在中间置 1 会被清掉（丢按键）。
  *         进入前保存 PRIMASK，退出时恢复，避免破坏外层中断状态。
  */
static uint8_t KeyEvent_Take(void)
{
    uint8_t evt;
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    evt = g_key_evt;
    g_key_evt = 0U;
    __set_PRIMASK(primask);

    return evt;
}

/**
  * @brief  写 CCR1。CCR1 预装载使能，新值在下一个更新事件生效，
  *         不会把当前 PWM 周期截断成毛刺。
  */
static void LED_SetCcr(uint16_t ccr)
{
    if (ccr > PWM_ARR)
    {
        ccr = PWM_ARR;
    }
    s_ccr = ccr;
    __HAL_TIM_SET_COMPARE(&htim10, LED_TIM_CHANNEL, ccr);
}

/**
  * @brief  进入某个模式：重置亮度、方向、闪烁相位和计时基准，
  *         保证每次切换后效果都从同一起点开始、可重复。
  */
static void Effect_Start(uint8_t mode)
{
    s_mode = mode;
    s_effect_t0 = g_app_ms;
    s_blink_on = 1U;
    s_breath_dir = 1U;

    switch (mode)
    {
    case MODE_STEADY:                       /* 常亮：满占空比 */
        LED_SetCcr(PWM_ARR);
        break;

    case MODE_BLINK:                        /* 闪烁：从"亮"开始 */
        LED_SetCcr(PWM_ARR);
        break;

    case MODE_BREATH:                       /* 呼吸：从最暗开始变亮 */
        LED_SetCcr(0U);
        break;

    default:
        break;
    }
}

/**
  * @brief  按时间条件推进灯效。函数本身不等待，直接返回。
  */
static void Effect_Update(void)
{
    uint32_t now = g_app_ms;

    switch (s_mode)
    {
    case MODE_STEADY:
        /* CCR1 保持不变，由 TIM10 硬件持续输出 */
        break;

    case MODE_BLINK:
        if ((uint32_t)(now - s_effect_t0) >= BLINK_HALF_MS)
        {
            s_effect_t0 = now;
            s_blink_on = (s_blink_on != 0U) ? 0U : 1U;
            LED_SetCcr((s_blink_on != 0U) ? PWM_ARR : 0U);
        }
        break;

    case MODE_BREATH:
        if ((uint32_t)(now - s_effect_t0) >= BREATH_STEP_MS)
        {
            uint16_t next;

            s_effect_t0 = now;

            if (s_breath_dir != 0U)
            {
                if ((uint16_t)(s_ccr + BREATH_STEP_CCR) >= PWM_ARR)
                {
                    next = PWM_ARR;
                    s_breath_dir = 0U;      /* 到达最亮，转向变暗 */
                }
                else
                {
                    next = (uint16_t)(s_ccr + BREATH_STEP_CCR);
                }
            }
            else
            {
                if (s_ccr <= BREATH_STEP_CCR)
                {
                    next = 0U;
                    s_breath_dir = 1U;      /* 到达最暗，转向变亮 */
                }
                else
                {
                    next = (uint16_t)(s_ccr - BREATH_STEP_CCR);
                }
            }

            LED_SetCcr(next);
        }
        break;

    default:
        break;
    }
}

/**
  * @brief  按键轮询 + 消抖状态机（在主循环中调用，不使用任何延时）
  *
  *   IDLE          : 等候选事件
  *   PRESS_DEBOUNCE: 连续 20 ms 读到低电平 -> 确认按下 -> 切模式 -> 进入释放等待
  *   RELEASE_WAIT  : 连续 20 ms 读到高电平 -> 回到 IDLE，允许下一次
  *   按住期间一直停在 RELEASE_WAIT，因此只会切换一次。
  */
static void Key_Poll(void)
{
    uint8_t  evt = KeyEvent_Take();
    uint32_t now = g_app_ms;
    uint8_t  pressed = (HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == GPIO_PIN_RESET) ? 1U : 0U;

    switch (s_key_state)
    {
    case KEY_IDLE:
        if (evt != 0U)
        {
            s_key_t0 = now;
            s_key_state = KEY_PRESS_DEBOUNCE;
        }
        break;

    case KEY_PRESS_DEBOUNCE:
        if (pressed == 0U)
        {
            /* 电平已回高：抖动或干扰，放弃这次候选事件 */
            s_key_state = KEY_IDLE;
        }
        else if ((uint32_t)(now - s_key_t0) >= KEY_DEBOUNCE_MS)
        {
            Effect_Start((uint8_t)((s_mode + 1U) % MODE_COUNT));
            s_key_t0 = now;
            s_key_state = KEY_RELEASE_WAIT;
        }
        else
        {
            /* 还在消抖窗口内，继续等 */
        }
        break;

    case KEY_RELEASE_WAIT:
        if (pressed != 0U)
        {
            /* 仍按住：不断刷新计时起点，直到真正松开 */
            s_key_t0 = now;
        }
        else if ((uint32_t)(now - s_key_t0) >= KEY_DEBOUNCE_MS)
        {
            s_key_state = KEY_IDLE;
        }
        else
        {
            /* 高电平还不够 20 ms */
        }
        break;

    default:
        s_key_state = KEY_IDLE;
        break;
    }
}

/**
  * @brief  EXTI0 回调（弱函数覆盖）：只记录候选事件
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == KEY_Pin)
    {
        g_key_evt = 1U;
    }
}

/**
  * @brief  TIM6 更新中断回调：应用节拍
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        g_app_ms++;
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_TIM6_Init();          /* 1 ms 应用节拍 */
    MX_TIM10_Init();         /* 10 kHz PWM，PF6 */

    /* 先启动节拍与 PWM，再进主循环 */
    if (HAL_TIM_Base_Start_IT(&htim6) != HAL_OK)
    {
        Error_Handler();
    }
    if (HAL_TIM_PWM_Start(&htim10, LED_TIM_CHANNEL) != HAL_OK)
    {
        Error_Handler();
    }

    Effect_Start(MODE_STEADY);   /* 上电默认常亮 */

    while (1)
    {
        Key_Poll();          /* 取事件、消抖、切模式 */
        Effect_Update();     /* 按时间条件更新 CCR1，不阻塞 */
    }
}

/**
  * @brief 系统时钟：HSE 8 MHz，SYSCLK 168 MHz
  *        AHB 168 MHz / APB1 42 MHz（TIM6 84 MHz）/ APB2 84 MHz（TIM10 168 MHz）
  */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 4U;
    RCC_OscInitStruct.PLL.PLLN = 168U;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4U;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
    {
        Error_Handler();
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}
#endif
