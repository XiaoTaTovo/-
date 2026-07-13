#include "Motor.h"

#include <string.h>

#define MOTOR_FUNC_READ_HOLDING_REGS    (0x03U)
#define MOTOR_FUNC_WRITE_SINGLE_REG     (0x06U)
#define MOTOR_FUNC_WRITE_MULTIPLE_REGS  (0x10U)
#define MOTOR_PID_SCALE                 (1000.0f)

typedef enum {
    MOTOR_RX_WAIT_ADDR = 0,
    MOTOR_RX_WAIT_FUNC,
    MOTOR_RX_WAIT_BYTE_COUNT,
    MOTOR_RX_WAIT_DATA_HIGH,
    MOTOR_RX_WAIT_DATA_LOW,
    MOTOR_RX_WAIT_CRC_LOW,
    MOTOR_RX_WAIT_CRC_HIGH
} Motor_RxState_t;

typedef struct {
    Motor_RxState_t state;
    uint8_t raw[MOTOR_MAX_FRAME_LEN];
    uint8_t raw_len;
    uint8_t byte_count;
    uint8_t reg_count;
    uint8_t reg_index;
    uint16_t reg_temp;
    uint8_t crc_low;
} Motor_RxParser_t;

static Motor_WheelMap_t g_wheel_map = {
    MOTOR_CHANNEL_B,
    MOTOR_CHANNEL_D,
    true,
    false,
};

static Motor_RxParser_t g_rx_parser;
static Motor_RxFrame_t g_last_frame;
static volatile bool g_new_frame;
static volatile Motor_Status_t g_last_rx_status = MOTOR_OK;
static volatile uint32_t g_tx_frame_count;
static uint8_t g_last_tx_frame[MOTOR_MAX_FRAME_LEN];
static uint8_t g_last_tx_frame_len;

static void Motor_AppendU16(uint8_t *frame, uint8_t *idx, uint16_t value);
static Motor_Status_t Motor_AppendCRC(uint8_t *frame, uint8_t *idx, uint8_t max_len);
static Motor_Status_t Motor_SendFrame(const uint8_t *frame, uint8_t length);
static Motor_Status_t Motor_WriteSingleRegister(uint16_t reg, uint16_t value);
static Motor_Status_t Motor_WriteMultipleRegisters(uint16_t start_reg,
                                                   const uint16_t *values,
                                                   uint16_t count);
static int16_t Motor_ApplyInvert(int16_t value, bool inverted);
static uint16_t Motor_PIDToRaw(float value);
static bool Motor_IsValidChannel(Motor_Channel_t channel);
static void Motor_SaveRxByte(uint8_t byte);
static void Motor_ResetRxParserInternal(void);

void Motor_Init(const Motor_WheelMap_t *wheel_map)
{
    if (wheel_map != NULL) {
        Motor_SetWheelMap(wheel_map);
    }

    Motor_ResetRxParser();
    g_new_frame = false;
    g_last_rx_status = MOTOR_OK;
    g_tx_frame_count = 0U;
    g_last_tx_frame_len = 0U;
    memset(g_last_tx_frame, 0, sizeof(g_last_tx_frame));
}

void Motor_SetWheelMap(const Motor_WheelMap_t *wheel_map)
{
    if ((wheel_map == NULL) ||
        !Motor_IsValidChannel(wheel_map->left_channel) ||
        !Motor_IsValidChannel(wheel_map->right_channel)) {
        return;
    }

    g_wheel_map = *wheel_map;
}

Motor_Status_t Motor_SetClosedLoop(bool enable)
{
    return Motor_WriteSingleRegister(MOTOR_REG_CLOSED_LOOP_ENABLE, enable ? 1U : 0U);
}

Motor_Status_t Motor_SetRawSpeeds(int16_t ch_a, int16_t ch_b, int16_t ch_c, int16_t ch_d)
{
    uint16_t speeds[MOTOR_CHANNEL_COUNT];

    speeds[MOTOR_CHANNEL_A] = (uint16_t) ch_a;
    speeds[MOTOR_CHANNEL_B] = (uint16_t) ch_b;
    speeds[MOTOR_CHANNEL_C] = (uint16_t) ch_c;
    speeds[MOTOR_CHANNEL_D] = (uint16_t) ch_d;

    return Motor_WriteMultipleRegisters(MOTOR_REG_SPEED_START, speeds, MOTOR_CHANNEL_COUNT);
}

Motor_Status_t Motor_SetWheelSpeeds(int16_t left_speed, int16_t right_speed)
{
    int16_t speeds[MOTOR_CHANNEL_COUNT] = {0, 0, 0, 0};
    Motor_Status_t status = MOTOR_OK;

    if (!Motor_IsValidChannel(g_wheel_map.left_channel) ||
        !Motor_IsValidChannel(g_wheel_map.right_channel)) {
        return MOTOR_ERROR_ARG;
    }

    speeds[g_wheel_map.left_channel] =
        Motor_ApplyInvert(left_speed, g_wheel_map.left_inverted);
    speeds[g_wheel_map.right_channel] =
        Motor_ApplyInvert(right_speed, g_wheel_map.right_inverted);

    if (Motor_WriteSingleRegister(
            (uint16_t)(MOTOR_REG_SPEED_START + g_wheel_map.left_channel),
            (uint16_t)speeds[g_wheel_map.left_channel]) != MOTOR_OK) {
        status = MOTOR_ERROR_ARG;
    }

    if (g_wheel_map.right_channel != g_wheel_map.left_channel) {
        if (Motor_WriteSingleRegister(
                (uint16_t)(MOTOR_REG_SPEED_START + g_wheel_map.right_channel),
                (uint16_t)speeds[g_wheel_map.right_channel]) != MOTOR_OK) {
            status = MOTOR_ERROR_ARG;
        }
    }

    return status;
}

Motor_Status_t Motor_Stop(void)
{
    return Motor_SetWheelSpeeds(0, 0);
}

Motor_Status_t Motor_EmergencyStop(void)
{
    Motor_Status_t status = MOTOR_OK;

    if (Motor_Stop() != MOTOR_OK) {
        status = MOTOR_ERROR_ARG;
    }
    if (Motor_Stop() != MOTOR_OK) {
        status = MOTOR_ERROR_ARG;
    }
    if (Motor_SetClosedLoop(false) != MOTOR_OK) {
        status = MOTOR_ERROR_ARG;
    }
    if (Motor_Stop() != MOTOR_OK) {
        status = MOTOR_ERROR_ARG;
    }

    return status;
}

Motor_Status_t Motor_ClearEncoder(Motor_Channel_t channel)
{
    if (!Motor_IsValidChannel(channel)) {
        return MOTOR_ERROR_ARG;
    }

    return Motor_WriteSingleRegister((uint16_t)(MOTOR_REG_ENCODER_CLEAR_START + channel), 0U);
}

Motor_Status_t Motor_ClearAllEncoders(void)
{
    const uint16_t zeros[MOTOR_CHANNEL_COUNT] = {0U, 0U, 0U, 0U};

    return Motor_WriteMultipleRegisters(MOTOR_REG_ENCODER_CLEAR_START,
                                        zeros,
                                        MOTOR_CHANNEL_COUNT);
}

Motor_Status_t Motor_RequestRegisters(uint16_t start_register, uint16_t register_count)
{
    uint8_t idx = 0;
    uint8_t frame[8];

    if ((register_count == 0U) || (register_count > MOTOR_MAX_RX_REGS)) {
        return MOTOR_ERROR_ARG;
    }

    frame[idx++] = MOTOR_SLAVE_ADDR;
    frame[idx++] = MOTOR_FUNC_READ_HOLDING_REGS;
    Motor_AppendU16(frame, &idx, start_register);
    Motor_AppendU16(frame, &idx, register_count);

    return (Motor_AppendCRC(frame, &idx, sizeof(frame)) == MOTOR_OK) ?
        Motor_SendFrame(frame, idx) : MOTOR_ERROR_FRAME_TOO_LONG;
}

Motor_Status_t Motor_RequestEncoderSnapshot(Motor_Channel_t channel)
{
    if (!Motor_IsValidChannel(channel)) {
        return MOTOR_ERROR_ARG;
    }

    /*
     * 参考 STM32 例程把 0x0009~0x000C 用作编码器/速度读取触发位。
     * 实测前先保留独立接口，避免上层误以为这是累计编码器清零。
     */
    return Motor_WriteSingleRegister((uint16_t)(MOTOR_REG_ENCODER_SNAPSHOT_START + channel), 1U);
}

Motor_Status_t Motor_SetAllPID(const Motor_PID_t pid[MOTOR_CHANNEL_COUNT])
{
    uint16_t raw[MOTOR_CHANNEL_COUNT * 3U];
    uint8_t idx = 0;

    if (pid == NULL) {
        return MOTOR_ERROR_ARG;
    }

    for (uint8_t ch = 0; ch < MOTOR_CHANNEL_COUNT; ch++) {
        raw[idx++] = Motor_PIDToRaw(pid[ch].kp);
        raw[idx++] = Motor_PIDToRaw(pid[ch].ki);
        raw[idx++] = Motor_PIDToRaw(pid[ch].kd);
    }

    return Motor_WriteMultipleRegisters(MOTOR_REG_PID_START, raw, idx);
}

void Motor_OnRxByte(uint8_t byte)
{
    Motor_SaveRxByte(byte);

    switch (g_rx_parser.state) {
        case MOTOR_RX_WAIT_ADDR:
            if (byte == MOTOR_SLAVE_ADDR) {
                Motor_ResetRxParserInternal();
                Motor_SaveRxByte(byte);
                g_rx_parser.state = MOTOR_RX_WAIT_FUNC;
            } else {
                g_rx_parser.raw_len = 0;
            }
            break;

        case MOTOR_RX_WAIT_FUNC:
            if (byte == MOTOR_FUNC_READ_HOLDING_REGS) {
                g_rx_parser.state = MOTOR_RX_WAIT_BYTE_COUNT;
            } else {
                Motor_ResetRxParserInternal();
            }
            break;

        case MOTOR_RX_WAIT_BYTE_COUNT:
            g_rx_parser.byte_count = byte;
            if (((byte & 0x01U) != 0U) ||
                ((byte / 2U) > MOTOR_MAX_RX_REGS) ||
                (byte == 0U)) {
                g_last_rx_status = MOTOR_ERROR_UNSUPPORTED;
                Motor_ResetRxParserInternal();
            } else {
                g_rx_parser.reg_count = (uint8_t)(byte / 2U);
                g_rx_parser.reg_index = 0;
                g_rx_parser.state = MOTOR_RX_WAIT_DATA_HIGH;
            }
            break;

        case MOTOR_RX_WAIT_DATA_HIGH:
            g_rx_parser.reg_temp = ((uint16_t)byte << 8);
            g_rx_parser.state = MOTOR_RX_WAIT_DATA_LOW;
            break;

        case MOTOR_RX_WAIT_DATA_LOW:
            g_rx_parser.reg_temp |= byte;
            g_last_frame.registers[g_rx_parser.reg_index++] = g_rx_parser.reg_temp;
            if (g_rx_parser.reg_index >= g_rx_parser.reg_count) {
                g_rx_parser.state = MOTOR_RX_WAIT_CRC_LOW;
            } else {
                g_rx_parser.state = MOTOR_RX_WAIT_DATA_HIGH;
            }
            break;

        case MOTOR_RX_WAIT_CRC_LOW:
            g_rx_parser.crc_low = byte;
            g_rx_parser.state = MOTOR_RX_WAIT_CRC_HIGH;
            break;

        case MOTOR_RX_WAIT_CRC_HIGH:
        {
            const uint16_t crc_calc =
                Motor_CalcModbusCRC16(g_rx_parser.raw, (uint16_t)(g_rx_parser.raw_len - 2U));
            const uint16_t crc_recv = (uint16_t)g_rx_parser.crc_low | ((uint16_t)byte << 8);

            if (crc_calc == crc_recv) {
                g_last_frame.function = MOTOR_FUNC_READ_HOLDING_REGS;
                g_last_frame.register_count = g_rx_parser.reg_count;
                g_new_frame = true;
                g_last_rx_status = MOTOR_OK;
            } else {
                g_last_rx_status = MOTOR_ERROR_CRC;
            }
            Motor_ResetRxParserInternal();
            break;
        }

        default:
            Motor_ResetRxParserInternal();
            break;
    }
}

void Motor_ResetRxParser(void)
{
    Motor_ResetRxParserInternal();
}

bool Motor_HasNewFrame(void)
{
    return g_new_frame;
}

Motor_Status_t Motor_GetLastFrame(Motor_RxFrame_t *frame)
{
    if (frame == NULL) {
        return MOTOR_ERROR_ARG;
    }

    *frame = g_last_frame;
    return (Motor_Status_t)g_last_rx_status;
}

void Motor_ClearNewFrameFlag(void)
{
    g_new_frame = false;
}

uint32_t Motor_GetTxFrameCount(void)
{
    return g_tx_frame_count;
}

uint8_t Motor_GetLastTxFrame(uint8_t *frame, uint8_t max_length)
{
    uint8_t copy_len = g_last_tx_frame_len;

    if ((frame == NULL) || (max_length == 0U)) {
        return 0U;
    }

    if (copy_len > max_length) {
        copy_len = max_length;
    }

    (void) memcpy(frame, g_last_tx_frame, copy_len);
    return copy_len;
}

uint8_t Motor_GetLastTxFrameLength(void)
{
    return g_last_tx_frame_len;
}

uint16_t Motor_CalcModbusCRC16(const uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFFU;

    if (data == NULL) {
        return 0U;
    }

    for (uint16_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8U; bit++) {
            if ((crc & 0x0001U) != 0U) {
                crc = (uint16_t)((crc >> 1U) ^ 0xA001U);
            } else {
                crc >>= 1U;
            }
        }
    }

    return crc;
}

static void Motor_AppendU16(uint8_t *frame, uint8_t *idx, uint16_t value)
{
    frame[(*idx)++] = (uint8_t)((value >> 8) & 0xFFU);
    frame[(*idx)++] = (uint8_t)(value & 0xFFU);
}

static Motor_Status_t Motor_AppendCRC(uint8_t *frame, uint8_t *idx, uint8_t max_len)
{
    uint16_t crc;

    if (((uint16_t)(*idx) + 2U) > max_len) {
        return MOTOR_ERROR_FRAME_TOO_LONG;
    }

    crc = Motor_CalcModbusCRC16(frame, *idx);
    frame[(*idx)++] = (uint8_t)(crc & 0xFFU);
    frame[(*idx)++] = (uint8_t)((crc >> 8) & 0xFFU);

    return MOTOR_OK;
}

static Motor_Status_t Motor_SendFrame(const uint8_t *frame, uint8_t length)
{
    if ((frame == NULL) || (length == 0U)) {
        return MOTOR_ERROR_ARG;
    }

    if (length > MOTOR_MAX_FRAME_LEN) {
        return MOTOR_ERROR_FRAME_TOO_LONG;
    }

    (void) memcpy(g_last_tx_frame, frame, length);
    g_last_tx_frame_len = length;
    g_tx_frame_count++;

    for (uint8_t i = 0; i < length; i++) {
        while (DL_UART_isBusy(UART_motor_INST) == true) {
        }
        DL_UART_Main_transmitData(UART_motor_INST, frame[i]);
    }

    return MOTOR_OK;
}

static Motor_Status_t Motor_WriteSingleRegister(uint16_t reg, uint16_t value)
{
    uint8_t idx = 0;
    uint8_t frame[8];

    frame[idx++] = MOTOR_SLAVE_ADDR;
    frame[idx++] = MOTOR_FUNC_WRITE_SINGLE_REG;
    Motor_AppendU16(frame, &idx, reg);
    Motor_AppendU16(frame, &idx, value);

    return (Motor_AppendCRC(frame, &idx, sizeof(frame)) == MOTOR_OK) ?
        Motor_SendFrame(frame, idx) : MOTOR_ERROR_FRAME_TOO_LONG;
}

static Motor_Status_t Motor_WriteMultipleRegisters(uint16_t start_reg,
                                                   const uint16_t *values,
                                                   uint16_t count)
{
    uint8_t idx = 0;
    uint8_t frame[MOTOR_MAX_FRAME_LEN];

    if ((values == NULL) || (count == 0U) || (count > 12U)) {
        return MOTOR_ERROR_ARG;
    }

    frame[idx++] = MOTOR_SLAVE_ADDR;
    frame[idx++] = MOTOR_FUNC_WRITE_MULTIPLE_REGS;
    Motor_AppendU16(frame, &idx, start_reg);
    Motor_AppendU16(frame, &idx, count);
    frame[idx++] = (uint8_t)(count * 2U);

    for (uint16_t i = 0; i < count; i++) {
        Motor_AppendU16(frame, &idx, values[i]);
    }

    return (Motor_AppendCRC(frame, &idx, sizeof(frame)) == MOTOR_OK) ?
        Motor_SendFrame(frame, idx) : MOTOR_ERROR_FRAME_TOO_LONG;
}

static int16_t Motor_ApplyInvert(int16_t value, bool inverted)
{
    return inverted ? (int16_t)(-value) : value;
}

static uint16_t Motor_PIDToRaw(float value)
{
    if (value <= 0.0f) {
        return 0U;
    }

    if (value >= 65.535f) {
        return 65535U;
    }

    return (uint16_t)(value * MOTOR_PID_SCALE + 0.5f);
}

static bool Motor_IsValidChannel(Motor_Channel_t channel)
{
    return ((uint8_t)channel < (uint8_t)MOTOR_CHANNEL_COUNT);
}

static void Motor_SaveRxByte(uint8_t byte)
{
    if (g_rx_parser.raw_len < MOTOR_MAX_FRAME_LEN) {
        g_rx_parser.raw[g_rx_parser.raw_len++] = byte;
    } else {
        g_last_rx_status = MOTOR_ERROR_FRAME_TOO_LONG;
        Motor_ResetRxParserInternal();
    }
}

static void Motor_ResetRxParserInternal(void)
{
    memset(&g_rx_parser, 0, sizeof(g_rx_parser));
    g_rx_parser.state = MOTOR_RX_WAIT_ADDR;
}
