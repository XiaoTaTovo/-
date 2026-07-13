#include "T13_MotorTest.h"

#include <stdint.h>

#include "Drivers/Motor/Motor.h"
#include "ti_msp_dl_config.h"

typedef enum {
    T13_STEP_ARM_DELAY = 0,
    T13_STEP_PRE_STOP,
    T13_STEP_ACTION,
    T13_STEP_POST_STOP,
    T13_STEP_DONE
} T13_TestStep_t;

static T13_TestStep_t g_step = T13_STEP_ARM_DELAY;

static void T13_DelayMs(uint32_t ms);
static void T13_Beep(uint8_t count);
static void T13_SafeStop(void);
static bool T13_ShouldRepeat(void);
static void T13_RunSelectedAction(void);
static void T13_RunSingleChannel(Motor_Channel_t channel, int16_t speed);
static int16_t T13_LimitSpeed(int32_t speed);

ti_car_status_t T13_MotorTest_Init(void)
{
    /*
     * 默认左=A、右=B、不反向。实车必须通过 CHANNEL_A/B/C/D 悬空测试确认；
     * 确认后如果不同，只改这里的映射，不改 Motor 协议层。
     */
    const Motor_WheelMap_t wheel_map = {
        MOTOR_CHANNEL_B,
        MOTOR_CHANNEL_D,
        true,
        false
    };

    Motor_Init(&wheel_map);
    T13_SafeStop();
    T13_Beep(1U);
    g_step = T13_STEP_ARM_DELAY;

    return TI_CAR_OK;
}

void T13_MotorTest_Task(void)
{
    switch (g_step) {
        case T13_STEP_ARM_DELAY:
            T13_DelayMs(TI_CAR_T13_ARM_DELAY_MS);
            g_step = T13_STEP_PRE_STOP;
            break;

        case T13_STEP_PRE_STOP:
            T13_SafeStop();
            T13_DelayMs(TI_CAR_T13_STOP_GAP_MS);
            g_step = T13_STEP_ACTION;
            break;

        case T13_STEP_ACTION:
            if ((T13_MotorTestMode_t) TI_CAR_T13_TEST_MODE != T13_MOTOR_TEST_STOP_ONLY) {
                T13_Beep(2U);
            }
            T13_RunSelectedAction();
            T13_DelayMs(TI_CAR_T13_RUN_TIME_MS);
            g_step = T13_STEP_POST_STOP;
            break;

        case T13_STEP_POST_STOP:
            T13_SafeStop();
            T13_DelayMs(TI_CAR_T13_STOP_GAP_MS);
            g_step = T13_STEP_DONE;
            break;

        case T13_STEP_DONE:
        default:
            /*
             * 测试结束后持续停车。这样即使驱动板漏掉一次停车帧，
             * 主循环也会继续补发停车命令。
             */
            T13_SafeStop();
            T13_DelayMs(TI_CAR_T13_STOP_GAP_MS);
            if (T13_ShouldRepeat()) {
                g_step = T13_STEP_PRE_STOP;
            }
            break;
    }
}

static bool T13_ShouldRepeat(void)
{
    const T13_MotorTestMode_t mode = (T13_MotorTestMode_t) TI_CAR_T13_TEST_MODE;

    return (mode != T13_MOTOR_TEST_STOP_ONLY);
}

static void T13_RunSelectedAction(void)
{
    switch ((T13_MotorTestMode_t) TI_CAR_T13_TEST_MODE) {
        case T13_MOTOR_TEST_STOP_ONLY:
            T13_SafeStop();
            break;

        case T13_MOTOR_TEST_ENABLE_CLOSED_LOOP:
            (void) Motor_SetClosedLoop(true);
            break;

        case T13_MOTOR_TEST_CHANNEL_A:
            (void) Motor_SetClosedLoop(true);
            T13_RunSingleChannel(MOTOR_CHANNEL_A, TI_CAR_T13_CHANNEL_TEST_SPEED);
            break;

        case T13_MOTOR_TEST_CHANNEL_B:
            (void) Motor_SetClosedLoop(true);
            T13_RunSingleChannel(MOTOR_CHANNEL_B, TI_CAR_T13_CHANNEL_TEST_SPEED);
            break;

        case T13_MOTOR_TEST_CHANNEL_C:
            (void) Motor_SetClosedLoop(true);
            T13_RunSingleChannel(MOTOR_CHANNEL_C, TI_CAR_T13_CHANNEL_TEST_SPEED);
            break;

        case T13_MOTOR_TEST_CHANNEL_D:
            (void) Motor_SetClosedLoop(true);
            T13_RunSingleChannel(MOTOR_CHANNEL_D, TI_CAR_T13_CHANNEL_TEST_SPEED);
            break;

        case T13_MOTOR_TEST_WHEEL_LEFT:
            (void) Motor_SetClosedLoop(true);
            (void) Motor_SetWheelSpeeds(T13_LimitSpeed(TI_CAR_T13_WHEEL_TEST_SPEED), 0);
            break;

        case T13_MOTOR_TEST_WHEEL_RIGHT:
            (void) Motor_SetClosedLoop(true);
            (void) Motor_SetWheelSpeeds(0, T13_LimitSpeed(TI_CAR_T13_WHEEL_TEST_SPEED));
            break;

        case T13_MOTOR_TEST_WHEEL_BOTH:
            (void) Motor_SetClosedLoop(true);
            (void) Motor_SetWheelSpeeds(T13_LimitSpeed(TI_CAR_T13_WHEEL_TEST_SPEED),
                                        T13_LimitSpeed(TI_CAR_T13_WHEEL_TEST_SPEED));
            break;

        case T13_MOTOR_TEST_STRAIGHT_TRIM:
            (void) Motor_SetClosedLoop(true);
            (void) Motor_SetWheelSpeeds(T13_LimitSpeed(TI_CAR_T13_STRAIGHT_LEFT_SPEED),
                                        T13_LimitSpeed(TI_CAR_T13_STRAIGHT_RIGHT_SPEED));
            break;

        default:
            T13_SafeStop();
            break;
    }
}

static void T13_RunSingleChannel(Motor_Channel_t channel, int16_t speed)
{
    int16_t speeds[MOTOR_CHANNEL_COUNT] = {0, 0, 0, 0};

    if ((uint8_t) channel >= (uint8_t) MOTOR_CHANNEL_COUNT) {
        T13_SafeStop();
        return;
    }

    speeds[channel] = T13_LimitSpeed(speed);
    (void) Motor_SetRawSpeeds(speeds[MOTOR_CHANNEL_A],
                              speeds[MOTOR_CHANNEL_B],
                              speeds[MOTOR_CHANNEL_C],
                              speeds[MOTOR_CHANNEL_D]);
}

static int16_t T13_LimitSpeed(int32_t speed)
{
    const int32_t max_speed = 150;

    if (speed > max_speed) {
        return (int16_t) max_speed;
    }

    if (speed < -max_speed) {
        return (int16_t) -max_speed;
    }

    return (int16_t) speed;
}

static void T13_DelayMs(uint32_t ms)
{
    while (ms > 0U) {
        DL_Common_delayCycles(CPUCLK_FREQ / 1000U);
        ms--;
    }
}

static void T13_Beep(uint8_t count)
{
    for (uint8_t i = 0; i < count; i++) {
        DL_GPIO_setPins(GPIO_BUZZER_PORT, GPIO_BUZZER_PIN_BUZZER_PIN);
        T13_DelayMs(100U);
        DL_GPIO_clearPins(GPIO_BUZZER_PORT, GPIO_BUZZER_PIN_BUZZER_PIN);
        T13_DelayMs(120U);
    }
}

static void T13_SafeStop(void)
{
    (void) Motor_EmergencyStop();
    T13_DelayMs(20U);
    (void) Motor_EmergencyStop();
}
