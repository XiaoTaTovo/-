#ifndef USERS_DRIVERS_MOTOR_MOTOR_H_
#define USERS_DRIVERS_MOTOR_MOTOR_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ti_msp_dl_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MOTOR_SLAVE_ADDR                 (0x0AU)
#define MOTOR_MAX_FRAME_LEN              (34U)
#define MOTOR_MAX_RX_REGS                (8U)

/* 当前资料确认的寄存器表。未实测项先集中在这里，避免散落硬编码。 */
#define MOTOR_REG_SPEED_START            (0x0000U)
#define MOTOR_REG_ENCODER_CLEAR_START    (0x0004U)
#define MOTOR_REG_CLOSED_LOOP_ENABLE     (0x0008U)
#define MOTOR_REG_ENCODER_SNAPSHOT_START (0x0009U)
#define MOTOR_REG_PID_START              (0x0015U)

typedef enum {
    MOTOR_OK = 0,
    MOTOR_ERROR_ARG,
    MOTOR_ERROR_FRAME_TOO_LONG,
    MOTOR_ERROR_CRC,
    MOTOR_ERROR_UNSUPPORTED
} Motor_Status_t;

typedef enum {
    MOTOR_CHANNEL_A = 0,
    MOTOR_CHANNEL_B = 1,
    MOTOR_CHANNEL_C = 2,
    MOTOR_CHANNEL_D = 3,
    MOTOR_CHANNEL_COUNT = 4
} Motor_Channel_t;

typedef struct {
    Motor_Channel_t left_channel;
    Motor_Channel_t right_channel;
    bool left_inverted;
    bool right_inverted;
} Motor_WheelMap_t;

typedef struct {
    float kp;
    float ki;
    float kd;
} Motor_PID_t;

typedef struct {
    uint8_t function;
    uint8_t register_count;
    uint16_t registers[MOTOR_MAX_RX_REGS];
} Motor_RxFrame_t;

void Motor_Init(const Motor_WheelMap_t *wheel_map);
void Motor_SetWheelMap(const Motor_WheelMap_t *wheel_map);

Motor_Status_t Motor_SetClosedLoop(bool enable);
Motor_Status_t Motor_SetRawSpeeds(int16_t ch_a, int16_t ch_b, int16_t ch_c, int16_t ch_d);
Motor_Status_t Motor_SetWheelSpeeds(int16_t left_speed, int16_t right_speed);
Motor_Status_t Motor_Stop(void);
Motor_Status_t Motor_EmergencyStop(void);

Motor_Status_t Motor_ClearEncoder(Motor_Channel_t channel);
Motor_Status_t Motor_ClearAllEncoders(void);
Motor_Status_t Motor_RequestRegisters(uint16_t start_register, uint16_t register_count);
Motor_Status_t Motor_RequestEncoderSnapshot(Motor_Channel_t channel);
Motor_Status_t Motor_SetAllPID(const Motor_PID_t pid[MOTOR_CHANNEL_COUNT]);

void Motor_OnRxByte(uint8_t byte);
void Motor_ResetRxParser(void);
bool Motor_HasNewFrame(void);
Motor_Status_t Motor_GetLastFrame(Motor_RxFrame_t *frame);
void Motor_ClearNewFrameFlag(void);

uint16_t Motor_CalcModbusCRC16(const uint8_t *data, uint16_t length);
uint32_t Motor_GetTxFrameCount(void);
uint8_t Motor_GetLastTxFrame(uint8_t *frame, uint8_t max_length);
uint8_t Motor_GetLastTxFrameLength(void);

#ifdef __cplusplus
}
#endif

#endif /* USERS_DRIVERS_MOTOR_MOTOR_H_ */
