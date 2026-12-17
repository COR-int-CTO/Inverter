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
