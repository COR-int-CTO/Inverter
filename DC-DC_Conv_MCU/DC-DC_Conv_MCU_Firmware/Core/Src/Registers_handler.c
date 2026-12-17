#include "Registers_handler.h"
#include "modbusSlave.h"
void Registers_handler(ModbusPort_t*p,uint16_t n){if(!p||n<4||n>MODBUS_RX_BUFFER_SIZE)return;if(p->rxBuffer[0]!=(uint8_t)MODBUS_SLAVE_ID)return;uint16_t got=(uint16_t)p->rxBuffer[n-2]|((uint16_t)p->rxBuffer[n-1]<<8);if(got!=calcCRC16ModBus(p->rxBuffer,n-2))return;Modbus_HandleRequest(p,n);}
