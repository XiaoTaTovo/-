# T7 OLED 显示模块说明

## 任务边界

- 认领任务：T7 - OLED 显示模块。
- 修改范围：只新增 `Users/Drivers/OLED/` 下的自写驱动文件，不修改 `.syscfg`，不修改 `Debug/syscfg/ti_msp_dl_config.c/h`。
- 当前硬件资源：`I2C_OLED_INST = I2C1`，SDA=`PB3`，SCL=`PB2`，总线速度 100 kHz。

## 型号判断

当前资料显示参考 OLED 代码使用 8-bit 地址 `0x78`，换算为 7-bit 地址 `0x3C`；初始化序列包含 `0xA8 0x3F`、`0x8D 0x14`，初判为 SSD1306 128x64 I2C 屏。

但 SSD1306 和 SH1106 都可能使用 `0x3C`，不能只靠地址定型号。建议实测顺序：

1. 用 `OLED_ProbeAddress(0x3C)` 和 `OLED_ProbeAddress(0x3D)` 扫描地址。
2. 若商品页/丝印确认是 0.96 寸 128x64，优先传入 `OLED_MakeSSD1306Config(0x3C)`。
3. 若是 1.3 寸屏或显示横向偏 2 列，改传 `OLED_MakeSH1106Config(0x3C)`，该配置会使用列偏移 `+2`。
4. 若仍显示异常，暂停初始化序列继续硬写，先回报型号/屏幕资料差异。

## 当前 API

- `OLED_MakeSSD1306Config()` / `OLED_MakeSH1106Config()`：显式生成型号配置。
- `OLED_ProbeAddress()`：用零长度 I2C 传输探测地址是否应答。
- `OLED_Init()`：按显式型号配置初始化屏幕；`OLED_MODEL_UNKNOWN` 会返回错误。
- `OLED_Clear()` / `OLED_Fill()` / `OLED_Update()`：显存清屏、填充和整屏刷新。
- `OLED_SetPixel()`：设置单点。
- `OLED_ShowChar()` / `OLED_ShowString()`：最小 5x7 ASCII 调试字符显示，页坐标为 0-7。
- `OLED_RenderDebugPage()`：渲染任务状态、前/右/左距离、左右电机速度、错误码。

## 调试页面规划

当前 `OLED_RenderDebugPage()` 预留 5 行：

- 第 0 页：`TASK:<state>`
- 第 1 页：`F:<front> R:<right>`
- 第 2 页：`L:<left>`
- 第 3 页：`M:<left>/<right>`
- 第 4 页：`ERR:<hex>`

剩余第 5-7 页可后续给 IMU 航向、导航坐标、通信状态或按键状态使用。

## CCS 接入说明

本次 T7 未直接修改 CCS 工程配置。并行 T2 已将根目录 `Users/` 通过 CCS linked folder 挂入 `empty_mspm0g3507_nortos_ticlang/`，并加入 `${PROJECT_ROOT}/../Users` 与 `${PROJECT_ROOT}/../Users/Common` include path。

后续在 CCS 中刷新工程并重新 Build 后，新增源码应由自动生成的 Debug makefile 纳入构建：

- `Users/Drivers/OLED/OLED.c`
- `Users/Drivers/OLED/OLED.h`

如果自动生成 makefile 没有拾取新增 `.c`，应在 CCS 中刷新 linked folder 或检查 source entry；不要手动改 `Debug/` 下的 makefile。

## 参考来源

- 参考资料：`Docs/官方硬件驱动文件/25_E_CAR/car_motor_icm42688/Hardware/OLED.c/h`。
- 已提炼内容：SSD1306 初始化序列、128x64 页显存布局、`0x78 -> 0x3C` 地址换算、SH1106 可能需要列偏移 `+2`。
- 未直接搬运内容：旧工程的软件 I2C GPIO bit-bang、STM32/旧 MSPM0 引脚、混杂头文件、完整绘图库和中文点阵。
