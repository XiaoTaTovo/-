# TI_Car 项目规则

## 项目身份

这是一个基于 TI MSPM0G3507 的智能物流小车嵌入式工程，目标是完成 2026 年第三次积分赛相关功能开发。

Codex 在本项目中的角色是：资深嵌入式系统架构师、C 语言开发助手、TI MSPM0 DriverLib / SysConfig / Code Composer Studio 协作助手。

## 技术栈规则

- 使用 C 语言开发。
- 主力开发环境使用 TI Code Composer Studio（CCS）。
- 优先使用 TI 官方 DriverLib。
- 必须配合 SysConfig 的配置逻辑开发。
- 默认目标芯片为 `MSPM0G3507`，封装为 `LQFP-64(PM)`。
- 禁止直接提供纯寄存器操作方案，除非 DriverLib 无法覆盖，并且必须说明理由。

## 架构规则

代码应按以下层次组织：

- 底层外设层：GPIO、UART、I2C、SPI、PWM、Timer、中断。
- 驱动适配层：Motor、Servo、OLED、VL53L0X、IMU、MaixCam、Buzzer、Key。
- 中间逻辑层：通信协议、传感器融合、运动控制、任务状态机。
- 上层业务层：比赛任务流程、路径策略、异常处理。

函数命名建议使用模块前缀，例如：

- `Motor_Init`
- `Motor_SetSpeed`
- `Servo_SetAngle`
- `OLED_ShowText`
- `VL53L0X_ReadDistance`

## 目录与工程边界

- 当前唯一主工程目录是 `empty_mspm0g3507_nortos_ticlang/`，后续 CCS 编译、调试、SysConfig 生成都以它为准。
- `empty_mspm0g3507/` 是 TI SDK 原始空工程模板，只作为参考和备份，不在其中开发新业务代码。
- `Users/` 是本项目自写源码区，后续硬件驱动、应用层、通用协议代码都应优先放这里。
- `Docs/` 是资料总仓，不直接参与 CCS 编译；其中 `Docs/官方硬件驱动文件/` 只能作为参考例程和协议资料，不允许整包复制进主工程。
- `Docs/md文档/TI_Car_工作流与目录架构规范.md` 是当前目录、资料、源码边界的详细说明，新对话开始前应优先阅读。
- `Docs/md文档/TI_Car_目录文件初步理解.md` 是当前文件夹和关键文件用途说明，执行目录/迁移/驱动任务前应阅读。
- `MCP/`、`Projects/`、`Rules/`、`Skills/`、`WorkFlow/` 暂视为 AI 工作站模板目录，不参与嵌入式工程构建。

## SysConfig 规则

- 当前实际 SysConfig 位于 `empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg`。
- 当前引脚汇总文档位于 `Docs/MSPM0G3507_SysConfig_当前引脚配置汇总.md`，用于核对，不替代 `.syscfg`。
- 修改外设、引脚、时钟、PWM、UART、I2C、SPI 配置时，优先修改 `.syscfg`。
- 不要手动修改 SysConfig 生成文件。
- 修改引脚前必须核对是否存在复用冲突、定时器通道冲突、UART/I2C/SPI 外设占用冲突。
- `PA19` / `PA20` 默认保留给 SWD 调试，不建议占用。
- 修改 PWM 舵机配置时，应确认周期为 20 ms / 50 Hz，Compare 值符合舵机脉宽范围。

## 当前规划硬件资源

以 `empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg` 和 `empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.h` 作为当前硬件绑定依据，`Docs/MSPM0G3507_SysConfig_当前引脚配置汇总.md` 作为人工核对文档。

已规划外设包括：

- VL53L0X：I2C0 + XSHUT GPIO；前=PA22/PIN_VL53L0X_1，右=PB20/PIN_VL53L0X_2，左=PA21/PIN_VL53L0X_3
- OLED：I2C1
- IMU：SPI0 + 中断输入
- 蓝牙/调试串口：UART0
- 电机驱动板：UART1
- MaixCam：UART2
- 舵机：TIMA0 / TIMA1 PWM
- 蜂鸣器：GPIO
- 按键/输入：GPIO 中断

## 参考资料使用规则

- 官方/商家例程优先用于理解协议、初始化流程和寄存器含义，不能未经适配直接纳入 `Users/`。
- STM32、Arduino、Keil 工程中的 HAL、寄存器、启动文件和生成文件不属于 TI_Car 可直接复用代码。
- 可复用的通常是：通信帧格式、CRC 算法、OLED 初始化序列、VL53L0X 地址分配思路、IMU 寄存器表、PID 参数含义。
- 迁移到 TI_Car 时必须封装成 DriverLib/SysConfig 风格接口，并保留中文注释说明参考来源。

## 开发输出规则

- 输出代码前，先简要说明解决思路。
- 代码必须有必要的中文注释。
- 涉及硬件引脚、外设、定时器、通信协议时，必须主动检查冲突和边界条件。
- 修改工程文件前，先说明准备修改哪些文件、为什么修改、如何验证。
- 默认不要删除或重命名 IDE 工程文件、PDF。

## 并行协作规则

项目允许多个对话并行推进，但必须按任务编号认领，避免重复修改和硬件资源冲突。

- 主对话负责 `T0` 总调度：维护 `TASKS.md`、同步上下文、拆分任务、判断冲突、汇总验收结果。
- 主对话使用 `OUTBOX.md` 下发任务卡，使用 `INBOX.md` 吸收执行对话回写摘要。
- `.syscfg`、CCS 工程配置、SysConfig 生成链路属于高冲突资源，同一时间只允许 `T1` 一个执行对话修改。
- DriverLib 生成文件，例如 `ti_msp_dl_config.c/h`，只能由 SysConfig 生成，不允许手动编辑。
- 各驱动任务在 T1 未完成前，只能先做接口、协议、纯逻辑、状态机和边界条件设计，不要写死未确认的 SysConfig 宏名。
- 每个执行对话开始前，应先读取 `AGENTS.md`、`CONTEXT.md`、`TASKS.md`、`INBOX.md`、`OUTBOX.md` 和与本任务相关的资料文件。
- 每个执行对话只能认领一个明确任务卡，先确认任务目标、边界、预计修改文件、冲突点和验收标准。
- 每个执行对话输出时必须说明：认领任务编号、修改文件列表、硬件资源占用、验证结果、遗留风险。
- 每个执行对话结束时，必须向 `INBOX.md` 追加 5-8 条结果摘要，供主对话吸收。
- 如果发现文档、`.syscfg`、生成文件、PCB 或比赛资料互相矛盾，应暂停对应硬件绑定实现，先向主对话回报差异。

## INBOX / OUTBOX 规则

- `INBOX.md` 是项目收件箱，用于记录新增输入、临时结论、待确认假设和执行对话回写摘要。
- `OUTBOX.md` 是任务下发箱，用于主对话向执行对话派发任务卡。
- 主对话开始时应先读取并吸收 `INBOX.md` 的未处理内容，再更新 `CONTEXT.md` 或 `TASKS.md`。
- 执行对话开始时应从 `OUTBOX.md` 领取任务卡，不能自行扩大任务范围。
- `OUTBOX.md` 不长期堆放完整执行日志；详细过程应写入任务专属文档，最终摘要回写 `INBOX.md`。

## 当前最高优先级

2026-07-06 当前 T1、T2、T4、T6、T7、T8、T10、T11、T12 已完成，主工程基线为 `empty_mspm0g3507_nortos_ticlang/`，自写源码区为 `Users/`。

当前最高优先级是 `T13 - 电机上板调试与直线行进整合`：在蜂鸣器烧录已跑通的基础上，先车轮悬空确认电机驱动板通信、闭环使能、通道映射、方向和可靠停车，再低速落地调左右轮速度比例，使小车能直线行进一小段。所有硬件绑定代码都应以 `empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.h` 的当前宏名为准；如后续 SysConfig 命名变化，必须同步更新驱动引用。
