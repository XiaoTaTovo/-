# T1 执行提示词：SysConfig / CCS 基线核对与同步

你现在认领 TI_Car 项目的 `T1 - SysConfig / CCS 基线核对与同步`。

## 项目身份

这是一个基于 TI MSPM0G3507 的智能物流小车嵌入式工程，主力环境为 TI Code Composer Studio（CCS），使用 C 语言、TI DriverLib 和 SysConfig。目标芯片为 `MSPM0G3507`，封装为 `LQFP-64(PM)`。

## 开始前必须读取

请先读取以下文件：

- `AGENTS.md`
- `CONTEXT.md`
- `TASKS.md`
- `MSPM0G3507_SysConfig_当前引脚配置汇总.md`
- `empty_mspm0g3507/empty_mspm0g3507.syscfg`
- `empty_mspm0g3507/empty_mspm0g3507.c`

## 当前已知矛盾

根目录 `MSPM0G3507_SysConfig_当前引脚配置汇总.md` 描述了一套完整外设配置，包括 GPIO、UART、I2C、SPI、PWM。

但当前实际 `empty_mspm0g3507/empty_mspm0g3507.syscfg` 需要重新核对：它可能仍只有基础 `SYSCTL`、`ProjectConfig`、`Board` 配置，尚未包含汇总文档中的外设模块。

你的首要目标是判断：

1. 汇总文档描述的是已经生成过的真实结果，还是目标规划。
2. 当前 `.syscfg` 是否已经同步了这些外设。
3. CCS 是否能基于当前 `.syscfg` 生成 `ti_msp_dl_config.c/h` 并编译。

## 任务目标

请完成以下工作：

1. 核对 `empty_mspm0g3507/empty_mspm0g3507.syscfg` 当前真实配置。
2. 对照 `MSPM0G3507_SysConfig_当前引脚配置汇总.md` 列出缺失、已匹配、存在疑问的模块。
3. 检查或确认 CCS 工程构建方式，以 CCS 工程为主。
4. 如果你能在 CCS / SysConfig 中操作，请把汇总文档中确认无冲突的配置同步到 `.syscfg`。
5. 生成或确认 `ti_msp_dl_config.c/h`。
6. 检查工程是否可编译。
7. 输出硬件资源冲突检查结果。

## 重点检查资源

- SWD：`PA19` / `PA20` 必须保留给调试。
- VL53L0X：I2C0，SDA=`PA28`，SCL=`PA31`，XSHUT=`PA22/PB20/PA21`。
- OLED：I2C1，SDA=`PB3`，SCL=`PB2`。
- IMU：SPI0，SCLK=`PA11`，MOSI=`PB17`，MISO=`PA10`，CS0=`PA2`，INT=`PA13`。
- UART0 蓝牙/调试：TX=`PA0`，RX=`PA1`，115200 8N1。
- UART1 电机：TX=`PA8`，RX=`PA9`，115200 8N1。
- UART2 MaixCam：TX=`PB15`，RX=`PB16`，115200 8N1。
- Servo PWM：TIMA0_CCP2=`PB12`，TIMA1_CCP0=`PB04`，TIMA1_CCP1=`PB05`，周期 20 ms / 50 Hz。
- 蜂鸣器：`PA25` GPIO 输出。
- 按键：`PA24`、`PA15`、`PB24` GPIO 输入中断。

## 禁止事项

- 不要手动修改 SysConfig 生成文件，例如 `ti_msp_dl_config.c/h`。
- 不要删除或重命名 IDE 工程文件、PDF、非 CCS 示例目录。
- 不要直接写纯寄存器方案；优先使用 SysConfig + DriverLib。
- 不要同时开展 Servo、Motor、MaixCam、VL53L0X、OLED 驱动实现。T1 只负责基线。

## 建议执行顺序

1. 只读扫描工程结构，确认 `.syscfg`、`.projectspec`、源码和生成文件位置。
2. 读取 `.syscfg`，列出当前已有模块。
3. 读取引脚汇总文档，列出目标模块。
4. 做一张差异表：已存在 / 缺失 / 需要人工确认。
5. 检查引脚复用、定时器通道、UART/I2C/SPI 外设占用冲突。
6. 如可操作 CCS / SysConfig，则同步配置并生成文件；否则明确说明无法操作的原因和手动操作步骤。
7. 尝试或说明 CCS 编译验证方式。
8. 回报给主调度对话。

## 最终回报格式

请按以下结构回报：

```text
认领任务：T1 - SysConfig / CCS 基线核对与同步

结论：
- 当前 `.syscfg` 状态：
- 与引脚汇总文档是否一致：
- 是否已生成 `ti_msp_dl_config.c/h`：
- CCS 是否可编译：

已修改文件：
- 如果没有修改，写“无”

差异表：
- 已匹配：
- 缺失：
- 需要人工确认：

冲突检查：
- PA19/PA20：
- UART0/1/2：
- I2C0/1：
- SPI0：
- TIMA0/TIMA1 PWM：
- GPIO 中断：

下一步建议：
- 对 T2-T7 的放行建议：
- 仍阻塞的事项：
```
