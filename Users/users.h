#ifndef USERS_USERS_H_
#define USERS_USERS_H_

#include "Common/ti_car_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Users_Init 是自写模块的统一初始化入口。
 * T2 阶段只建立工程骨架，具体硬件驱动初始化由后续 T3-T7 模块补充。
 */
ti_car_status_t Users_Init(void);

/*
 * Users_Task 是主循环中的轻量调度入口。
 * 后续可在这里接入任务状态机或非阻塞轮询逻辑。
 */
void Users_Task(void);

#ifdef __cplusplus
}
#endif

#endif /* USERS_USERS_H_ */
