# TI_Car

基于 TI MSPM0G3507 的三轮智能物流小车工程，用于 2026 年第三次积分赛。底盘为两个动力轮加一个万向轮，开发环境为 Code Composer Studio、TI Clang、DriverLib 和 SysConfig。

## 当前基线

- 唯一主工程：`empty_mspm0g3507_nortos_ticlang/`
- 自写源码：`Users/`
- SysConfig 源文件：`empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg`
- 芯片：MSPM0G3507，LQFP-64(PM)
- 当前 SDK 基线：MSPM0 SDK 2.09.x

不要在 `empty_mspm0g3507/` 旧空模板中开发，也不要手动修改 `Debug/syscfg/ti_msp_dl_config.c/h` 或自动生成的 makefile。

## 目录说明

| 路径 | 用途 |
| --- | --- |
| `empty_mspm0g3507_nortos_ticlang/` | 可直接导入 CCS 的当前主工程，包含工程元数据、入口文件、SysConfig 和目标配置 |
| `Users/users.c/.h` | 当前硬件联调入口，负责 OLED、蜂鸣器、舵机、VOFA+ 和电机测试流程 |
| `Users/Drivers/OLED/` | SSD1306/SH1106 I2C 显示驱动 |
| `Users/Drivers/VL53L0X/` | 三路 VL53L0X 地址分配、探测和测距驱动 |
| `Users/Drivers/Motor/` | 电机驱动板 UART/Modbus-like 协议、CRC、速度与 PID 接口 |
| `Users/App/T13_MotorTest/` | 电机通道、方向、停车和直线速度标定测试框架 |
| `Users/Common/` | 工程通用类型定义 |
| `Docs/md文档/` | 项目架构、工作流和任务设计文档 |
| `Docs/硬件接线与烧录记录/` | 已验证的烧录与 PCB 实物记录 |
| `Docs/MSPM0G3507_SysConfig_当前引脚配置汇总.md` | 当前引脚和外设资源人工核对表 |

商家例程、STM32/Keil 工程、CMSIS 预编译库、压缩包和上位机 EXE 只保存在本地资料库，不进入 Git 仓库。

## 硬件验证状态

| 模块 | 当前状态 | 已确认信息 |
| --- | --- | --- |
| 蜂鸣器 | 已上板验证 | GPIO 输出和烧录链路正常 |
| OLED | 已上板验证 | SSD1306，地址 `0x3C`，I2C1，SDA=`PB3`，SCL=`PB2` |
| VL53L0X | 已上板验证 | 三路轮询和距离变化可用；前=`PA22`、右=`PB20`、左=`PA21` 控制 XSHUT，右侧稳定性略差 |
| 三路舵机 | 已上板验证 | `PB12`、`PB4`、`PB5`，50 Hz PWM；舵机使用独立 5 V 并与主控共地 |
| UART0 / VOFA+ | 已上板验证 | `PA0` TX、`PA1` RX，115200 8N1，ASCII 命令和 CSV 遥测可用 |
| 电机 UART1 | 协议与 TX 已验证，整车调试中 | `PA8` TX、`PA9` RX，站号 `0x0A`；已确认 B 为左轮、D 为右轮，前进目标为 B=-20、D=+20；当前仍需解决驱动板供电和物理串口连接可靠性 |
| IMU | 尚未上板验收 | SysConfig 已规划 SPI0，驱动未形成可用基线 |
| MaixCam | 尚未上板验收 | SysConfig 已规划 UART2，协议驱动未形成可用基线 |

“已上板验证”只表示对应基础功能已经在当前硬件上观察到正确现象，不代表比赛任务闭环已经完成。

## 关键串口方向

UART 信号按发送端和接收端交叉连接：

```text
TI PA8 / MOTOR_TX_TI  -> 电机驱动板 RX
TI PA9 / MOTOR_RX_TI  <- 电机驱动板 TX
TI GND                -- 电机驱动板 GND
```

USB-TTL 直接调试驱动板时同样是 `TXD -> 驱动板 RX`、`RXD <- 驱动板 TX`、`GND -> GND`，不要连接 USB-TTL 的 3.3 V 给已经独立供电的板卡反向供电。

## 导入与构建

1. 安装 CCS 和匹配的 MSPM0 SDK。
2. 在 CCS 中导入 `empty_mspm0g3507_nortos_ticlang/`，不要导入旧模板目录。
3. 打开 `.syscfg`，确认本机 SDK 能正常解析外设配置。
4. Clean 后重新 Build，让 CCS/SysConfig 自动生成 `Debug/` 内容。
5. 通过板载调试器或 SWD 下载，首次测试优先使用蜂鸣器和 OLED 等低风险模块。

本机已使用 TI Arm Clang 5.1.1 LTS 和 MSPM0 SDK 2.09.00.01 完成 Debug 构建。

## 电机安全

- 第一次发送速度前必须悬空车轮。
- 12 V 与 GND 使用可靠端子固定，不能让散开的铜丝相碰。
- 主控、USB-TTL 和驱动板必须共地，但不同电源输出不能直接并联。
- 当前电机供电曾出现疑似短接/BMS 保护，确认供电稳定前不要进行落地运行。

## 协作入口

- 项目上下文：`CONTEXT.md`
- 当前任务：`TASKS.md`
- 任务下发与结果回收：`OUTBOX.md`、`INBOX.md`
- 目录与工作流规范：`Docs/md文档/TI_Car_工作流与目录架构规范.md`
- SysConfig 入门：`Docs/md文档/工作文档/T1/SysConfig/TI_Car_CCS_SysConfig_保姆级上手.md`

提交前应确保没有纳入 `Debug/`、固件二进制、密钥、上位机 EXE 或未经整理的第三方工程。
