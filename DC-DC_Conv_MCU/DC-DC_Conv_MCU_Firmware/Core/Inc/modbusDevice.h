#ifndef INC_MODBUS_DEVICE_H_
#define INC_MODBUS_DEVICE_H_
#include "stm32g4xx_hal.h"
#include <stdint.h>
#ifndef MODBUS_SLAVE_ID
#define MODBUS_SLAVE_ID 1U
#endif
#define MODBUS_RX_BUFFER_SIZE 256U
#define MODBUS_TX_BUFFER_SIZE 256U
#define MODBUS_HOLDING_REG_COUNT 60U
#define MODBUS_INPUT_REG_COUNT 60U
#define MODBUS_COIL_COUNT 200U
#define MODBUS_DISCRETE_COUNT 200U
#define MODBUS_TX_TIMEOUT_MS 1000U
/*
 * Input Register map (FC04).
 * Номера в комментариях — 1-based Modbus register numbers.
 * Индексы массива inputRegisters[] — 0-based PDU addresses.
 */
typedef enum
{
    MODBUS_INPUT_REG_VIN             = 0U,  /* Register 01 */
    MODBUS_INPUT_REG_VOUT            = 1U,  /* Register 02 */
    MODBUS_INPUT_REG_VMID            = 2U,  /* Register 03 */
    MODBUS_INPUT_REG_IIN             = 3U,  /* Register 04 */
    MODBUS_INPUT_REG_IOUT            = 4U,  /* Register 05 */
    MODBUS_INPUT_REG_IL1             = 5U,  /* Register 06 */
    MODBUS_INPUT_REG_IL2             = 6U,  /* Register 07 */
    MODBUS_INPUT_REG_TEMPERATURE_1   = 7U,  /* Register 08 */
    MODBUS_INPUT_REG_TEMPERATURE_2   = 8U,  /* Register 09 */
    MODBUS_INPUT_REG_STATUS          = 9U,  /* Register 10 */

    MODBUS_INPUT_REG_PWR_IN_LOW      = 10U, /* Register 11: мощность батарейной стороны, младшее слово */
    MODBUS_INPUT_REG_PWR_IN_HIGH     = 11U, /* Register 12: мощность батарейной стороны, старшее слово */
    MODBUS_INPUT_REG_PWR_OUT_LOW     = 12U, /* Register 13: мощность стороны DC-шины, младшее слово */
    MODBUS_INPUT_REG_PWR_OUT_HIGH    = 13U, /* Register 14: мощность стороны DC-шины, старшее слово */
    MODBUS_INPUT_REG_EFFICIENCY      = 14U, /* Register 15: КПД, 0,01 %/бит */

    /* Registers 16-29 reserved. */

    MODBUS_INPUT_REG_ADC1_RANK1      = 29U, /* Register 30 */
    MODBUS_INPUT_REG_ADC1_RANK2      = 30U, /* Register 31 */
    MODBUS_INPUT_REG_ADC2_RANK1      = 31U, /* Register 32 */
    MODBUS_INPUT_REG_ADC2_RANK2      = 32U, /* Register 33 */
    MODBUS_INPUT_REG_ADC3_RANK1      = 33U, /* Register 34 */
    MODBUS_INPUT_REG_ADC3_RANK2      = 34U, /* Register 35 */
    MODBUS_INPUT_REG_ADC4_RANK1      = 35U, /* Register 36 */
    MODBUS_INPUT_REG_ADC4_RANK2      = 36U, /* Register 37 */
    MODBUS_INPUT_REG_ADC5_RANK1      = 37U, /* Register 38 */
    MODBUS_INPUT_REG_ADC5_RANK2      = 38U  /* Register 39 */
} ModbusInputRegister_t;

typedef struct {
 UART_HandleTypeDef *huart; GPIO_TypeDef *dePort; uint16_t dePin;
 uint8_t rxBuffer[MODBUS_RX_BUFFER_SIZE],txBuffer[MODBUS_TX_BUFFER_SIZE];
 uint16_t holdingRegisters[MODBUS_HOLDING_REG_COUNT],inputRegisters[MODBUS_INPUT_REG_COUNT];
 uint8_t coils[MODBUS_COIL_COUNT],discreteInputs[MODBUS_DISCRETE_COUNT];
 volatile uint8_t txBusy; uint32_t txStartedAt; uint8_t initialized;
} ModbusPort_t;
uint16_t calcCRC16ModBus(const uint8_t*,uint16_t);
HAL_StatusTypeDef Modbus_Init(ModbusPort_t*,UART_HandleTypeDef*,GPIO_TypeDef*,uint16_t);
HAL_StatusTypeDef Modbus_UART_StartReceive(ModbusPort_t*);
HAL_StatusTypeDef Modbus_UART_Reset(ModbusPort_t*);
void Modbus_CheckTimeout(ModbusPort_t*);
void Modbus_UART_RxEventCallback(UART_HandleTypeDef*,uint16_t);
void Modbus_UART_TxCompleteCallback(UART_HandleTypeDef*);
void Modbus_UART_ErrorCallback(UART_HandleTypeDef*);
HAL_StatusTypeDef Modbus_SendFrame(ModbusPort_t*,const uint8_t*,uint16_t);
#endif
