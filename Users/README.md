# TI_Car 自写源码区

`Users/` 是项目自写代码的唯一主目录，通过 CCS linked folder 纳入 `empty_mspm0g3507_nortos_ticlang/`。商家例程和其他芯片平台的工程只用于理解协议，不直接复制进这里。

## 当前内容

| 路径 | 作用 | 状态 |
| --- | --- | --- |
| `users.c/.h` | 当前统一初始化和周期任务入口，承载硬件联调页面及临时测试逻辑 | 可构建，持续整理中 |
| `Drivers/OLED/` | SSD1306/SH1106 I2C 驱动、显存和 5x7 字符显示 | SSD1306 `0x3C` 已验证 |
| `Drivers/VL53L0X/` | 三路 XSHUT 地址分配、探测、测距和错误状态 | 三路基础测距已验证 |
| `Drivers/Motor/` | UART1、Modbus CRC16、闭环使能、轮速、PID 和反馈解析 | UART TX 与协议帧已验证，驱动板供电/接线仍在调试 |
| `App/T13_MotorTest/` | 电机通道、方向、停车和直线速度标定测试 | 已用于 B/D 通道确认 |
| `Common/ti_car_types.h` | 通用状态类型 | 可用 |

舵机、蜂鸣器和 UART0/VOFA+ 当前已经在 `users.c` 中完成上板测试，但尚未拆成各自独立的 `Drivers/Servo`、`Drivers/Buzzer` 和 `Drivers/Bluetooth` 模块。IMU、MaixCam、Key、MotionControl、Navigation 和 Competition 仍属于后续工作，不应在文档中标记为已完成驱动。

## 代码边界

- 驱动函数使用模块前缀，例如 `Motor_SetWheelSpeeds`、`OLED_ShowString`、`VL53L0X_ReadMeasurement`。
- 新外设先在 `Users/Drivers/<Module>/` 建立清晰接口，再由应用层调用。
- 不手动修改 `Debug/syscfg/ti_msp_dl_config.c/h` 或 `Debug/` 下的 makefile。
- 外设和引脚发生变化时先修改 `.syscfg`，重新生成后再同步驱动引用。
- 临时上板测试可以放在 `users.c`，确认稳定后应拆回对应驱动或应用模块。

## 当前硬件映射

```text
OLED:       I2C1, PB3 SDA, PB2 SCL, 0x3C
VL53L0X:    I2C0, front PA22, right PB20, left PA21
Motor:      UART1, PA8 TX, PA9 RX, 115200 8N1
Bluetooth:  UART0, PA0 TX, PA1 RX, 115200 8N1
MaixCam:    UART2, PB15 TX, PB16 RX, 115200 8N1
Servo:      PB12 / PB4 / PB5, 50 Hz PWM
```

当前电机映射为左轮 B 通道并取反、右轮 D 通道不取反；正向低速测试目标为左轮逻辑速度 `+20`、右轮逻辑速度 `+20`，协议层实际写入 B=`-20`、D=`+20`。
