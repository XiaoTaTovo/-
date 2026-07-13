#ifndef USERS_DRIVERS_VL53L0X_VL53L0X_H_
#define USERS_DRIVERS_VL53L0X_VL53L0X_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VL53L0X_DEFAULT_ADDR_7BIT  (0x29U)
#define VL53L0X_FRONT_ADDR_7BIT    (0x30U)
#define VL53L0X_RIGHT_ADDR_7BIT    (0x31U)
#define VL53L0X_LEFT_ADDR_7BIT     (0x32U)
#define VL53L0X_SENSOR_COUNT       (3U)

typedef enum {
    VL53L0X_SENSOR_FRONT = 0,
    VL53L0X_SENSOR_RIGHT = 1,
    VL53L0X_SENSOR_LEFT = 2
} VL53L0X_SensorId;

typedef enum {
    VL53L0X_OK = 0,
    VL53L0X_ERROR_PARAM,
    VL53L0X_ERROR_I2C_TIMEOUT,
    VL53L0X_ERROR_I2C_NACK,
    VL53L0X_ERROR_NOT_INITIALIZED,
    VL53L0X_ERROR_NOT_READY,
    VL53L0X_ERROR_ID_MISMATCH,
    VL53L0X_ERROR_RANGE_STATUS,
    VL53L0X_ERROR_NEED_FULL_API
} VL53L0X_Status;

typedef struct {
    uint16_t distance_mm;
    uint16_t ambient_count;
    uint16_t signal_count;
    uint8_t raw_status;
    uint8_t range_status;
    bool valid;
} VL53L0X_Measurement;

/*
 * 初始化三路 VL53L0X 的 XSHUT 上电顺序，并把默认地址 0x29
 * 依次改为前 0x30、右 0x31、左 0x32。
 * 调用前必须已执行 SYSCFG_DL_init()。
 */
VL53L0X_Status VL53L0X_Init(void);
VL53L0X_Status VL53L0X_InitSingle(VL53L0X_SensorId sensor);
VL53L0X_Status VL53L0X_InitSingleDefaultAddress(VL53L0X_SensorId sensor);
VL53L0X_Status VL53L0X_DebugReadDefaultIds(
    VL53L0X_SensorId sensor, uint8_t *id0, uint8_t *id1, uint8_t *id2);

VL53L0X_Status VL53L0X_AssignAddresses(void);
VL53L0X_Status VL53L0X_Probe(VL53L0X_SensorId sensor);
VL53L0X_Status VL53L0X_ReadDistance(VL53L0X_SensorId sensor, uint16_t *distance_mm);
VL53L0X_Status VL53L0X_ReadMeasurement(
    VL53L0X_SensorId sensor, VL53L0X_Measurement *measurement);

uint8_t VL53L0X_GetAddress(VL53L0X_SensorId sensor);
uint8_t VL53L0X_GetLastModelId(void);
uint8_t VL53L0X_GetLastIdValue(uint8_t index);
uint8_t VL53L0X_GetLastStep(void);
uint8_t VL53L0X_GetLastDebug(void);
uint32_t VL53L0X_GetLastI2CStatus(void);
const char *VL53L0X_StatusString(VL53L0X_Status status);

#ifdef __cplusplus
}
#endif

#endif /* USERS_DRIVERS_VL53L0X_VL53L0X_H_ */
