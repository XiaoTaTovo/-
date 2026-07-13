# TI_Car 项目任务下发箱

## 待领取

### T13：电机上板调试与直线行进整合

- 状态：待领取
- 建议优先级：最高，当前实车主线
- 目标：基于当前 `Users/Drivers/Motor/` 和 `Users_Init()` / `Users_Task()` 骨架，整合一份可分阶段烧录的电机上板测试与直线行进代码，最终调到小车可低速直线行进并可靠停车。
- 必读上下文：`AGENTS.md`、`CONTEXT.md`、`TASKS.md`、`INBOX.md`、`OUTBOX.md`、`Users/Drivers/Motor/Motor.h`、`Users/Drivers/Motor/Motor.c`、`Users/Drivers/Motor/Motor_Protocol.md`、`Docs/MSPM0G3507_SysConfig_当前引脚配置汇总.md`、`Docs/md文档/工作文档/T11/TI_Car_T11_MotionControl_接口设计.md`
- 任务边界：只处理电机上板调试、直线行进和必要的测试入口；不改 `.syscfg`；不手动修改 SysConfig 生成文件；不推进比赛导航；不接入舵机/MaixCam 真实动作。
- 安全要求：程序启动默认 `Motor_Stop()`；所有速度限幅；默认先车轮悬空测试；必须提供急停/停止路径；落地测试前必须已经确认通道映射和方向。
- 分阶段代码要求：至少支持闭环使能、全停、单通道 A-D 低速测试、左右轮映射测试、左右轮同速低速测试、左右速度比例修正直线测试。
- PID 要求：优先使用驱动板内部速度闭环/PID；写 PID 前必须记录默认值或说明无法读取默认值；若编码器/速度读回未确认，先不要宣称完成外环 PID，只输出可调左右速度比例的直线方案。
- 实测记录：输出通道映射、方向反转、低速安全范围、左右速度修正比例、PID 参数、异常现象和下一步外环 PID 依赖。
- 验收：车轮悬空时能单独控制左右轮并停车；落地时能低速直线行进一小段；完成后向 `INBOX.md` 追加 5-8 条摘要。

### T14：ICM42688 IMU 最小 SPI 驱动与 yaw 反馈准备

- 状态：待领取
- 建议优先级：高，可与 T13 并行做代码和静态验证，但不要和 T13 同时做实车动作。
- 目标：基于当前 SPI0 硬件基线建立 `Users/Drivers/IMU/` 最小 ICM42688 驱动，先验证通信和原始数据，为后续转角控制、直线外环 PID 和导航接轨提供 yaw 反馈。
- 必读上下文：核心文件、`empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.h`、`Docs/MSPM0G3507_SysConfig_当前引脚配置汇总.md`、`Docs/官方硬件驱动文件/ICM42688/ICM42688/说明.txt`、`Docs/官方硬件驱动文件/ICM42688/ICM42688/icm42688.ino`、`Docs/官方硬件驱动文件/25_E_CAR/car_motor_icm42688/imu_n/icm42688_drive.c`
- 任务边界：只处理 `Users/Drivers/IMU` 和必要说明；不改 `.syscfg`；不改 SysConfig 生成文件；不接入真实电机运动；不整包移植参考工程姿态算法。
- 硬件基线：`SPI_IMU_INST` / SPI0，SCLK=`PA11`，MOSI/PICO=`PB17`，MISO/POCI=`PA10`，CS0=`PA2`，INT=`PA13`。
- 最小接口要求：建议包含 `IMU_Init`、`IMU_ReadWhoAmI`、`IMU_ReadRawAccelGyro`、`IMU_UpdateYaw`、`IMU_ResetYaw`、状态码和量程换算说明。
- 关键验收：`WHO_AM_I` 期望 `0x47`；能读取加速度和陀螺原始值；明确采样周期、零偏校准、yaw 漂移风险和后续外环 PID 依赖。
- 完成后：向 `INBOX.md` 追加 5-8 条摘要。

### T15：HC-05 蓝牙 / VOFA+ 调参与状态日志框架

- 状态：待领取
- 建议优先级：中，可与 T13/T14 并行做框架；上板联调时优先保证 T13 安全停车。
- 目标：基于 UART0 建立蓝牙调试输出和简单调参命令框架，为后续 PID、速度比例、yaw 修正和传感器状态观测服务。
- 必读上下文：核心文件、`empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.h`、`Docs/MSPM0G3507_SysConfig_当前引脚配置汇总.md`、`CONTEXT.md` 中 HC-05/VOFA+ 相关结论。
- 任务边界：只处理 `Users/Drivers/Bluetooth`、`Users/Common/Protocol` 或调试协议说明；不改 `.syscfg`；不接入高频真实控制闭环；不让日志阻塞主循环。
- 硬件基线：`UART_Bluetooth_INST` / UART0，TX=`PA0`，RX=`PA1`，115200 8N1。
- 最小接口要求：建议包含非阻塞发送/接收框架、行命令解析、参数设置回调或占位、VOFA+ 低频输出格式说明。
- 关键验收：明确输出字段、输出频率限制、命令格式、异常输入处理和后续如何接入 T13/T14/T11。
- 完成后：向 `INBOX.md` 追加 5-8 条摘要。

### T3：Servo 舵机控制驱动

- 状态：待领取
- 目标：实现或设计 Servo 模块，支持 3 路舵机角度控制、安全限幅、脉宽映射。
- 必读上下文：核心文件、当前 `ti_msp_dl_config.h`、`MSPM0G3507_SysConfig_当前引脚配置汇总.md`
- 任务边界：只处理 `Drivers/Servo`；不改 `.syscfg`；不改其他驱动模块。
- 硬件基线：TIMA0_CCP2=`PB12`，TIMA1_CCP0=`PB04`，TIMA1_CCP1=`PB05`，周期 20 ms / 50 Hz，Compare 初值 1500。
- 验收：`Servo_Init`、`Servo_SetAngle`、`Servo_SetPulseUs` 等接口清晰，边界条件和 Compare 计算说明完整。
- 完成后：向 `INBOX.md` 追加 5-8 条摘要。

### T5：MaixCam UART2 视觉协议解析

- 状态：待领取，协议图已确认
- 目标：按 `Docs/官方硬件驱动文件/通信协议Gemini设计的，看能否直接使用.png` 中的定长帧协议，建立 MaixCam UART2 请求/应答通信模块，支持命令发送、反馈帧同步、字段解析、校验和、超时处理。
- 必读上下文：核心文件、当前 `ti_msp_dl_config.h`、`Docs/MSPM0G3507_SysConfig_当前引脚配置汇总.md`、`Docs/官方硬件驱动文件/通信协议Gemini设计的，看能否直接使用.png`
- 任务边界：只处理 `Users/Drivers/MaixCam`、必要的 `Users/Common/Protocol` 支撑或视觉协议说明；不改 `.syscfg`；不改 SysConfig 生成文件；不接入比赛导航实车动作。
- 硬件基线：`UART_maixcam` / UART2，TX=`PB15`，RX=`PB16`，115200 8N1。
- 协议基线：MSPM0 为 Master，MaixCam 为 Slave；主控发送 6 字节命令帧 `55 AA cmd reserved checksum EE`；MaixCam 回复 8 字节反馈帧 `55 AA 11 target_id x_offset y_offset checksum EE`。
- 命令码：`0x01` 找动物，`0x02` 找出口数字，`0x00` 待机休眠；命令帧校验和为 `Byte2 + Byte3` 低 8 位。
- 反馈字段：`target_id=0` 表示未识别，`1~3` 表示动物代号，`10~13` 表示出口数字代号；`x_offset` / `y_offset` 为 `int8_t`，范围 `-100~100`，表示目标中心相对画面中心的百分比偏差；反馈帧校验和为 `Byte2` 到 `Byte5` 之和低 8 位。
- 验收：接口能发送查询命令、解析一帧有效反馈、拒绝错误帧头/帧尾/校验和/越界偏移、处理超时和无目标；同时说明仍需用 MaixCam 端实际程序或串口助手确认它是否完全按该协议发送。
- 完成后：向 `INBOX.md` 追加 5-8 条摘要。

### T9：比赛任务 / 导航接轨设计

- 状态：待领取
- 目标：基于 T8 队友代码分析，把 4x4 栅格/BFS/任务流程接到 TI_Car 的应用层架构。
- 必读上下文：核心文件、`INBOX.md` 中 T8 摘要、比赛 PDF
- 任务边界：只做设计和接口清单；不直接合入队友代码；不改底层驱动。
- 重点：`nav_map` 纯逻辑如何保留，`motion_*`/`sensor_*` 如何映射到 `MotionControl`、`Motor`、`IMU`、`VL53L0X`。
- 底盘约束：当前小车是双轮差速 + 万向轮，导航层只能调用 MotionControl 抽象接口，不直接拼电机 UART 帧。
- 资料依赖：比赛规则细节、A/C 入口定义、4x4 场地尺寸与障碍规则、任务 1/2 评分要求。
- 验收：输出最小迁移路径、应用层模块边界、需要驱动提供的接口清单。
- 完成后：向 `INBOX.md` 追加 5-8 条摘要。

## 进行中

- 暂无。

## 已完成

### T12：GitHub 协作与版本管理基线

- 状态：已完成
- 结论：已初始化本地 Git 仓库，当前分支为 `main`，并新增 `.gitignore`、`.gitattributes` 和 `Docs/md文档/工作文档/T12/TI_Car_T12_GitHub协作与版本管理基线.md`。
- 忽略规则：已覆盖 `Debug/`、`Release/`、`Objects/`、`Listings/`、编译产物、固件二进制、第三方预编译库、密钥文件、压缩包、临时文件和本地环境文件。
- 协作规范：已记录建议仓库名 `TI_Car`、默认分支 `main`、比赛阶段 Private、任务分支命名、提交信息规范和 PR 合并流程。
- 远程约束：当前机器未检测到可用 `gh` 命令，且 GitHub 账号/仓库名/可见性未由用户确认，因此未创建远程仓库、未推送。
- 后续动作：用户确认 GitHub 仓库信息后，再添加 `origin` 并推送 `main`；是否纳入 `Docs/官方硬件驱动文件/` 需单独决策。

### T2：基础模块目录与工程组织

- 状态：已完成
- 结论：已在根目录 `Users/` 下建立 `Drivers/`、`App/`、`Common/` 三层骨架，并通过 CCS linked folder 挂入当前主工程。
- 工程纳入：已更新 `empty_mspm0g3507_nortos_ticlang/.project` 和 `.cproject`，加入 `Users` linked folder 与 include path；`Debug/` 自动生成 makefile 未手动修改，需在 CCS 中刷新/Build 后自动重生成。
- 后续约束：T3-T7 在各自 `Users/Drivers/<Module>/` 目录内工作；应用层进入 `Users/App/`；通用协议、数学、环形缓冲放入 `Users/Common/`。

### T11：双轮差速底盘运动控制接口设计

- 状态：已完成
- 结论：已输出 `MotionControl` API 草案，按“左动力轮 + 右动力轮 + 万向轮”的双轮差速模型设计，不按四轮/全向底盘处理。
- 成果文件：`Docs/md文档/工作文档/T11/TI_Car_T11_MotionControl_接口设计.md`。
- 后续约束：T4 Motor 对上提供左右轮速度与编码器反馈接口；T9 Navigation/Competition 只调用 `MotionControl_MoveCell`、`MotionControl_TurnAngle`、`MotionControl_Stop` 等抽象运动接口。

### T1：SysConfig / CCS 基线核对与同步

- 状态：已完成
- 结论：当前主工程为 `empty_mspm0g3507_nortos_ticlang/`，SysConfig 生成链路和 CCS 编译链路已跑通。
- 后续约束：硬件绑定代码以当前生成的 `Debug/syscfg/ti_msp_dl_config.h` 宏名为准。

### T8：队友 contest-3 代码只读审阅与接轨方案

- 状态：已完成
- 结论：队友代码适合作为应用层任务/导航逻辑参考，不可直接作为底层实车驱动使用。
- 后续约束：通过 T9 设计接轨路径，不直接合入队友代码。

### T10：目录架构与资料工作流规范

- 状态：已完成
- 结论：已新增 `Docs/md文档/TI_Car_工作流与目录架构规范.md`，并同步 `AGENTS.md`、`CONTEXT.md`、`TASKS.md`。
- 后续约束：新源码进 `Users/`；参考资料留在 `Docs/官方硬件驱动文件/`；主工程为 `empty_mspm0g3507_nortos_ticlang/`。

### T7：OLED 显示模块

- 状态：已完成
- 结论：已新增 `Users/Drivers/OLED/OLED.h`、`OLED.c`、`README.md`，建立 I2C OLED 显示模块骨架，包含显式 SSD1306/SH1106 配置、地址探测、显存刷新、最小字符 API 和调试页面渲染。
- 后续约束：未改 `.syscfg` 或 SysConfig 生成文件；上板时需通过 I2C 扫描和显示偏移确认 SSD1306 / SH1106。

### T4：UART 电机通信基础层

- 状态：已完成
- 结论：已新增 `Users/Drivers/Motor/Motor.h`、`Motor.c`、`Motor_Protocol.md`，建立 UART1 / Modbus-like 电机驱动板通信基础层。
- 协议基线：站号 `0x0A`、CRC16 低字节先发、功能码 `0x06/0x10/0x03`；已通过已知测试帧核对 CRC。
- 后续约束：左右轮与驱动板通道映射、速度单位、最大安全速度、正反方向和读寄存器语义必须上板确认。

### T6：VL53L0X 测距模块驱动

- 状态：已完成
- 结论：已新增 `Users/Drivers/VL53L0X/VL53L0X.h`、`VL53L0X.c`、`README.md`，建立三路 VL53L0X XSHUT 地址分配和基础测距接口。
- 硬件基线：I2C0=`I2C_VL53L0X`，前=PA22，右=PB20，左=PA21；默认地址 `0x29`，运行地址规划为 `0x30/0x31/0x32`。
- 后续约束：当前只实现基础单次测距流程，稳定测距参数、官方 API 深度初始化、安装方向和阈值必须上板验证。
