#ifndef USERS_APP_T13_MOTORTEST_T13_MOTORTEST_H_
#define USERS_APP_T13_MOTORTEST_T13_MOTORTEST_H_

#include "Common/ti_car_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * T13 电机上板测试模式。
 * 默认 STOP_ONLY 最安全：烧录后只初始化电机协议层并持续发送停车命令。
 * 确认悬空、安全停车路径可靠后，再逐个切换为单通道或左右轮测试。
 */
typedef enum {
    T13_MOTOR_TEST_STOP_ONLY = 0,
    T13_MOTOR_TEST_ENABLE_CLOSED_LOOP,
    T13_MOTOR_TEST_CHANNEL_A,
    T13_MOTOR_TEST_CHANNEL_B,
    T13_MOTOR_TEST_CHANNEL_C,
    T13_MOTOR_TEST_CHANNEL_D,
    T13_MOTOR_TEST_WHEEL_LEFT,
    T13_MOTOR_TEST_WHEEL_RIGHT,
    T13_MOTOR_TEST_WHEEL_BOTH,
    T13_MOTOR_TEST_STRAIGHT_TRIM
} T13_MotorTestMode_t;

/*
 * 修改这里选择本次烧录要执行的测试。
 * 强烈建议顺序：
 * STOP_ONLY -> ENABLE_CLOSED_LOOP -> CHANNEL_A/B/C/D -> WHEEL_LEFT/RIGHT
 * -> WHEEL_BOTH -> STRAIGHT_TRIM。
 */
#ifndef TI_CAR_T13_TEST_MODE
#define TI_CAR_T13_TEST_MODE T13_MOTOR_TEST_STOP_ONLY
// #define TI_CAR_T13_TEST_MODE T13_MOTOR_TEST_CHANNEL_A
#endif

/*
 * 单通道测试速度。先从很小的数值开始，车轮必须悬空。
 * 如果电机不动，再小步增加；如果方向或速度异常，立即断电并回到 STOP_ONLY。
 */
#ifndef TI_CAR_T13_CHANNEL_TEST_SPEED
#define TI_CAR_T13_CHANNEL_TEST_SPEED (20)
#endif

/* 左右轮测试速度，同样先悬空确认。 */
#ifndef TI_CAR_T13_WHEEL_TEST_SPEED
#define TI_CAR_T13_WHEEL_TEST_SPEED (20)
#endif

/*
 * 直线微调速度。未确认映射/方向前不要使用 STRAIGHT_TRIM。
 * 如果车偏左，通常需要略降右轮或略升左轮；如果车偏右则相反。
 */
#ifndef TI_CAR_T13_STRAIGHT_LEFT_SPEED
#define TI_CAR_T13_STRAIGHT_LEFT_SPEED (20)
#endif

#ifndef TI_CAR_T13_STRAIGHT_RIGHT_SPEED
#define TI_CAR_T13_STRAIGHT_RIGHT_SPEED (20)
#endif

/* 每次动作持续时间，默认 2000 ms，便于观察；车轮必须悬空。 */
#ifndef TI_CAR_T13_RUN_TIME_MS
#define TI_CAR_T13_RUN_TIME_MS (2000U)
#endif

/* 上电后先等待一会再发运动命令，给人留出观察和断电时间。 */
#ifndef TI_CAR_T13_ARM_DELAY_MS
#define TI_CAR_T13_ARM_DELAY_MS (2000U)
#endif

/* 两次测试之间保持停车的时间。 */
#ifndef TI_CAR_T13_STOP_GAP_MS
#define TI_CAR_T13_STOP_GAP_MS (1200U)
#endif

ti_car_status_t T13_MotorTest_Init(void);
void T13_MotorTest_Task(void);

#ifdef __cplusplus
}
#endif

#endif /* USERS_APP_T13_MOTORTEST_T13_MOTORTEST_H_ */
