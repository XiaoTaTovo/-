# TI_Car 目录文件初步理解

更新时间：2026-07-06

本文是当前目录扫描后的“地图”。它解释每个主要文件夹和关键文件的用途，帮助后续对话不乱改、不乱搬、不乱编译。

## 根目录

| 路径 | 作用 | 是否参与编译 | 备注 |
| --- | --- | --- | --- |
| `AGENTS.md` | 项目硬规则和协作规范 | 否 | 新对话必须读 |
| `CONTEXT.md` | 长期上下文、当前事实 | 否 | 主控吸收结果后更新 |
| `TASKS.md` | 任务看板和依赖关系 | 否 | 主控维护 |
| `INBOX.md` | 执行对话回写摘要 | 否 | 主控吸收后清空未处理 |
| `OUTBOX.md` | 主控下发任务卡 | 否 | 执行对话从这里认领 |
| `empty_mspm0g3507/` | TI SDK 空工程模板 | 否 | 参考/备份，不写新代码 |
| `empty_mspm0g3507_nortos_ticlang/` | 当前 CCS 主工程 | 是 | 当前唯一开发入口 |
| `Docs/` | 资料和工作文档 | 否 | 不直接编译 |
| `Users/` | 自写源码区 | 是 | 当前已有 Motor、OLED、VL53L0X 基础模块 |
| `MCP/`、`Projects/`、`Rules/`、`Skills/`、`WorkFlow/` | AI 工作站模板目录 | 否 | 暂保留，不参与嵌入式工程 |

## `empty_mspm0g3507/`

这是 TI SDK 导出的原始 empty 示例。

关键文件：

- `empty_mspm0g3507.c`：最小 main，只调用 SysConfig 初始化。
- `empty_mspm0g3507.syscfg`：基础空配置，不是当前实车配置。
- `README.md`：TI empty 示例说明。
- `gcc/`、`ticlang/`、`iar/`、`keil/`：不同编译器/IDE 的工程入口。

判断：保留它能帮助查 TI 原始工程结构，但不要在这里开发。

## `empty_mspm0g3507_nortos_ticlang/`

这是当前从 CCS 导入并配置过 SysConfig 的主工程。

关键文件：

- `.project`：Eclipse/CCS 工程描述。
- `.cproject`：C/C++ 构建配置，包含 include path、source entry、编译选项等。
- `.ccsproject`：CCS 工程元信息。
- `.clangd`：辅助 clangd 识别项目。
- `empty_mspm0g3507.c`：当前 main，后续会逐步调用 `Users/` 中的模块初始化和任务调度。
- `empty_mspm0g3507.syscfg`：当前真实 SysConfig，已配置 GPIO、UART、I2C、SPI、PWM。
- `README.md`：TI 示例说明。
- `targetConfigs/MSPM0G3507.ccxml`：仿真/下载目标配置。
- `Debug/`：构建输出目录，包含 makefile、对象文件、map、out、syscfg 生成文件。
- `Debug/syscfg/ti_msp_dl_config.c/h`：SysConfig 生成代码，只读，不手动改。

判断：所有实车开发最终都要接入此工程。

## `Users/`

当前已通过 CCS linked folder 接入主工程，用于硬件驱动和自写业务代码。

建议用途：

- `Users/Drivers/`：Motor、Servo、OLED、VL53L0X、IMU、MaixCam、Buzzer、Key、Bluetooth。
- `Users/App/`：MotionControl、TaskStateMachine、Competition、Navigation。
- `Users/Common/`：CRC、协议解析、环形缓冲、数学工具、公共类型。

当前已落地：

- `Users/users.c/h`：`Users_Init()` / `Users_Task()` 入口骨架，当前尚未接入具体硬件动作。
- `Users/Common/ti_car_types.h`：项目公共类型和状态码。
- `Users/Drivers/Motor/`：UART1 / Modbus-like 电机驱动板通信基础层。
- `Users/Drivers/OLED/`：I2C1 OLED 基础显示层，支持 SSD1306/SH1106 显式配置。
- `Users/Drivers/VL53L0X/`：三路 VL53L0X XSHUT 地址分配和基础测距。

判断：这是后续最重要的源码区。新增源码仍应按任务卡进入对应 `Users/Drivers/<Module>/` 或 `Users/App/<Module>/`，不要把 `Docs/官方硬件驱动文件/` 整包复制进来。

## `Docs/`

资料总仓。

关键文件：

- `2026第三次积分赛.pdf`：比赛任务规则。
- `硬件pcb图.pdf`：PCB 资料。
- `ti引脚图.png`、`ti引脚图2.png`：引脚/原理图截图。
- `MSPM0G3507_SysConfig_当前引脚配置汇总.md`：人工维护的外设与引脚汇总。

判断：这里是依据区，不是源码区。

## `Docs/md文档/`

工作文档目录。

关键文件：

- `context_inbox_workflow.md`：INBOX/OUTBOX 主控-执行对话流程。
- `TI_Car_工作流与目录架构规范.md`：当前目录职责、主工程入口、资料区/源码区边界。
- `TI_Car_目录文件初步理解.md`：本文。
- `工作文档/T1/`：T1 SysConfig / CCS 基线任务资料。
- `工作文档/T1/SysConfig/TI_Car_CCS_SysConfig_保姆级上手.md`：SysConfig 学习/配置说明。

判断：文档层应服务开发，不要把散乱提示词继续堆到根目录。

## `Docs/官方硬件驱动文件/`

参考资料仓库，内容很多，来源混杂。

### `25_E_CAR/car_motor_icm42688/`

一个较完整的小车参考工程。

有价值文件：

- `motor/comm_motor.c/h`：电机 Modbus 风格组帧、速度设置、闭环设置、编码器清零等参考。
- `motor/comm_modbus.c/h`：Modbus 反馈解析状态机和 CRC16。
- `Hardware/OLED.c/h`、`OLED_Data.c/h`：OLED 显示和字模参考。
- `imu_n/icm42688_drive.c/h`、`imu_algorithm.c/h`：ICM42688 和姿态算法参考。
- `driver/con_angle.c/h`：角度控制 PID 参考。
- `driver/con_track.c/h`：循迹控制 PID 参考。
- `my_math/pid.c/h`：PID 基础实现参考。
- `ti_msp_dl_config.c/h`：该参考工程自己的生成文件，只能看，不能用于当前工程。

判断：适合作为思路来源，但与本项目 SysConfig 命名不完全一致，不能直接编译进来。

### `GY-530 VL53L0X/`

包含 VL53L0X 数据手册、模块图片、Arduino 示例。

有价值点：

- 默认 I2C 地址通常为 `0x29`。
- 多模块必须用 XSHUT 控制逐个改地址。
- 可参考 ST API 或 Arduino 库流程，但要移植成 DriverLib I2C。

### `TOF200C/`

包含 VL53L0X/TOF200C 相关 STM32 示例和标准库文件。

判断：大量 STM32 标准库文件不适合迁移；只提炼 VL53L0X 初始化、测距、地址设置流程。

### `ICM42688/`

包含 ICM42688 数据手册、模块规格书、Arduino/STM32/MSPM0 示例压缩包。

有价值点：

- `WHO_AM_I` 寄存器 `0x75`，期望值 `0x47`。
- Arduino 示例偏 I2C，当前项目走 SPI0，应优先看 SPI 示例或数据手册。
- 当前 SysConfig 用 SPI0、硬件 CS0=PA2、INT=PA13。

### `舵机型号与参数/`

包含商品图和参数文本。

已提炼：

- 标准信号 1000-2000 us。
- 工作角度 90 度。
- 工作电压 3.6-4.8 V。
- 电流小于 350 mA。

判断：当前 PWM 50 Hz、Compare=1500 合理。后续需要机械安装后标定安全角度。

### `驱动板闭环固件及说明 (1)/`

包含闭环固件、说明、测试指令和参考例程。

已提炼：

- 驱动板内部支持速度闭环。
- 可设置电机速度、调 PID、读编码器和速度。
- 测试命令包含 `0A 06 ...` 和 `0A 10 ...`，确认使用 Modbus 风格协议。

判断：这是 T4 的关键资料来源。主控先发目标速度，驱动板做底层速度闭环。

### `通信协议Gemini设计的，看能否直接使用.png`

这是当前 MaixCam UART2 视觉通信协议图，T5 按它实现主控查询和视觉反馈解析。

已提炼：

- 主控命令帧定长 6 字节：`55 AA cmd reserved checksum EE`。
- MaixCam 反馈帧定长 8 字节：`55 AA 11 target_id x_offset y_offset checksum EE`。
- 命令码 `0x01/0x02/0x00` 分别对应找动物、找出口数字、待机休眠。
- `target_id` 表示未识别、动物代号或出口数字代号，`x_offset/y_offset` 为 `int8_t` 百分比偏移。

判断：协议格式可用于 T5 实现；仍需用 MaixCam 端实际程序或串口助手确认发送端完全按图工作。

### `应该是驱动板的STM32F103C8T6例程/`

STM32F103 驱动板协议例程。

有价值文件：

- `MSP_Motor_Ctrl/motor_crc.c/h`：Modbus CRC16。
- `MSP_Motor_Ctrl/motor_set_speed.c/h`：设置闭环、设置四轮速度、设置 PID、编码器相关命令。
- `MSP_Motor_Ctrl/motor_read_enc.c/h`：反馈解析状态机。

风险：

- 依赖 STM32 HAL。
- 存在重复定义变量等代码质量问题。
- 只能提炼协议，不能原样迁移。

## 当前方向判断

你的整理方向是对的：

- 把资料集中进 `Docs/` 是对的。
- 把官方/商家驱动例程单独放进 `Docs/官方硬件驱动文件/` 是对的。
- 把我们自己的代码预留到 `Users/` 是对的。
- 主工程保留在 `empty_mspm0g3507_nortos_ticlang/` 是对的。
- 电机先利用驱动板闭环是对的，主控后续再做外层运动控制和蓝牙调参。

需要纠偏的地方：

- 不要把参考例程叫“官方硬件驱动文件”后就默认可信可直接移植；其中很多是 STM32/Arduino/旧工程。
- 不要把 `Debug/syscfg` 生成文件当源码改。
- 不要把 `Docs` 下资料加入 CCS 编译。
- 不要在 T2 之前让多个驱动对话同时创建不同风格目录。

## OLED 型号判断

当前最可能是 SSD1306，但要按下面顺序确认：

1. 看屏幕尺寸和商品页：0.96 寸 128x64 多为 SSD1306，1.3 寸多为 SH1106。
2. 用 I2C 扫描确认地址：常见 `0x3C` 或 `0x3D`。
3. 用 SSD1306 初始化画边框和字符。
4. 如果显示正常，按 SSD1306 继续。
5. 如果字符横向偏移、边缘列异常，尝试 SH1106 的 `X += 2` 列偏移。
6. 地址不能单独证明型号，因为 SSD1306 和 SH1106 都可能在 `0x3C`。

## 后续接轨思路

先做薄驱动层：

- `Motor`：封装 UART1 + Modbus CRC + 速度/PID/编码器命令。
- `Servo`：封装 PWM Compare。
- `OLED`：封装 I2C 写命令/数据和调试页面。
- `VL53L0X`：封装 XSHUT 地址分配和三向距离。
- `IMU`：封装 SPI 读 WHO_AM_I、角速度、姿态。
- `Bluetooth`：封装 UART0 调参/VOFA+ 输出。

再做中间层：

- `MotionControl`：把“目标速度、目标距离、目标角度”转换为 Motor/IMU/VL53L0X 调用。
- `Navigation`：保留队友 4x4 BFS 逻辑。
- `Competition`：按比赛任务组织流程。

最后由 `main()` 调用：

1. `SYSCFG_DL_init()`
2. `Users` 各模块 `Init`
3. 任务状态机循环
