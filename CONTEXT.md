# TI_Car 项目上下文

## 项目目标

本项目用于开发 2026 年第三次积分赛智能物流小车，主控为 TI MSPM0G3507，主力开发环境为 Code Composer Studio（CCS）。

项目重点包括：

- MSPM0G3507 固件开发
- SysConfig 外设配置
- DriverLib 驱动开发
- 电机、舵机、测距、IMU、OLED、MaixCam 通信
- 比赛任务流程与小车运动控制

## 当前状态

当前主工程已切换为 `empty_mspm0g3507_nortos_ticlang/`。这是 CCS 导入后的 TI Clang / NoRTOS 工程，已经完成主要 SysConfig 外设配置并生成 `Debug/syscfg/ti_msp_dl_config.c/h`。

旧目录 `empty_mspm0g3507/` 是 TI SDK 空工程模板，保留用于参考，不作为当前开发入口。

当前 `empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.c` 已接入 `Users_Init()` 和 `Users_Task()` 空壳，后续自写代码优先放入 `Users/`。

当前已有基础模块代码：

- `Users/Drivers/Motor/`
- `Users/Drivers/VL53L0X/`
- `Users/Drivers/OLED/`
- `Users/Common/ti_car_types.h`

## 2026-06-08 调度校正

当前项目进入并行推进阶段，Codex 主对话负责总体调度、任务拆分、冲突控制和验收口径；具体执行任务可以拆到独立对话中完成。

已发现一个必须优先处理的基线矛盾：

- 根目录存在 `MSPM0G3507_SysConfig_当前引脚配置汇总.md`，内容描述了一套完整的 GPIO、UART、I2C、SPI、PWM 配置。
- 当前实际存在的 `empty_mspm0g3507/empty_mspm0g3507.syscfg` 只包含基础 `SYSCTL`、`ProjectConfig`、`Board` 配置，尚未看到这些外设模块写入。

因此今天最重要的任务不是直接写业务驱动，而是先完成 T1：核对并冻结 SysConfig / CCS 工程基线。只有当 `.syscfg`、生成文件、引脚汇总文档三者一致后，Servo、Motor、MaixCam、VL53L0X、OLED 等驱动才可以进入硬件绑定实现。

## 2026-06-18 INBOX / OUTBOX 协作升级

项目配置已升级为“主控对话 + 执行对话”的协作模式：

- `TASKS.md` 继续作为任务看板和冲突控制中心。
- `OUTBOX.md` 用于主控对话下发任务卡，执行对话从这里领取单个任务。
- `INBOX.md` 用于执行对话回写结果摘要，主控对话从这里吸收结论并更新上下文。

当前建议先通过 `OUTBOX.md` 下发 `T1 - SysConfig / CCS 基线核对与同步`，因为该任务是后续所有硬件驱动任务的前置条件。

## 2026-06-18 T1 / T8 结果吸收

T1 已完成并形成新的工程基线：

- 当前主工程目录是 `empty_mspm0g3507_nortos_ticlang/`，不是旧模板目录 `empty_mspm0g3507/`。
- 当前主 `.syscfg` 是 `empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg`。
- SysConfig 已配置 UART0/1/2、I2C0/1、SPI0、TIMA0/TIMA1 PWM、VL53L0X XSHUT GPIO、IMU 中断、按键中断、蜂鸣器 GPIO。
- 已生成 `empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.c/h`，并已生成 `.out` 等编译产物，说明 SysConfig 生成链路和 CCS 编译链路已跑通。
- 后续硬件绑定代码必须以当前生成的 `ti_msp_dl_config.h` 宏名为准；若再改 SysConfig 名称，需要同步更新驱动引用。

T8 已完成队友 `contest-3` 代码只读审阅：

- 队友代码本质是“任务层 + 4x4 栅格地图/BFS 规划层”骨架，不是完整实车工程。
- 可复用的是 `RobotNav` 状态结构、方向枚举、边阻塞同步、访问标记、BFS 第一方向输出、任务 1/任务 2 的高层流程。
- 不可直接复用的是 `motion_*` 和 `sensor_*` 占位函数，必须改接 TI_Car 的 `MotionControl`、`Motor`、`IMU`、`VL53L0X` 等适配层。
- 后续应新增比赛任务/导航接轨任务，把队友纯逻辑接到本项目应用层，而不是直接搬进底层驱动。

## 2026-06-18 T2 / T4 / T6 / T7 / T11 结果吸收

T2 已完成基础工程骨架：

- `Users/` 已建立 `Drivers/`、`App/`、`Common/` 三层结构。
- `Drivers/` 下包含 Motor、Servo、OLED、VL53L0X、IMU、MaixCam、Buzzer、Key、Bluetooth。
- `App/` 下包含 MotionControl、TaskStateMachine、Competition、Navigation。
- `Common/` 下包含 Protocol、Math、RingBuffer，并新增 `ti_car_types.h`。
- 主工程已通过 CCS linked folder 引入 `Users/`，并在 `empty_mspm0g3507.c` 中接入空壳 `Users_Init()` / `Users_Task()`。
- 需要在 CCS 中刷新或重新 Build，让 `Debug/` 自动生成 makefile 纳入 linked source。

T4 已完成电机驱动板 UART1 通信基础层：

- 已新增 `Users/Drivers/Motor/Motor.h`、`Motor.c`、`Motor_Protocol.md`。
- 固化协议特征：站号 `0x0A`、Modbus CRC16、低字节先发、功能码 `0x06/0x10/0x03`。
- 当前接口包括闭环使能、原始多通道速度、左右轮速度、停车、编码器清零、寄存器读取、PID 写入、字节级接收解析状态机。
- 仍需实车确认左右轮与 A-D 通道映射、速度单位、最大安全速度、正反方向和读寄存器语义。

T6 已完成 VL53L0X 多模块测距驱动基础层：

- 已新增 `Users/Drivers/VL53L0X/VL53L0X.h`、`VL53L0X.c`、`README.md`。
- 使用 `I2C_VL53L0X` / I2C0 400 kHz，XSHUT 方向映射为前=PA22、右=PB20、左=PA21。
- 初始化流程为三路 XSHUT 全低，再按前、右、左逐个释放默认地址 `0x29`，识别 `MODEL_ID=0xEE` 后改为 `0x30/0x31/0x32`。
- 当前测距为基础单次测距流程，稳定量程、timing budget、VCSEL、校准和官方 API 深度移植仍需上板验证。

T7 已完成 OLED 显示模块基础层：

- 已新增 `Users/Drivers/OLED/OLED.h`、`OLED.c`、`README.md`。
- 使用 `I2C_OLED` / I2C1，支持 SSD1306/SH1106 显式配置、地址探测、显存刷新、点绘制、5x7 调试字符、字符串和调试页面。
- 当前仍初判 SSD1306 128x64 / 7-bit `0x3C`；上板后需通过 I2C 扫描和显示偏移判断是否为 SH1106。

T11 已完成 MotionControl 接口设计：

- 成果文档为 `Docs/md文档/工作文档/T11/TI_Car_T11_MotionControl_接口设计.md`。
- 底盘按“左动力轮 + 右动力轮 + 万向轮”的双轮差速模型处理。
- MotionControl 上层建议使用 `mm/s`、`mm`、`mdeg` 等定点友好单位。
- T9 Navigation/Competition 只能调用 `MotionControl_MoveCell`、`MotionControl_TurnAngle`、`MotionControl_Stop` 等抽象接口，不直接拼 Motor UART 帧。
- 轮径、轮距、单格距离、编码器单位、电机通道映射、左右轮正方向、PID 参数、ToF 安装偏置均需实测标定。

## 2026-07-04 硬件实物 / PCB 初步判断

用户当前处于上板前准备阶段：还不会烧录，线尚未全部连接，不确定哪些硬件可以先测。主控判断当前不应直接进入电机运动测试，应先完成烧录、供电和单模块冒烟测试。

根据实物图和 `Docs/硬件pcb图.pdf` 初步判断：

- 白色 MSPM0G3507 开发板已插在蓝色底板上，开发板自带 USB-C；实物图中还有 ARM v9 仿真器。烧录链路应先确认 CCS 能否通过 USB-C/板载调试识别目标，若不能，则使用 ARM v9/SWD 连接 SWDIO、SWCLK、GND、3V3 参考电平和可选 RST。
- 蓝色底板右上区域有 DC 电源座、拨动开关和 12V 输入链路；PCB 中 `DC1` / `SW2` 对应 12V 输入到 `12VOUT`。
- 底板上有两个降压模块区域，PCB 中 V5/V1 从 12V 转出 `5VOUT_logic` / `5VOUT`，分别供逻辑/外设使用；接 12V 前必须先确认降压输出电压。
- PCB 已画出 OLED、三路 VL53L0X、IMU、蓝牙、MaixCam、电机串口、蜂鸣器、三路舵机接口和按键输入。
- OLED、VL53L0X、蜂鸣器属于低风险优先测试对象；电机、舵机、MaixCam、蓝牙和 12V 供电应放在烧录成功和基础电压确认之后。
- 当前目录已建立 Git 仓库，默认分支为 `main`，远端为 `git@github.com:XiaoTaTovo/-.git`；首个可协作基线已于 2026-07-13 推送。

当前建议学习顺序：

1. CCS 导入工程、选择目标板、Build、Debug/Download、Run、Stop；同时确认到底使用 USB-C/板载调试还是 ARM v9/SWD 仿真器。
2. 区分 USB-C 调试供电、底板 12V 输入、5V/逻辑 5V 输出，学会用万用表确认 GND/5V/12V。
3. 先跑最小程序，例如蜂鸣器或板载 LED/空循环，证明能烧录。
4. 再测 OLED I2C 地址和显示、VL53L0X 三路地址分配与距离。
5. 最后低速空载测电机通道、方向和速度单位，再进入 MotionControl。

## 2026-07-06 烧录打通与直线行进目标

用户已完成最基础蜂鸣器烧录并跑通，说明 CCS 下载链路、主控启动和最小 GPIO 输出已经验证通过。当前阶段从“会烧录”进入“电机上板调试与直线行进”。

当前主控判断：

- 不能直接跳到完整比赛导航或真正外环 PID；应先做电机驱动板通信、通道映射、方向确认和低速安全停车。
- `Users/Drivers/Motor/` 已有 UART1 / Modbus-like 基础协议层，但左右轮通道、速度单位、最大安全速度、驱动板闭环 PID 参数和读速度/编码器寄存器仍未实测。
- `Users/App/MotionControl/` 目前还没有实现代码，T11 只有接口设计文档。
- 在 IMU yaw 或可靠编码器反馈接入前，第一版直线应采用“驱动板内部速度闭环 + 左右轮目标速度比例微调”；等 IMU/编码器反馈稳定后，再升级为 MotionControl 外环直线 PID。
- 新增 `T13 - 电机上板调试与直线行进整合`，目标是输出可分阶段烧录的电机测试/直线行进代码，并沉淀实测参数。

T13 的最小成功标准：

1. 车轮悬空时可以使能闭环、停车、单通道低速转动。
2. 确认左/右动力轮对应的驱动板通道和正反方向。
3. 能同时控制左右轮低速同向转动并可靠停车。
4. 落地后能低速直行一小段，通过左右速度比例修正明显跑偏。
5. 记录驱动板 PID 参数、速度命令范围、左右轮修正比例和遗留风险。

## 2026-07-06 参考资料移植策略复核

本轮重新扫描 `Users/`、`Docs/官方硬件驱动文件/` 和当前 `ti_msp_dl_config.h` 后，主控判断如下：

- `Motor`：已经有自写 UART1 / Modbus-like 基础层，应继续用 `Users/Drivers/Motor/`，不再移植参考工程整包。参考资料只用于核对站号 `0x0A`、CRC、寄存器、闭环使能、速度/PID/编码器语义。当前最缺的是 T13 上板确认通道映射、方向、安全速度和读回语义。
- `OLED`：已经有自写 I2C1 显示层，适合继续上板验证。参考 `25_E_CAR` 的 OLED 代码只保留 SSD1306/SH1106 初始化、页显存和列偏移经验，不搬运旧工程的软件 I2C。
- `VL53L0X`：已经有三路 XSHUT 地址分配和基础单次测距。短期先自写验证 I2C、地址和方向；如果读数不稳定，再选择性移植 ST 官方 API 的平台适配层，而不是直接搬 STM32/Arduino 工程。
- `Servo`：资料已足够，自写一个薄 PWM 包装最合适。只需要把 50 Hz、1000-2000 us、安全角度和三路 TIMA0/TIMA1 通道封装好。
- `IMU/ICM42688`：应新建自写最小 SPI 驱动，先做 `WHO_AM_I=0x47`、复位/上电配置、加速度/陀螺原始值读取，再做 yaw 零偏和积分。`25_E_CAR` 与 ICM42688 资料可参考寄存器和读写时序，但其 CS 宏、延时和姿态算法不能直接搬进当前工程。
- `PID/运动控制`：参考工程里的 `pid.c/h` 和角度控制只适合作为思想来源。当前直线第一阶段仍是驱动板内部速度闭环 + 左右速度比例；等 T13 电机事实和 T14 IMU yaw 验证后，再写主控外环 PID。
- `MaixCam`：已在 `Docs/官方硬件驱动文件/通信协议Gemini设计的，看能否直接使用.png` 中确认 UART2 定长帧协议，可自写查询/反馈解析模块；仍需用 MaixCam 端实际程序或串口助手确认发送端是否完全按该图实现。
- `Bluetooth/HC-05/VOFA+`：适合自写 UART0 日志/调参框架，用于后续 PID 与状态观测；注意低频输出、非阻塞解析，不让调试串口影响控制周期。
- `Buzzer/Key`：适合自写最小驱动，作为安全提示、模式切换和急停输入；不是当前直线主路径的阻塞项。

并行策略：T13 是当前实车主线；T3 Servo、T5 MaixCam 接收框架、T9 导航接轨设计、T14 IMU 最小驱动、T15 蓝牙/VOFA+ 框架可以并行。不要并行修改 `.syscfg`、CCS 工程元数据、SysConfig 生成文件，也不要同时让多个对话做真实电机/舵机运动测试。

### MaixCam UART2 协议基线

- 协议来源：`Docs/官方硬件驱动文件/通信协议Gemini设计的，看能否直接使用.png`。
- 串口配置：UART2 / 115200 8N1，当前主工程为 `UART_maixcam_INST`，TX=`PB15`，RX=`PB16`。
- 交互关系：MSPM0 为 Master，MaixCam 为 Slave；MaixCam 平时静默，主控发查询命令后回复一帧当前视觉结果。
- MSPM0 -> MaixCam 命令帧：定长 6 字节，`55 AA cmd reserved checksum EE`。
- 命令码：`0x01` 找动物，`0x02` 找出口数字，`0x00` 待机休眠；命令帧校验和为 `cmd + reserved` 低 8 位。
- MaixCam -> MSPM0 反馈帧：定长 8 字节，`55 AA 11 target_id x_offset y_offset checksum EE`。
- `target_id`：`0` 未看到目标，`1~3` 为动物代号，`10~13` 为出口数字代号。
- `x_offset` / `y_offset`：`int8_t`，范围 `-100~100`，表示目标中心相对画面中心的百分比偏差；反馈帧校验和为 `Byte2` 到 `Byte5` 之和低 8 位。

## 2026-06-18 目录整理与资料吸收

用户已整理项目目录，当前约定如下：

- `Docs/`：项目资料总仓，包含赛题 PDF、PCB/引脚图、SysConfig 汇总、工作文档、官方/商家硬件驱动资料。
- `Docs/md文档/`：项目工作文档目录，新增 `TI_Car_工作流与目录架构规范.md` 作为目录和流程规范。
- `Docs/官方硬件驱动文件/`：参考资料，不直接参与 CCS 编译。
- `Users/`：自写硬件驱动、应用层、通用模块代码目录，当前已有 Motor、OLED、VL53L0X 基础模块和 `Users_Init()` / `Users_Task()` 骨架。

已确认硬件事实：

- 底盘结构为三轮小车：左右两个动力轮 + 一个万向轮。运动学应按双轮差速底盘处理，不按四轮麦轮/全向底盘处理。
- VL53L0X 三路 XSHUT：前=PA22 / `PIN_VL53L0X_1`，右=PB20 / `PIN_VL53L0X_2`，左=PA21 / `PIN_VL53L0X_3`。
- OLED 当前更可能是 SSD1306 128x64 I2C 屏，参考代码地址为 8-bit `0x78`，即 7-bit `0x3C`；仍需用 I2C 扫描和显示偏移确认是否为 SH1106。
- 舵机资料显示标准信号 1000-2000 us，工作角度 90 度，当前 50 Hz / Compare=1500 合理。
- 电机驱动板资料显示支持内部速度闭环、PID 设置、编码器/速度读取；主控第一阶段应通过 UART1 发送目标速度，不重复实现底层速度闭环。
- HC-05 蓝牙可接 UART0，用于 VOFA+ 调参和状态输出；注意避免高频日志堵塞控制周期。

关于参考代码：

- STM32/Arduino/Keil 例程只能提炼协议和初始化思路，不能整包搬进 `Users/`。
- 电机协议可提炼 Modbus CRC16、站号 `0x0A`、写速度、开闭环、读编码器、写 PID 等。
- OLED 参考代码可提炼初始化序列和显存绘制接口，但底层 I2C 应改为当前 `I2C_OLED` DriverLib 适配。
- ICM42688 资料可提炼寄存器、`WHO_AM_I=0x47`、陀螺/加速度配置，实际项目使用 SPI0。

## 已有资料

建议整理为：

- `Docs/md文档/`：AI 协作、工作流、任务文档。
- `Docs/MSPM0G3507_SysConfig_当前引脚配置汇总.md`：当前外设和引脚核对文档。
- `Docs/2026第三次积分赛.pdf`：比赛资料。
- `Docs/硬件pcb图.pdf`：硬件 PCB 资料。
- `Docs/ti引脚图.png`、`Docs/ti引脚图2.png`：引脚图资料。
- `Docs/官方硬件驱动文件/`：电机驱动板、VL53L0X、ICM42688、OLED、舵机等参考资料。
- `empty_mspm0g3507/`：TI MSPM0G3507 示例工程。
- `empty_mspm0g3507_nortos_ticlang/`：当前 CCS 主工程。

## 关键事实

用户确认：当前项目以 CCS + SysConfig + DriverLib 为主线。所有涉及外设、引脚、时钟、PWM、UART、I2C、SPI 的改动，都应优先通过 `.syscfg` 完成，不手动修改 SysConfig 生成文件。

当前主工程 `.syscfg` 已位于 `empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg`。后续开发应以该文件和生成的 `Debug/syscfg/ti_msp_dl_config.h` 为准。

## 初步架构方向

建议后续在 `Users/` 下逐步建立以下模块：

- `Drivers/Motor`
- `Drivers/Servo`
- `Drivers/OLED`
- `Drivers/VL53L0X`
- `Drivers/IMU`
- `Drivers/MaixCam`
- `Drivers/Buzzer`
- `Drivers/Key`
- `App/TaskStateMachine`
- `App/MotionControl`
- `App/Competition`

具体目录结构应在 CCS 工程和 SysConfig 配置确认后再写入。
