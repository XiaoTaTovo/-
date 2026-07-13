# T4 Motor UART 协议说明

更新时间：2026-06-18

## 任务边界

本目录只处理电机驱动板 UART1 通信基础层，不修改 `.syscfg`、SysConfig 生成文件或 CCS 工程元数据。当前硬件基线来自 `empty_mspm0g3507_nortos_ticlang/Debug/syscfg/ti_msp_dl_config.h`：

| 项目 | 当前配置 |
| --- | --- |
| UART 实例 | `UART_motor_INST` / UART1 |
| TX/RX | PA8 / PA9 |
| 串口参数 | 115200 8N1 |
| 驱动板站号 | `0x0A` |

## 参考来源

- `Docs/官方硬件驱动文件/驱动板闭环固件及说明 (1)/闭环固件说明.txt`
- `Docs/官方硬件驱动文件/驱动板闭环固件及说明 (1)/驱动板到货测试说明.txt`
- `Docs/官方硬件驱动文件/25_E_CAR/car_motor_icm42688/motor/comm_motor.c`
- `Docs/官方硬件驱动文件/25_E_CAR/car_motor_icm42688/motor/comm_modbus.c`
- `Docs/官方硬件驱动文件/应该是驱动板的STM32F103C8T6例程/MSP_Motor_Ctrl/motor_set_speed.c`
- `Docs/官方硬件驱动文件/应该是驱动板的STM32F103C8T6例程/MSP_Motor_Ctrl/motor_read_enc.c`

以上资料只提炼协议格式、寄存器和 CRC 思路，未直接复制 STM32 HAL 或旧工程代码。

## 帧格式

驱动板使用 Modbus RTU 风格帧：

```text
写单寄存器 0x06:
  [站号][0x06][寄存器高][寄存器低][值高][值低][CRC低][CRC高]

写多寄存器 0x10:
  [站号][0x10][起始寄存器高][起始寄存器低][寄存器数量高][寄存器数量低][字节数][数据...][CRC低][CRC高]

读保持寄存器 0x03:
  请求: [站号][0x03][起始寄存器高][起始寄存器低][寄存器数量高][寄存器数量低][CRC低][CRC高]
  响应: [站号][0x03][字节数][寄存器数据...][CRC低][CRC高]
```

CRC 为标准 Modbus CRC16，初值 `0xFFFF`，多项式 `0xA001`，发送时低字节在前。

## 已固化寄存器

| 寄存器 | 作用 | 函数 |
| --- | --- | --- |
| `0x0000` 起，4 个寄存器 | 四路目标速度 | `Motor_SetRawSpeeds` / `Motor_SetWheelSpeeds` |
| `0x0004` 起，4 个寄存器 | 清除 A-D 编码器 | `Motor_ClearEncoder` / `Motor_ClearAllEncoders` |
| `0x0008` | 闭环使能，`1` 为使能 | `Motor_SetClosedLoop` |
| `0x0009` 起，4 个寄存器 | 参考例程用作编码器/速度读取触发位，仍需实测确认 | `Motor_RequestEncoderSnapshot` |
| `0x0015` 起，12 个寄存器 | 四路 PID，顺序为 A/B/C/D 的 Kp/Ki/Kd，按 `float * 1000` 转 `uint16_t` | `Motor_SetAllPID` |

## 上层接口约束

当前小车是左、右两个动力轮加一个万向轮。`Motor_SetWheelSpeeds(left, right)` 是推荐给 `MotionControl` 的接口；四路 `Motor_SetRawSpeeds` 只作为调试和实测映射使用。

当前悬空串口测试已确认：B 通道对应左轮，D 通道对应右轮；小车前进时 B 需要负值、D 需要正值。因此当前 `Motor_WheelMap_t` 使用左=B 且取反、右=D 且不取反。该结论只确认了通道和方向，驱动板 12 V 供电、串口接插件和可靠停车仍需完成稳定性验收。

## 接收策略

`Motor_OnRxByte(uint8_t byte)` 是字节级解析状态机，适合在 UART1 RX 中断中调用；它只接受站号 `0x0A`、功能码 `0x03` 的读寄存器响应。写命令的回显/确认帧暂不作为业务数据处理，后续如驱动板实际会回显 `0x06/0x10`，再扩展解析状态机。

## 待实测风险

- B=左轮、D=右轮以及前进方向已经通过悬空串口测试确认；仍需在供电和接线稳定后复测并记录最终线序。
- 速度单位、最大安全速度、电机正反方向需要实测标定。
- `0x0009~0x000C` 的编码器/速度读取触发语义来自参考例程，仍需用串口助手验证。
- 读编码器和速度的寄存器起始地址、数量还没有完整说明，当前提供通用 `Motor_RequestRegisters` 入口。
- PID 的缩放 `*1000` 来自 STM32 参考例程，写入前建议先备份驱动板默认参数。
