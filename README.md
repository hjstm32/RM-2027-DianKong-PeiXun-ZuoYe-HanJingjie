# RM-2027 第四次电控培训作业 · STM32F103C8T6 + SG90 舵机角度定序

> 南海鲨战队电控组 第四次培训作业
> 姓名：韩景捷　学号：20263008520
> 平台：STM32F103C8T6 最小系统板（蓝丸）／SG90 180° 舵机／0.96" SSD1306 OLED／USB-TTL 串口

---

## 一、作业要求与实现对照

| 要求 | 实现位置 |
|---|---|
| TIM2_CH1(PA0) 输出 50Hz PWM | `Core/Src/main.c : tim2_pwm_init()` |
| 角度 0~180° 线性换算成脉宽并写 CCR | `Core/Src/main.c : deg_to_ccr()` |
| 序列 0→45→90→135→180，每点停 1s，循环 | `Core/Src/main.c : main()` 主循环 |
| OLED 三行显示 Target / CCR / Pulse | `Core/Src/main.c : report()`、`Core/Src/oled.c` |
| 串口 115200 同步打印当前角度与 CCR | `Core/Src/main.c : report()` |
| 舵机独立 5V 供电、与板子共地 | 硬件接线（见第二节） |

---

## 二、硬件接线

| 器件 | 引脚 | 接到 |
|---|---|---|
| SG90 舵机 | 橙（信号） | **PA0**（TIM2_CH1） |
| SG90 舵机 | 红（电源） | **独立 5V 正**（LM2596 OUT+） |
| SG90 舵机 | 棕（地） | 独立 5V 负 ＋ 面包板公共地母线 |
| OLED | VCC | 3.3V |
| OLED | GND | 面包板公共地母线 |
| OLED | SCL | **PB8** |
| OLED | SDA | **PB9** |
| USB-TTL | RXD | **PA9**（USART1_TX） |
| USB-TTL | TXD | **PA10**（USART1_RX） |
| USB-TTL | GND | 面包板公共地母线 |
| USB-TTL | VCC | 不接（板子由 ST-Link 供电） |
| ST-Link V2 | SWDIO | **PA13** |
| ST-Link V2 | SWCLK | **PA14** |
| ST-Link V2 | 3.3V / GND | 3.3V / 公共地（给板子供电） |

两点必须做到：

1. 舵机不从最小系统板 5V 取电，否则一动作就拉低电压导致板子复位；
2. 舵机的地与板子的地必须落在同一根母线（面包板蓝色负电源轨）上，否则 PWM 没有共同参考点。

---

## 三、时钟与定时器推导（PSC / ARR 怎么来的）

### 3.1 系统时钟 72MHz

| 步骤 | 配置 | 结果 |
|---|---|---|
| 时钟源 | HSE 外部晶振 8MHz | 8MHz |
| PLL | PLLSRC = HSE，PLLMUL = ×9 | 72MHz |
| AHB 预分频 HPRE | /1 | HCLK = 72MHz |
| APB2 预分频 PPRE2 | /1 | PCLK2 = 72MHz（USART1、GPIO 挂这里） |
| APB1 预分频 PPRE1 | /2 | PCLK1 = 36MHz（TIM2 挂这里） |

**APB1 定时器倍频规则**：当 APB1 预分频 ≠ 1 时，挂在 APB1 上的定时器时钟 = PCLK1 × 2。
所以 **TIM2 的计数时钟 = 36MHz × 2 = 72MHz**，而不是 36MHz。

### 3.2 预分频 PSC

要让 1 个计数 = 1µs，即计数频率 1MHz：

```
PSC = TIM_CLK / 1MHz - 1 = 72MHz / 1MHz - 1 = 71
```

### 3.3 自动重装 ARR

舵机标准控制信号是 50Hz，周期 20ms = 20000µs：

```
ARR = 20ms / 1µs - 1 = 20000 - 1 = 19999
```

于是 CCR 的数值直接就是高电平的微秒数，**CCR = 高电平宽度（µs）**。

### 3.4 角度 → 脉宽 → CCR

SG90 的 0° 对应 0.5ms、180° 对应 2.5ms 是理论值，实际留余量取 **0.55ms ~ 2.45ms**，
这样两端不会顶到机械限位（顶死会堵转发热、抖舵）。

```
Pulse(us) = 550 + angle * (2450 - 550) / 180
          = 550 + angle * 1900 / 180
CCR       = Pulse(us)          （因为 1 count = 1us）
```

| 角度 | 计算式 | CCR | 脉宽 |
|---|---|---|---|
| 0° | 550 + 0 | 550 | 0.550ms |
| 45° | 550 + 475 | 1025 | 1.025ms |
| 90° | 550 + 950 | 1500 | 1.500ms |
| 135° | 550 + 1425 | 1975 | 1.975ms |
| 180° | 550 + 1900 | 2450 | 2.450ms |

代码用整数运算，避免浮点：

```c
return SERVO_MIN_US + ((uint32_t)deg * (SERVO_MAX_US - SERVO_MIN_US)) / 180UL;
```

45° 时 45×1900 = 85500，85500/180 = 475 整除，五个点全部精确无误差。

---

## 四、代码结构

```
.
├── startup/startup.c      C 语言启动文件：向量表 + Reset_Handler + 弱定义中断
├── Core/
│   ├── Inc/
│   │   ├── board.h        STM32F103 寄存器定义（不依赖 HAL/标准库）
│   │   ├── oled.h         OLED 驱动接口
│   │   └── font8x16.h     8x16 ASCII 字库声明
│   └── Src/
│       ├── main.c         时钟 / GPIO / TIM2 / USART1 / 角度序列
│       ├── oled.c         SSD1306 驱动（软件 I2C，PB8/PB9）
│       └── font8x16.c     95 个 ASCII 字形点阵数据
├── stm32f103c8.ld         链接脚本（64KB Flash / 20KB RAM）
├── Makefile               arm-none-eabi-gcc 构建
├── flash.bat              一键烧录（OpenOCD + ST-Link）
├── docs/                  串口实测截图
└── README.md
```

工程不使用 HAL 库，直接操作寄存器，便于逐行对照参考手册 RM0008，体积也只有 5KB 左右。

---

## 五、编译与烧录

环境：arm-none-eabi-gcc、mingw32-make、OpenOCD + ST-Link V2。

```bash
make
```

产物在 `build/`：`firmware.elf`（调试）、`firmware.hex`（ST-Link Utility）、`firmware.bin`（裸二进制）。

当前体积：**Flash 5440 B / 64KB（8.3%）**，**RAM 2568 B / 20KB（12.5%）**。

烧录（也可双击 `flash.bat`）：

```bash
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
        -c "program build/firmware.elf verify reset exit"
```

---

## 六、验收现象

### 6.1 OLED

上电后屏幕显示三行（居中）：

```
Target:000deg
CCR:0550
Pulse:0.550ms
```

每 1 秒刷新一次，角度与 CCR 同步变化。

### 6.2 串口（115200 8N1）

```
Target: 000deg
CCR   : 0550
Pulse : 0.550ms

Target: 045deg
CCR   : 1025
Pulse : 1.025ms

Target: 090deg
CCR   : 1500
Pulse : 1.500ms

Target: 135deg
CCR   : 1975
Pulse : 1.975ms

Target: 180deg
CCR   : 2450
Pulse : 2.450ms
```

串口助手实测截图见 `docs/serial_screenshot.png`。

### 6.3 舵机

舵机臂按 0° → 45° → 90° → 135° → 180° 顺序转动，每档停顿 1 秒，循环往复。
