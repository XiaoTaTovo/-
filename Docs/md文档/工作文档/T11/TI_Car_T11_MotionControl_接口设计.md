# T11 双轮差速底盘运动控制接口设计

更新时间：2026-06-18

## 1. 任务认领与边界

认领任务：`T11 - 双轮差速底盘运动控制接口设计`。

本任务只输出 `MotionControl` 接口草案、模块边界和实测参数清单，不实现底层 UART 电机协议，不修改 `.syscfg`，不修改 SysConfig 生成文件，不合入队友导航代码。

当前底盘按“三轮差速车”处理：

- 左动力轮：由电机驱动板一路电机通道控制。
- 右动力轮：由电机驱动板一路电机通道控制。
- 万向轮：只提供支撑，不参与运动学解算。

因此后续运动控制不能按四轮麦轮、四轮全向或四路独立底盘建模。即使电机驱动板支持四路电机，上层也应优先暴露“左轮/右轮”两路动力接口。

## 2. 分层位置

建议后续目录落点：

```text
Users/
  App/
    MotionControl/
      motion_control.h
      motion_control.c
```

`MotionControl` 位于中间逻辑层，向上服务 `Navigation` / `Competition`，向下调用 `Motor` / `IMU` / `VL53L0X`。它不直接组 Modbus 帧，也不直接操作 UART1。

调用关系建议如下：

```text
Competition / Navigation
        |
        v
MotionControl
        |
        +-- Motor：左右轮目标速度、编码器/速度反馈
        +-- IMU：Yaw 角、角速度、转向闭环反馈
        +-- VL53L0X：前/左/右距离，辅助对墙和避障
```

## 3. 运动学抽象

基础输入：

- 线速度 `v`：车体前进方向速度，单位建议为 `mm/s`。
- 角速度 `w`：绕车体中心的偏航角速度，单位建议为 `mdeg/s` 或内部定点弧度。
- 轮距 `L`：左右动力轮接地点中心距离，单位 `mm`。

差速换算：

```text
left_speed  = v - w * L / 2
right_speed = v + w * L / 2
```

实际 C 实现时建议避免在主控制周期中大量使用浮点，可把角速度统一为 `mdeg/s`，在内部用 `int32_t` 定点计算。调试文档和 VOFA+ 输出可以保留浮点换算值，方便看趋势。

符号约定建议：

| 项目 | 正方向 |
| --- | --- |
| `linear_mm_s > 0` | 小车前进 |
| `linear_mm_s < 0` | 小车后退 |
| `angular_mdeg_s > 0` | 原地左转或逆时针转 |
| `angular_mdeg_s < 0` | 原地右转或顺时针转 |
| 左右轮速度正值 | 对应车体前进方向 |

左右轮电机通道、正反转极性必须实车确认，不能在 T11 阶段写死。

## 4. MotionControl API 草案

以下是建议的头文件草案，供 T2 建目录后落地。注释保留中文，便于后续硬件调试时快速确认单位和边界。

```c
#ifndef MOTION_CONTROL_H
#define MOTION_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MOTION_CONTROL_OK = 0,
    MOTION_CONTROL_ERR_BUSY,
    MOTION_CONTROL_ERR_PARAM,
    MOTION_CONTROL_ERR_MOTOR,
    MOTION_CONTROL_ERR_IMU,
    MOTION_CONTROL_ERR_TOF,
    MOTION_CONTROL_ERR_TIMEOUT
} MotionControl_Status;

typedef enum {
    MOTION_CONTROL_STATE_IDLE = 0,
    MOTION_CONTROL_STATE_SPEED,
    MOTION_CONTROL_STATE_MOVE_DISTANCE,
    MOTION_CONTROL_STATE_TURN_ANGLE,
    MOTION_CONTROL_STATE_BRAKE,
    MOTION_CONTROL_STATE_FAULT
} MotionControl_State;

typedef struct {
    uint16_t wheel_diameter_mm;       /* 动力轮直径，实测后填写 */
    uint16_t wheel_track_mm;          /* 左右动力轮中心距，实测后填写 */
    uint16_t cell_distance_mm;        /* 比赛场地单格距离 */
    uint16_t max_linear_mm_s;         /* 最大线速度限幅 */
    uint16_t max_angular_mdeg_s;      /* 最大角速度限幅 */
    uint16_t accel_limit_mm_s2;       /* 线速度斜坡限制 */
    uint16_t turn_accel_limit_mdeg_s2;/* 角速度斜坡限制 */
    uint16_t stop_tolerance_mm;       /* 直行停止误差 */
    uint16_t turn_tolerance_mdeg;     /* 转向停止误差 */
} MotionControl_Config;

typedef struct {
    MotionControl_State state;
    int16_t target_linear_mm_s;
    int32_t target_angular_mdeg_s;
    int32_t target_distance_mm;
    int32_t target_angle_mdeg;
    int32_t current_distance_mm;
    int32_t current_angle_mdeg;
    uint16_t last_error;
} MotionControl_Runtime;

MotionControl_Status MotionControl_Init(const MotionControl_Config *config);
MotionControl_Status MotionControl_SetConfig(const MotionControl_Config *config);
MotionControl_Status MotionControl_GetRuntime(MotionControl_Runtime *runtime);

/* 设置连续速度，适合调试、手动控制或路径跟踪。 */
MotionControl_Status MotionControl_SetLinearAngular(int16_t linear_mm_s,
                                                    int32_t angular_mdeg_s);

/* 走指定距离，distance_mm 可正可负；内部使用编码器为主、IMU 修正航向。 */
MotionControl_Status MotionControl_MoveDistance(int32_t distance_mm,
                                                uint16_t speed_mm_s);

/* 走比赛网格，可由 Navigation 直接调用；cell_count 通常为 1。 */
MotionControl_Status MotionControl_MoveCell(int16_t cell_count);

/* 原地转角，正值左转，负值右转；建议 T9 只调用 90/180 度等离散角。 */
MotionControl_Status MotionControl_TurnAngle(int32_t angle_mdeg,
                                             uint16_t angular_speed_mdeg_s);

/* 普通停止会做减速；急停直接下发 0 速并进入刹停/故障保护路径。 */
MotionControl_Status MotionControl_Stop(void);
MotionControl_Status MotionControl_EmergencyStop(void);

/* 周期调度入口，由 main 或任务状态机按固定周期调用，例如 5 ms 或 10 ms。 */
void MotionControl_Update(uint32_t dt_ms);

bool MotionControl_IsBusy(void);
bool MotionControl_IsFault(void);
MotionControl_Status MotionControl_ClearFault(void);

#endif
```

## 5. T4 Motor 需要提供的接口

T4 电机通信层建议隐藏 UART1、Modbus CRC、寄存器地址和驱动板四路能力，对上至少提供以下能力：

```c
typedef enum {
    MOTOR_WHEEL_LEFT = 0,
    MOTOR_WHEEL_RIGHT
} Motor_Wheel;

typedef struct {
    int32_t encoder_count;
    int16_t speed_mm_s;
    uint16_t status;
} Motor_WheelFeedback;

Motor_Status Motor_SetWheelSpeed(Motor_Wheel wheel, int16_t speed_mm_s);
Motor_Status Motor_SetDifferentialSpeed(int16_t left_mm_s, int16_t right_mm_s);
Motor_Status Motor_StopAll(void);
Motor_Status Motor_GetWheelFeedback(Motor_Wheel wheel, Motor_WheelFeedback *feedback);
Motor_Status Motor_ClearEncoder(void);
```

如果驱动板速度寄存器单位不是 `mm/s`，建议由 `Motor` 模块内部通过标定参数完成换算，避免 `MotionControl` 直接依赖电机板寄存器单位。

需要 T4 实测确认：

- 左动力轮对应电机板哪个通道。
- 右动力轮对应电机板哪个通道。
- 正速度命令是否让车体前进。
- 速度寄存器单位、限幅和饱和行为。
- 编码器读数方向、溢出范围和清零命令是否可靠。

## 6. IMU / VL53L0X 依赖接口

IMU 建议提供：

```c
IMU_Status IMU_GetYawMdeg(int32_t *yaw_mdeg);
IMU_Status IMU_GetGyroZMdps(int32_t *gyro_z_mdps);
IMU_Status IMU_ResetYawReference(void);
```

用途：

- `TurnAngle` 以 IMU yaw 作为主要闭环反馈。
- `MoveDistance` 中用 yaw 偏差做左右轮微调，减少直行跑偏。
- IMU 不可用时，允许降级为编码器差速估计，但要降低速度并上报风险。

VL53L0X 建议提供：

```c
VL53L0X_Status VL53L0X_GetDistanceMm(VL53L0X_Direction dir, uint16_t *distance_mm);
```

用途：

- 前向 ToF 用于走格前的障碍和停车余量判断。
- 左/右 ToF 可作为对墙居中、贴边修正或迷宫边界感知输入。
- ToF 不应替代编码器距离闭环；它更适合做慢速修正和安全判断。

## 7. T9 Navigation / Competition 调用方式

导航层只表达离散动作，不直接关心左右轮速度：

```c
MotionControl_MoveCell(1);
MotionControl_TurnAngle(90000, 60000);   /* 左转 90 度，60 deg/s */
MotionControl_TurnAngle(-90000, 60000);  /* 右转 90 度 */
MotionControl_Stop();
```

建议 T9 的动作状态机遵循：

1. 调用 `MotionControl_MoveCell` 或 `MotionControl_TurnAngle`。
2. 每个主循环调用 `MotionControl_Update`。
3. 轮询 `MotionControl_IsBusy` 或接收完成事件。
4. 完成后再更新格子坐标和朝向。
5. 若 `MotionControl_IsFault` 为真，进入异常处理，不继续规划下一格。

这样 T9 可以保留队友 `nav_map` / BFS 的纯逻辑，运动细节集中到 `MotionControl`。

## 8. 闭环策略建议

第一阶段建议采用三层闭环：

| 层级 | 执行者 | 反馈来源 | 说明 |
| --- | --- | --- | --- |
| 电机速度内环 | 电机驱动板 | 驱动板编码器 | 驱动板已有闭环，MSPM0 只给目标速度 |
| 直行距离外环 | MotionControl | 左右编码器平均值 | 控制走固定距离和走一格 |
| 转角/航向外环 | MotionControl | IMU yaw / gyro_z | 控制原地转角和直行航向修正 |

前期实现优先级：

1. `SetLinearAngular`：先能连续控制左右轮。
2. `Stop` / `EmergencyStop`：先有可靠停车。
3. `MoveDistance`：编码器平均距离闭环。
4. `TurnAngle`：IMU yaw 闭环。
5. `MoveCell`：包装 `MoveDistance(cell_distance_mm)`。
6. ToF 对墙修正：等 VL53L0X 稳定后再加入。

## 9. 安全与边界条件

必须处理的边界：

- 所有速度命令都要限幅，超过 `max_linear_mm_s` / `max_angular_mdeg_s` 时截断。
- 从静止到目标速度要有斜坡，避免打滑和供电跌落。
- `MoveDistance` 和 `TurnAngle` 必须有超时保护。
- 编码器或 IMU 数据长时间无更新，应停车并进入 `FAULT`。
- 前向 ToF 距离小于安全阈值时，禁止继续高速前进。
- `EmergencyStop` 不等待状态机完成，直接下发左右轮 0 速。
- 蓝牙/VOFA+ 调参只能修改限幅和 PID 参数，不能绕过急停和最大速度限制。

## 10. 待实测参数清单

后续实车必须补齐：

| 参数 | 用途 | 当前状态 |
| --- | --- | --- |
| 左右轮直径 `wheel_diameter_mm` | 编码器距离换算 | 待实测 |
| 左右轮中心距 `wheel_track_mm` | 差速转角换算 | 待实测 |
| 单格距离 `cell_distance_mm` | `MoveCell` | 需按赛题/场地确认 |
| 左轮电机通道 | Motor 映射 | 待实测 |
| 右轮电机通道 | Motor 映射 | 待实测 |
| 左右轮正方向 | 速度符号 | 待实测 |
| 编码器每圈计数或驱动板速度单位 | 距离/速度换算 | 待 T4 固化 |
| 驱动板速度命令范围 | 限幅 | 待 T4 固化 |
| 直行 PID / 航向修正参数 | 外环控制 | 待调参 |
| 转向 PID / 停止阈值 | 转角控制 | 待调参 |
| 前向安全距离 | 避障停车 | 待 T6 实测 |
| 左右 ToF 安装偏置 | 对墙修正 | 待 T6 实测 |

## 11. 验收结论

T11 当前输出为接口设计稿，不占用新增硬件资源，不修改 SysConfig，不进入 CCS 构建。后续 T2 建立 `Users/App/MotionControl` 目录后，可按本文 API 草案落地头文件；T4 电机层完成左右轮速度和编码器反馈接口后，再实现 `MotionControl_SetLinearAngular`、`MoveDistance` 和 `TurnAngle`。
