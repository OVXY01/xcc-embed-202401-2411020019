# 实验 4　PWM 调光与按键控制呼吸灯（08-10_02_PWM_BreathingLED）

STM32F407ZET6 + STM32F4 HAL 库。TIM10_CH1 在 PF6 输出 10 kHz PWM 驱动 L7，
K1（PE0，EXTI0 下降沿）在主循环中消抖后循环切换「常亮 → 闪烁 → 呼吸」。

## 1. 硬件连接

| 项目 | 连接 |
|---|---|
| 主控 | STM32F407ZET6，HSE 8 MHz，SYSCLK 168 MHz |
| LED | L7 → **PF6**，低电平点亮，TIM10_CH1 的 AF3 复用输出 |
| 按键 | K1 → **PE0**，内部上拉，按下为低电平，下降沿触发 EXTI0 |
| 跳线 | **P8 的 2、3 脚短接**（K1 所在行接地）；1 脚接 PE4，本实验不接 |
| 下载调试 | 板载 CMSIS-DAP，SWD 接口 |

> 注意：P8 是「矩阵 / 独立」选择跳线。若 P8 处在矩阵档，K1 不会把 PE0 拉到地，
> 按键将完全没有反应。做本实验前务必确认是单键接地（2-3 短接）方式。

## 2. 时钟与定时器参数

| 外设 | 总线 | 输入时钟 | PSC | ARR | 结果 |
|---|---|---|---|---|---|
| TIM6 | APB1 (42 MHz) | **84 MHz** | 83 | 999 | 1 kHz → 1 ms 应用节拍 |
| TIM10 | APB2 (84 MHz) | **168 MHz** | 20 | 799 | 8 MHz/800 = **10 kHz** PWM |

- TIM6：内部时钟、向上计数、更新中断；HAL 时基仍是 SysTick，两者不混用。
- TIM10：PWM Mode 1、**Low 极性**、CCR1 预装载，不启用 TIM10 中断。
- PF6 配置为 `GPIO_AF3_TIM10`，不再用普通 GPIO 翻转。

## 3. 灯效与模式

| 模式 | 编号 | 实现 |
|---|---|---|
| 常亮 | 0 | CCR1 固定 800（100% 有效占空比，全亮） |
| 闪烁 | 1 | 每 500 ms 在 CCR1 = 800 / 0 之间翻转，完整周期约 1 s |
| 呼吸 | 2 | 每 5 ms 更新 CCR1 一次，步长 ±4，0↔800，完整周期约 2 s |

上电默认常亮。每次切换模式都会重置亮度、方向、闪烁相位和计时基准。

## 4. 程序结构

```
EXTI0 回调   →  只置 g_key_evt = 1        （不延时、不消抖、不切模式）
TIM6 回调    →  g_app_ms++                （1 ms 应用节拍）
主循环       →  Key_Poll()  ：取事件 → 20 ms 消抖 → 切模式 → 等 20 ms 稳定释放
             →  Effect_Update()：按时间条件更新 CCR1，绝不阻塞
TIM10 硬件   →  按 CCR1 持续输出 10 kHz PWM，CPU 不参与
```

- 事件交接用短临界区（保存/恢复 PRIMASK），避免「读 → 清」被中断打断而丢事件。
- `g_app_ms` 是 32 位对齐变量，32 位读写单指令完成，可安全共享。

## 5. 2 s / 4 s 呼吸版本切换

呼吸参数集中在 `Core/Inc/main.h`：

```c
#define BREATH_PERIOD_MS   2000U   /* 改成 4000U 即为 4 s 版本 */
#define BREATH_STEP_CCR    4U
#define BREATH_STEPS       (PWM_ARR / BREATH_STEP_CCR)               /* 200 */
#define BREATH_STEP_MS     ((BREATH_PERIOD_MS / 2U) / BREATH_STEPS)  /* 5 或 10 ms */
```

| 版本 | 更新间隔 | 步长 | 半程步数 | 单程时间 | 完整周期 |
|---|---|---|---|---|---|
| 基础 | 5 ms | 4 | 200 | 1 s | **约 2 s** |
| 改速 | 10 ms | 4 | 200 | 2 s | **约 4 s** |

两种版本 PWM 频率（10 kHz）与 CCR1 范围（0~800）完全不变。

## 6. 目录结构

```
08-10_02_PWM_BreathingLED/
├── Core/
│   ├── Inc/  main.h  gpio.h  tim.h  stm32f4xx_it.h  stm32f4xx_hal_conf.h
│   └── Src/  main.c  gpio.c  tim.c  stm32f4xx_it.c  stm32f4xx_hal_msp.c  system_stm32f4xx.c
├── Drivers/   CMSIS + STM32F4 HAL（含 stm32f4xx_hal_tim.c / _tim_ex.c）
├── MDK-ARM/   08-10_02_PWM_BreathingLED.uvprojx  startup_stm32f407xx.s
├── docs/      实验报告.md
├── 08-10_02_PWM_BreathingLED.ioc
└── README.md
```

## 7. 编译与下载

1. 打开 `MDK-ARM/08-10_02_PWM_BreathingLED.uvprojx`；
2. `Options for Target → Debug` 选 **CMSIS-DAP Debugger**，`Settings` 中 Port 选 **SW**；
3. `Utilities → Use Target Driver for Flash Programming` 同样选 CMSIS-DAP；
4. F7 编译（应 0 Error 0 Warning），F8 下载。

> 器件支持包：`Keil.STM32F4xx_DFP`。工程基于 `STM32Cube FW_F4 V1.28.3`（HAL 1.8.5）。

## 8. 验证要点

1. 上电 LED 常亮（不是闪、不是暗）。
2. 按一次 K1 → 闪烁（0.5 s 亮 0.5 s 灭）；再按 → 呼吸；再按 → 常亮。
3. 按住 K1 约 2 s，只切换一次；松开稳定后还能继续切换。
4. 呼吸/闪烁期间按键，立刻响应，不必等一轮灯效结束。
5. 把 `BREATH_PERIOD_MS` 改成 4000 重新编译，呼吸明显变慢，但 LED 不闪、不抖
   （PWM 仍是 10 kHz）。

## 9. 固定占空比测试（任务 1）

把 `Effect_Start()` 调用换成固定值，或在主循环里直接写死：

```c
__HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, 200U);   /* 0 / 200 / 400 / 800 */
```

| CCR1 | 有效低电平占空比 | 现象 |
|---|---|---|
| 0 | 0% | 熄灭（输出恒高） |
| 200 | 25% | 偏暗 |
| 400 | 50% | 中等亮度 |
| 800 | 100% | 最亮（输出恒低） |

测完后请把 `Effect_Start(MODE_STEADY)` 与主循环恢复，否则灯效逻辑会被覆盖。

## 10. 交叉验证与说明

本工程在本机用 **ARM Compiler 5.06（armcc，`--cpu=Cortex-M4.fp`）** 做过一次完整校验：

- 6 个 Core 源文件 + 15 个 HAL 源文件 + 启动文件：编译 **0 error**；
- `armlink` 全链接：**0 undefined symbol**；
- 镜像大小：Code + RO Data ≈ **23.7 KB**，RW + ZI ≈ **1.8 KB**（适合 512 KB / 128 KB）。

说明：

- `.ioc` 是按本工程的配置手工整理的，用于对照 CubeMX 设置；
  **以 `Core/` 下的源码和 `MDK-ARM/` 工程为编译依据**，重新生成代码时请核对
  时钟树、TIM6/TIM10 参数、PE0 与 PF6 的复用配置是否与本文一致。
- 若 Keil 提示找不到器件，请安装 `Keil.STM32F4xx_DFP` 2.14.0 及以上。

