# STM32 智能道闸 · 口袋机（Smart Gate on STM32F407）

> 2026 年江苏省测绘行业职业技能竞赛 ·「苏技匠心」智能硬件装调员赛项 —— 学生组实操作品
> 用一颗 STM32F407ZET6 同时驱动超声波测距、四位数码管、WS2812 彩灯矩阵、SPI 彩屏与四相步进电机，完成「车辆接近 → 开闸 → 通过 → 关闸」的完整闭环。

![MCU](https://img.shields.io/badge/MCU-STM32F407ZET6-03234B)
![IDE](https://img.shields.io/badge/IDE-Keil%20MDK%205-1B6EC2)
![Lang](https://img.shields.io/badge/Language-C-A8B9CC)
![License](https://img.shields.io/badge/License-MIT%20%2B%20BSD--3--Clause-green)

---

## 一、这是什么

一块「口袋机」开发板上，五类外设被同一套状态机串起来：

| 外设 | 作用 |
| --- | --- |
| HC-SR04 超声波 | 测前方障碍物距离，是整个系统的唯一输入 |
| 4 位共阳数码管（HC595 驱动） | 实时显示距离值，未检测到时高位自动消隐 |
| 5×5 WS2812 彩灯矩阵 | 用颜色 + 图案表达系统状态（黄色 O / 绿色箭头 / 红色叉号） |
| 320×240 SPI 彩屏 | 显示中文标题与状态文案（自检结果、开闸/关闸提示） |
| 四相步进电机 | 模拟道闸抬杆/落杆，各转 90° |

系统有两个工作模式：
- **自检模式**：A / B / C 三个按键分别自检数码管、步进电机、彩灯矩阵，屏幕逐项显示 `OK` 或 `XX`；
- **运行模式**：按 D 键进入，超声波每 100 ms 采样一次，按距离阈值切换状态并联动全部外设。

判分要求里最容易被扣分的一条是「**处于同一状态期间不得因循环检测而重复触发开/关闸**」。本项目用一个 `g_state` 状态缓存 + `g_gate_open` 电平标志解决：只有状态真的发生跳变时才执行动作，动作本身再判断当前闸门是否已经在目标位置。

![系统框图](docs/system-block-diagram.png)

---

## 二、功能与判据

### 距离分区

| 距离 | 状态 | 数码管 | 彩灯矩阵 | 屏幕文案 | 道闸 |
| --- | --- | --- | --- | --- | --- |
| `dist > 50` cm | `ST_IDLE` | 实测值 | 黄色 `O` | 系统启动 / 未检测到车辆 | 保持关闭 |
| `30 ≤ dist ≤ 50` cm | `ST_NEAR` | 实测值 | 绿色 `↑` | 检测到车辆 / 开启道闸 | 抬起 90° |
| `dist < 30` cm | `ST_PASS` | 实测值 | 红色 `✕` | 车辆通过 / 关闭道闸 | 落下 90° |

无回波时按 `199` cm 处理（`DIST_NO_ECHO`），等效于「远处无障碍」，系统回到待机。

### 状态机

```mermaid
stateDiagram-v2
    [*] --> 关机
    关机 --> ST_IDLE: 按 D 键<br/>进入运行模式
    ST_IDLE --> ST_NEAR: 30 ≤ dist ≤ 50<br/>绿灯箭头 + 抬杆
    ST_NEAR --> ST_PASS: dist < 30<br/>红灯叉号 + 落杆
    ST_PASS --> ST_IDLE: dist > 50<br/>黄灯 O + 待机
    ST_NEAR --> ST_IDLE: dist > 50<br/>（未通过即离开）
    ST_IDLE --> 自检: 按 A / B / C
    ST_NEAR --> 自检: 按 A / B / C
    ST_PASS --> 自检: 按 A / B / C
    自检 --> 关机: 自检结束
```

### 自检流程

| 按键 | 动作 | 屏幕示意 |
| --- | --- | --- |
| **A** | 数码管全显 `8888`，检查每位每段 | `数码管自检：OK` |
| **B** | 步进电机正转 180° 后复位 | `电机自检：OK` |
| **C** | 彩灯依次红→绿→蓝→黄，每色 2 s，随后进入方向校准预览 | `彩灯矩阵：OK`，再显示 `WS2812 ORIENT` |
| **D** | 校准模式下确认方向；普通模式下进入运行 | 切换为道闸界面 |

未自检的项显示 `XX`，这既是给裁判看的，也方便现场快速定位坏掉的模块。

### 彩灯方向校准

灯板可能采用逐行、列优先或蛇形走线，代码无法从原理图判断其物理方向。按 **C** 完成纯色自检后，用 **左/右键**循环切换 10 种编号映射，屏幕显示当前编号，灯矩阵以绿色箭头即时预览；看到箭头方向正确后按 **D** 确认并进入运行。方向配置保留到本次上电，重新上电恢复默认 `0`。

| 编号 | 映射 |
| --- | --- |
| 0 | 逐行直排（默认） |
| 1 / 2 / 3 | 上下镜像 / 左右镜像 / 旋转 180° |
| 4 / 5 | 转置 / 主对角线镜像 |
| 6 / 7 | 旋转 90° / 副对角线镜像 |
| 8 / 9 | 两种蛇形走线 |

主机侧回归测试：`python tools/test_led_mapping.py`，验证 10 组映射均为 0–24 的排列，并检查图案渲染。

---

## 三、硬件连接

### 引脚分配

| 模块 | 信号 | 引脚 | 模式 |
| --- | --- | --- | --- |
| 超声波 | TRIG | `PC11` | 推挽输出 |
| 超声波 | ECHO | `PG2` | 双沿中断（EXTI2） |
| 步进电机 | A / B / C / D | `PC8` / `PD13` / `PC9` / `PE9` | 推挽输出 |
| WS2812 | DIN | `PF12` | 推挽输出（软件时序） |
| 数码管 | DI (SER) | `PF15` | 推挽输出 |
| 数码管 | RCK (LATCH) | `PD14` | 推挽输出 |
| 数码管 | SCK | `PD15` | 推挽输出 |
| 数码管 | EN | `PD12` | 推挽输出 |
| 数码管 | DIS1 / DIS2 / DIS3 / DIS4 | `PF1` / `PA5` / `PD7` / `PA4` | 推挽输出（低有效） |
| 彩屏 | SCK / MISO / MOSI | `PB3` / `PB4` / `PB5` | SPI1 |
| 彩屏 | DC / CS / RST | `PC3` / `PC2` / `PD0` | 推挽输出 |
| 按键 | UP / DOWN / LEFT / RIGHT | `PG11` / `PD6` / `PG10` / `PD3` | 上拉输入 |
| 按键 | A / B / C / D | `PA0` / `PG6` / `PG7` / `PG8` | 上拉输入 |
| 蜂鸣器 | BEEP | `PG14` | 推挽输出，高电平响 |
| 板载 LED | LED0 ~ LED7 | `PF8` `PF7` `PF6` `PE6` `PE5` `PE4` `PE3` `PE2` | 推挽输出，低电平亮 |
| 调试串口 | TX / RX | `PA9` / `PA10` | USART1, 115200 8N1 |

> 完整表格（含每个引脚的初始化代码位置）见 [docs/PINOUT.md](docs/PINOUT.md)。

### 时钟

HSE 25 MHz → PLL（M=8, N=336, P=2, Q=4）→ **SYSCLK 168 MHz**，AHB 168 MHz / APB1 42 MHz / APB2 84 MHz，Flash 5 等待周期。

---

## 四、几个值得说的实现

### 1. 超声波：EXTI + TIM1 硬件计时，不阻塞 CPU

`Ultrasonic_Send()` 拉高 TRIG 50 µs 触发测距。回波到来时 EXTI2 双边沿中断：
上升沿清零并启动 TIM1（1 MHz 计数），下降沿停止并读计数，距离直接由计数换算：

```c
distance = (float)num * 0.034f / 2.0f;   // 声速 340 m/s，单位 cm
```

若计数 ≥ 30000（对应 5.1 m 以上，必然是噪声）则判为无效回波；TIM1 溢出（35 ms）也会把状态置为无效，所以永远不会卡在「等回波」里。

### 2. 数码管：SysTick 里分频做动态扫描

`Smg_Scan()` 每次只点亮一位，四位数码管轮转。它被放在 `SysTick_Handler` 里并且 **每 5 次调用才执行一次**（即 1 kHz / 5 = 200 Hz 刷新，单字符 50 Hz），既不闪烁也不占用主循环。

段码表索引 10 是 `0xFF`（全灭），显示时高位为 0 会自动替换成索引 10，实现「0050 → 50」的消隐效果。

### 3. WS2812：纯软件 bit-bang 时序

没有用 PWM + DMA，直接 GPIO 位操作 + `__nop()` 凑时序（0.4 µs / 0.8 µs），配合 168 MHz 主频下的循环展开。刷新前先 `__disable_irq()`，避免 SysTick 打断把某一位拉长成错误码。

5×5 图案用每行一个 bitmask 描述，比 25 个 bool 好读：

```c
static const uint8_t PAT_ARROW[5] = {0x04, 0x0E, 0x15, 0x04, 0x04}; // ↑
static const uint8_t PAT_X[5]     = {0x11, 0x0A, 0x04, 0x0A, 0x11}; // ✕
static const uint8_t PAT_O[5]     = {0x1F, 0x1F, 0x1F, 0x1F, 0x1F}; // ■
```

### 4. 步进电机：四相八拍 + 角度抽象

`Step_Motor_Run(dir, step)` 走四相单四拍序列，每步 `Soft_Delay_Us(10000)`（约 100 步/秒）。上层只关心角度：

```c
#define MOTOR_CYCLE_PER_REV  512u
#define MOTOR_CYCLE(deg)     ((uint16_t)((uint32_t)MOTOR_CYCLE_PER_REV * (deg) / 360u))
```

于是「抬杆 90°」就是 `Step_Motor_Run(GATE_OPEN_DIR, MOTOR_CYCLE(90))`，换电机只改一个宏。

### 5. 中文字库：把汉字变成数组下标

LCD 要显示「检测到车辆 / 开启道闸」这类文案，但一个字模 32 字节、句子又长，直接写字符串会让代码很难维护。做法是自己做了一套 16×16 点阵字库：

- `hz_font.h` 用枚举给 41 个汉字编号（`HZ_SU=0` … `HZ_COLON=40`）；
- `hz_font_data.c` 存 `hz16_masks[41][32]` 位图（PCtoLCD2002 同规格，逐行、低位在前）；
- 文案写成 id 数组，`0xFF` 作结束符：

```c
static const uint8_t S_CAR[] = {HZ_JIAN_B, HZ_CE, HZ_DAO_B, HZ_CHE, HZ_LIANG, HZ_END}; // 检测到车辆
```

好处是文案与字模解耦，改字只改数组，不需要理解 GBK 编码。

> **工程细节**：`HardWare/Src/sys_font.c` 里另有一份按 GBK 双字节比对的 `hz16[]` 字模表（原厂例程遗留）。因为源码已统一为 UTF-8，该表的字符串字面量改写成 `"\xB9\xA4"` 形式的十六进制转义，保证编译后字节流与原设计完全一致。

---

## 五、目录结构

```
.
├── Core/                 # CubeMX 生成的启动与 HAL 初始化
│   ├── Inc/              #   main.h / gpio.h / spi.h / tim.h / usart.h / core.h
│   └── Src/              #   main.c / system_stm32f4xx.c / stm32f4xx_it.c ...
├── Drivers/              # ST 官方 HAL 与 CMSIS（已裁剪至实际使用的 18 个模块）
│   ├── CMSIS/
│   └── STM32F4xx_HAL_Driver/
├── HardWare/             # 手写外设驱动层
│   ├── Inc/
│   └── Src/              #   lcd.c  smg.c  hc595.c  ws2812.c  stepmotor.c
│                         #   ultrasonic.c  touch_key.c  beep.c  led.c  uart_log.c
├── Logic/                # 业务逻辑层
│   ├── Inc/              #   app.h  hz_font.h
│   └── Src/              #   app.c（状态机）hz_font.c  hz_font_data.c
├── MDK-ARM/              # Keil 工程
│   ├── Programe.uvprojx
│   ├── startup_stm32f407xx.s
│   ├── DebugConfig/
│   └── RTE/
└── docs/
    ├── PINOUT.md         # 引脚表 + 初始化位置
    └── ARCHITECTURE.md   # 分层与调用关系
```

分层是严格的单向依赖：`main.c → App（Logic） → HardWare 驱动 → HAL`。`HardWare` 层不认识业务，`Logic` 层不认识寄存器。

---

## 六、编译与烧录

**环境**
- Keil MDK-ARM 5.x + `Keil.STM32F4xx_DFP` 器件包
- 目标芯片：`STM32F407ZETx`（Cortex-M4F，512 KB Flash / 192 KB RAM）

**步骤**

1. 打开 `MDK-ARM/Programe.uvprojx`
2. 确认 `Options for Target → Device` 为 `STM32F407ZETx`
3. `Project → Rebuild all target files`（0 Error / 0 Warning 即通过）
4. 接 ST-Link，`Flash → Download`（或按 F8）

**资源占用**（原工程构建记录）

| 项 | 大小 |
| --- | --- |
| Code | 16,542 B |
| RO-data | 10,094 B |
| RW-data | 340 B |
| ZI-data | 20,884 B |

`Preprocessor Symbols`：`USE_HAL_DRIVER, STM32F407xx`

---

## 七、已知限制

- 步进电机用 `Soft_Delay_Us(10000)` 做延时，每一步要跑完四个相位 = 4 × 10 ms = 40 ms。`MOTOR_CYCLE(90)` 是 128 步，所以**开闸/关闸各阻塞主循环约 5.1 s**（自检里转 180° 约 10.2 s），这段时间不采样距离。`SysTick` 仍在跑，所以数码管刷新和按键扫描不受影响。演示与判分场景够用，若要连续测距应改成定时器中断推进或降速走细分。
- 超声波只做单次测距、没有中值滤波，近距离的偶发跳变会让灯色闪一下。可以改成连续 3 次取中位数。
- 数码管动态扫描在 `SysTick` 中断里执行，如果后续加入更重的中断负载需要重新评估扫描频率。
- 中文字库是手工挑选的 41 个汉字，新增文案需要自己用 PCtoLCD2002 生成字模并追加枚举。

---

## 八、License

本项目**自写代码**（`Core/`、`HardWare/`、`Logic/` 中的用户代码、`docs/`）采用 [MIT License](LICENSE)。

`Drivers/` 目录下的 STM32 HAL 驱动与 CMSIS 组件版权归 STMicroelectronics / ARM 所有，遵循其各自目录中的 `LICENSE.txt`（BSD-3-Clause 系）。二次分发时请保留原版权声明。

---

## 九、致谢

- 赛题与硬件平台：2026 年江苏省测绘行业职业技能竞赛「苏技匠心」智能硬件装调员赛项
- STM32 HAL 驱动与 CMSIS：STMicroelectronics / ARM
- 字模生成：PCtoLCD2002
