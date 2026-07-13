# T6 VL53L0X 测距模块

## 任务边界

- 本目录只处理 `Drivers/VL53L0X`，不修改 `.syscfg`，不手动修改 `Debug/syscfg/ti_msp_dl_config.c/h`。
- 当前硬件基线来自 `empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.h`：I2C0=`I2C_VL53L0X`，400 kHz。
- XSHUT 方向固定为：前=`PA22/PIN_VL53L0X_1`，右=`PB20/PIN_VL53L0X_2`，左=`PA21/PIN_VL53L0X_3`。

## 地址分配流程

1. `SYSCFG_DL_init()` 完成 GPIO/I2C 初始化后，调用 `VL53L0X_Init()`。
2. 驱动先把三路 XSHUT 全部拉低，确保所有模块退出 I2C 总线。
3. 依次释放前、右、左三路 XSHUT，每次只让一个模块保持默认地址 `0x29`。
4. 对当前模块读取 `MODEL_ID`，期望值为 `0xEE`。
5. 向寄存器 `0x8A` 写入新的 7-bit 地址：
   - 前：`0x30`
   - 右：`0x31`
   - 左：`0x32`
6. 再用新地址读取 `MODEL_ID` 复核，成功后保留该模块在线。

## 对外 API

- `VL53L0X_Init()`：完成 XSHUT 上电排序和地址分配。
- `VL53L0X_AssignAddresses()`：只执行地址分配流程，便于调试。
- `VL53L0X_Probe(sensor)`：按已分配地址读取 `MODEL_ID`。
- `VL53L0X_ReadDistance(sensor, &distance_mm)`：读取指定方向距离。
- `VL53L0X_ReadMeasurement(sensor, &measurement)`：读取距离、range status 和 valid 标记。
- `VL53L0X_GetAddress(sensor)`：返回当前方向的 7-bit I2C 地址。

## 当前限制

- 本版没有整包移植 ST 官方 VL53L0X API，也没有搬运 STM32/Arduino 库。
- `VL53L0X_ReadMeasurement()` 仅实现公开示例中的单次测距寄存器流程，适合验证 I2C、地址分配和基础读数；稳定量程、校准、timing budget、VCSEL 参数等仍应后续接入 ST 官方 API 或经确认的最小初始化序列。
- 实车安装后需要用单个遮挡测试复核“前/右/左”和 PCB 标签是否完全一致。

## 建议验收

1. 烧录后调用 `VL53L0X_Init()`，确认三路地址分配无 NACK。
2. 分别调用 `VL53L0X_Probe(VL53L0X_SENSOR_FRONT/RIGHT/LEFT)`，确认 `MODEL_ID=0xEE`。
3. 分别遮挡前、右、左模块，确认方向映射正确。
4. 若读数长期 `NOT_READY` 或 `RANGE_STATUS` 非 0，下一步优先接入 ST 官方初始化/校准流程。
