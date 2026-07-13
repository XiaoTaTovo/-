# TI_Car 项目收件箱

## 未处理

- 暂无。

## 已处理

### 2026-07-04 T12 GitHub 协作与版本管理基线

- 认领任务：T12；已按 OUTBOX 边界完成 Git/GitHub 协作基线，不修改业务代码、不修改 `.syscfg`、不修改 SysConfig 生成文件、不执行强推/重置/清历史等破坏性 Git 操作。
- 修改文件：新增 `.gitignore`、`.gitattributes`、`Docs/md文档/工作文档/T12/TI_Car_T12_GitHub协作与版本管理基线.md`；并初始化本地 Git 仓库，当前分支为 `main`。
- 本地状态检查：任务开始前根目录不是 Git 仓库、无远程仓库、无 `.gitignore`；当前已具备本地提交基础，但尚未创建 GitHub 远程。
- 忽略规则结果：已忽略 `Debug/`、`Release/`、`Objects/`、`Listings/`、`.o/.d/.map/.out/.elf/.hex/.bin/.lib/.a`、`.pem/.key`、压缩包、日志、临时文件和本地环境文件。
- 目录纳入策略：建议纳入根目录协作文件、`Users/`、`empty_mspm0g3507_nortos_ticlang/` 的 CCS 工程元数据/`.syscfg`/`targetConfigs/`、`Docs/md文档/` 和必要小体积资料；`MCP/`、`Projects/`、`Rules/`、`Skills/`、`WorkFlow/` 已按 AI 工作站模板目录忽略。
- 风险发现：`Docs/官方硬件驱动文件/` 内存在大体积压缩包、预编译库、编译产物、固件二进制和示例 `.pem` 密钥；当前忽略规则会阻止这些高风险文件进入首次提交。
- GitHub 远程：当前机器未检测到可用 `gh` 命令，且仓库账号/仓库名/可见性未确认，因此未创建远程；建议仓库名 `TI_Car`，默认分支 `main`，比赛阶段先设为 Private。
- 验证结果：`git init -b main` 成功；`git check-ignore` 已验证主工程 `Debug` 产物、参考资料 `.pem`、大压缩包和 AI 模板目录会被忽略；`git ls-files --others --exclude-standard` 中未再出现这些高风险候选。

### 2026-06-18 T7 OLED 显示模块

- 认领任务：T7；已按 OUTBOX 任务卡在 `Users/Drivers/OLED/` 新增 OLED 自写模块，未修改 `.syscfg`、SysConfig 生成文件或 CCS 工程元数据。
- 修改文件：新增 `Users/Drivers/OLED/OLED.h`、`Users/Drivers/OLED/OLED.c`、`Users/Drivers/OLED/README.md`。
- 硬件资源占用：仅使用当前硬件基线 `I2C_OLED_INST` / I2C1，SDA=`PB3`，SCL=`PB2`，100 kHz；没有新增或改动 GPIO、UART、SPI、PWM、定时器配置。
- 接口结果：提供显式型号配置 `OLED_MakeSSD1306Config()` / `OLED_MakeSH1106Config()`、地址探测 `OLED_ProbeAddress()`、显存清屏/填充/刷新、单点、5x7 调试字符、字符串和 `OLED_RenderDebugPage()`。
- 型号判断：当前仍初判 SSD1306 128x64 / 7-bit `0x3C`；若上板显示横向偏 2 列或确认为 1.3 寸屏，应改用 SH1106 配置，其列偏移为 `+2`。
- 参考资料：只提炼 `Docs/官方硬件驱动文件/25_E_CAR/car_motor_icm42688/Hardware/OLED.c/h` 的初始化序列、页显存布局、`0x78 -> 0x3C` 地址换算和 SH1106 偏移经验，未直接搬运软件 I2C/旧引脚/完整绘图库。
- 验证结果：使用 TI Clang 4.0.4 LTS、当前工程 `Debug/syscfg/device.opt`、MSPM0 SDK include 路径对 `Users/Drivers/OLED/OLED.c` 做 `-fsyntax-only` 检查通过；当前根目录无 `.git` 元数据，无法使用 git diff/status。
- 遗留风险：并行 T2 已将 `Users/` 作为 linked folder 挂入 CCS，但本次未重新生成 Debug makefile 或完整 CCS Build；`OLED_ProbeAddress()` 的零长度探测和 SSD1306/SH1106 显示偏移仍需上板确认。

### 2026-06-18 T4 UART 电机通信基础层

- 认领任务：T4；已按 OUTBOX 任务卡建立电机驱动板 UART1 通信基础层，范围限定在 `Users/Drivers/Motor`，未修改 `.syscfg`、SysConfig 生成文件或 CCS 工程元数据。
- 修改文件：新增 `Users/Drivers/Motor/Motor.h`、`Users/Drivers/Motor/Motor.c`、`Users/Drivers/Motor/Motor_Protocol.md`；未改动 `empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.c/h`。
- 协议结论：固化驱动板站号 `0x0A`、Modbus CRC16 低字节先发、功能码 `0x06/0x10/0x03`；寄存器初步整理为速度 `0x0000` 起、编码器清零 `0x0004` 起、闭环使能 `0x0008`、编码器/速度触发 `0x0009` 起、PID `0x0015` 起。
- 接口结果：提供 `Motor_SetClosedLoop`、`Motor_SetRawSpeeds`、`Motor_SetWheelSpeeds`、`Motor_Stop`、`Motor_ClearEncoder`、`Motor_ClearAllEncoders`、`Motor_RequestRegisters`、`Motor_SetAllPID` 和 `Motor_OnRxByte` 字节级反馈解析状态机。
- 硬件资源占用：使用当前硬件基线 `UART_motor_INST` / UART1，TX=PA8、RX=PA9、115200 8N1；没有新增或改动引脚、定时器、I2C/SPI/UART 配置。
- 验证结果：使用临时 `ti_msp_dl_config.h` 桩头通过 `gcc -std=c99 -Wall -Wextra -fsyntax-only Users/Drivers/Motor/Motor.c` 语法检查；CRC 算法核对到货测试帧 `0A 06 00 08 00 01 C8 B3`，计算结果为 `0xB3C8`，发送低/高字节 `C8 B3`。
- 遗留风险：左右动力轮与驱动板 A-D 通道映射、速度单位/最大安全速度、正反方向、`0x0009~0x000C` 读取触发语义、编码器/速度读寄存器地址仍需实车或串口助手确认；写 PID 前建议备份驱动板默认参数。

### 2026-06-18 T2 基础模块目录与工程组织

- 认领任务：T2；已按 OUTBOX 任务卡完成基础模块目录与工程组织，未实现具体硬件驱动逻辑。
- 修改文件：新增 `Users/README.md`、`Users/users.h`、`Users/users.c`、`Users/Common/ti_car_types.h`；更新 `empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.c`、`.project`、`.cproject`、`OUTBOX.md`、`INBOX.md`。
- 目录结果：`Users/Drivers/` 下已建立 Motor、Servo、OLED、VL53L0X、IMU、MaixCam、Buzzer、Key、Bluetooth；`Users/App/` 下已建立 MotionControl、TaskStateMachine、Competition、Navigation；`Users/Common/` 下已建立 Protocol、Math、RingBuffer。
- 工程接入：已通过 CCS linked folder 将根目录 `Users/` 挂入主工程，并添加 `${PROJECT_ROOT}/../Users`、`${PROJECT_ROOT}/../Users/Common` include path；`main()` 已接入空壳 `Users_Init()` 和 `Users_Task()`。
- 硬件资源占用：本任务不占用新增引脚、外设、定时器或通信资源；未修改 `.syscfg`，未手动修改 `Debug/syscfg/ti_msp_dl_config.c/h`。
- 验证结果：`.project`、`.cproject` XML 解析通过；使用 TI Clang 对 `empty_mspm0g3507.c` 与 `Users/users.c` 做轻量编译检查通过。
- 遗留风险：`Debug/` 下 makefile 是 CCS 自动生成文件，本次未手改；需要在 CCS 中刷新/重新 Build，让 linked `Users` 源码正式进入自动生成构建文件。

### 2026-06-18 T11 双轮差速底盘运动控制接口设计

- 认领任务：T11；已按 OUTBOX 任务卡完成双轮差速底盘 `MotionControl` 接口设计，不修改 `.syscfg`、不修改 SysConfig 生成文件、不写底层 UART 电机帧。
- 新增成果文件：`Docs/md文档/工作文档/T11/TI_Car_T11_MotionControl_接口设计.md`，用于后续落地 `Users/App/MotionControl` 头文件和实现。
- 底盘模型结论：当前小车按“左动力轮 + 右动力轮 + 万向轮”的三轮差速底盘处理，不按四轮麦轮/全向底盘处理；上层只暴露左右轮差速抽象。
- API 草案：建议提供 `MotionControl_SetLinearAngular`、`MotionControl_MoveDistance`、`MotionControl_MoveCell`、`MotionControl_TurnAngle`、`MotionControl_Stop`、`MotionControl_EmergencyStop`、`MotionControl_Update` 等接口，单位优先使用 `mm/s`、`mm`、`mdeg`，便于定点实现。
- 与 T4 边界：T4 Motor 应隐藏 UART1/Modbus/寄存器细节，对上提供 `Motor_SetDifferentialSpeed`、左右轮速度设置、编码器/速度反馈、编码器清零等接口；左右轮通道和正反方向仍需实车确认。
- 与 T9/T6/IMU 边界：T9 Navigation/Competition 只调用走格、转角、停车等运动接口；IMU yaw 用于转角和航向修正；VL53L0X 前/左/右距离用于安全停车、对墙修正和边界感知，不替代编码器距离闭环。
- 协作状态：已将 `OUTBOX.md` 中 T11 从待领取移到已完成区，只保留成果文件、接口结论和后续约束，详细设计留在 T11 专属文档。
- 硬件资源占用与验证：本任务未占用新增硬件资源，未进入 CCS 构建；已核对当前 `ti_msp_dl_config.h` 中 UART_motor、I2C_VL53L0X、SPI_IMU 等宏仅作为依赖说明。遗留风险为轮径、轮距、单格距离、编码器单位、电机通道映射、左右轮正方向、PID 参数和 ToF 安装偏置均需后续实测标定。

### 2026-06-18 T6 VL53L0X 测距模块驱动

- 认领任务：T6；已在 `Users/Drivers/VL53L0X/` 建立 VL53L0X 多模块测距驱动，任务范围仅限该驱动目录，未修改 `.syscfg`、CCS 工程元数据和 SysConfig 生成文件。
- 修改文件：新增 `Users/Drivers/VL53L0X/VL53L0X.h`、`Users/Drivers/VL53L0X/VL53L0X.c`、`Users/Drivers/VL53L0X/README.md`。
- 硬件资源占用：使用当前基线 `I2C_VL53L0X` / I2C0 400 kHz；XSHUT 映射为前=`GPIO_VL53L0X_PIN_VL53L0X_1`/PA22，右=`GPIO_VL53L0X_PIN_VL53L0X_2`/PB20，左=`GPIO_VL53L0X_PIN_VL53L0X_3`/PA21。
- 初始化流程：`VL53L0X_Init()` 先三路 XSHUT 全低，再按前、右、左逐个释放默认地址 `0x29`，读取 `MODEL_ID=0xEE`，并分别改为 `0x30/0x31/0x32` 后复核。
- 对外接口：提供 `VL53L0X_Init`、`VL53L0X_AssignAddresses`、`VL53L0X_Probe`、`VL53L0X_ReadDistance`、`VL53L0X_ReadMeasurement`、`VL53L0X_GetAddress` 和状态码字符串接口。
- 验证结果：已核对当前 `ti_msp_dl_config.h` 中 I2C0 和三路 XSHUT 宏名；当前目录不是 Git 仓库，且本机 PATH 未发现 `tiarmclang`/`gmake` 命令，因此未执行命令行 CCS 编译或实机验证。
- 遗留风险：`VL53L0X_ReadMeasurement()` 只实现公开示例中的基础单次测距寄存器流程，未整包移植 ST 官方 API；稳定量程、校准、timing budget、VCSEL 参数和实车方向映射仍需后续接入官方初始化流程并上车验证。

### 2026-06-18 T10 目录架构与资料工作流规范

- 关联任务：T10；已完成当前工作目录、主工程、`Docs/`、`Users/` 和参考资料区的重新梳理。
- 关键结论：`empty_mspm0g3507_nortos_ticlang/` 是当前 CCS 主工程，`empty_mspm0g3507/` 只是 TI SDK 空工程模板。
- 关键结论：`Users/` 作为后续自写驱动和应用层代码区，`Docs/官方硬件驱动文件/` 只作为参考资料区，不直接参与编译。
- 硬件吸收：VL53L0X 方向固定为前=PA22、右=PB20、左=PA21；OLED 初判 SSD1306 128x64 / 0x3C；舵机信号 1000-2000 us；电机驱动板支持内部速度闭环和 PID 设置。
- 工作流更新：新增 `Docs/md文档/TI_Car_工作流与目录架构规范.md`，并同步更新 `AGENTS.md`、`CONTEXT.md`、`TASKS.md`、`OUTBOX.md`、`Docs/md文档/context_inbox_workflow.md`。
- 后续动作：T2 应优先建立 `Users/` 下的工程骨架，T4/T6/T7 可基于已有资料进一步提炼协议和驱动接口。

### 2026-06-18 T1 SysConfig / CCS 基线核对与同步

- 认领任务：T1；用户已在 CCS 实际工程 `empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg` 中完成主要 SysConfig 外设配置，原模板目录 `empty_mspm0g3507/empty_mspm0g3507.syscfg` 仍是基础空配置，不作为当前主工程依据。
- 已核对外设：UART0/1/2 分别配置为 `UART_Bluetooth`、`UART_motor`、`UART_maixcam`，均为 115200；I2C0=`I2C_VL53L0X` 400 kHz，I2C1=`I2C_OLED` 100 kHz；SPI0=`SPI_IMU`；PWM 使用 `PWM_servo1`/`PWM_servo23`，TIMA0/TIMA1，20 ms 周期，Compare=1500。
- 已核对 GPIO：VL53L0X XSHUT 为 PA22/PB20/PA21；IMU 中断为 PA13 输入上升沿；按键为 PA24/PA15/PB24 输入双边沿中断；蜂鸣器为 PA25 输出。
- 冲突检查：PA19/PA20 仍由 DEBUGSS/SWD 保留；UART0/1/2、I2C0/1、SPI0、TIMA0/TIMA1、GPIO 中断未发现引脚复用冲突。
- 生成与编译结果：Build 后已生成 `Debug/syscfg/ti_msp_dl_config.c`、`Debug/syscfg/ti_msp_dl_config.h`、`empty_mspm0g3507_nortos_ticlang.out` 和 map/linkInfo 等产物，说明 SysConfig 生成链路与 CCS 编译链路已跑通。
- 补充核对：用户已进一步规范 GPIO 命名；当前 `.syscfg` 中 VL53L0X 分组为 `GPIO_VL53L0X`，蜂鸣器为 `GPIO_BUZZER/PIN_BUZZER`，并已将蜂鸣器引脚重新固定为 PA25。因本次只修改 `.syscfg`，需在 CCS 中重新 Build 以刷新 `Debug/syscfg/ti_msp_dl_config.c/h`。
- 放行建议：T1 可视为硬件基线初步通过，允许启动 T2 基础目录组织和 T3-T7 的接口/驱动开发；但写硬件绑定代码时必须以当前生成的 `ti_msp_dl_config.h` 宏名为准，若后续再改 SysConfig 名称，需要同步更新驱动引用。

### 2026-06-18 T8 队友 contest-3 代码只读审阅与接轨方案

- 认领任务：T8；已只读克隆 `https://github.com/bdr0752/contest-3.git` 到系统临时目录 `C:\Users\taowz\AppData\Local\Temp\contest-3-readonly`，未纳入当前 TI_Car 工程构建。
- 代码性质：队友仓库当前只有 `hardware/taskc.c`、`task.h`、`nav_map.c`、`nav_map.h` 和 README，本质是“任务层 + 4x4 栅格地图/BFS 规划层”骨架，不是完整实车工程。
- 主流程理解：任务入口为 `task_1_go_from_a_to_c()` 和 `task_2_traverse_16_cells_then_exit_c()`；先执行 A 口入图并初始化为 `(0,2)` 朝东，再通过 BFS 规划下一格，执行转向/前进/更新坐标，任务 2 遍历 16 格后再到 C 口 `(3,1)` 并朝东驶出。
- 合理性判断：分层思路总体合理，`nav_map.c` 保持纯地图与 BFS，`taskc.c` 负责把方向转换为动作；每走一格重新感知和规划，适合随机挡板场景，也便于后续接入 TI_Car 的 DriverLib 驱动层。
- 可复用点：`RobotNav` 状态结构、方向枚举、边阻塞同步、访问标记、BFS 第一方向输出、任务 1/任务 2 的高层状态流程可以迁移到 TI_Car 的 `App/Competition` 或 `App/TaskStateMachine` 层。
- 风险与不可直接迁移点：`motion_*` 和 `sensor_*` 全是占位函数，不能实车运行；A/C 坐标、45cm 单格距离、ToF 阈值、IMU 转向闭环、编码器距离闭环都需要实测标定；`nav_map.h` 同时把 `NAV_MAP_H` 用作 include guard 和地图高度宏，GCC C99 语法检查通过但会产生宏重定义警告。
- 接轨建议：最小路径是保留 `nav_map` 纯逻辑，重写 `taskc.c` 的硬件占位接口为 TI_Car 适配层，分别调用 `MotionControl`、`Motor`、`IMU`、`VL53L0X`、`Buzzer/OLED/Key`；硬件绑定必须等待 T1 的 `.syscfg`/生成符号冻结，当前不要写死 UART/I2C/SPI/PWM 宏名。

### 2026-06-18 INBOX / OUTBOX 协作逻辑加入

- 来源：Codex 工作站工作流升级。
- 关联任务：T0 总调度。
- 关键结论：项目开始使用 `INBOX.md` 回收执行对话摘要，使用 `OUTBOX.md` 下发任务卡。
- 已吸收到：`AGENTS.md`、`CONTEXT.md`、`TASKS.md`、`OUTBOX.md`。
- 后续动作：优先领取并完成 `OUTBOX.md` 中的 T1 任务卡。

### 2026-07-13 T12 GitHub 首次基线推送

- GitHub 远端已确认并配置为 `git@github.com:XiaoTaTovo/-.git`，本地 `main` 已跟踪 `origin/main`。
- 首个基线提交为 `f66a47f`，提交信息为 `feat: 建立 TI_Car 可用驱动与 CCS 工程基线`，已成功推送。
- 已提交当前 CCS 主工程、SysConfig 源文件、`Users/` 自写驱动、T13 电机测试框架、关键引脚/PCB/赛题资料和协作文档。
- 根 `README.md` 已说明目录职责、导入构建方法、UART 接线方向、硬件验证状态和电机供电安全边界。
- `.gitignore` 已排除 `Debug/`、编译产物、本地 `.codex/.theia/.clangd`、旧空模板、商家整包、压缩包和上位机 EXE。
- 已验证暂存清单无敏感口令或密钥，47 个文件总量约 5.3 MB，无 GitHub 大文件风险。
- 主工程 Debug 构建通过；电机模块只标记为协议/TX 与 B/D 映射已验证，驱动板供电和可靠停车仍属于 T13 风险。
