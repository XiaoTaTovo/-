# TI_Car 工作流与目录架构规范

更新时间：2026-06-18

本文用于防止多对话、vibecoding 和资料迁移导致工程混乱。所有新对话、驱动开发和文档整理都应先读本文，再读 `AGENTS.md`、`CONTEXT.md`、`TASKS.md`、`INBOX.md`、`OUTBOX.md`。

## 1. 两个 empty 工程目录的区别

### `empty_mspm0g3507/`

这是 TI SDK 示例模板目录，里面保留了多 IDE / 多编译器入口：

- `empty_mspm0g3507.c`：TI 空工程主文件示例，只调用 `SYSCFG_DL_init()`，主循环为空。
- `empty_mspm0g3507.syscfg`：原始空 SysConfig，仅有基础配置，不是当前实车主配置。
- `gcc/`、`ticlang/`、`iar/`、`keil/`：不同工具链的 projectspec / 工程文件。

定位：**模板和参考，不作为当前主工程开发入口**。不要删除，因为它保留了 TI 示例工程迁移信息；但不要把新驱动写进这里。

### `empty_mspm0g3507_nortos_ticlang/`

这是当前 CCS 导入后的主工程目录，使用 TI Clang 和 NoRTOS。

- `.project`、`.cproject`、`.ccsproject`：CCS/Eclipse 工程元数据。
- `empty_mspm0g3507.c`：当前主入口，仍是空主循环。
- `empty_mspm0g3507.syscfg`：当前主 SysConfig，已经配置 UART、I2C、SPI、PWM、GPIO。
- `Debug/syscfg/ti_msp_dl_config.c/h`：SysConfig 生成文件，只读核对，不手动改。
- `Debug/*.out`、`.map`、`.o`、`.d`：编译产物。
- `targetConfigs/MSPM0G3507.ccxml`：调试目标配置。

定位：**当前唯一主工程**。后续所有 DriverLib 硬件绑定、CCS 编译、SysConfig 生成，都以这里为准。

## 2. TI / CCS / SysConfig 的多模块引用逻辑

MSPM0 工程不是“手写所有初始化代码”的模式，而是：

1. 在 `.syscfg` 中配置外设、引脚、时钟、中断。
2. SysConfig 生成 `ti_msp_dl_config.c/h`。
3. 用户代码 `#include "ti_msp_dl_config.h"`。
4. `main()` 先调用 `SYSCFG_DL_init()`。
5. 各模块使用 `ti_msp_dl_config.h` 中的宏名调用 DriverLib。

例如当前主工程中：

- UART0 蓝牙/调试：`UART_Bluetooth_INST`
- UART1 电机：`UART_motor_INST`
- UART2 MaixCam：`UART_maixcam_INST`
- I2C0 测距：`I2C_VL53L0X_INST`
- I2C1 OLED：`I2C_OLED_INST`
- SPI0 IMU：`SPI_IMU_INST`
- 舵机 PWM：`PWM_servo1_INST`、`PWM_servo23_INST`
- VL53L0X XSHUT：`GPIO_VL53L0X_PIN_VL53L0X_1/2/3`

规则：

- 不手动改 `Debug/syscfg/ti_msp_dl_config.c/h`。
- 需要改外设名、引脚、波特率、PWM 周期时，只改 `.syscfg`。
- 如果 `.syscfg` 名称变化，所有驱动里引用的宏名都要同步检查。
- 执行对话不能自己猜宏名，必须读当前 `ti_msp_dl_config.h`。

## 3. 当前目录职责

### 根目录

- `AGENTS.md`：项目硬规则。
- `CONTEXT.md`：长期事实和已吸收结论。
- `TASKS.md`：任务看板、依赖关系、冲突边界。
- `INBOX.md`：执行对话回写摘要。
- `OUTBOX.md`：主控对话下发任务卡。

### `Docs/`

资料总仓，不直接参与 CCS 编译。

- `2026第三次积分赛.pdf`：赛题要求。
- `硬件pcb图.pdf`、`ti引脚图.png`、`ti引脚图2.png`：硬件和 PCB 依据。
- `MSPM0G3507_SysConfig_当前引脚配置汇总.md`：引脚与外设配置汇总。
- `md文档/`：项目工作文档和流程规范。
- `官方硬件驱动文件/`：厂家例程、模块资料、协议参考。

`Docs/官方硬件驱动文件/` 只能作为参考资料，不直接拷贝进主工程编译。原因是里面混有 Arduino、STM32、Keil、TI 示例、二进制固件和大量生成文件，平台和风格不统一。

### `Users/`

项目自写代码区，后续用于存放硬件驱动和应用层代码。

建议结构：

```text
Users/
  Drivers/
    Motor/
    Servo/
    OLED/
    VL53L0X/
    IMU/
    MaixCam/
    Buzzer/
    Key/
    Bluetooth/
  App/
    MotionControl/
    TaskStateMachine/
    Competition/
    Navigation/
  Common/
    Protocol/
    Math/
    RingBuffer/
```

规则：

- 新驱动优先放 `Users/Drivers/<Module>/`。
- 任务流程和导航策略放 `Users/App/`。
- 通用 CRC、环形缓冲、限幅、数据类型放 `Users/Common/`。
- 不要把厂家例程整包复制到 `Users/`；只能按需要移植最小代码。

### `MCP/`、`Projects/`、`Rules/`、`Skills/`、`WorkFlow/`

当前更像 AI 工作站模板目录，暂时保留，不参与 CCS 编译，也不作为嵌入式源码入口。后续如需整理，应先写任务卡，不要随手删除。

## 4. 当前硬件基线

主控：TI MSPM0G3507，LQFP-64(PM)。

当前主工程：`empty_mspm0g3507_nortos_ticlang/`

当前 SysConfig：`empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg`

当前已确认：

| 模块 | 外设 | 引脚/配置 |
| --- | --- | --- |
| VL53L0X I2C | I2C0 | SDA=PA28, SCL=PA31, 400 kHz |
| VL53L0X 前 | GPIO | XSHUT=PA22 / `PIN_VL53L0X_1` |
| VL53L0X 右 | GPIO | XSHUT=PB20 / `PIN_VL53L0X_2` |
| VL53L0X 左 | GPIO | XSHUT=PA21 / `PIN_VL53L0X_3` |
| OLED | I2C1 | SDA=PB3, SCL=PB2, 100 kHz |
| IMU ICM42688 | SPI0 | SCLK=PA11, MOSI=PB17, MISO=PA10, CS0=PA2, INT=PA13 |
| 蓝牙/调试 | UART0 | TX=PA0, RX=PA1, 115200 8N1 |
| 电机驱动板 | UART1 | TX=PA8, RX=PA9, 115200 8N1 |
| MaixCam | UART2 | TX=PB15, RX=PB16, 115200 8N1 |
| 舵机 1 | TIMA0 PWM | PB12, 20 ms / 50 Hz, Compare=1500 |
| 舵机 2 | TIMA1 PWM | PB4, 20 ms / 50 Hz, Compare=1500 |
| 舵机 3 | TIMA1 PWM | PB5, 20 ms / 50 Hz, Compare=1500 |
| 蜂鸣器 | GPIO | PA25 |
| 按键 | GPIO INT | PA24, PA15, PB24 |
| SWD | DEBUGSS | PA19/PA20 保留 |

注意：旧引脚汇总文档中 PWM Compare 仍可能写 20000，当前实际 `.syscfg` 已是 1500，应以后者为准。

## 5. 已收集资料的初步判断

### 电机驱动板

资料显示驱动板固件支持：

- 设置四路电机速度。
- 驱动板内部自动速度闭环。
- 调整驱动板速度环 PID。
- 读取编码器值和速度。

因此主控 MSPM0 的第一阶段策略应是：**通过 UART1 发送目标速度和 PID 参数，不在主控里重复做电机底层速度闭环**。主控后续可以做更外层的运动控制，例如直行距离、转角、路径跟踪。

已看到协议特征：

- 从站地址：`0x0A`
- 常见功能码：`0x06` 写单寄存器，`0x10` 写多寄存器，`0x03` 读保持寄存器响应
- CRC：Modbus CRC16，低字节先发
- 设置闭环：写寄存器 `0x0008 = 0x0001`
- 写四轮速度：起始寄存器 `0x0000`，连续 4 个寄存器
- 清/读编码器和 PID 寄存器需要进一步从资料中固化成协议表

注意：STM32 参考例程中存在重复定义变量等问题，只能提炼协议，不要原样搬运。

### 蓝牙 HC-05 / VOFA+

当前 UART0 已规划为蓝牙/调试口，适合接 HC-05。

建议用途：

- 输出 VOFA+ 可解析的调试数据，例如速度、距离、角度、PID 误差。
- 接收上位机调参命令，例如调整外层运动控制 PID 或转向参数。
- 不建议把高频、大量日志和关键实时控制混在一起，避免 UART0 堵塞影响控制周期。

参考链接：`https://wiki.lckfb.com/zh-hans/tmx-mspm0g3507/module/rf/hc05-bluetooth-module.html`

### MaixCam UART2

当前 MaixCam 协议图已在 `Docs/官方硬件驱动文件/通信协议Gemini设计的，看能否直接使用.png` 中确认，后续 T5 按该协议实现，不再视为“协议缺失”。

协议基线：

- UART2，115200 8N1。
- MSPM0 为 Master，MaixCam 为 Slave；主控查询后，MaixCam 回复当前视觉结果。
- 主控命令帧固定 6 字节：`55 AA cmd reserved checksum EE`。
- 命令码：`0x01` 找动物，`0x02` 找出口数字，`0x00` 待机休眠。
- 命令帧校验和：`cmd + reserved` 的低 8 位。
- MaixCam 反馈帧固定 8 字节：`55 AA 11 target_id x_offset y_offset checksum EE`。
- `target_id=0` 表示未识别，`1~3` 表示动物代号，`10~13` 表示出口数字代号。
- `x_offset` / `y_offset` 为 `int8_t`，范围 `-100~100`，表示相对画面中心的百分比偏差。
- 反馈帧校验和：`Byte2` 到 `Byte5` 之和的低 8 位。

注意：这张图是协议设计依据；上板联调时仍需用 MaixCam 端实际程序或串口助手确认发送端完全按此协议实现。

### OLED

当前参考 `OLED.c` 的初始化序列高度符合 SSD1306 128x64 I2C 屏：

- I2C 8-bit 地址 `0x78`，对应 7-bit 地址 `0x3C`。
- 初始化包含 `0xA8 0x3F`，说明 64 行。
- 包含 `0x8D 0x14` 电荷泵，SSD1306 常见。
- 代码中明确提示：如果是 1.3 寸 SH1106，列地址可能需要 `X += 2`。

判断 OLED 型号的方法：

1. 看商品页或丝印：0.96 寸 128x64 常见 SSD1306；1.3 寸常见 SH1106。
2. 用 I2C 扫描确认地址，常见 `0x3C` 或 `0x3D`。
3. 烧 SSD1306 初始化显示满屏/边框：如果整体正常，多半是 SSD1306。
4. 如果画面横向偏 2 列、边缘异常，尝试 SH1106 的列偏移。
5. 不要只靠地址判断，因为 SSD1306/SH1106 都可能是 `0x3C`。

### VL53L0X

当前三个 XSHUT 方向已确认：

- 前：PA22 / `PIN_VL53L0X_1`
- 右：PB20 / `PIN_VL53L0X_2`
- 左：PA21 / `PIN_VL53L0X_3`

默认 I2C 地址通常是 `0x29`。多模块同总线时必须通过 XSHUT 逐个上电并改地址，不能三个模块同时以默认地址上电通信。

### ICM42688

资料中 Arduino 示例确认：

- `WHO_AM_I` 寄存器：`0x75`
- 期望值：`0x47`
- 常见 I2C 地址：`0x68` 或 `0x69`
- 当前项目使用 SPI0，不走 I2C；应参考 SPI 示例和数据手册。

当前 SysConfig 为 SPI0 POL0/PHA0、8 MHz、硬件 CS0=PA2。后续驱动要先读 `WHO_AM_I` 验证通信。

### 舵机

已收集参数：

- 工作电压：3.6 V ~ 4.8 V
- 标准信号：1000 ~ 2000 us
- 工作角度：90 度
- 死区：3 us
- 电流：小于 350 mA

当前 50 Hz / 20 ms / Compare=1500 的基线合理。驱动层应默认限制在 1000~2000 us，机械装配后再收窄安全范围。

## 6. 后续开发顺序

1. 先完成 `Users/` 基础目录和 CCS 纳入方式。
2. 再做最小可测驱动：Buzzer、Key、Servo、OLED。
3. 再做通信驱动：Motor UART、Bluetooth UART、MaixCam UART。
4. 再做复杂传感器：VL53L0X 多地址、ICM42688 SPI。
5. 最后做 MotionControl、Competition、Navigation。

原则：每个模块先做到“可单独测试”，再接入任务状态机。

## 7. 执行对话边界

- 执行对话只能领取 `OUTBOX.md` 中一个任务。
- 如果任务要新增源码，优先写入 `Users/`。
- 如果任务要改 CCS 工程纳入路径，必须先说明修改哪些工程文件。
- 如果发现资料和 SysConfig 冲突，暂停代码实现，先回写 `INBOX.md`。
- 如果参考厂家代码，必须在回写中说明：参考了哪个文件、复用了什么思路、没有直接搬运什么。
