# 引脚分配与初始化位置

MCU：**STM32F407ZET6**（LQFP144，Cortex-M4F @ 168 MHz）

所有引脚都在外设自己的 `Xxx_Init()` 里配置，`Core/Src/gpio.c` 的 `MX_GPIO_Init()` 只负责打开 GPIO 时钟。

---

## 1. 超声波测距（HC-SR04 类）

| 信号 | 引脚 | 模式 | 配置位置 |
| --- | --- | --- | --- |
| TRIG | `PC11` | 推挽输出，下拉 | `HardWare/Src/ultrasonic.c` → `Ultrasonic_Init()` |
| ECHO | `PG2` | `GPIO_MODE_IT_RISING_FALLING`，无上下拉 | 同上，并 `HAL_NVIC_SetPriority(EXTI2_IRQn, 0, 0)` |

触发脉冲：拉高 50 µs（`Ultrasonic_Send()`）。

计时资源：`TIM1`，预分频 `168-1` → 1 MHz 计数，`Period = 35000` → 35 ms 溢出。
上升沿启动、下降沿读取，`distance = count × 0.034 / 2`（cm）。

---

## 2. 四相步进电机

| 相 | 引脚 | 模式 |
| --- | --- | --- |
| A | `PC8` | 推挽输出，无上下拉 |
| B | `PD13` | 推挽输出，无上下拉 |
| C | `PC9` | 推挽输出，无上下拉 |
| D | `PE9` | 推挽输出，无上下拉 |

配置位置：`HardWare/Src/stepmotor.c` → `Step_Motor_Init()`。
时序：单四拍 A→B→C→D，每拍 `Soft_Delay_Us(10000)`。

---

## 3. WS2812 彩灯矩阵（5×5 = 25 颗）

| 信号 | 引脚 | 模式 |
| --- | --- | --- |
| DIN | `PF12` | 推挽输出，直接操作 `GPIOF->ODR` |

配置位置：`HardWare/Src/ws2812.c` → `Ws2812_Init()`。

时序由 `__nop()` 循环展开拼出（主频 168 MHz）：
- bit 0：高 0.4 µs + 低 0.8 µs
- bit 1：高 0.8 µs + 低 0.4 µs
- 复位：低电平 ≥ 50 µs

每颗灯按 **G → R → B** 顺序发送 24 bit，25 颗共 600 bit。

---

## 4. 四位数码管（74HC595 驱动）

### 段码侧（串行移位）

| 信号 | 引脚 | 说明 |
| --- | --- | --- |
| DI (SER) | `PF15` | 串行数据 |
| RCK (LATCH) | `PD14` | 锁存时钟 |
| SCK | `PD15` | 移位时钟 |
| EN | `PD12` | 输出使能 |

配置位置：`HardWare/Src/hc595.c` → `Hc595_Init()`。

### 位选侧

| 位 | 引脚 | 有效电平 |
| --- | --- | --- |
| DIS1（千位） | `PF1` | 低有效 |
| DIS2（百位） | `PA5` | 低有效 |
| DIS3（十位） | `PD7` | 低有效 |
| DIS4（个位） | `PA4` | 低有效 |

配置位置：`HardWare/Src/smg.c` → `Smg_Init()`。

段码表（共阳，0 亮）：

```c
static const uint8_t smg_code[11] = {
    0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8, 0x80, 0x90, 0xFF
};  //  0     1     2     3     4     5     6     7     8     9    熄灭
```

扫描：`Smg_Scan()` 在 `SysTick_Handler` 里每 5 次调用一次。

---

## 5. SPI 彩屏（320×240）

### SPI1

| 信号 | 引脚 | 复用 |
| --- | --- | --- |
| SCK | `PB3` | `GPIO_AF5_SPI1` |
| MISO | `PB4` | `GPIO_AF5_SPI1` |
| MOSI | `PB5` | `GPIO_AF5_SPI1` |

配置位置：`Core/Src/spi.c` → `MX_SPI1_Init()`
- 主机模式、8 bit、`CPOL = LOW`、`CPHA = 1EDGE`、软件 NSS、预分频 4 → 21 MHz

### 控制脚

| 信号 | 引脚 | 模式 |
| --- | --- | --- |
| DC | `PC3` | 推挽输出 |
| CS | `PC2` | 推挽输出 |
| RST | `PD0` | 推挽输出 |

配置位置：`HardWare/Src/lcd.c` → `Lcd_Pin_Init()`。

初始化序列（`Lcd_Init()`）中的关键寄存器：

| 命令 | 值 | 含义 |
| --- | --- | --- |
| `0x36` | `0xA0` | 扫描方向 |
| `0x3A` | `0x65` | 16 bit/pixel |
| `0xB2` | `0x0C 0x0C 0x00 0x33 0x33` | Porch 设置 |
| `0xB7` | `0x72` | VGH |
| `0xBB` | `0x3D` | VCOM |
| `0xC0` | `0x2C` | 电源控制 1 |
| `0xC2` | `0x01` | 电源控制 3 |
| `0xC3` | `0x19` | VDV/VRH |
| `0xC4` | `0x20` | VDV |
| `0xC6` | `0x0F` | 帧率 |
| `0xD0` | `0xA4 0xA1` | 电源控制 4 |
| `0xE0/0xE1` | — | 正/负 gamma |
| `0x20` / `0x29` | — | 关/开显示 |

---

## 6. 触摸按键（8 键）

| 按键 | 引脚 | 模式 |
| --- | --- | --- |
| UP | `PG11` | 上拉输入 |
| DOWN | `PD6` | 上拉输入 |
| LEFT | `PG10` | 上拉输入 |
| RIGHT | `PD3` | 上拉输入 |
| A | `PA0` | 上拉输入 |
| B | `PG6` | 上拉输入 |
| C | `PG7` | 上拉输入 |
| D | `PG8` | 上拉输入 |

配置位置：`HardWare/Src/touch_key.c` → `Touch_Key_Init()`。

消抖：在 `SysTick` 里每 1 ms 扫描一次，连续 20 次电平一致才确认；8 个键用位域打包进一个 `uint8_t`：

```c
static union key_data {
    struct key_bit {
        uint8_t data_up   : 1;
        uint8_t data_down : 1;
        uint8_t data_left : 1;
        uint8_t data_right: 1;
        uint8_t data_A    : 1;
        uint8_t data_B    : 1;
        uint8_t data_C    : 1;
        uint8_t data_D    : 1;
    } key_bit_struct;
    uint8_t key_code;
} ;
```

---

## 7. 蜂鸣器与板载 LED

| 器件 | 引脚 | 有效电平 | 配置位置 |
| --- | --- | --- | --- |
| BEEP | `PG14` | 高电平响 | `HardWare/Src/beep.c` |
| LED0 | `PF8` | 低电平亮 | `HardWare/Src/led.c` |
| LED1 | `PF7` | 低电平亮 | 同上 |
| LED2 | `PF6` | 低电平亮 | 同上 |
| LED3 | `PE6` | 低电平亮 | 同上 |
| LED4 | `PE5` | 低电平亮 | 同上 |
| LED5 | `PE4` | 低电平亮 | 同上 |
| LED6 | `PE3` | 低电平亮 | 同上 |
| LED7 | `PE2` | 低电平亮 | 同上 |

---

## 8. 调试串口

| 信号 | 引脚 | 复用 |
| --- | --- | --- |
| USART1_TX | `PA9` | `GPIO_AF7_USART1` |
| USART1_RX | `PA10` | `GPIO_AF7_USART1` |

配置位置：`Core/Src/usart.c` → `MX_USART1_UART_Init()`，115200 8N1。

封装了 `Uart1_Printf(char *fmt, ...)`（`HardWare/Src/uart_log.c`），内部 50 字节静态缓冲，注意单条日志不要超长。

---

## 9. 时钟树

```
HSE 25 MHz
  └─ PLL: M=8, N=336, P=2, Q=4
       └─ SYSCLK = 168 MHz
            ├─ AHB  /1  → 168 MHz
            ├─ APB1 /4  →  42 MHz
            └─ APB2 /2  →  84 MHz
FLASH_LATENCY_5
```

配置位置：`Core/Src/core.c` → `SystemClock_Config()`。
