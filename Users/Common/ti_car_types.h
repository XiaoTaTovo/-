#ifndef USERS_COMMON_TI_CAR_TYPES_H_
#define USERS_COMMON_TI_CAR_TYPES_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    TI_CAR_OK = 0,
    TI_CAR_ERROR = -1,
    TI_CAR_INVALID_PARAM = -2,
    TI_CAR_NOT_READY = -3,
    TI_CAR_TIMEOUT = -4,
    TI_CAR_BUS_ERROR = -5
} ti_car_status_t;

#endif /* USERS_COMMON_TI_CAR_TYPES_H_ */
