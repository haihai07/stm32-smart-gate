# 架构说明

## 1. 分层

```
┌─────────────────────────────────────────────┐
│  Core/Src/main.c                            │  启动与编排
│    HAL_Init → 时钟 → 外设 MX_*_Init          │
│    → 各模块 Init → App_Init → while(App_Loop)│
└───────────────────┬─────────────────────────┘
                    │
┌───────────────────▼─────────────────────────┐
│  Logic/                                     │  业务逻辑（不认识寄存器）
│    app.c       状态机 + 自检 + 主循环        │
│    hz_font.c   汉字点阵渲染                  │
└───────────────────┬─────────────────────────┘
                    │ 只调用驱动 API
┌───────────────────▼─────────────────────────┐
│  HardWare/                                  │  外设驱动（不认识业务）
│    lcd.c  smg.c  hc595.c  ws2812.c          │
│    stepmotor.c  ultrasonic.c                │
│    touch_key.c  beep.c  led.c  uart_log.c   │
└───────────────────┬─────────────────────────┘
                    │
┌───────────────────▼─────────────────────────┐
│  Drivers/  (ST 官方 HAL + CMSIS，未改动)     │
└─────────────────────────────────────────────┘
```

依赖严格单向：**上层可以调下层，下层绝不 include 上层**。`HardWare/*.c` 里没有一处 `#include "app.h"`。

## 2. 运行时数据流

```
                    ┌──────────────┐
   EXTI2 (PG2) ────►│ TIM1 计数    │──► ultrasonic_data{distance, state}
                    └──────────────┘
                            │
  App_Loop (每 100 ms) ─────┤
                            ▼
                    Ultrasonic_ReadCm()
                            │  uint16_t dist
              ┌─────────────┼─────────────┐
              ▼             ▼             ▼
        Smg_ShowNumber  Gate_Update    (LCD/彩灯
        (数码管)         ByDistance     由状态机触发)
                            │
                    状态跳变时才调用
                            ▼
                     Gate_EnterState()
                     ├─ Ws2812_ShowPattern()
                     ├─ Lcd_ShowGateScreen()
                     └─ Step_Motor_Run()
```

## 3. 中断里做了什么

| 中断 | 频率 | 工作 | 位置 |
| --- | --- | --- | --- |
| `SysTick_Handler` | 1 kHz | `HAL_IncTick()` + `Touch_Key_Scan()`；每 5 次再跑 `Smg_Scan()` | `Core/Src/stm32f4xx_it.c` |
| `EXTI2_IRQHandler` | 每次回波 2 次 | 上升沿启动 TIM1，下降沿读计数算距离 | 同上 → `HAL_GPIO_EXTI_Callback` |
| `TIM1_UP_TIM10_IRQHandler` | 溢出时 | 置 `ultrasonic_data.state = false`（超时无回波） | 同上 |

中断里只做「记录事实」，不做显示和决策——所有业务判断都在 `App_Loop()` 的主循环里。

`Smg_Scan()` 之所以能放在中断里，是因为它只翻转 4 个位选脚 + 移 8 bit 段码，耗时在微秒级；但它每 5 个 tick 才执行一次，避免占满中断预算。

## 4. 状态机的去重设计

赛题要求「处于本状态期间，不得因循环检测而重复触发开/关闸动作」。实现分两层：

```c
// 第一层：距离没跨区就不进状态机
if (st != g_state) {
    Gate_EnterState(st);
}

// 第二层：动作前再确认闸门当前位置
if (!g_gate_open) { Step_Motor_Run(GATE_OPEN_DIR, MOTOR_CYCLE(90)); g_gate_open = 1; }
if ( g_gate_open) { Step_Motor_Run(GATE_CLOSE_DIR, MOTOR_CYCLE(90)); g_gate_open = 0; }
```

- `g_state` 挡住「同一状态下每 100 ms 重复进状态」；
- `g_gate_open` 挡住「从自检/复位直接跳进某状态时闸门已经到位还硬转」。

按 D 键进入运行模式时显式重置 `g_state = ST_IDLE; g_gate_open = 0;`，保证每次演示从确定的初始条件开始。

## 5. 显示层

### LCD

`lcd.c` 提供三档绘制：
- `Lcd_ShowChar / Lcd_ShowString / Lcd_ShowNum` —— ASCII，8×16 与 16×32 两套字模（`sys_font.c` 的 `asc2_1608` / `asc2_3216`）；
- `Hz16_ShowString` —— 中文，16×16 点阵，按 id 数组渲染（`hz_font.c`）；
- `Lcd_Clear / Lcd_Fill` —— 整屏填充。

`app.c` 里所有中文文案都是 `static const uint8_t S_xxx[]` 形式的 id 数组，以 `0xFF` 结尾，配 `Hz16_StrLen()` 做居中：

```c
Hz16_ShowString((LCD_W_SIZE - Hz16_StrLen(line1) * 16) / 2, 100, line1, WHITE);
```

### 数码管

上层只写 `smg_data` 结构体（4 个数字 + 4 个小数点标志），扫描函数自己按位取段码。数字 `10` 表示灭，`Smg_ShowNumber()` 负责高位消隐。

### 彩灯矩阵

上层只写 `ws2812_color_buffer[25]`，调用 `Ws2812_Refresh()` 推一帧。`app.c` 另外包了一层 `Ws2812_RefreshSafe()`，在推帧前后关/开全局中断：

```c
static void Ws2812_RefreshSafe(void)
{
    __disable_irq();
    Ws2812_Refresh();
    __enable_irq();
}
```

因为 WS2812 的时序窗口只有 ±150 ns，一次 SysTick 就足以让整条灯串颜色错乱。

图案坐标与灯珠物理编号通过 `led_map[10][25]` 解耦：0–7 为恒等、镜像、旋转、转置，8–9 为两种蛇形排列。C 键完成纯色自检后进入方向预览，左右键选择映射，D 键确认并进入运行状态。方向只保存在 RAM，重新上电恢复 0。

## 6. 模块清单

| 文件 | 行数 | 职责 |
| --- | --- | --- |
| `HardWare/Src/lcd.c` | 559 | SPI 彩屏驱动（ST7789 类），画点/画线/ASCII/中文/数字 |
| `HardWare/Src/sys_font.c` | 454 | ASCII 8×16 与 16×32 字模 + 遗留 GBK 汉字表 |
| `Logic/Src/app.c` | 425 | 状态机、自检流程、主循环 |
| `Logic/Src/hz_font_data.c` | 214 | 41 个 16×16 汉字点阵 |
| `HardWare/Src/touch_key.c` | 158 | 8 键扫描 + 20 次消抖 |
| `HardWare/Src/smg.c` | 140 | 数码管动态扫描 + 段码表 |
| `HardWare/Src/ws2812.c` | 127 | bit-bang 时序 + 24 bit 发送 |
| `HardWare/Src/stepmotor.c` | 107 | 四相单四拍驱动 |
| `HardWare/Src/hc595.c` | 83 | 595 串行移位 |
| `Logic/Inc/hz_font.h` | 61 | 汉字 id 枚举 + 渲染 API |
| `HardWare/Inc/lcd.h` | 57 | 颜色宏 + LCD 尺寸 + API |
| `HardWare/Src/led.c` | 51 | 8 颗板载 LED |
| `HardWare/Src/ultrasonic.c` | 42 | 触发脉冲 + EXTI 初始化 |
| `Logic/Src/hz_font.c` | 41 | 按 id 逐行画点 |
| `HardWare/Src/beep.c` | 27 | 蜂鸣器 |
| `HardWare/Src/uart_log.c` | 21 | 格式化串口输出 |

合计手写层（`HardWare` + `Logic`）约 **2 763 行**（含头文件）。

## 7. 想扩展的话

| 目标 | 改哪里 |
| --- | --- |
| 换距离阈值 | `Logic/Src/app.c` 顶部 `DIST_IDLE_MIN` / `DIST_PASS_MAX` |
| 改闸门角度 | `GATE_OPEN_DIR` 方向 + `MOTOR_CYCLE(90)` 的角度参数 |
| 换步进电机细分 | `MOTOR_CYCLE_PER_REV`（当前 512 步/圈） |
| 加新的彩灯图案 | `PAT_xxx[5]` 加一行 bitmask，再在 `Gate_EnterState` 里选用 |
| 加新的 LCD 文案 | `hz_font.h` 加枚举 + 用 PCtoLCD2002 生成 32 字节追加到 `hz_font_data.c` |
| 换屏幕分辨率 | `HardWare/Inc/lcd.h` 的 `LCD_W_SIZE` / `LCD_H_SIZE` |
| 改成非阻塞电机 | `stepmotor.c` 换成定时器中断推进，`app.c` 用状态机等完成标志 |
