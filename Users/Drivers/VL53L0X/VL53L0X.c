#include "VL53L0X.h"

#include "ti_msp_dl_config.h"

#define VL53L0X_REG_SYSRANGE_START            (0x00U)
#define VL53L0X_REG_SYSTEM_INTERRUPT_CLEAR    (0x0BU)
#define VL53L0X_REG_I2C_SLAVE_DEVICE_ADDRESS  (0x8AU)
#define VL53L0X_REG_RESULT_RANGE_STATUS       (0x14U)
#define VL53L0X_REG_IDENTIFICATION_MODEL_ID   (0xC0U)
#define VL53L0X_REG_IDENTIFICATION_ID_1       (0xC1U)
#define VL53L0X_REG_IDENTIFICATION_ID_2       (0xC2U)

#define VL53L0X_EXPECTED_MODEL_ID             (0xEEU)
#define VL53L0X_RANGE_READY_MASK              (0x01U)
#define VL53L0X_I2C_TIMEOUT_LOOPS             (320000U)
#define VL53L0X_BOOT_DELAY_MS                 (10U)
#define VL53L0X_RANGE_TIMEOUT_MS              (500U)
#define VL53L0X_I2C_DEBUG_TIMER_PERIOD_100K   (31U)
#define VL53L0X_I2C_CLEAR_INTERRUPTS          \
    (DL_I2C_INTERRUPT_CONTROLLER_NACK |        \
     DL_I2C_INTERRUPT_CONTROLLER_STOP |        \
     DL_I2C_INTERRUPT_CONTROLLER_START |       \
     DL_I2C_INTERRUPT_CONTROLLER_ARBITRATION_LOST)

typedef struct {
    GPIO_Regs *xshut_port;
    uint32_t xshut_pin;
    uint8_t address;
    bool online;
} VL53L0X_Device;

static VL53L0X_Device g_vl53l0xDevices[VL53L0X_SENSOR_COUNT] = {
    {GPIO_VL53L0X_PIN_VL53L0X_1_PORT, GPIO_VL53L0X_PIN_VL53L0X_1_PIN,
        VL53L0X_FRONT_ADDR_7BIT, false},
    {GPIO_VL53L0X_PIN_VL53L0X_2_PORT, GPIO_VL53L0X_PIN_VL53L0X_2_PIN,
        VL53L0X_RIGHT_ADDR_7BIT, false},
    {GPIO_VL53L0X_PIN_VL53L0X_3_PORT, GPIO_VL53L0X_PIN_VL53L0X_3_PIN,
        VL53L0X_LEFT_ADDR_7BIT, false},
};
static const uint8_t g_vl53l0xAssignedAddresses[VL53L0X_SENSOR_COUNT] = {
    VL53L0X_FRONT_ADDR_7BIT,
    VL53L0X_RIGHT_ADDR_7BIT,
    VL53L0X_LEFT_ADDR_7BIT,
};

static bool g_vl53l0xInitialized = false;
static uint8_t g_vl53l0xLastId[3] = {0U};
static uint8_t g_vl53l0xLastStep = 0U;
static uint8_t g_vl53l0xLastDebug = 0U;
static uint32_t g_vl53l0xLastI2CStatus = 0U;

static bool VL53L0X_IsSensorValid(VL53L0X_SensorId sensor);
static void VL53L0X_RestoreAssignedAddresses(void);
static void VL53L0X_DelayMs(uint32_t ms);
static void VL53L0X_SetXshut(VL53L0X_SensorId sensor, bool enabled);
static void VL53L0X_ShutdownAll(void);
static VL53L0X_Status VL53L0X_CheckId(uint8_t address);
static VL53L0X_Status VL53L0X_WriteReg8(uint8_t address, uint8_t reg, uint8_t value);
static VL53L0X_Status VL53L0X_ReadReg8(uint8_t address, uint8_t reg, uint8_t *value);
static VL53L0X_Status VL53L0X_ReadMulti(
    uint8_t address, uint8_t reg, uint8_t *buffer, uint8_t length);
static VL53L0X_Status VL53L0X_I2cWrite(
    uint8_t address, const uint8_t *buffer, uint8_t length);
static VL53L0X_Status VL53L0X_I2cRead(uint8_t address, uint8_t *buffer, uint8_t length);
static VL53L0X_Status VL53L0X_WaitBusIdle(void);
static VL53L0X_Status VL53L0X_WaitControllerIdle(void);
static void VL53L0X_PrepareTransfer(void);
static void VL53L0X_SendStop(void);
static bool VL53L0X_HasBusError(void);

VL53L0X_Status VL53L0X_Init(void)
{
    VL53L0X_Status status = VL53L0X_AssignAddresses();

    if (status == VL53L0X_OK) {
        g_vl53l0xInitialized = true;
    }

    return status;
}

VL53L0X_Status VL53L0X_InitSingle(VL53L0X_SensorId sensor)
{
    VL53L0X_Status status;

    if (!VL53L0X_IsSensorValid(sensor)) {
        return VL53L0X_ERROR_PARAM;
    }

    g_vl53l0xInitialized = false;
    VL53L0X_RestoreAssignedAddresses();
    for (uint8_t i = 0; i < VL53L0X_SENSOR_COUNT; i++) {
        g_vl53l0xDevices[i].online = false;
    }

    VL53L0X_ShutdownAll();
    VL53L0X_DelayMs(VL53L0X_BOOT_DELAY_MS);

    VL53L0X_SetXshut(sensor, true);
    VL53L0X_DelayMs(VL53L0X_BOOT_DELAY_MS);

    status = VL53L0X_CheckId(VL53L0X_DEFAULT_ADDR_7BIT);
    if (status != VL53L0X_OK) {
        return status;
    }

    status = VL53L0X_WriteReg8(VL53L0X_DEFAULT_ADDR_7BIT,
        VL53L0X_REG_I2C_SLAVE_DEVICE_ADDRESS, g_vl53l0xDevices[sensor].address);
    if (status != VL53L0X_OK) {
        return status;
    }

    VL53L0X_DelayMs(2U);
    status = VL53L0X_CheckId(g_vl53l0xDevices[sensor].address);
    if (status != VL53L0X_OK) {
        return status;
    }

    g_vl53l0xDevices[sensor].online = true;
    g_vl53l0xInitialized = true;
    return VL53L0X_OK;
}

VL53L0X_Status VL53L0X_InitSingleDefaultAddress(VL53L0X_SensorId sensor)
{
    VL53L0X_Status status;

    if (!VL53L0X_IsSensorValid(sensor)) {
        return VL53L0X_ERROR_PARAM;
    }

    g_vl53l0xInitialized = false;
    VL53L0X_RestoreAssignedAddresses();
    for (uint8_t i = 0; i < VL53L0X_SENSOR_COUNT; i++) {
        g_vl53l0xDevices[i].online = false;
    }

    VL53L0X_ShutdownAll();
    VL53L0X_DelayMs(50U);
    VL53L0X_SetXshut(sensor, true);
    VL53L0X_DelayMs(50U);

    status = VL53L0X_CheckId(VL53L0X_DEFAULT_ADDR_7BIT);
    if (status != VL53L0X_OK) {
        return status;
    }

    /*
     * 单模块硬件验证阶段不改 I2C 地址，直接使用默认 0x29。
     * 三模块同时在线时才需要 XSHUT 逐个改地址。
     */
    g_vl53l0xDevices[sensor].address = VL53L0X_DEFAULT_ADDR_7BIT;
    g_vl53l0xDevices[sensor].online = true;
    g_vl53l0xInitialized = true;
    return VL53L0X_OK;
}

VL53L0X_Status VL53L0X_DebugReadDefaultIds(
    VL53L0X_SensorId sensor, uint8_t *id0, uint8_t *id1, uint8_t *id2)
{
    VL53L0X_Status status;

    if (!VL53L0X_IsSensorValid(sensor) || (id0 == 0) ||
        (id1 == 0) || (id2 == 0)) {
        return VL53L0X_ERROR_PARAM;
    }

    *id0 = 0U;
    *id1 = 0U;
    *id2 = 0U;
    g_vl53l0xLastId[0] = 0U;
    g_vl53l0xLastId[1] = 0U;
    g_vl53l0xLastId[2] = 0U;

    /*
     * 纯硬件诊断：只读默认地址 0x29，不修改地址寄存器。
     * 这样可以排除“改地址后失败”对接线判断的干扰。
     */
    g_vl53l0xInitialized = false;
    VL53L0X_ShutdownAll();
    VL53L0X_DelayMs(50U);
    VL53L0X_SetXshut(sensor, true);
    VL53L0X_DelayMs(50U);

    status = VL53L0X_ReadReg8(VL53L0X_DEFAULT_ADDR_7BIT,
        VL53L0X_REG_IDENTIFICATION_MODEL_ID, id0);
    if (status != VL53L0X_OK) {
        return status;
    }

    (void) VL53L0X_ReadReg8(VL53L0X_DEFAULT_ADDR_7BIT,
        VL53L0X_REG_IDENTIFICATION_ID_1, id1);
    (void) VL53L0X_ReadReg8(VL53L0X_DEFAULT_ADDR_7BIT,
        VL53L0X_REG_IDENTIFICATION_ID_2, id2);

    g_vl53l0xLastId[0] = *id0;
    g_vl53l0xLastId[1] = *id1;
    g_vl53l0xLastId[2] = *id2;

    return (*id0 == VL53L0X_EXPECTED_MODEL_ID) ?
        VL53L0X_OK : VL53L0X_ERROR_ID_MISMATCH;
}

VL53L0X_Status VL53L0X_AssignAddresses(void)
{
    VL53L0X_Status status = VL53L0X_OK;

    g_vl53l0xInitialized = false;
    VL53L0X_RestoreAssignedAddresses();
    VL53L0X_ShutdownAll();
    VL53L0X_DelayMs(VL53L0X_BOOT_DELAY_MS);

    for (uint8_t i = 0; i < VL53L0X_SENSOR_COUNT; i++) {
        g_vl53l0xDevices[i].online = false;

        /* 每次只释放一个 XSHUT，避免多个模块同时占用默认地址 0x29。 */
        VL53L0X_SetXshut((VL53L0X_SensorId) i, true);
        VL53L0X_DelayMs(VL53L0X_BOOT_DELAY_MS);

        status = VL53L0X_CheckId(VL53L0X_DEFAULT_ADDR_7BIT);
        if (status != VL53L0X_OK) {
            return status;
        }

        status = VL53L0X_WriteReg8(VL53L0X_DEFAULT_ADDR_7BIT,
            VL53L0X_REG_I2C_SLAVE_DEVICE_ADDRESS, g_vl53l0xDevices[i].address);
        if (status != VL53L0X_OK) {
            return status;
        }

        VL53L0X_DelayMs(2U);
        status = VL53L0X_CheckId(g_vl53l0xDevices[i].address);
        if (status != VL53L0X_OK) {
            return status;
        }

        g_vl53l0xDevices[i].online = true;
    }

    g_vl53l0xInitialized = true;
    return VL53L0X_OK;
}

VL53L0X_Status VL53L0X_Probe(VL53L0X_SensorId sensor)
{
    if (!VL53L0X_IsSensorValid(sensor)) {
        return VL53L0X_ERROR_PARAM;
    }

    return VL53L0X_CheckId(g_vl53l0xDevices[sensor].address);
}

VL53L0X_Status VL53L0X_ReadDistance(VL53L0X_SensorId sensor, uint16_t *distance_mm)
{
    VL53L0X_Measurement measurement;
    VL53L0X_Status status;

    if (distance_mm == 0) {
        return VL53L0X_ERROR_PARAM;
    }

    status = VL53L0X_ReadMeasurement(sensor, &measurement);
    if (status == VL53L0X_OK) {
        *distance_mm = measurement.distance_mm;
    }

    return status;
}

VL53L0X_Status VL53L0X_ReadMeasurement(
    VL53L0X_SensorId sensor, VL53L0X_Measurement *measurement)
{
    uint8_t statusReg = 0;
    uint8_t raw[12] = {0};
    uint32_t elapsedMs = 0;
    uint8_t address;
    VL53L0X_Status status;

    if (!VL53L0X_IsSensorValid(sensor) || (measurement == 0)) {
        return VL53L0X_ERROR_PARAM;
    }
    if (!g_vl53l0xInitialized || !g_vl53l0xDevices[sensor].online) {
        return VL53L0X_ERROR_NOT_INITIALIZED;
    }

    address = g_vl53l0xDevices[sensor].address;
    g_vl53l0xLastStep = 1U;
    measurement->distance_mm = 0;
    measurement->ambient_count = 0;
    measurement->signal_count = 0;
    measurement->raw_status = 0;
    measurement->range_status = 0;
    measurement->valid = false;

    /*
     * 这个单次测距流程来自公开 Arduino 示例的寄存器级思路。
     * VL53L0X 完整初始化/校准参数仍建议后续接入 ST 官方 API。
     */
    status = VL53L0X_WriteReg8(address, VL53L0X_REG_SYSRANGE_START, 0x01U);
    if (status != VL53L0X_OK) {
        VL53L0X_SendStop();
        return status;
    }

    VL53L0X_DelayMs(10U);
    g_vl53l0xLastStep = 2U;
    while (elapsedMs < VL53L0X_RANGE_TIMEOUT_MS) {
        status = VL53L0X_ReadReg8(address, VL53L0X_REG_RESULT_RANGE_STATUS, &statusReg);
        if (status != VL53L0X_OK) {
            VL53L0X_SendStop();
            return status;
        }
        if ((statusReg & VL53L0X_RANGE_READY_MASK) != 0U) {
            break;
        }
        VL53L0X_DelayMs(1U);
        elapsedMs++;
    }

    if ((statusReg & VL53L0X_RANGE_READY_MASK) == 0U) {
        return VL53L0X_ERROR_NOT_READY;
    }

    g_vl53l0xLastStep = 3U;
    status = VL53L0X_ReadMulti(address, VL53L0X_REG_RESULT_RANGE_STATUS, raw, sizeof(raw));
    if (status != VL53L0X_OK) {
        VL53L0X_SendStop();
        return status;
    }

    measurement->raw_status = raw[0];
    measurement->range_status = (uint8_t) ((raw[0] & 0x78U) >> 3);
    measurement->ambient_count = ((uint16_t) raw[8] << 8) | raw[9];
    measurement->signal_count = ((uint16_t) raw[6] << 8) | raw[7];
    measurement->distance_mm = ((uint16_t) raw[10] << 8) | raw[11];
    measurement->valid = (measurement->range_status == 0U);

    g_vl53l0xLastStep = 4U;
    status = VL53L0X_WriteReg8(address, VL53L0X_REG_SYSTEM_INTERRUPT_CLEAR, 0x01U);
    if (status != VL53L0X_OK) {
        VL53L0X_SendStop();
        return status;
    }

    g_vl53l0xLastStep = 0U;
    return measurement->valid ? VL53L0X_OK : VL53L0X_ERROR_RANGE_STATUS;
}

uint8_t VL53L0X_GetAddress(VL53L0X_SensorId sensor)
{
    if (!VL53L0X_IsSensorValid(sensor)) {
        return 0U;
    }

    return g_vl53l0xDevices[sensor].address;
}

uint8_t VL53L0X_GetLastModelId(void)
{
    return g_vl53l0xLastId[0];
}

uint8_t VL53L0X_GetLastIdValue(uint8_t index)
{
    if (index >= sizeof(g_vl53l0xLastId)) {
        return 0U;
    }

    return g_vl53l0xLastId[index];
}

uint8_t VL53L0X_GetLastStep(void)
{
    return g_vl53l0xLastStep;
}

uint8_t VL53L0X_GetLastDebug(void)
{
    return g_vl53l0xLastDebug;
}

uint32_t VL53L0X_GetLastI2CStatus(void)
{
    return g_vl53l0xLastI2CStatus;
}

const char *VL53L0X_StatusString(VL53L0X_Status status)
{
    switch (status) {
        case VL53L0X_OK:
            return "OK";
        case VL53L0X_ERROR_PARAM:
            return "PARAM";
        case VL53L0X_ERROR_I2C_TIMEOUT:
            return "I2C_TIMEOUT";
        case VL53L0X_ERROR_I2C_NACK:
            return "I2C_NACK";
        case VL53L0X_ERROR_NOT_INITIALIZED:
            return "NOT_INITIALIZED";
        case VL53L0X_ERROR_NOT_READY:
            return "NOT_READY";
        case VL53L0X_ERROR_ID_MISMATCH:
            return "ID_MISMATCH";
        case VL53L0X_ERROR_RANGE_STATUS:
            return "RANGE_STATUS";
        case VL53L0X_ERROR_NEED_FULL_API:
            return "NEED_FULL_API";
        default:
            return "UNKNOWN";
    }
}

static bool VL53L0X_IsSensorValid(VL53L0X_SensorId sensor)
{
    return ((uint32_t) sensor < VL53L0X_SENSOR_COUNT);
}

static void VL53L0X_RestoreAssignedAddresses(void)
{
    for (uint8_t i = 0; i < VL53L0X_SENSOR_COUNT; i++) {
        g_vl53l0xDevices[i].address = g_vl53l0xAssignedAddresses[i];
    }
}

static void VL53L0X_DelayMs(uint32_t ms)
{
    while (ms > 0U) {
        DL_Common_delayCycles(CPUCLK_FREQ / 1000U);
        ms--;
    }
}

static void VL53L0X_SetXshut(VL53L0X_SensorId sensor, bool enabled)
{
    if (!VL53L0X_IsSensorValid(sensor)) {
        return;
    }

    if (enabled) {
        DL_GPIO_setPins(g_vl53l0xDevices[sensor].xshut_port,
            g_vl53l0xDevices[sensor].xshut_pin);
    } else {
        DL_GPIO_clearPins(g_vl53l0xDevices[sensor].xshut_port,
            g_vl53l0xDevices[sensor].xshut_pin);
    }
}

static void VL53L0X_ShutdownAll(void)
{
    for (uint8_t i = 0; i < VL53L0X_SENSOR_COUNT; i++) {
        VL53L0X_SetXshut((VL53L0X_SensorId) i, false);
    }
}

static VL53L0X_Status VL53L0X_CheckId(uint8_t address)
{
    uint8_t modelId = 0;
    VL53L0X_Status status = VL53L0X_ReadReg8(
        address, VL53L0X_REG_IDENTIFICATION_MODEL_ID, &modelId);

    if (status != VL53L0X_OK) {
        g_vl53l0xLastId[0] = 0U;
        g_vl53l0xLastId[1] = 0U;
        g_vl53l0xLastId[2] = 0U;
        return status;
    }

    g_vl53l0xLastId[0] = modelId;
    if (VL53L0X_ReadReg8(address, VL53L0X_REG_IDENTIFICATION_ID_1,
            &g_vl53l0xLastId[1]) != VL53L0X_OK) {
        g_vl53l0xLastId[1] = 0U;
    }
    if (VL53L0X_ReadReg8(address, VL53L0X_REG_IDENTIFICATION_ID_2,
            &g_vl53l0xLastId[2]) != VL53L0X_OK) {
        g_vl53l0xLastId[2] = 0U;
    }

    return (modelId == VL53L0X_EXPECTED_MODEL_ID) ?
        VL53L0X_OK : VL53L0X_ERROR_ID_MISMATCH;
}

static VL53L0X_Status VL53L0X_WriteReg8(uint8_t address, uint8_t reg, uint8_t value)
{
    uint8_t buffer[2] = {reg, value};

    return VL53L0X_I2cWrite(address, buffer, sizeof(buffer));
}

static VL53L0X_Status VL53L0X_ReadReg8(uint8_t address, uint8_t reg, uint8_t *value)
{
    return VL53L0X_ReadMulti(address, reg, value, 1U);
}

static VL53L0X_Status VL53L0X_ReadMulti(
    uint8_t address, uint8_t reg, uint8_t *buffer, uint8_t length)
{
    VL53L0X_Status status;

    if ((buffer == 0) || (length == 0U)) {
        return VL53L0X_ERROR_PARAM;
    }

    /*
     * GY-530 Arduino 例程使用 STOP 分隔“写寄存器地址”和“读数据”。
     * 临场排查阶段先采用这种更保守的事务形式，避免 repeated-start
     * 在飞线/接触不稳定时把总线状态拖死。
     */
    status = VL53L0X_I2cWrite(address, &reg, 1U);
    if (status != VL53L0X_OK) {
        return status;
    }

    return VL53L0X_I2cRead(address, buffer, length);
}

static VL53L0X_Status VL53L0X_I2cWrite(
    uint8_t address, const uint8_t *buffer, uint8_t length)
{
    uint16_t fifoCount;
    uint32_t guard = VL53L0X_I2C_TIMEOUT_LOOPS;
    uint32_t controllerStatus;
    VL53L0X_Status status;

    if ((buffer == 0) || (length == 0U)) {
        return VL53L0X_ERROR_PARAM;
    }

    g_vl53l0xLastDebug = 0U;

    status = VL53L0X_WaitBusIdle();
    if (status != VL53L0X_OK) {
        VL53L0X_PrepareTransfer();
        status = VL53L0X_WaitBusIdle();
    }
    if (status != VL53L0X_OK) {
        g_vl53l0xLastDebug = 11U;
        return status;
    }

    VL53L0X_PrepareTransfer();

    fifoCount = DL_I2C_fillControllerTXFIFO(
        I2C_VL53L0X_INST, (uint8_t *) buffer, length);
    if (fifoCount != length) {
        g_vl53l0xLastDebug = 12U;
        return VL53L0X_ERROR_I2C_TIMEOUT;
    }

    DL_I2C_startControllerTransfer(
        I2C_VL53L0X_INST, address, DL_I2C_CONTROLLER_DIRECTION_TX, length);

    DL_Common_delayCycles(16U);

    while ((DL_I2C_getControllerStatus(I2C_VL53L0X_INST) &
               DL_I2C_CONTROLLER_STATUS_BUSY) != 0U) {
        controllerStatus = DL_I2C_getControllerStatus(I2C_VL53L0X_INST);
        g_vl53l0xLastI2CStatus = controllerStatus;

        if ((controllerStatus & DL_I2C_CONTROLLER_STATUS_ERROR) != 0U) {
            DL_I2C_resetControllerTransfer(I2C_VL53L0X_INST);
            g_vl53l0xLastDebug = 14U;
            return VL53L0X_ERROR_I2C_NACK;
        }

        if (guard-- == 0U) {
            DL_I2C_resetControllerTransfer(I2C_VL53L0X_INST);
            g_vl53l0xLastDebug = 13U;
            return VL53L0X_ERROR_I2C_TIMEOUT;
        }
    }

    controllerStatus = DL_I2C_getControllerStatus(I2C_VL53L0X_INST);
    g_vl53l0xLastI2CStatus = controllerStatus;
    if ((controllerStatus & DL_I2C_CONTROLLER_STATUS_ERROR) != 0U) {
        DL_I2C_resetControllerTransfer(I2C_VL53L0X_INST);
        g_vl53l0xLastDebug = 14U;
        return VL53L0X_ERROR_I2C_NACK;
    }

    status = VL53L0X_WaitBusIdle();
    if (status != VL53L0X_OK) {
        g_vl53l0xLastDebug = 15U;
        return status;
    }

    return VL53L0X_HasBusError() ? VL53L0X_ERROR_I2C_NACK : VL53L0X_OK;
}

static VL53L0X_Status VL53L0X_I2cRead(uint8_t address, uint8_t *buffer, uint8_t length)
{
    uint32_t guard = VL53L0X_I2C_TIMEOUT_LOOPS;
    uint8_t index = 0;

    if ((buffer == 0) || (length == 0U)) {
        return VL53L0X_ERROR_PARAM;
    }

    VL53L0X_Status status = VL53L0X_WaitBusIdle();
    if (status != VL53L0X_OK) {
        return status;
    }

    VL53L0X_PrepareTransfer();
    DL_I2C_startControllerTransfer(
        I2C_VL53L0X_INST, address, DL_I2C_CONTROLLER_DIRECTION_RX, length);

    while (index < length) {
        if (!DL_I2C_isControllerRXFIFOEmpty(I2C_VL53L0X_INST)) {
            buffer[index] = DL_I2C_receiveControllerData(I2C_VL53L0X_INST);
            index++;
            guard = VL53L0X_I2C_TIMEOUT_LOOPS;
        } else if (guard-- == 0U) {
            return VL53L0X_ERROR_I2C_TIMEOUT;
        }

        if (VL53L0X_HasBusError()) {
            return VL53L0X_ERROR_I2C_NACK;
        }
    }

    status = VL53L0X_WaitBusIdle();
    if (status != VL53L0X_OK) {
        return status;
    }

    return VL53L0X_HasBusError() ? VL53L0X_ERROR_I2C_NACK : VL53L0X_OK;
}

static VL53L0X_Status VL53L0X_WaitBusIdle(void)
{
    uint32_t guard = VL53L0X_I2C_TIMEOUT_LOOPS;
    uint32_t controllerStatus;

    controllerStatus = DL_I2C_getControllerStatus(I2C_VL53L0X_INST);
    g_vl53l0xLastI2CStatus = controllerStatus;
    while ((controllerStatus & DL_I2C_CONTROLLER_STATUS_IDLE) == 0U) {
        if (guard-- == 0U) {
            g_vl53l0xLastI2CStatus = controllerStatus;
            return VL53L0X_ERROR_I2C_TIMEOUT;
        }
        controllerStatus = DL_I2C_getControllerStatus(I2C_VL53L0X_INST);
        g_vl53l0xLastI2CStatus = controllerStatus;
    }

    return VL53L0X_OK;
}

static VL53L0X_Status VL53L0X_WaitControllerIdle(void)
{
    uint32_t guard = VL53L0X_I2C_TIMEOUT_LOOPS;
    uint32_t controllerStatus;

    controllerStatus = DL_I2C_getControllerStatus(I2C_VL53L0X_INST);
    g_vl53l0xLastI2CStatus = controllerStatus;
    while ((controllerStatus & DL_I2C_CONTROLLER_STATUS_BUSY) != 0U) {
        if (guard-- == 0U) {
            g_vl53l0xLastI2CStatus = controllerStatus;
            return VL53L0X_ERROR_I2C_TIMEOUT;
        }
        controllerStatus = DL_I2C_getControllerStatus(I2C_VL53L0X_INST);
        g_vl53l0xLastI2CStatus = controllerStatus;
    }

    return VL53L0X_HasBusError() ? VL53L0X_ERROR_I2C_NACK : VL53L0X_OK;
}

static void VL53L0X_PrepareTransfer(void)
{
    /*
     * NACK 后控制器可能残留一次传输状态。每次新事务前清理状态，
     * 让三路扫描结果互不影响，便于硬件排查。
     */
    DL_I2C_resetControllerTransfer(I2C_VL53L0X_INST);
    DL_I2C_clearInterruptStatus(I2C_VL53L0X_INST, VL53L0X_I2C_CLEAR_INTERRUPTS);
    /* 杜邦线临时飞线阶段先降到 100 kHz，降低线长和接触不良带来的误码。 */
    DL_I2C_setTimerPeriod(I2C_VL53L0X_INST, VL53L0X_I2C_DEBUG_TIMER_PERIOD_100K);
    DL_I2C_flushControllerTXFIFO(I2C_VL53L0X_INST);
    DL_I2C_flushControllerRXFIFO(I2C_VL53L0X_INST);
}

static void VL53L0X_SendStop(void)
{
    DL_I2C_startControllerTransferAdvanced(I2C_VL53L0X_INST, 0U,
        DL_I2C_CONTROLLER_DIRECTION_TX, 0U,
        DL_I2C_CONTROLLER_START_DISABLE,
        DL_I2C_CONTROLLER_STOP_ENABLE,
        DL_I2C_CONTROLLER_ACK_DISABLE);
    (void) VL53L0X_WaitBusIdle();
    DL_I2C_clearInterruptStatus(I2C_VL53L0X_INST, VL53L0X_I2C_CLEAR_INTERRUPTS);
}

static bool VL53L0X_HasBusError(void)
{
    return (((DL_I2C_getControllerStatus(I2C_VL53L0X_INST) &
                DL_I2C_CONTROLLER_STATUS_ERROR) != 0U) ||
            ((DL_I2C_getRawInterruptStatus(I2C_VL53L0X_INST,
                DL_I2C_INTERRUPT_CONTROLLER_NACK) != 0U)));
}
