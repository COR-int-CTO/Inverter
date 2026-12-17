#include "modbusDevice.h"
#include "Registers_handler.h"
#include <string.h>
static ModbusPort_t *s_port;
static void Dir(ModbusPort_t*p,GPIO_PinState s){if(p&&p->dePort&&p->dePin)HAL_GPIO_WritePin(p->dePort,p->dePin,s);}
uint16_t calcCRC16ModBus(const uint8_t*b,uint16_t n){uint16_t c=0xFFFFU;if(!b)return 0;for(uint16_t i=0;i<n;i++){c^=b[i];for(uint8_t j=0;j<8;j++)c=(c&1U)?(uint16_t)((c>>1)^0xA001U):(uint16_t)(c>>1);}return c;}
HAL_StatusTypeDef Modbus_UART_StartReceive(ModbusPort_t*p){if(!p||!p->huart)return HAL_ERROR;if(p->txBusy)return HAL_BUSY;Dir(p,GPIO_PIN_RESET);HAL_StatusTypeDef s=HAL_UARTEx_ReceiveToIdle_DMA(p->huart,p->rxBuffer,MODBUS_RX_BUFFER_SIZE);if(s==HAL_OK&&p->huart->hdmarx)__HAL_DMA_DISABLE_IT(p->huart->hdmarx,DMA_IT_HT);return s;}
HAL_StatusTypeDef Modbus_UART_Reset(ModbusPort_t*p){if(!p||!p->huart)return HAL_ERROR;(void)HAL_UART_Abort(p->huart);p->txBusy=0;__HAL_UART_CLEAR_OREFLAG(p->huart);__HAL_UART_CLEAR_FEFLAG(p->huart);__HAL_UART_CLEAR_NEFLAG(p->huart);__HAL_UART_CLEAR_PEFLAG(p->huart);memset(p->rxBuffer,0,sizeof(p->rxBuffer));Dir(p,GPIO_PIN_RESET);return Modbus_UART_StartReceive(p);}
HAL_StatusTypeDef Modbus_Init(ModbusPort_t*p,UART_HandleTypeDef*u,GPIO_TypeDef*d,uint16_t pin){if(!p||!u)return HAL_ERROR;memset(p,0,sizeof(*p));p->huart=u;p->dePort=d;p->dePin=pin;p->initialized=1;s_port=p;Dir(p,GPIO_PIN_RESET);return Modbus_UART_StartReceive(p);}
HAL_StatusTypeDef Modbus_SendFrame(ModbusPort_t*p,const uint8_t*f,uint16_t n){if(!p||!p->huart||!f||!n||n+2U>MODBUS_TX_BUFFER_SIZE)return HAL_ERROR;if(p->txBusy)return HAL_BUSY;memcpy(p->txBuffer,f,n);uint16_t c=calcCRC16ModBus(p->txBuffer,n);p->txBuffer[n]=(uint8_t)c;p->txBuffer[n+1]=(uint8_t)(c>>8);p->txBusy=1;p->txStartedAt=HAL_GetTick();Dir(p,GPIO_PIN_SET);HAL_StatusTypeDef s=HAL_UART_Transmit_DMA(p->huart,p->txBuffer,n+2U);if(s!=HAL_OK){p->txBusy=0;Dir(p,GPIO_PIN_RESET);(void)Modbus_UART_StartReceive(p);}return s;}
void Modbus_UART_RxEventCallback(UART_HandleTypeDef*u,uint16_t n){ModbusPort_t*p=s_port;if(!p||!p->initialized||u!=p->huart)return;if(n>=4&&n<=MODBUS_RX_BUFFER_SIZE)Registers_handler(p,n);if(!p->txBusy)(void)Modbus_UART_StartReceive(p);}
void Modbus_UART_TxCompleteCallback(UART_HandleTypeDef*u){ModbusPort_t*p=s_port;if(!p||u!=p->huart)return;p->txBusy=0;Dir(p,GPIO_PIN_RESET);(void)Modbus_UART_StartReceive(p);}
void Modbus_UART_ErrorCallback(UART_HandleTypeDef*u){ModbusPort_t*p=s_port;if(p&&u==p->huart)(void)Modbus_UART_Reset(p);}
void Modbus_CheckTimeout(ModbusPort_t*p){if(p&&p->initialized&&p->txBusy&&HAL_GetTick()-p->txStartedAt>=MODBUS_TX_TIMEOUT_MS)(void)Modbus_UART_Reset(p);}
