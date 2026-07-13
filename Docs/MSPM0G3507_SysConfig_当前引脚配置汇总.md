# MSPM0G3507 SysConfig 当前引脚配置汇总

生成日期：2026-05-20

本文只汇总当前工程中已经配置并生成的 SysConfig 引脚，不参考外部截图或历史规划。

数据来源：

- `empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg`
- `empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.h`
- `empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.c`

注意：`Debug/syscfg/ti_msp_dl_config.c/h` 是 SysConfig 生成文件，只用于核对结果，不建议手工修改。后续改引脚应优先修改 `empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg`。

---

## 1. 当前已启用的 SysConfig 模块

| 模块名 | SysConfig 实例名 | 外设/资源 | 作用 |
| --- | --- | --- | --- |
| GPIO | `GPIO_VL53L0X` | GPIO 输出 | 3 路 VL53L0X XSHUT/使能控制 |
| GPIO | `GPIO_IMU` | GPIO 输入中断 | IMU 中断输入 |
| GPIO | `GPIO_key` | GPIO 输入中断 | 3 路按键/控制输入 |
| GPIO | `GPIO_BUZZER` | GPIO 输出 | 蜂鸣器控制 |
| I2C | `I2C_VL53L0X` | I2C0 | VL53L0X 测距模块总线 |
| I2C | `I2C_OLED` | I2C1 | OLED I2C 总线 |
| PWM | `PWM_servo1` | TIMA0 | 1 路舵机 PWM 输出 |
| PWM | `PWM_servo23` | TIMA1 | 2 路舵机 PWM 输出 |
| SPI | `SPI_IMU` | SPI0 | ICM-42688 IMU SPI 通信 |
| UART | `UART_Bluetooth` | UART0 | 蓝牙透传/电脑调试串口 |
| UART | `UART_motor` | UART1 | 串口电机驱动板通信 |
| UART | `UART_maixcam` | UART2 | MaixCam Pro 通信 |
| SYSCTL | `SYSCTL` | SYSCTL | 默认系统时钟配置 |
| Board | `Board` | DEBUGSS | SWD 调试接口 |

当前 `SYSCFG_DL_init()` 初始化顺序：GPIO、SYSCTL、PWM、I2C、UART、SPI。

---

## 2. 当前引脚总表

| 功能模块 | 信号/实例 | 外设资源 | MSPM0 引脚 | 方向/模式 | 当前关键参数 |
| --- | --- | --- | --- | --- | --- |
| VL53L0X I2C | SDA | I2C0 | `PA28` | I2C | 400 kHz |
| VL53L0X I2C | SCL | I2C0 | `PA31` | I2C | 400 kHz |
| VL53L0X 前向控制 | `PIN_VL53L0X_1` | GPIO | `PA22` | 输出 | 初始化为低 |
| VL53L0X 右向控制 | `PIN_VL53L0X_2` | GPIO | `PB20` | 输出 | 初始化为低 |
| VL53L0X 左向控制 | `PIN_VL53L0X_3` | GPIO | `PA21` | 输出 | 初始化为低 |
| IMU SPI | SCLK | SPI0 | `PA11` | 输出 | SPI 时钟 8 MHz |
| IMU SPI | MOSI/PICO | SPI0 | `PB17` | 输出 | 8 bit，MSB first |
| IMU SPI | MISO/POCI | SPI0 | `PA10` | 输入 | 8 bit，MSB first |
| IMU SPI | CS0 | SPI0 | `PA2` | 输出 | 硬件 CS0 |
| IMU 中断 | `PIN_IMU` | GPIOA INT | `PA13` | 输入中断 | 上升沿 |
| 蓝牙/调试串口 | TX | UART0 | `PA0` | 输出 | 115200 8N1 |
| 蓝牙/调试串口 | RX | UART0 | `PA1` | 输入 | 115200 8N1 |
| 电机驱动串口 | TX | UART1 | `PA8` | 输出 | 115200 8N1 |
| 电机驱动串口 | RX | UART1 | `PA9` | 输入 | 115200 8N1 |
| MaixCam 串口 | TX | UART2 | `PB15` | 输出 | 115200 8N1 |
| MaixCam 串口 | RX | UART2 | `PB16` | 输入 | 115200 8N1 |
| 舵机/PWM 1 | PWM0 | TIMA0_CCP2| `PB12` | PWM 输出 | 50 Hz 周期，当前 Compare=1500 |
| 舵机/PWM 2 | PWM1 | TIMA1_CCP0 | `PB04` | PWM 输出 | 50 Hz 周期，当前 Compare=1500 |
| 舵机/PWM 3 | PWM2 | TIMA1_CCP1 | `PB05` | PWM 输出 | 50 Hz 周期，当前 Compare=1500 |
| OLED I2C | SDA | I2C1 | `PB3` | I2C | 100 kHz |
| OLED I2C | SCL | I2C1 | `PB2` | I2C | 100 kHz |
| 按键/输入 1 | `PIN_key_1` | GPIOA INT | `PA24` | 输入中断 | 双边沿 |
| 按键/输入 2 | `PIN_key_2` | GPIOA INT | `PA15` | 输入中断 | 双边沿 |
| 按键/输入 3 | `PIN_key_3` | GPIOB INT | `PB24` | 输入中断 | 双边沿 |
| 蜂鸣器 | `PIN_BUZZER` | GPIO | `PA25` | 输出 | 初始化为低 |
| SWD 调试 | SWCLK | DEBUGSS | `PA20` | 调试 | 保留 |
| SWD 调试 | SWDIO | DEBUGSS | `PA19` | 调试 | 保留 |

---

## 3. I2C 配置

### 3.1 VL53L0X 测距总线

| 项目 | 当前配置 |
| --- | --- |
| SysConfig 实例 | `I2C_VL53L0X` |
| 外设 | `I2C0` |
| 模式 | Controller |
| 总线速度 | 400 kHz Fast Mode |
| SDA | `PA28` |
| SCL | `PA31` |
| 生成初始化函数 | `SYSCFG_DL_I2C_VL53L0X_init()` |

当前生成代码中 `I2C_VL53L0X` 已启用 Controller，并配置 400 kHz 总线速度。

### 3.2 OLED I2C 总线

| 项目 | 当前配置 |
| --- | --- |
| SysConfig 实例 | `I2C_OLED` |
| 外设 | `I2C1` |
| 模式 | Controller |
| 总线速度 | 100 kHz Standard Mode |
| SDA | `PB3` |
| SCL | `PB2` |
| 生成初始化函数 | `SYSCFG_DL_I2C_OLED_init()` |

当前 `I2C_OLED` 已启用 Controller，生成代码中设置了 100 kHz 总线速度。

---

## 4. VL53L0X 控制 GPIO

当前 `GPIO_VL53L0X` 配置了 3 个数字输出，适合做 3 路 VL53L0X 的 XSHUT/使能控制。

| 信号名 | GPIO | 方向 | 生成定义 | 当前初始化状态 |
| --- | --- | --- | --- | --- |
| `PIN_VL53L0X_1` | `PA22` | 输出 | `GPIO_VL53L0X_PIN_VL53L0X_1` | 前向 XSHUT，清零后使能输出 |
| `PIN_VL53L0X_2` | `PB20` | 输出 | `GPIO_VL53L0X_PIN_VL53L0X_2` | 右向 XSHUT，清零后使能输出 |
| `PIN_VL53L0X_3` | `PA21` | 输出 | `GPIO_VL53L0X_PIN_VL53L0X_3` | 左向 XSHUT，清零后使能输出 |

当前前/右/左分配已按用户提供的原理图截图确认：前=PA22，右=PB20，左=PA21。

---

## 5. SPI_IMU 配置

当前 `SPI_IMU` 已配置为 `SPI0` 控制器模式，用于 ICM-42688 IMU。

| 项目 | 当前配置 |
| --- | --- |
| SysConfig 实例 | `SPI_IMU` |
| 外设 | `SPI0` |
| 模式 | Controller |
| 帧格式 | Motorola 4-wire，POL0/PHA0 |
| 数据位宽 | 8 bit |
| 位序 | MSB first |
| 片选 | CS0 |
| 目标 SPI 时钟 | 8 MHz |
| 生成初始化函数 | `SYSCFG_DL_SPI_IMU_init()` |

| SPI 信号 | MSPM0 引脚 | DriverLib 命名 | 说明 |
| --- | --- | --- | --- |
| SCLK | `PA11` | `SPI0_SCLK` | SPI 时钟输出 |
| MOSI | `PB17` | `SPI0_PICO` | MCU 输出，接 IMU SDI |
| MISO | `PA10` | `SPI0_POCI` | MCU 输入，接 IMU SDO |
| CS0 | `PA2` | `SPI0_CS0` | 硬件片选输出 |

IMU 中断输入：

| 信号名 | GPIO | 方向 | 中断 | 极性 |
| --- | --- | --- | --- | --- |
| `PIN_IMU` | `PA13` | 输入 | 开启 | 上升沿 |

注意：ICM-42688 实际 SPI Mode 需要以芯片/模块手册为准。当前工程配置为 POL0/PHA0。

---

## 6. UART 配置

### 6.1 蓝牙透传 / 电脑调试串口

| 项目 | 当前配置 |
| --- | --- |
| SysConfig 实例 | `UART_Bluetooth` |
| 外设 | `UART0` |
| TX | `PA0` |
| RX | `PA1` |
| 波特率 | 115200 |
| 实际波特率 | 115211.52 |
| 数据格式 | 8N1，无流控 |
| 生成初始化函数 | `SYSCFG_DL_UART_Bluetooth_init()` |

### 6.2 串口电机驱动板

| 项目 | 当前配置 |
| --- | --- |
| SysConfig 实例 | `UART_motor` |
| 外设 | `UART1` |
| TX | `PA8` |
| RX | `PA9` |
| 波特率 | 115200 |
| 实际波特率 | 115211.52 |
| 数据格式 | 8N1，无流控 |
| 生成初始化函数 | `SYSCFG_DL_UART_motor_init()` |

当前 `UART_motor` 已经改为 115200，和之前整理的电机驱动板常用串口参数一致。

### 6.3 MaixCam Pro 通信

| 项目 | 当前配置 |
| --- | --- |
| SysConfig 实例 | `UART_maixcam` |
| 外设 | `UART2` |
| TX | `PB15` |
| RX | `PB16` |
| 波特率 | 115200 |
| 实际波特率 | 115211.52 |
| 数据格式 | 8N1，无流控 |
| 生成初始化函数 | `SYSCFG_DL_UART_maixcam_init()` |

当前 `UART_maixcam` 已经改为 115200。MaixCam 端程序也需要配置成相同波特率。

---

## 7. PWM / 舵机配置

当前 3 路 PWM 已经配置为 20 ms 周期，适合舵机 50 Hz 框架。

### 7.1 PWM_servo1

| 项目 | 当前配置 |
| --- | --- |
| SysConfig 实例 | `PWM_servo1` |
| 定时器 | `TIMA0` |
| 通道 2 | `PB12` / `TIMA0_CCP2` |
| Timer clock | 1 MHz |
| Prescale | 31 |
| Period | 20000 |
| 周期时间 | 20 ms / 50 Hz |
| Compare value | 1500 |
| 启动状态 | `DL_TIMER_STOP` |
| 生成初始化函数 | `SYSCFG_DL_PWM_servo1_init()` |

### 7.2 PWM_servo23

| 项目 | 当前配置 |
| --- | --- |
| SysConfig 实例 | `PWM_servo23` |
| 定时器 | `TIMA1` |
| 通道 0 | `PB04` / `TIMA1_CCP0` |
| 通道 1 | `PB05` / `TIMA1_CCP1` |
| Timer clock | 1 MHz |
| Prescale | 31 |
| Period | 20000 |
| 周期时间 | 20 ms / 50 Hz |
| Compare value | 1500 |
| 启动状态 | `DL_TIMER_STOP` |
| 生成初始化函数 | `SYSCFG_DL_PWM_servo23_init()` |

注意：现在 PWM 周期已经符合舵机 50 Hz 要求，当前 Compare value 为 1500，适合作为舵机中位初值。后续动作中使用约 1000~2000 的 Compare 值控制角度，并按机械安装进一步收窄安全范围。

---

## 8. 按键 / 输入 GPIO

当前 `GPIO_key` 配置了 3 个输入中断。

| 信号名 | GPIO | 方向 | 中断 | 极性 | 说明 |
| --- | --- | --- | --- | --- | --- |
| `PIN_key_1` | `PA24` | 输入 | 开启 | 上升沿 + 下降沿 | 可作为启动/任务按键输入 |
| `PIN_key_2` | `PA15` | 输入 | 开启 | 上升沿 + 下降沿 | 可作为任务切换/急停输入 |
| `PIN_key_3` | `PB24` | 输入 | 开启 | 上升沿 + 下降沿 | 可作为第三路按键或检测输入 |

当前生成代码中：

- `PA24`、`PA15` 使用 GPIOA 中断。
- `PB24` 使用 GPIOB 中断。

---

## 9. 蜂鸣器 GPIO

当前配置了 `GPIO_BUZZER`。

| 信号名 | GPIO | 方向 | 当前初始化状态 |
| --- | --- | --- | --- |
| `PIN_BUZZER` | `PA25` | 输出 | 清零后使能输出 |

如果使用有源蜂鸣器，当前 GPIO 输出即可控制开关。如果使用无源蜂鸣器，后续应改为 PWM 输出或用定时器翻转 GPIO 产生频率。

---

## 10. OLED 当前配置

当前工程只保留了 OLED 的 I2C 配置：

| 信号 | 外设 | 引脚 | 速度 |
| --- | --- | --- | --- |
| OLED SDA | I2C1 | `PB3` | 100 kHz |
| OLED SCL | I2C1 | `PB2` | 100 kHz |

当前 `empty.syscfg` 中没有配置 OLED 的 DC/RST/BLK GPIO，也没有单独 SPI_OLED 外设。因此当前更像是按 I2C OLED 方案配置。

---

## 11. 调试接口与系统时钟

### 11.1 SWD 调试接口

SysConfig 的 Board 建议解保留了调试接口：

| 信号 | 引脚 |
| --- | --- |
| SWCLK | `PA20` |
| SWDIO | `PA19` |

这两个引脚用于 XDS110/SWD 调试，开发阶段不建议占用。

### 11.2 系统时钟

| 项目 | 当前配置 |
| --- | --- |
| CPUCLK | 32 MHz |
| SYSCTL | `forceDefaultClkConfig = true` |
| HFXT | 关闭 |
| SYSPLL | 关闭 |
| ULPCLK divider | 1 |
| MCLK divider | 不分频 |

---

## 12. 与上一版相比的主要变化

1. `UART_motor` 已从 9600 更新为 115200。
2. `UART_maixcam` 已从 9600 更新为 115200。
3. `UART_Bluetooth`、`UART_motor`、`UART_maixcam` 三路 UART 现在统一为 115200 8N1。
4. `PWM_servo1` 和 `PWM_servo23` 仍保持 1 MHz 计数、20000 周期，即 20 ms / 50 Hz，引脚已修正为 PB12, PB04, PB05，Compare 初值已调整为 1500。
5. `GPIO_IMU` 中断脚仍为 `PA13`。
6. `GPIO_BUZZER` 仍为 `PA25`。
7. `PIN_key_3` 仍为 `PB24` 输入中断。

---

## 13. 当前仍建议优先复核的地方

1. 3 路 PWM 周期已正确到 50 Hz，Compare 初值已为 1500；后续需要结合舵机机械结构标定安全范围。
2. `SPI_IMU` 当前使用硬件 CS0=`PA2`，如果后续 IMU 驱动想手动控制 CS，可以改成普通 GPIO 片选。
3. 3 路 VL53L0X XSHUT 已配置，当前方向固定为前=PA22、右=PB20、左=PA21；后续实车安装后仍建议用单个遮挡测试复核方向。
4. MaixCam 端程序需要同步配置 115200，否则 UART2 会收不到正确数据。
5. 电机驱动板通信协议层仍需要在应用代码中实现 UART RX 中断、CRC16、Modbus 组帧和反馈解析。
