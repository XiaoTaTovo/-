# TI_Car CCS / SysConfig 保姆级上手

本文用于帮助第一次使用 CCS / SysConfig 配置 TI_Car 工程的人，理解“文件在哪里、各自干什么、下一步到底点哪里”。

当前项目目标芯片：

- MCU：MSPM0G3507
- Package：LQFP-64(PM)
- 工具链：CCS + SysConfig + DriverLib
- 当前主任务：T1 - SysConfig / CCS 基线核对与同步

---

## 1. 你现在已经做对了什么

如果你在 CCS 里看到类似界面：

- 左侧是 Project Explorer / 资源管理器
- 中间打开了 `empty_mspm0g3507.syscfg`
- SysConfig 左侧有 `MSPM0 DRIVER LIBRARY`
- 能看到 `GPIO`、`I2C`、`SPI`、`UART`、`TIMER - PWM`
- 右侧有 `Problems` 和 `Generated Files`
- 右下角有 `MSPM0G3507 (Device) LQFP-64(PM)`

说明你已经成功进入 SysConfig 图形配置界面。

之前弹出的错误：

```text
Expected option but got "D:\...\empty_mspm0g3507.syscfg"
Options start with a leading "--" prefix
```

不是配置错误，而是你在 Windows 文件夹里直接双击了 `.syscfg`，导致系统把它交给了 SysConfig 命令行工具。正确做法是：在 CCS 工程里打开 `.syscfg`。

现在你已经在正确界面，不需要再处理这个错误。

---

## 2. 当前项目核心文件地图

### 2.1 项目总目录

路径：

```text
D:\01_Workspace\12_Dev_Projects\AllCode\TI\TI_Car
```

用途：

- 放整个 TI_Car 项目的工程、文档、任务记录、硬件资料。
- 这里不是一个单独的 CCS 工程，而是项目总仓库。

重要文件：

| 文件 | 用途 | 是否手动改 |
| --- | --- | --- |
| `AGENTS.md` | 项目规则，规定用 CCS、SysConfig、DriverLib，不手改生成文件 | 可以改，但要谨慎 |
| `CONTEXT.md` | 项目当前上下文，记录现在做到哪一步 | 可以改 |
| `TASKS.md` | 项目任务看板，T1/T2/T3 等任务状态 | 可以改 |
| `INBOX.md` | 执行结果回写收件箱 | 可以改 |
| `OUTBOX.md` | 任务下发箱，当前 T1 在这里 | 可以改 |
| `MSPM0G3507_SysConfig_当前引脚配置汇总.md` | 目标外设和引脚规划表 | 可以改，但先核对 |
| `T1_SysConfig_CCS_Baseline_Prompt.md` | T1 任务说明 | 可以看，通常不改 |
| `2026第三次积分赛.pdf` | 比赛资料 | 不改 |
| `硬件pcb图.pdf` | 硬件 PCB 资料 | 不改 |

### 2.2 TI 原始空工程模板

路径：

```text
D:\01_Workspace\12_Dev_Projects\AllCode\TI\TI_Car\empty_mspm0g3507
```

用途：

- 这是从 TI SDK 示例里复制来的空工程模板。
- 它更像“原始备份”或“空杯模板”。
- 不建议直接在这里长期开发。

重要内容：

| 文件/目录 | 用途 |
| --- | --- |
| `empty_mspm0g3507.c` | 空工程 main 文件，只调用 `SYSCFG_DL_init()` |
| `empty_mspm0g3507.syscfg` | 原始 SysConfig 配置文件，目前基本为空 |
| `ticlang/empty_mspm0g3507_nortos_ticlang.projectspec` | CCS 导入工程用的工程描述文件 |
| `gcc/` / `iar/` / `keil/` | 其他工具链示例，不要删 |

### 2.3 当前真正操作的 CCS 工程

路径：

```text
D:\01_Workspace\12_Dev_Projects\AllCode\TI\TI_Car\empty_mspm0g3507_nortos_ticlang
```

用途：

- 这是你通过 CCS 导入 `projectspec` 后生成的实际工程。
- 后续 SysConfig 配置、编译、下载调试，优先围绕这个目录。

重要内容：

| 文件/目录 | 用途 | 是否手动改 |
| --- | --- | --- |
| `empty_mspm0g3507.syscfg` | 外设、引脚、时钟、PWM、UART、I2C、SPI 配置源文件 | 通过 SysConfig 图形界面改 |
| `empty_mspm0g3507.c` | 当前 main 程序入口 | 以后写代码时会改 |
| `Debug/` | 编译输出目录，后续会出现 `syscfg/` 和目标文件 | 不手改 |
| `targetConfigs/MSPM0G3507.ccxml` | XDS110 / SWD 调试连接配置 | 一般不改 |
| `.project` | Eclipse / CCS 工程描述 | 不手改 |
| `.cproject` | C/C++ 编译配置 | 不手改 |
| `.ccsproject` | CCS 工程配置 | 不手改 |
| `.settings/` | CCS 设置 | 不手改 |

### 2.4 TI 工具安装目录

MSPM0 SDK：

```text
C:\ti\mspm0_sdk_2_09_00_01
```

用途：

- DriverLib 源码和头文件
- MSPM0 示例工程
- SysConfig 需要的产品元数据
- 芯片支持文件

SysConfig 工具：

```text
C:\ti\sysconfig_1.25.0
```

用途：

- CCS 调用它打开 `.syscfg`
- 根据 `.syscfg` 生成 `ti_msp_dl_config.c/h`

平时不要手动改这两个安装目录。

---

## 3. 核心思路：SysConfig 到底在干什么

你可以把 SysConfig 理解成“外设初始化代码生成器”。

你在图形界面里做三件事：

1. 选择要用的外设模块，例如 UART、I2C、PWM、SPI、GPIO。
2. 给每个外设填写参数，例如 UART 波特率、I2C 速度、PWM 周期。
3. 给每个外设分配引脚，例如 UART0 TX 用 PA0，RX 用 PA1。

然后 SysConfig 自动生成：

- `ti_msp_dl_config.c`
- `ti_msp_dl_config.h`
- linker / compiler 辅助文件

你的 C 程序里只需要：

```c
#include "ti_msp_dl_config.h"

int main(void)
{
    SYSCFG_DL_init();

    while (1) {
    }
}
```

`SYSCFG_DL_init()` 会调用 SysConfig 生成的初始化代码，把外设配置好。

所以当前阶段最重要的是：

- 不直接写寄存器。
- 不手动改 `ti_msp_dl_config.c/h`。
- 所有外设、引脚、时钟、PWM、UART、I2C、SPI 先在 `.syscfg` 里配好。

---

## 4. SysConfig 界面的“点三下”规律

每添加一个外设，基本都是同一套动作：

1. 在左侧模块列表找到模块，点右边的 `+`。
2. 在右侧把实例名改成项目规划名。
3. 设置外设编号、参数和引脚。
4. 看右上角 `Problems` 是否还是 0。
5. 按 `Ctrl + S` 保存。

例如 UART：

```text
COMMUNICATIONS -> UART -> 点 +
改实例名
选 UART0 / UART1 / UART2
填 115200 8N1
分配 TX/RX 引脚
看 Problems
保存
```

你不用一次全部配完。建议每配一个外设就保存一次。

---

## 5. 推荐配置顺序

当前项目建议顺序：

1. UART
2. I2C
3. PWM
4. SPI
5. GPIO
6. 保存并 Build Project
7. 核对生成文件和 Problems

原因：

- UART 最适合后续调试输出和通信联调。
- I2C / SPI 是传感器基础总线。
- PWM 涉及定时器资源，需要早一点锁定。
- GPIO 最后配置，避免普通 GPIO 先占住本该给外设复用的引脚。

---

## 6. UART 保姆级配置

目标配置：

| 实例名 | 外设 | TX | RX | 参数 |
| --- | --- | --- | --- | --- |
| `UART_Bluetooth` | UART0 | PA0 | PA1 | 115200 8N1 |
| `UART_motor` | UART1 | PA8 | PA9 | 115200 8N1 |
| `UART_maixcam` | UART2 | PB15 | PB16 | 115200 8N1 |

操作步骤：

1. 在 SysConfig 左侧找到 `COMMUNICATIONS`。
2. 展开后找到 `UART`。
3. 点 `UART` 右侧的 `+`。
4. 右侧会出现一个新的 UART 实例。
5. 把实例名改成 `UART_Bluetooth`。
6. 找到外设选择项，把 Peripheral 选成 `UART0`。
7. 找到 Baud Rate，填 `115200`。
8. 数据格式保持常用默认：8 data bits，No parity，1 stop bit，No flow control。
9. 在 Pins / PinMux 区域，把 TX 分配到 `PA0`，RX 分配到 `PA1`。
10. 看右上角 `Problems` 是否没有错误。
11. 按 `Ctrl + S` 保存。

第二路重复：

1. 再点一次 `UART` 右侧的 `+`。
2. 实例名：`UART_motor`
3. Peripheral：`UART1`
4. Baud Rate：`115200`
5. TX：`PA8`
6. RX：`PA9`
7. 保存。

第三路重复：

1. 再点一次 `UART` 右侧的 `+`。
2. 实例名：`UART_maixcam`
3. Peripheral：`UART2`
4. Baud Rate：`115200`
5. TX：`PB15`
6. RX：`PB16`
7. 保存。

检查点：

- 三个 UART 外设不能都选 UART0。
- TX/RX 不要反。
- MaixCam 和电机驱动板也要设置成 115200。

---

## 7. I2C 保姆级配置

目标配置：

| 实例名 | 外设 | SDA | SCL | 速度 | 用途 |
| --- | --- | --- | --- | --- | --- |
| `I2C_VL53L0X` | I2C0 | PA28 | PA31 | 400 kHz | 测距 |
| `I2C_OLED` | I2C1 | PB3 | PB2 | 100 kHz | OLED |

VL53L0X I2C0：

1. 左侧 `COMMUNICATIONS -> I2C`。
2. 点 `I2C` 右侧的 `+`。
3. 实例名改成 `I2C_VL53L0X`。
4. Mode 选择 Controller。
5. Peripheral 选择 `I2C0`。
6. Bus Speed 选择或填写 `400 kHz`。
7. SDA 选择 `PA28`。
8. SCL 选择 `PA31`。
9. 保存。

OLED I2C1：

1. 再点一次 `I2C` 右侧的 `+`。
2. 实例名改成 `I2C_OLED`。
3. Mode 选择 Controller。
4. Peripheral 选择 `I2C1`。
5. Bus Speed 选择或填写 `100 kHz`。
6. SDA 选择 `PB3`。
7. SCL 选择 `PB2`。
8. 保存。

检查点：

- I2C0 给 VL53L0X，I2C1 给 OLED。
- I2C 总线需要上拉电阻，很多模块板自带，但最终要按硬件确认。

---

## 8. PWM / 舵机保姆级配置

目标配置：

| 实例名 | Timer | 通道 | 引脚 | 周期 | 初始脉宽建议 |
| --- | --- | --- | --- | --- | --- |
| `PWM_servo1` | TIMA0 | CCP2 | PB12 | 20 ms / 50 Hz | 1500 us |
| `PWM_servo23` | TIMA1 | CCP0 | PB04 | 20 ms / 50 Hz | 1500 us |
| `PWM_servo23` | TIMA1 | CCP1 | PB05 | 20 ms / 50 Hz | 1500 us |

注意：

- 规划文档里写过 Compare=20000，但这不适合作为舵机中位。
- 舵机常用脉宽约 1000-2000 us。
- 中位建议 1500 us。
- 如果 SysConfig 用 duty percent 表示，1500 us / 20000 us = 7.5%。
- 如果当前 PWM 模式是 `Edge-aligned Down Counting`，SysConfig 的 `Counter Compare Value` 与高电平宽度通常是反向关系。此时不要只看 Compare 数值，要看 `Actual Duty Cycle (%)`。1500 us 中位应让 `Actual Duty Cycle` 约为 `7.5%`。
- 在当前界面中，若 `Period = 20000` 且使用 `Edge-aligned Down Counting`，中位 1500 us 可先填 `Counter Compare Value = 18500`，因为 `20000 - 1500 = 18500`。1000 us 对应约 `19000`，2000 us 对应约 `18000`。
- 当前 CCS / SysConfig 界面里 `Timer Clock Divider` 最高可能只有 `Divide by 8`。这时不要找 `Divide by 32`，而是用两级分频：`Timer Clock Divider = Divide by 8`，`Timer Clock Prescale = 4`，使 `32 MHz / 8 / 4 = 1 MHz`。

PWM_servo1：

1. 左侧找到 `TIMERS -> TIMER - PWM`。
2. 点 `TIMER - PWM` 右侧的 `+`。
3. 实例名改成 `PWM_servo1`。
4. Timer / Peripheral 选择 `TIMA0`。
5. `Timer Clock Source` 保持 `BUSCLK`。
6. `Timer Clock Divider` 选择 `Divide by 8`。
7. `Timer Clock Prescale` 填 `4`，确认 `Calculated Clock Frequency (Hz)` 约为 `1000000`。
8. `PWM Period Count` 设置为 `20000`，确认 `Calculated PWM Frequency (Hz)` 约为 `50`。
9. `PWM Channel(s)` 只选择 `PWM Channel 2`。
10. 在 `PWM Channel 2` 中，`Initial Value` 选 `Low`，`Counter Compare Value` 先填 `18500`，确认 `Actual Duty Cycle (%)` 约为 `7.5`。
11. 在 `PinMux` 中，`Capture/Compare Pin 2` 选择 `PB12`。
12. 保存。

PWM_servo23：

1. 再点一次 `TIMER - PWM` 右侧的 `+`。
2. 实例名改成 `PWM_servo23`。
3. Timer / Peripheral 选择 `TIMA1`。
4. `Timer Clock Source` 保持 `BUSCLK`。
5. `Timer Clock Divider` 选择 `Divide by 8`。
6. `Timer Clock Prescale` 填 `4`，确认 `Calculated Clock Frequency (Hz)` 约为 `1000000`。
7. `PWM Period Count` 设置为 `20000`，确认 `Calculated PWM Frequency (Hz)` 约为 `50`。
8. `PWM Channel(s)` 选择 `PWM Channel 0, PWM Channel 1`。
9. 在 `PWM Channel 0` 中，`Initial Value` 选 `Low`，`Counter Compare Value` 先填 `18500`，确认 `Actual Duty Cycle (%)` 约为 `7.5`。
10. 在 `PWM Channel 1` 中，`Initial Value` 选 `Low`，`Counter Compare Value` 先填 `18500`，确认 `Actual Duty Cycle (%)` 约为 `7.5`。
11. 在 `PinMux` 中，`Capture/Compare Pin 0` 选择 `PB04`。
12. 在 `PinMux` 中，`Capture/Compare Pin 1` 选择 `PB05`。
13. 保存。

检查点：

- TIMA0 和 TIMA1 不要混。
- PB04 / PB05 的 0 不影响含义，文档里 `PB04` 和界面里 `PB4` 通常是同一个脚。
- 50 Hz / 20 ms 是舵机关键参数。

---

## 9. SPI / IMU 保姆级配置

目标配置：

| 实例名 | 外设 | SCLK | MOSI/PICO | MISO/POCI | CS | 参数 |
| --- | --- | --- | --- | --- | --- | --- |
| `SPI_IMU` | SPI0 | PA11 | PB17 | PA10 | PA2 | 8 MHz, Mode 0, 8 bit |

### 9.1 界面参数解释

| 界面字段 | 含义 | 我们常用值 |
| --- | --- | --- |
| `Mode Select` | SPI 角色，谁发时钟 | `Controller` |
| `Target Bit Rate (Hz)` | 目标 SPI 时钟 | `8000000` |
| `Calculated Bit Rate` | 实际算出来的 SPI 时钟 | 只看，不手改 |
| `Calculated Error (%)` | 目标和实际的误差 | 越小越好 |
| `Frame Format` | SPI 传输格式 | `Motorola 4-wire` |
| `Clock Polarity` | 时钟空闲时是高还是低 | `Low` |
| `Phase` | 在哪一个边沿采样数据 | `Data captured on first clock edge` |
| `Frame Size (bits)` | 每帧多少位 | `8` |
| `Bit Order` | 先发高位还是低位 | `MSB` |
| `Chip Select` | 片选方式 | `CS0` |

### 9.2 这些词怎么理解

- `Controller` 就是 SPI 主机，MSPM0 主动发时钟。
- `Target` 就是 SPI 从机，被动等主机来访问。
- `MSB` 是 Most Significant Bit，意思是先发最高位。
- `LSB` 就是先发最低位。
- `Mode 0` 一般等价于 `CPOL=0` + `CPHA=0`，也就是时钟空闲低电平、在第一个边沿采样。
- `Motorola 4-wire` 是常见标准 SPI，包含 SCLK、MOSI、MISO、CS 四根线。

### 9.3 你这版界面为什么没直接写 Mode 0 和 MSB first

这版 SysConfig 把它拆开写了：

- `Clock Polarity`
- `Phase`
- `Bit Order`

所以你要这样对应：

- `Mode 0` = `Clock Polarity: Low` + `Phase: Data captured on first clock edge`
- `MSB` = `Bit Order: MSB`

操作步骤：

1. 左侧 `COMMUNICATIONS -> SPI`。
2. 点 `SPI` 右侧的 `+`。
3. 实例名改成 `SPI_IMU`。
4. Mode 选择 Controller。
5. Peripheral 选择 `SPI0`。
6. Frame format 选择 Motorola 4-wire。
7. `Clock Polarity` 选 `Low`。
8. `Phase` 选 `Data captured on first clock edge`。
9. `Frame Size (bits)` 选 `8`。
10. `Bit Order` 选 `MSB`。
11. `Target Bit Rate (Hz)` 填 `8000000`。
12. `SCLK` 选择 `PA11`。
13. `PICO / MOSI` 选择 `PB17`。
14. `POCI / MISO` 选择 `PA10`。
15. `CS0` 选择 `PA2`。
16. 保存。

检查点：

- ICM-42688 的 SPI Mode 后续还要按模块手册确认。
- 如果以后驱动想手动控制片选，可以把 PA2 改成普通 GPIO，但当前先按硬件 CS0 配。

---

## 10. GPIO 保姆级配置

GPIO 建议最后配置。

这版 SysConfig 里，GPIO 输出初始电平通常不直接写 `Low/High`：

- `Initial Value = Cleared` 表示初始低电平，也就是 `Low`。
- `Initial Value = Set` 表示初始高电平，也就是 `High`。

### 10.1 VL53L0X XSHUT 输出

目标：

| 实例名 | 引脚名 | 引脚 | 方向 | 初始状态 |
| --- | --- | --- | --- | --- |
| `GPIO_VL53L0X` | `PIN_VL53L0X_1` | PA22 | 输出 | Low |
| `GPIO_VL53L0X` | `PIN_VL53L0X_2` | PB20 | 输出 | Low |
| `GPIO_VL53L0X` | `PIN_VL53L0X_3` | PA21 | 输出 | Low |

操作：

1. 左侧 `SYSTEM -> GPIO`。
2. 点 `GPIO` 右侧的 `+`。
3. 实例名改成 `GPIO_VL53L0X`。
4. 添加 3 个 GPIO output pin。
5. 分别命名为 `PIN_VL53L0X_1`、`PIN_VL53L0X_2`、`PIN_VL53L0X_3`。
6. 分别绑定 `PA22`、`PB20`、`PA21`。
7. Direction 选 Output。
8. Initial output state 选 `Cleared`。
9. 保存。

### 10.2 IMU 中断输入

目标：

| 实例名 | 引脚名 | 引脚 | 方向 | 中断 |
| --- | --- | --- | --- | --- |
| `GPIO_IMU` | `PIN_IMU` | PA13 | 输入 | 上升沿 |

操作：

1. 再添加一个 GPIO 实例。
2. 实例名改成 `GPIO_IMU`。
3. 添加 input pin，命名 `PIN_IMU`。
4. 绑定 `PA13`。
5. Direction 选 Input。
6. Enable Interrupt。
7. Interrupt Edge 选 Rising Edge。
8. 保存。

### 10.3 按键 / 输入中断

目标：

| 实例名 | 引脚名 | 引脚 | 中断 |
| --- | --- | --- | --- |
| `GPIO_key` | `PIN_key_1` | PA24 | 双边沿 |
| `GPIO_key` | `PIN_key_2` | PA15 | 双边沿 |
| `GPIO_key` | `PIN_key_3` | PB24 | 双边沿 |

操作：

1. 再添加一个 GPIO 实例。
2. 实例名改成 `GPIO_key`。
3. 添加 3 个 input pin。
4. 分别命名 `PIN_key_1`、`PIN_key_2`、`PIN_key_3`。
5. 分别绑定 `PA24`、`PA15`、`PB24`。
6. Enable Interrupt。
7. Interrupt Edge 选 Both Edges 或 Rising + Falling。
8. 保存。

### 10.4 蜂鸣器输出

目标：

| 实例名 | 引脚名 | 引脚 | 方向 | 初始状态 |
| --- | --- | --- | --- | --- |
| `GPIO_BUZZER` | `PIN_BUZZER` | PA25 | 输出 | Low |

操作：

1. 再添加一个 GPIO 实例。
2. 实例名改成 `GPIO_BUZZER`。
3. 添加 output pin，命名 `PIN_BUZZER`。
4. 绑定 `PA25`。
5. Initial output state 选 `Cleared`。
6. 保存。

检查点：

- 如果蜂鸣器是有源蜂鸣器，GPIO 输出控制开关即可。
- 如果蜂鸣器是无源蜂鸣器，后续可能要改成 PWM 或定时器翻转。

---

## 11. 保存、生成、编译怎么做

每配置完一个模块：

1. 按 `Ctrl + S` 保存 `.syscfg`。
2. 看右侧 `Problems`。
3. 如果有红色错误，先不要继续配下一个模块。

全部配置完后：

1. 顶部菜单点 `Project`。
2. 点 `Build Project`。
3. 等编译完成。
4. 左侧工程目录里查看 `Debug`。
5. 正常情况下，编译后会生成 SysConfig 相关文件。

右侧 `Generated Files` 面板里能看到将会生成的文件，例如：

| 文件 | 作用 |
| --- | --- |
| `ti_msp_dl_config.c` | SysConfig 生成的外设初始化实现 |
| `ti_msp_dl_config.h` | SysConfig 生成的宏、句柄、声明 |
| `device.opt` | 编译器选项 |
| `device_linker.cmd` | 链接命令文件 |
| `device.cmd.genlibs` | DriverLib 链接库引用 |

这些文件都不要手动修改。

---

## 12. 当前必须避开的坑

1. 不要占用 `PA19` / `PA20`。
   - 它们是 SWD 调试接口。
   - 占了之后可能无法下载和调试。

2. 不要在 Windows 文件夹里双击 `.syscfg`。
   - 要在 CCS 工程里打开。

3. 不要手改 `ti_msp_dl_config.c/h`。
   - 下次 SysConfig 生成会覆盖。

4. 不要先写 Servo / Motor / OLED / VL53L0X 驱动。
   - 先把 `.syscfg` 配好，生成宏名稳定后再写。

5. 不要看到汇总文档就以为工程已经配置完成。
   - 当前实际 `.syscfg` 仍需要和汇总文档同步。

---

## 13. 最小上手路线

如果你现在只想知道“接下来点什么”，按这个走：

1. 当前已经打开 `empty_mspm0g3507.syscfg`。
2. 点左侧 `COMMUNICATIONS -> UART` 右侧的 `+`。
3. 建第一个实例 `UART_Bluetooth`。
4. 选 `UART0`。
5. 填 `115200`。
6. 设 TX=`PA0`，RX=`PA1`。
7. 看 `Problems` 是否为 0。
8. `Ctrl + S` 保存。
9. 再重复两次，配置 `UART_motor` 和 `UART_maixcam`。
10. UART 配完后再继续 I2C。

建议每次只配一个实例。配完截图给我，我帮你检查右侧有没有冲突，再继续下一个。

---

## 14. 最终验收标准

T1 完成时应满足：

- `.syscfg` 里包含规划的 UART、I2C、PWM、SPI、GPIO。
- 右侧 `Problems` 没有红色错误。
- `PA19` / `PA20` 仍保留给 SWD。
- `Project -> Build Project` 能编译通过。
- 生成 `ti_msp_dl_config.c/h`。
- 汇总文档和实际 `.syscfg` 能对应起来。

完成 T1 之后，才建议进入：

- T2：整理模块目录
- T3：Servo 舵机驱动
- T4：UART 电机通信
- T5：MaixCam 通信
- T6：VL53L0X 测距
- T7：OLED 显示
