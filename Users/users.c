#include "users.h"

#include <stdio.h>

#include "Drivers/Motor/Motor.h"
#include "Drivers/OLED/OLED.h"
#include "Drivers/VL53L0X/VL53L0X.h"
#include "ti_msp_dl_config.h"

typedef enum {
    OLED_TEST_STATE_OK = 0,
    OLED_TEST_STATE_INIT_FAILED
} OLED_TestState_t;

typedef struct {
    VL53L0X_SensorId sensor;
    const char *name;
    const char *xshut;
    uint8_t address;
    uint8_t modelId;
    uint8_t id1;
    uint8_t id2;
    VL53L0X_Status status;
} VL53_TestSlot;

typedef struct {
    VL53L0X_Status initStatus;
    VL53L0X_Status readStatus;
    VL53L0X_Measurement measurement;
    uint16_t filteredDistance;
    bool hasFilteredDistance;
    bool acceptedNow;
    char state;
} VL53_LiveSlot;

#define VL53_VALID_MIN_MM    (40U)
#define VL53_VALID_MAX_MM    (1200U)
#define SERVO_MIN_US         (1000U)
#define SERVO_CENTER_US      (1500U)
#define SERVO_MAX_US         (2000U)
#define SERVO_STEP_US        (50U)
#define VOFA_SEND_DIVIDER    (5U)
#define MOTOR_BASE_DEFAULT   (20)
#define MOTOR_BASE_STEP      (5)
#define MOTOR_TRIM_STEP      (1)
#define MOTOR_SPEED_MAX      (80)

static OLED_TestState_t g_oledTestState = OLED_TEST_STATE_INIT_FAILED;
static VL53_TestSlot g_vl53Slots[] = {
    {VL53L0X_SENSOR_FRONT, "F", "A22", VL53L0X_FRONT_ADDR_7BIT,
        0U, 0U, 0U, VL53L0X_ERROR_NOT_INITIALIZED},
    {VL53L0X_SENSOR_RIGHT, "R", "B20", VL53L0X_RIGHT_ADDR_7BIT,
        0U, 0U, 0U, VL53L0X_ERROR_NOT_INITIALIZED},
    {VL53L0X_SENSOR_LEFT, "L", "A21", VL53L0X_LEFT_ADDR_7BIT,
        0U, 0U, 0U, VL53L0X_ERROR_NOT_INITIALIZED},
};
static VL53_LiveSlot g_vl53Live[VL53L0X_SENSOR_COUNT];
static VL53L0X_SensorId g_activeSensor = VL53L0X_SENSOR_FRONT;
static bool g_hasActiveSensor = false;
static bool g_hasRawSensor = false;
static bool g_vl53FastMode = false;
static VL53L0X_Status g_activeStatus = VL53L0X_ERROR_NOT_INITIALIZED;
static uint32_t g_oledTaskCounter;
static uint16_t g_servoPulseUs[3] = {
    SERVO_CENTER_US, SERVO_CENTER_US, SERVO_CENTER_US
};
static int16_t g_servoDirection = 1;
static uint32_t g_bluetoothRxCount;
static uint8_t g_bluetoothLastRx;
static bool g_motorRunning;
static bool g_motorClosedLoopSet;
static int16_t g_motorBaseSpeed = MOTOR_BASE_DEFAULT;
static int16_t g_motorLeftTrim;
static int16_t g_motorRightTrim;
static int16_t g_motorLeftCommand;
static int16_t g_motorRightCommand;

static void Users_DelayMs(uint32_t ms);
static void Users_Beep(uint8_t count);
static void Users_CommandBeep(void);
static bool Users_TryOLEDConfig(OLED_Config config, const char *modelText);
static void Users_RunVL53Scan(void);
static void Users_ShowVL53ScanResult(void);
static void Users_PollVL53All(void);
static void Users_UpdateVL53Filter(uint8_t index);
static void Users_ShowVL53Live(void);
static bool Users_IsVL53Usable(
    VL53L0X_Status status, const VL53L0X_Measurement *measurement);
static void Users_InitServoTest(void);
static void Users_UpdateServoTest(void);
static void Users_SetServoPulse(uint8_t channel, uint16_t pulse_us);
static uint16_t Users_GetFilteredDistanceOrZero(uint8_t index);
static void Users_BluetoothPollRx(void);
static void Users_BluetoothSendChar(char ch);
static void Users_BluetoothSendString(const char *text);
static void Users_BluetoothSendTelemetry(void);
static void Users_MotorInitTest(void);
static void Users_MotorHandleCommand(uint8_t command);
static void Users_MotorTask(void);
static void Users_MotorApplyRun(void);
static void Users_MotorApplyStop(void);
static void Users_ShowMotorTest(void);
static int16_t Users_MotorLimitSpeed(int16_t speed);

ti_car_status_t Users_Init(void)
{
    Users_Beep(1U);

    if (Users_TryOLEDConfig(OLED_MakeSSD1306Config(0x3CU), "SSD1306 3C") ||
        Users_TryOLEDConfig(OLED_MakeSSD1306Config(0x3DU), "SSD1306 3D") ||
        Users_TryOLEDConfig(OLED_MakeSH1106Config(0x3CU), "SH1106 3C") ||
        Users_TryOLEDConfig(OLED_MakeSH1106Config(0x3DU), "SH1106 3D")) {
        g_oledTestState = OLED_TEST_STATE_OK;
        Users_InitServoTest();
        Users_MotorInitTest();
        Users_BluetoothSendString("0,0,0,20,0,0,0\r\n");
        Users_Beep(2U);
        Users_ShowMotorTest();

        return TI_CAR_OK;
    }

    g_oledTestState = OLED_TEST_STATE_INIT_FAILED;
    Users_Beep(5U);
    return TI_CAR_ERROR;
}

void Users_Task(void)
{
    if (g_oledTestState != OLED_TEST_STATE_OK) {
        Users_DelayMs(1200U);
        Users_Beep(5U);
        return;
    }

    Users_BluetoothPollRx();
    Users_MotorTask();
    Users_ShowMotorTest();
    Users_BluetoothSendTelemetry();

    Users_DelayMs(50U);
}

static void Users_RunVL53Scan(void)
{
    bool found = false;
    VL53L0X_SensorId firstOkSensor = VL53L0X_SENSOR_FRONT;

    g_hasActiveSensor = false;
    g_hasRawSensor = false;
    g_activeStatus = VL53L0X_ERROR_NOT_INITIALIZED;

    for (uint8_t i = 0U; i < VL53L0X_SENSOR_COUNT; i++) {
        g_vl53Slots[i].status = VL53L0X_DebugReadDefaultIds(
            g_vl53Slots[i].sensor,
            &g_vl53Slots[i].modelId,
            &g_vl53Slots[i].id1,
            &g_vl53Slots[i].id2);
        if (!found && (g_vl53Slots[i].status == VL53L0X_OK)) {
            found = true;
            firstOkSensor = g_vl53Slots[i].sensor;
        }
        Users_DelayMs(40U);
    }

    if (found) {
        g_activeSensor = firstOkSensor;
        g_hasRawSensor = true;
        g_activeStatus = VL53L0X_Init();
        g_vl53FastMode = (g_activeStatus == VL53L0X_OK);

        if (!g_vl53FastMode) {
            g_activeStatus = VL53L0X_InitSingleDefaultAddress(g_activeSensor);
        }

        g_hasActiveSensor = (g_activeStatus == VL53L0X_OK);
    }
}

static void Users_ShowVL53ScanResult(void)
{
    char line[22];

    (void) OLED_Clear();
    (void) OLED_ShowString(0U, 0U, "VL53 RAW29");
    (void) OLED_ShowString(0U, 1U, "NO ADDR CHANGE");

    for (uint8_t i = 0U; i < VL53L0X_SENSOR_COUNT; i++) {
        if ((g_vl53Slots[i].status == VL53L0X_ERROR_ID_MISMATCH) ||
            (g_vl53Slots[i].status == VL53L0X_OK)) {
            (void) snprintf(line, sizeof(line), "%s RAW %02X/%02X/%02X",
                g_vl53Slots[i].name,
                g_vl53Slots[i].modelId,
                g_vl53Slots[i].id1,
                g_vl53Slots[i].id2);
        } else {
            (void) snprintf(line, sizeof(line), "%s X%s A%02X %s",
                g_vl53Slots[i].name,
                g_vl53Slots[i].xshut,
                g_vl53Slots[i].address,
                VL53L0X_StatusString(g_vl53Slots[i].status));
        }
        (void) OLED_ShowString(0U, (uint8_t) (2U + i), line);
    }

    if (g_hasRawSensor) {
        (void) snprintf(line, sizeof(line), "%s INIT %s",
            g_vl53Slots[(uint8_t) g_activeSensor].name,
            VL53L0X_StatusString(g_activeStatus));
        (void) OLED_ShowString(0U, 5U, line);
    } else {
        (void) OLED_ShowString(0U, 5U, "NO EE CHECK WIRE");
    }

    (void) OLED_Update();
}

static void Users_PollVL53All(void)
{
    for (uint8_t i = 0U; i < VL53L0X_SENSOR_COUNT; i++) {
        VL53_LiveSlot *live = &g_vl53Live[i];

        live->acceptedNow = false;
        live->state = 'E';
        live->measurement.distance_mm = 0U;
        live->measurement.ambient_count = 0U;
        live->measurement.signal_count = 0U;
        live->measurement.raw_status = 0U;
        live->measurement.range_status = 0U;
        live->measurement.valid = false;

        if (g_vl53Slots[i].status != VL53L0X_OK) {
            live->initStatus = g_vl53Slots[i].status;
            live->readStatus = VL53L0X_ERROR_NOT_INITIALIZED;
            live->state = 'M';
            continue;
        }

        if (g_vl53FastMode) {
            live->initStatus = VL53L0X_OK;
        } else {
            live->initStatus =
                VL53L0X_InitSingleDefaultAddress(g_vl53Slots[i].sensor);
        }

        if (live->initStatus != VL53L0X_OK) {
            live->readStatus = live->initStatus;
            live->state = 'I';
            continue;
        }

        live->readStatus =
            VL53L0X_ReadMeasurement(g_vl53Slots[i].sensor, &live->measurement);
        Users_UpdateVL53Filter(i);
    }
}

static void Users_UpdateVL53Filter(uint8_t index)
{
    VL53_LiveSlot *live = &g_vl53Live[index];

    if (Users_IsVL53Usable(live->readStatus, &live->measurement)) {
        live->filteredDistance = live->measurement.distance_mm;
        live->hasFilteredDistance = true;
        live->acceptedNow = true;
        live->state = 'V';
        return;
    }

    if (live->readStatus == VL53L0X_ERROR_I2C_TIMEOUT) {
        live->state = 'T';
    } else if (live->readStatus == VL53L0X_ERROR_I2C_NACK) {
        live->state = 'N';
    } else if (live->hasFilteredDistance) {
        live->state = 'H';
    } else {
        live->state = 'E';
    }
}

static void Users_ShowVL53Live(void)
{
    char line[22];

    (void) OLED_Clear();
    (void) OLED_ShowString(0U, 0U,
        g_vl53FastMode ? "VL53 3WAY FAST" : "VL53 3WAY SAFE");

    for (uint8_t i = 0U; i < VL53L0X_SENSOR_COUNT; i++) {
        const VL53_LiveSlot *live = &g_vl53Live[i];

        if (live->hasFilteredDistance) {
            (void) snprintf(line, sizeof(line), "%s:%4u RAW%4u %c%02u",
                g_vl53Slots[i].name,
                live->filteredDistance,
                live->measurement.distance_mm,
                live->state,
                live->measurement.range_status);
        } else {
            (void) snprintf(line, sizeof(line), "%s:---- RAW%4u %c%02u",
                g_vl53Slots[i].name,
                live->measurement.distance_mm,
                live->state,
                live->measurement.range_status);
        }
        (void) OLED_ShowString(0U, (uint8_t) (1U + i), line);
    }

    (void) snprintf(line, sizeof(line), "STEP:%u DBG:%u",
        VL53L0X_GetLastStep(), VL53L0X_GetLastDebug());
    (void) OLED_ShowString(0U, 4U, line);
    (void) snprintf(line, sizeof(line), "SV:%u %u %u",
        g_servoPulseUs[0], g_servoPulseUs[1], g_servoPulseUs[2]);
    (void) OLED_ShowString(0U, 5U, line);
    (void) snprintf(line, sizeof(line), "BT RX:%lu %02X",
        (unsigned long) g_bluetoothRxCount, g_bluetoothLastRx);
    (void) OLED_ShowString(0U, 6U, line);
    (void) snprintf(line, sizeof(line), "CNT:%lu V/H OK",
        (unsigned long) g_oledTaskCounter++);
    (void) OLED_ShowString(0U, 7U, line);
    (void) OLED_Update();
}

static bool Users_IsVL53Usable(
    VL53L0X_Status status, const VL53L0X_Measurement *measurement)
{
    if (measurement == NULL) {
        return false;
    }

    if ((status != VL53L0X_OK) && (status != VL53L0X_ERROR_RANGE_STATUS)) {
        return false;
    }

    return (measurement->distance_mm >= VL53_VALID_MIN_MM) &&
           (measurement->distance_mm <= VL53_VALID_MAX_MM);
}

static void Users_InitServoTest(void)
{
    Users_SetServoPulse(0U, SERVO_CENTER_US);
    Users_SetServoPulse(1U, SERVO_CENTER_US);
    Users_SetServoPulse(2U, SERVO_CENTER_US);
    DL_TimerA_startCounter(PWM_servo1_INST);
    DL_TimerA_startCounter(PWM_servo23_INST);
}

static void Users_UpdateServoTest(void)
{
    static uint8_t divider;
    static bool reachedMax;
    uint16_t next = g_servoPulseUs[0];

    /*
     * 三路舵机单向慢速测试：从 1000us 缓慢增加到 2000us 后保持。
     * 这样比固定 1500us 更容易肉眼确认 PB12/PB4/PB5 是否真的有 PWM 输出。
     */
    if (reachedMax) {
        return;
    }

    divider++;
    if (divider < 5U) {
        return;
    }
    divider = 0U;

    if (next < SERVO_MAX_US) {
        next = (uint16_t) (next + 25U);
        if (next >= SERVO_MAX_US) {
            next = SERVO_MAX_US;
            reachedMax = true;
        }
    } else {
        reachedMax = true;
    }

    Users_SetServoPulse(0U, next);
    Users_SetServoPulse(1U, next);
    Users_SetServoPulse(2U, next);
}

static void Users_SetServoPulse(uint8_t channel, uint16_t pulse_us)
{
    if (pulse_us < SERVO_MIN_US) {
        pulse_us = SERVO_MIN_US;
    }
    if (pulse_us > SERVO_MAX_US) {
        pulse_us = SERVO_MAX_US;
    }

    if (channel == 0U) {
        g_servoPulseUs[0] = pulse_us;
        DL_TimerA_setCaptureCompareValue(
            PWM_servo1_INST, pulse_us, GPIO_PWM_servo1_C2_IDX);
    } else if (channel == 1U) {
        g_servoPulseUs[1] = pulse_us;
        DL_TimerA_setCaptureCompareValue(
            PWM_servo23_INST, pulse_us, GPIO_PWM_servo23_C0_IDX);
    } else if (channel == 2U) {
        g_servoPulseUs[2] = pulse_us;
        DL_TimerA_setCaptureCompareValue(
            PWM_servo23_INST, pulse_us, GPIO_PWM_servo23_C1_IDX);
    }
}

static uint16_t Users_GetFilteredDistanceOrZero(uint8_t index)
{
    if ((index >= VL53L0X_SENSOR_COUNT) ||
        !g_vl53Live[index].hasFilteredDistance) {
        return 0U;
    }

    return g_vl53Live[index].filteredDistance;
}

static void Users_BluetoothPollRx(void)
{
    while (!DL_UART_Main_isRXFIFOEmpty(UART_Bluetooth_INST)) {
        g_bluetoothLastRx = DL_UART_Main_receiveData(UART_Bluetooth_INST);
        g_bluetoothRxCount++;
        Users_MotorHandleCommand(g_bluetoothLastRx);
    }
}

static void Users_BluetoothSendChar(char ch)
{
    while (DL_UART_Main_isBusy(UART_Bluetooth_INST) == true) {
    }
    DL_UART_Main_transmitData(UART_Bluetooth_INST, (uint8_t) ch);
}

static void Users_BluetoothSendString(const char *text)
{
    if (text == 0) {
        return;
    }

    while (*text != '\0') {
        Users_BluetoothSendChar(*text);
        text++;
    }
}

static void Users_BluetoothSendTelemetry(void)
{
    static uint8_t divider;
    uint8_t txFrame[4] = {0U, 0U, 0U, 0U};
    uint8_t txLen;
    char line[96];

    divider++;
    if (divider < VOFA_SEND_DIVIDER) {
        return;
    }
    divider = 0U;

    txLen = Motor_GetLastTxFrame(txFrame, sizeof(txFrame));

    (void) snprintf(line, sizeof(line),
        "%u,%d,%d,%d,%d,%d,%lu,%lu,%u,%02X,%02X,%02X,%02X\r\n",
        g_motorRunning ? 1U : 0U,
        g_motorBaseSpeed,
        g_motorLeftCommand,
        g_motorRightCommand,
        g_motorLeftTrim,
        g_motorRightTrim,
        (unsigned long) g_bluetoothRxCount,
        (unsigned long) Motor_GetTxFrameCount(),
        txLen,
        txFrame[0],
        txFrame[1],
        txFrame[2],
        txFrame[3]);
    Users_BluetoothSendString(line);
}

static void Users_MotorInitTest(void)
{
    const Motor_WheelMap_t wheelMap = {
        MOTOR_CHANNEL_B,
        MOTOR_CHANNEL_D,
        true,
        false
    };

    Motor_Init(&wheelMap);
    g_motorRunning = false;
    g_motorClosedLoopSet = false;
    g_motorBaseSpeed = MOTOR_BASE_DEFAULT;
    g_motorLeftTrim = 0;
    g_motorRightTrim = 0;
    g_motorLeftCommand = 0;
    g_motorRightCommand = 0;
    Users_MotorApplyStop();
}

static void Users_MotorHandleCommand(uint8_t command)
{
    bool handled = true;

    switch (command) {
        case 'S':
        case 's':
            g_motorRunning = true;
            g_motorClosedLoopSet = false;
            break;

        case 'X':
        case 'x':
        case '0':
            g_motorRunning = false;
            g_motorClosedLoopSet = false;
            Users_MotorApplyStop();
            break;

        case '+':
        case '=':
            g_motorBaseSpeed = Users_MotorLimitSpeed(
                (int16_t) (g_motorBaseSpeed + MOTOR_BASE_STEP));
            break;

        case '-':
        case '_':
            g_motorBaseSpeed = Users_MotorLimitSpeed(
                (int16_t) (g_motorBaseSpeed - MOTOR_BASE_STEP));
            break;

        case 'L':
        case 'l':
            g_motorLeftTrim = Users_MotorLimitSpeed(
                (int16_t) (g_motorLeftTrim + MOTOR_TRIM_STEP));
            break;

        case 'K':
        case 'k':
            g_motorLeftTrim = Users_MotorLimitSpeed(
                (int16_t) (g_motorLeftTrim - MOTOR_TRIM_STEP));
            break;

        case 'R':
        case 'r':
            g_motorRightTrim = Users_MotorLimitSpeed(
                (int16_t) (g_motorRightTrim + MOTOR_TRIM_STEP));
            break;

        case 'E':
        case 'e':
            g_motorRightTrim = Users_MotorLimitSpeed(
                (int16_t) (g_motorRightTrim - MOTOR_TRIM_STEP));
            break;

        case 'C':
        case 'c':
            g_motorLeftTrim = 0;
            g_motorRightTrim = 0;
            g_motorBaseSpeed = MOTOR_BASE_DEFAULT;
            break;

        default:
            handled = false;
            break;
    }

    if (handled) {
        Users_CommandBeep();
    }
}

static void Users_MotorTask(void)
{
    if (g_motorRunning) {
        if (!g_motorClosedLoopSet) {
            (void) Motor_SetClosedLoop(true);
            g_motorClosedLoopSet = true;
        }
        Users_MotorApplyRun();
    } else {
        Users_MotorApplyStop();
    }
}

static void Users_MotorApplyRun(void)
{
    g_motorLeftCommand = Users_MotorLimitSpeed(
        (int16_t) (g_motorBaseSpeed + g_motorLeftTrim));
    g_motorRightCommand = Users_MotorLimitSpeed(
        (int16_t) (g_motorBaseSpeed + g_motorRightTrim));
    (void) Motor_SetWheelSpeeds(g_motorLeftCommand, g_motorRightCommand);
}

static void Users_MotorApplyStop(void)
{
    g_motorLeftCommand = 0;
    g_motorRightCommand = 0;
    (void) Motor_Stop();
    (void) Motor_Stop();
}

static void Users_ShowMotorTest(void)
{
    uint8_t txFrame[4] = {0U, 0U, 0U, 0U};
    char line[22];
    uint8_t txLen = Motor_GetLastTxFrame(txFrame, sizeof(txFrame));

    (void) OLED_Clear();
    (void) OLED_ShowString(0U, 0U, "MOTOR VOFA TEST");
    (void) snprintf(line, sizeof(line), "STATE:%s",
        g_motorRunning ? "RUN" : "STOP");
    (void) OLED_ShowString(0U, 1U, line);
    (void) snprintf(line, sizeof(line), "BASE:%d", g_motorBaseSpeed);
    (void) OLED_ShowString(0U, 2U, line);
    (void) snprintf(line, sizeof(line), "L:%d R:%d",
        g_motorLeftCommand, g_motorRightCommand);
    (void) OLED_ShowString(0U, 3U, line);
    (void) snprintf(line, sizeof(line), "TRIM:%d %d",
        g_motorLeftTrim, g_motorRightTrim);
    (void) OLED_ShowString(0U, 4U, line);
    (void) snprintf(line, sizeof(line), "RX:%lu %02X",
        (unsigned long) g_bluetoothRxCount, g_bluetoothLastRx);
    (void) OLED_ShowString(0U, 5U, line);
    (void) snprintf(line, sizeof(line), "TX:%lu N:%u",
        (unsigned long) Motor_GetTxFrameCount(), txLen);
    (void) OLED_ShowString(0U, 6U, line);
    (void) snprintf(line, sizeof(line), "F:%02X %02X %02X %02X",
        txFrame[0], txFrame[1], txFrame[2], txFrame[3]);
    (void) OLED_ShowString(0U, 7U, line);
    (void) OLED_Update();
}

static int16_t Users_MotorLimitSpeed(int16_t speed)
{
    if (speed > MOTOR_SPEED_MAX) {
        return MOTOR_SPEED_MAX;
    }

    if (speed < -MOTOR_SPEED_MAX) {
        return (int16_t) -MOTOR_SPEED_MAX;
    }

    return speed;
}

static bool Users_TryOLEDConfig(OLED_Config config, const char *modelText)
{
    OLED_Status status = OLED_Init(&config);

    if (status != OLED_STATUS_OK) {
        return false;
    }

    (void) OLED_Fill(true);
    (void) OLED_Update();
    Users_DelayMs(600U);

    (void) OLED_Clear();
    (void) OLED_ShowString(0U, 0U, "TI CAR OLED");
    (void) OLED_ShowString(0U, 1U, modelText);
    (void) OLED_ShowString(0U, 2U, "I2C1 PB3/PB2");
    (void) OLED_ShowString(0U, 3U, "ADDR OK");
    (void) OLED_Update();

    return true;
}

static void Users_DelayMs(uint32_t ms)
{
    while (ms > 0U) {
        DL_Common_delayCycles(CPUCLK_FREQ / 1000U);
        ms--;
    }
}

static void Users_Beep(uint8_t count)
{
    for (uint8_t i = 0U; i < count; i++) {
        DL_GPIO_setPins(GPIO_BUZZER_PORT, GPIO_BUZZER_PIN_BUZZER_PIN);
        Users_DelayMs(80U);
        DL_GPIO_clearPins(GPIO_BUZZER_PORT, GPIO_BUZZER_PIN_BUZZER_PIN);
        Users_DelayMs(120U);
    }
}

static void Users_CommandBeep(void)
{
    DL_GPIO_setPins(GPIO_BUZZER_PORT, GPIO_BUZZER_PIN_BUZZER_PIN);
    Users_DelayMs(25U);
    DL_GPIO_clearPins(GPIO_BUZZER_PORT, GPIO_BUZZER_PIN_BUZZER_PIN);
}
